package com.ballmill.app.viewmodel

import android.app.Application
import android.bluetooth.le.ScanResult
import androidx.lifecycle.AndroidViewModel
import androidx.lifecycle.viewModelScope
import com.ballmill.app.ble.BleConnectionState
import com.ballmill.app.ble.BleManager
import com.ballmill.app.repository.MillRepository
import kotlinx.coroutines.Job
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.flow.update
import kotlinx.coroutines.launch
import kotlinx.serialization.json.Json
import kotlinx.serialization.json.JsonObject
import kotlinx.serialization.json.jsonObject
import kotlinx.serialization.json.jsonPrimitive

enum class ConnectionStatus { DISCONNECTED, BLE_SCANNING, BLE_CONNECTED, WIFI_CONNECTING, WIFI_CONNECTED }

data class ConnectionUiState(
    val status: ConnectionStatus = ConnectionStatus.DISCONNECTED,
    val savedIp: String = "",
    val bleDevices: List<ScanResult> = emptyList(),
    val showBleSheet: Boolean = false,
    val showWifiModal: Boolean = false,
    val ssid: String = "",
    val password: String = "",
    val assignedIp: String = "",
    val wifiError: String = ""
)

class ConnectionViewModel(application: Application) : AndroidViewModel(application) {

    private val bleManager = BleManager(application)
    // Shared repository reference — MillViewModel gets its own instance; we share the same here
    // via a singleton or pass it in. For simplicity, we expose bleManager for the mill VM.
    val ble: BleManager get() = bleManager

    private val _uiState = MutableStateFlow(ConnectionUiState())
    val uiState: StateFlow<ConnectionUiState> = _uiState.asStateFlow()

    val bleState: StateFlow<BleConnectionState> = bleManager.connectionState

    init {
        viewModelScope.launch {
            bleManager.wifiStatusFlow.collect { json ->
                handleWifiStatusResponse(json)
            }
        }
    }

    // ── WiFi modal ────────────────────────────────────────────────────────────

    fun openWifiModal()  = _uiState.update { it.copy(showWifiModal = true) }
    fun closeWifiModal() = _uiState.update { it.copy(showWifiModal = false, wifiError = "") }
    fun setSsid(v: String)     = _uiState.update { it.copy(ssid = v) }
    fun setPassword(v: String) = _uiState.update { it.copy(password = v) }

    fun connectWifi(millRepo: MillRepository) {
        val s = _uiState.value
        _uiState.update { it.copy(status = ConnectionStatus.WIFI_CONNECTING, wifiError = "") }
        viewModelScope.launch {
            val payload = """{"ssid":"${s.ssid}","password":"${s.password}"}"""
            val ok = bleManager.writeWifiConfig(payload)
            if (!ok) {
                _uiState.update { it.copy(status = ConnectionStatus.BLE_CONNECTED, wifiError = "Write failed") }
            }
            // Result arrives via wifiStatusFlow → handleWifiStatusResponse
        }
    }

    fun connectDirectIp(ip: String, millRepo: MillRepository) {
        viewModelScope.launch {
            _uiState.update { it.copy(status = ConnectionStatus.WIFI_CONNECTING) }
            millRepo.saveIp(ip)
            _uiState.update { it.copy(status = ConnectionStatus.WIFI_CONNECTED, savedIp = ip, assignedIp = ip) }
        }
    }

    fun getIpFromBle(millRepo: MillRepository) {
        viewModelScope.launch {
            val payload = """{"cmd":"get_ip"}"""
            bleManager.writeCommand(payload)
            // Response arrives via wifiStatusFlow → handleWifiStatusResponse
            // which fills assignedIp and calls millRepo implicitly via the caller
        }
    }

    // ── BLE scan ──────────────────────────────────────────────────────────────

    private var scanJob: Job? = null

    fun startScan() {
        scanJob?.cancel()
        _uiState.update { it.copy(status = ConnectionStatus.BLE_SCANNING, bleDevices = emptyList(), showBleSheet = true) }
        scanJob = viewModelScope.launch {
            bleManager.scan().collect { result ->
                val current = _uiState.value.bleDevices
                if (current.none { it.device.address == result.device.address }) {
                    _uiState.update { it.copy(bleDevices = current + result) }
                }
            }
        }
    }

    fun stopScan() {
        scanJob?.cancel()
        _uiState.update { it.copy(status = ConnectionStatus.DISCONNECTED) }
    }

    fun closeBleSheet() {
        stopScan()
        _uiState.update { it.copy(showBleSheet = false) }
    }

    fun connectBleDevice(result: ScanResult) {
        viewModelScope.launch {
            val ok = bleManager.connect(result.device)
            _uiState.update {
                it.copy(status = if (ok) ConnectionStatus.BLE_CONNECTED else ConnectionStatus.DISCONNECTED)
            }
        }
    }

    fun disconnectBle() {
        bleManager.disconnect()
        _uiState.update { it.copy(status = ConnectionStatus.DISCONNECTED) }
    }

    // ── Private ───────────────────────────────────────────────────────────────

    private fun handleWifiStatusResponse(json: String) {
        runCatching {
            val obj = Json.parseToJsonElement(json).jsonObject
            val ok = obj["ok"]?.jsonPrimitive?.content == "true"
            val ip = obj["ip"]?.jsonPrimitive?.content ?: ""
            if (ok && ip.isNotEmpty()) {
                _uiState.update {
                    it.copy(
                        status      = ConnectionStatus.WIFI_CONNECTED,
                        assignedIp  = ip,
                        savedIp     = ip,
                        showWifiModal = false
                    )
                }
            } else {
                _uiState.update {
                    it.copy(status = ConnectionStatus.BLE_CONNECTED, wifiError = "Connection failed")
                }
            }
        }
    }

    override fun onCleared() {
        super.onCleared()
        bleManager.disconnect()
    }
}

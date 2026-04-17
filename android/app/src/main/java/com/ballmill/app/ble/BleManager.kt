package com.ballmill.app.ble

import android.annotation.SuppressLint
import android.bluetooth.BluetoothAdapter
import android.bluetooth.BluetoothDevice
import android.bluetooth.BluetoothGatt
import android.bluetooth.BluetoothGattCallback
import android.bluetooth.BluetoothGattCharacteristic
import android.bluetooth.BluetoothGattDescriptor
import android.bluetooth.BluetoothManager
import android.bluetooth.BluetoothProfile
import android.bluetooth.le.ScanCallback
import android.bluetooth.le.ScanFilter
import android.bluetooth.le.ScanResult
import android.bluetooth.le.ScanSettings
import android.content.Context
import android.os.ParcelUuid
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.channels.Channel
import kotlinx.coroutines.channels.awaitClose
import kotlinx.coroutines.flow.Flow
import kotlinx.coroutines.flow.MutableSharedFlow
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asSharedFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.flow.callbackFlow
import kotlinx.coroutines.launch
import kotlinx.coroutines.withTimeoutOrNull
import java.util.UUID

enum class BleConnectionState { DISCONNECTED, CONNECTING, CONNECTED }

@SuppressLint("MissingPermission")
class BleManager(private val context: Context) {

    companion object {
        val SERVICE_UUID:   UUID = UUID.fromString("12345678-1234-1234-1234-1234567890AB")
        val CMD_UUID:       UUID = UUID.fromString("12345678-1234-1234-1234-1234567890A1")
        val TELEMETRY_UUID: UUID = UUID.fromString("12345678-1234-1234-1234-1234567890A2")
        val WIFI_CFG_UUID:  UUID = UUID.fromString("12345678-1234-1234-1234-1234567890A3")
        val WIFI_STAT_UUID: UUID = UUID.fromString("12345678-1234-1234-1234-1234567890A4")
        val CCCD_UUID:      UUID = UUID.fromString("00002902-0000-1000-8000-00805f9b34fb")
    }

    private val bluetoothAdapter: BluetoothAdapter =
        (context.getSystemService(Context.BLUETOOTH_SERVICE) as BluetoothManager).adapter

    private val scope = CoroutineScope(Dispatchers.IO + SupervisorJob())

    private val _connectionState = MutableStateFlow(BleConnectionState.DISCONNECTED)
    val connectionState: StateFlow<BleConnectionState> = _connectionState.asStateFlow()

    private val _telemetry   = MutableSharedFlow<String>(replay = 1)
    val telemetryFlow = _telemetry.asSharedFlow()

    private val _wifiStatus  = MutableSharedFlow<String>(replay = 1)
    val wifiStatusFlow = _wifiStatus.asSharedFlow()

    private var gatt: BluetoothGatt? = null

    // CONFLATED so a missed write result never blocks
    private val writeChannel   = Channel<Boolean>(Channel.CONFLATED)
    // Rendezvous — we drain it before each connect to avoid stale values
    private val connectChannel = Channel<Boolean>(Channel.RENDEZVOUS)

    // ── Scanning ──────────────────────────────────────────────────────────────

    fun scan(): Flow<ScanResult> = callbackFlow {
        val scanner = bluetoothAdapter.bluetoothLeScanner
            ?: run { close(IllegalStateException("BT scanner unavailable")); return@callbackFlow }

        val callback = object : ScanCallback() {
            override fun onScanResult(callbackType: Int, result: ScanResult) {
                trySend(result)
            }
            override fun onScanFailed(errorCode: Int) {
                close(IllegalStateException("Scan failed: $errorCode"))
            }
        }
        val filters  = listOf(ScanFilter.Builder().setServiceUuid(ParcelUuid(SERVICE_UUID)).build())
        val settings = ScanSettings.Builder().setScanMode(ScanSettings.SCAN_MODE_LOW_LATENCY).build()
        scanner.startScan(filters, settings, callback)
        awaitClose { scanner.stopScan(callback) }
    }

    // ── Connection ────────────────────────────────────────────────────────────

    suspend fun connect(device: BluetoothDevice): Boolean {
        // Close any old GATT so Android doesn't reuse a stale handle
        gatt?.close()
        gatt = null

        _connectionState.value = BleConnectionState.CONNECTING

        gatt = device.connectGatt(context, false, gattCallback, BluetoothDevice.TRANSPORT_LE)
            ?: return false

        // Await service discovery (or failure) with a generous timeout
        val result = withTimeoutOrNull(15_000L) { connectChannel.receive() } ?: false
        if (!result) {
            gatt?.close()
            gatt = null
            _connectionState.value = BleConnectionState.DISCONNECTED
        }
        return result
    }

    private val gattCallback = object : BluetoothGattCallback() {

        override fun onConnectionStateChange(gatt: BluetoothGatt, status: Int, newState: Int) {
            if (status != BluetoothGatt.GATT_SUCCESS) {
                // Transport error (common Android bug: status 133 / 8 / 22)
                _connectionState.value = BleConnectionState.DISCONNECTED
                connectChannel.trySend(false)
                gatt.close()
                this@BleManager.gatt = null
                return
            }
            when (newState) {
                BluetoothProfile.STATE_CONNECTED    -> {
                    _connectionState.value = BleConnectionState.CONNECTED
                    gatt.discoverServices()
                }
                BluetoothProfile.STATE_DISCONNECTED -> {
                    _connectionState.value = BleConnectionState.DISCONNECTED
                    connectChannel.trySend(false)
                }
            }
        }

        override fun onServicesDiscovered(gatt: BluetoothGatt, status: Int) {
            if (status == BluetoothGatt.GATT_SUCCESS) {
                connectChannel.trySend(true)
                enableNotify(TELEMETRY_UUID)
                enableNotify(WIFI_STAT_UUID)
            } else {
                connectChannel.trySend(false)
            }
        }

        @Suppress("DEPRECATION")
        override fun onCharacteristicChanged(
            gatt: BluetoothGatt,
            characteristic: BluetoothGattCharacteristic
        ) {
            val json = String(characteristic.value ?: return, Charsets.UTF_8)
            scope.launch {
                when (characteristic.uuid) {
                    TELEMETRY_UUID -> _telemetry.emit(json)
                    WIFI_STAT_UUID -> _wifiStatus.emit(json)
                }
            }
        }

        override fun onCharacteristicWrite(
            gatt: BluetoothGatt,
            characteristic: BluetoothGattCharacteristic,
            status: Int
        ) {
            writeChannel.trySend(status == BluetoothGatt.GATT_SUCCESS)
        }
    }

    // ── Helpers ───────────────────────────────────────────────────────────────

    @Suppress("DEPRECATION")
    private fun enableNotify(charUuid: UUID) {
        val char = gatt?.getService(SERVICE_UUID)?.getCharacteristic(charUuid) ?: return
        gatt?.setCharacteristicNotification(char, true)
        char.getDescriptor(CCCD_UUID)?.let { desc ->
            desc.value = BluetoothGattDescriptor.ENABLE_NOTIFICATION_VALUE
            gatt?.writeDescriptor(desc)
        }
    }

    @Suppress("DEPRECATION")
    suspend fun writeCharacteristic(uuid: UUID, payload: String): Boolean {
        val char = gatt?.getService(SERVICE_UUID)?.getCharacteristic(uuid) ?: return false
        char.value = payload.toByteArray(Charsets.UTF_8)
        char.writeType = BluetoothGattCharacteristic.WRITE_TYPE_DEFAULT
        gatt?.writeCharacteristic(char) ?: return false
        return withTimeoutOrNull(5_000L) { writeChannel.receive() } ?: false
    }

    suspend fun writeCommand(json: String)    = writeCharacteristic(CMD_UUID, json)
    suspend fun writeWifiConfig(json: String) = writeCharacteristic(WIFI_CFG_UUID, json)

    fun disconnect() {
        gatt?.disconnect()
        gatt?.close()
        gatt = null
        _connectionState.value = BleConnectionState.DISCONNECTED
    }
}

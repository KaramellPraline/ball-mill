package com.ballmill.app.repository

import android.content.Context
import androidx.datastore.preferences.core.edit
import androidx.datastore.preferences.core.stringPreferencesKey
import androidx.datastore.preferences.preferencesDataStore
import com.ballmill.app.model.MillConfig
import com.ballmill.app.model.RuntimeUpdate
import com.ballmill.app.model.TelemetryState
import com.ballmill.app.network.RestClient
import com.ballmill.app.network.WebSocketClient
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.first

private val Context.millConnectionStore by preferencesDataStore(name = "mill_connection")

private const val DEFAULT_HOST = "my-ball-mill.local"

class MillRepository(private val context: Context) {

    private val restClient = RestClient()
    val wsClient = WebSocketClient()

    private val ipKey = stringPreferencesKey("esp_ip")

    val telemetry: StateFlow<TelemetryState> = wsClient.telemetry
    val wsConnected: StateFlow<Boolean>       = wsClient.connected

    suspend fun loadSavedIp(): String =
        context.millConnectionStore.data.first()[ipKey] ?: DEFAULT_HOST

    suspend fun saveIp(ip: String) {
        context.millConnectionStore.edit { it[ipKey] = ip }
        restClient.baseUrl = "http://$ip"
        wsClient.connect(ip)
    }

    suspend fun initBaseUrlFromSavedIp(): Boolean {
        val host = loadSavedIp()
        restClient.baseUrl = "http://$host"
        wsClient.connect(host)
        return true
    }

    suspend fun sendSettings(maxRpm: Int, kp: Float, ki: Float, kd: Float) =
        restClient.postSettings(maxRpm, kp, ki, kd)

    suspend fun configure(config: MillConfig) = restClient.postConfig(config)
    suspend fun start()  = restClient.postStart()
    suspend fun pause()  = restClient.postPause()
    suspend fun stop()   = restClient.postStop()
    suspend fun runtimeUpdate(update: RuntimeUpdate) = restClient.postRuntimeUpdate(update)
    suspend fun setLed(on: Boolean, brightness: Int = 255) = restClient.postLed(on, brightness)
    suspend fun getStatus(): String = restClient.getStatus()
    fun currentHost(): String = restClient.baseUrl.removePrefix("http://")
}

package com.ballmill.app.network

import com.ballmill.app.model.MillConfig
import com.ballmill.app.model.RuntimeUpdate
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.withContext
import kotlinx.serialization.encodeToString
import kotlinx.serialization.json.Json
import okhttp3.MediaType.Companion.toMediaType
import okhttp3.OkHttpClient
import okhttp3.Request
import okhttp3.RequestBody.Companion.toRequestBody
import java.util.concurrent.TimeUnit

class RestClient {

    private val client = OkHttpClient.Builder()
        .connectTimeout(5, TimeUnit.SECONDS)
        .readTimeout(5, TimeUnit.SECONDS)
        .build()

    private val json = Json { ignoreUnknownKeys = true }
    private val jsonMedia = "application/json; charset=utf-8".toMediaType()

    var baseUrl: String = ""

    private suspend fun post(path: String, body: String = "{}"): Result<Unit> =
        withContext(Dispatchers.IO) {
            runCatching {
                val request = Request.Builder()
                    .url("$baseUrl$path")
                    .post(body.toRequestBody(jsonMedia))
                    .build()
                client.newCall(request).execute().use { resp ->
                    if (!resp.isSuccessful) error("HTTP ${resp.code}")
                }
            }
        }

    suspend fun postConfig(config: MillConfig): Result<Unit> =
        post("/control/config", json.encodeToString(config))

    suspend fun postStart(): Result<Unit> = post("/control/start")
    suspend fun postPause(): Result<Unit> = post("/control/pause")
    suspend fun postStop(): Result<Unit>  = post("/control/stop")

    suspend fun postRuntimeUpdate(update: RuntimeUpdate): Result<Unit> =
        post("/control/runtime_update", json.encodeToString(update))

    suspend fun postLed(on: Boolean, brightness: Int = 255): Result<Unit> =
        post("/control/led", """{"state":"${if (on) "on" else "off"}","brightness":$brightness}""")

    suspend fun postSettings(maxRpm: Int, kp: Float, ki: Float, kd: Float): Result<Unit> =
        post("/control/settings", """{"max_rpm":$maxRpm,"pid_kp":$kp,"pid_ki":$ki,"pid_kd":$kd}""")

    suspend fun getStatus(): String = withContext(Dispatchers.IO) {
        runCatching {
            val req = Request.Builder().url("$baseUrl/status").get().build()
            client.newCall(req).execute().use { it.body?.string() ?: "" }
        }.getOrElse { throw it }
    }
}

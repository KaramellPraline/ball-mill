package com.ballmill.app.model

import kotlinx.serialization.Serializable

@Serializable
data class MillConfig(
    val mode: String,
    val value: Int = 0,
    val rpm: Int,
    val drum: String,
    val weight: Int = 0,
    val material: String = ""
)

@Serializable
data class RuntimeUpdate(
    val rpm: Int? = null,
    val value: Int? = null
)

@Serializable
data class TelemetryMessage(
    val time: Int = 0,
    val revolutions: Int = 0,
    val rpm: Float = 0f,
    val status: String = "stopped",
    val hall_rpm: Float = 0f,
    val hall_count: Int = 0,
    val position: String = "unknown",
    val power_w: Float = 0f,
    val voltage: Float = 0f,
    val current: Float = 0f
) {
    fun toTelemetryState() = com.ballmill.app.model.TelemetryState(
        timeElapsed  = time,
        revolutions  = revolutions,
        rpm          = rpm,
        status       = MillStatus.fromString(status),
        hallRpm      = hall_rpm,
        hallCount    = hall_count,
        position     = position,
        powerW       = power_w,
        voltage      = voltage,
        current      = current
    )
}

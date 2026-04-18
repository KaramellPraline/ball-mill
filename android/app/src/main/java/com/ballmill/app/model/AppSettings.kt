package com.ballmill.app.model

import kotlinx.serialization.Serializable

@Serializable
data class AppSettings(
    val maxPowerW: Float = 100f,
    val maxRpm: Int = 160,
    val pidKp: Float = 2.0f,
    val pidKi: Float = 0.8f,
    val pidKd: Float = 0.05f
)

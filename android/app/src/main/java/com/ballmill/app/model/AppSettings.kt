package com.ballmill.app.model

import kotlinx.serialization.Serializable

@Serializable
data class AppSettings(
    val maxPowerW: Float = 100f
)

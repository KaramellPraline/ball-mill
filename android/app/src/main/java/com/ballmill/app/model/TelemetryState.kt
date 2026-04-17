package com.ballmill.app.model

data class TelemetryState(
    val timeElapsed: Int = 0,
    val revolutions: Int = 0,
    val rpm: Float = 0f,
    val status: MillStatus = MillStatus.STOPPED,
    val hallRpm: Float = 0f,
    val hallCount: Int = 0,
    val position: String = "unknown",
    val powerW: Float = 0f,
    val voltage: Float = 0f,
    val current: Float = 0f
) {
    val elapsedFormatted: String
        get() {
            val h = timeElapsed / 3600
            val m = (timeElapsed % 3600) / 60
            val s = timeElapsed % 60
            return "%02d:%02d:%02d".format(h, m, s)
        }
}

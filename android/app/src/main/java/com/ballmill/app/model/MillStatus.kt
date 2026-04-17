package com.ballmill.app.model

enum class MillStatus {
    RUNNING, PAUSED, STOPPED, ALIGNING;

    companion object {
        fun fromString(s: String): MillStatus = when (s.lowercase()) {
            "running"  -> RUNNING
            "paused"   -> PAUSED
            "aligning" -> ALIGNING
            else       -> STOPPED
        }
    }
}

package com.ballmill.app.model

enum class RunMode {
    TIME,
    ROTATIONS,
    MANUAL,
    PRESETS;

    fun toApiString(): String = when (this) {
        TIME -> "time"
        ROTATIONS -> "rotations"
        MANUAL -> "manual"
        PRESETS -> "manual"
    }
}

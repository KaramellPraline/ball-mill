package com.ballmill.app.model

import kotlinx.serialization.Serializable
import java.util.UUID

@Serializable
data class Preset(
    val id: String = UUID.randomUUID().toString(),
    val name: String,
    val mode: String,       // "time" | "rotations"
    val value: Int,         // seconds (time) or count (rotations)
    val rpm: Int,
    val weight: Int,        // grams
    val drum: String,       // "A" | "B" | "C"
    val material: String
) {
    val displayValue: String
        get() = if (mode == "time") {
            val h = value / 3600
            val m = (value % 3600) / 60
            if (h > 0) "${h}h ${m}min" else "${m} min"
        } else {
            "$value rev"
        }
}

package com.ballmill.app.model

import kotlinx.serialization.Serializable
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale
import java.util.UUID

@Serializable
data class HistoryEntry(
    val id: String = UUID.randomUUID().toString(),
    val timestamp: Long = System.currentTimeMillis(),
    val mode: String,
    val targetValue: Int,
    val rpm: Int,
    val drum: String,
    val weight: Int,
    val material: String,
    val actualDuration: Int,       // seconds
    val actualRevolutions: Int,
    val completionReason: String   // "completed" | "stopped" | "error"
) {
    val timestampFormatted: String
        get() = SimpleDateFormat("dd.MM.yyyy HH:mm", Locale.getDefault())
            .format(Date(timestamp))

    val summaryLabel: String
        get() = when (mode) {
            "time" -> {
                val h = targetValue / 3600
                val m = (targetValue % 3600) / 60
                if (h > 0) "${h}h ${m}min" else "${m}min"
            }
            "rotations" -> "$targetValue rev"
            else -> "Manual"
        }
}

package com.ballmill.app.ui.main

import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.Spacer
import androidx.compose.material3.Card
import androidx.compose.material3.CardDefaults
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import com.ballmill.app.model.TelemetryState

@Composable
fun StatusCard(
    telemetry: TelemetryState,
    maxPowerW: Float = 0f,
    energyWh: Float = 0f,
    modifier: Modifier = Modifier
) {
    val loadPct = if (maxPowerW > 0f) (telemetry.powerW / maxPowerW * 100f).coerceIn(0f, 999f) else null

    Card(
        modifier = modifier.fillMaxWidth(),
        colors   = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surface)
    ) {
        Column(modifier = Modifier.fillMaxWidth().padding(16.dp)) {
            Row(
                modifier = Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.SpaceEvenly
            ) {
                StatItem("Elapsed",     telemetry.elapsedFormatted)
                StatItem("Revolutions", telemetry.revolutions.toString())
                StatItem("RPM",         "%.1f".format(telemetry.rpm))
            }
            if (telemetry.powerW > 0f || loadPct != null || energyWh >= 0.001f) {
                Row(
                    modifier = Modifier.fillMaxWidth().padding(top = 8.dp),
                    horizontalArrangement = Arrangement.SpaceEvenly
                ) {
                    StatItem("Power",   "%.1fW".format(telemetry.powerW))
                    if (loadPct != null)
                        StatItem("Load", "%.0f%%".format(loadPct))
                    StatItem("Current", "%.2fA".format(telemetry.current))
                    if (energyWh >= 0.001f)
                        StatItem("Energy", "%.2f Wh".format(energyWh))
                }
            }
        }
    }
}

@Composable
private fun StatItem(label: String, value: String) {
    Column(horizontalAlignment = Alignment.CenterHorizontally) {
        Text(
            text  = value,
            style = MaterialTheme.typography.headlineSmall,
            fontWeight = FontWeight.Bold,
            color = MaterialTheme.colorScheme.primary
        )
        Text(
            text  = label,
            style = MaterialTheme.typography.labelMedium,
            color = MaterialTheme.colorScheme.onSurface.copy(alpha = 0.6f)
        )
    }
}

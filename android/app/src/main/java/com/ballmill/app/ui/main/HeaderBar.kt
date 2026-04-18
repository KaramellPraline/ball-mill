package com.ballmill.app.ui.main

import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.filled.Bluetooth
import androidx.compose.material.icons.filled.BluetoothConnected
import androidx.compose.material.icons.filled.FlashlightOff
import androidx.compose.material.icons.filled.FlashlightOn
import androidx.compose.material.icons.filled.Settings
import androidx.compose.material.icons.filled.Wifi
import androidx.compose.material.icons.filled.WifiOff
import androidx.compose.material3.Icon
import androidx.compose.material3.IconButton
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Surface
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import com.ballmill.app.model.MillStatus
import com.ballmill.app.ui.theme.StatusAligning
import com.ballmill.app.viewmodel.ConnectionStatus
import com.ballmill.app.viewmodel.ConnectionUiState
import com.ballmill.app.ui.theme.StatusPaused
import com.ballmill.app.ui.theme.StatusRunning
import com.ballmill.app.ui.theme.StatusStopped

@Composable
fun HeaderBar(
    connectionState: ConnectionUiState,
    telemetryStatus: MillStatus,
    flashlightOn: Boolean,
    onFlashlightClick: () -> Unit,
    onSettingsClick: () -> Unit,  // also used by connection icon → routes to Settings
    modifier: Modifier = Modifier
) {
    Row(
        modifier = modifier.fillMaxWidth(),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.SpaceBetween
    ) {
        Text(
            text       = "Ball Mill",
            style      = MaterialTheme.typography.headlineMedium,
            fontWeight = FontWeight.Bold
        )

        Row(verticalAlignment = Alignment.CenterVertically) {
            IconButton(onClick = onFlashlightClick) {
                Icon(
                    imageVector        = if (flashlightOn) Icons.Default.FlashlightOn else Icons.Default.FlashlightOff,
                    contentDescription = "Flashlight",
                    tint               = if (flashlightOn) MaterialTheme.colorScheme.tertiary
                                         else MaterialTheme.colorScheme.onSurface.copy(alpha = 0.5f)
                )
            }
            // Connection icon — tapping navigates to Settings → connection section
            IconButton(onClick = onSettingsClick) {
                val (icon, tint) = when (connectionState.status) {
                    ConnectionStatus.WIFI_CONNECTED  ->
                        Icons.Default.Wifi to MaterialTheme.colorScheme.primary
                    ConnectionStatus.BLE_CONNECTED   ->
                        Icons.Default.BluetoothConnected to MaterialTheme.colorScheme.primary
                    ConnectionStatus.BLE_SCANNING,
                    ConnectionStatus.WIFI_CONNECTING ->
                        Icons.Default.Bluetooth to MaterialTheme.colorScheme.tertiary
                    ConnectionStatus.DISCONNECTED    ->
                        Icons.Default.WifiOff to MaterialTheme.colorScheme.onSurface.copy(alpha = 0.4f)
                }
                Icon(imageVector = icon, contentDescription = "Connection settings", tint = tint)
            }
            IconButton(onClick = onSettingsClick) {
                Icon(
                    imageVector        = Icons.Default.Settings,
                    contentDescription = "Settings",
                    tint               = MaterialTheme.colorScheme.onSurface.copy(alpha = 0.7f)
                )
            }
            Spacer(Modifier.width(4.dp))
            StatusPill(telemetryStatus)
        }
    }
}

@Composable
private fun StatusPill(status: MillStatus) {
    val (label, color) = when (status) {
        MillStatus.RUNNING  -> "Running"  to StatusRunning
        MillStatus.PAUSED   -> "Paused"   to StatusPaused
        MillStatus.ALIGNING -> "Aligning" to StatusAligning
        MillStatus.STOPPED  -> "Stopped"  to StatusStopped
    }
    Surface(
        shape    = RoundedCornerShape(50),
        color    = color.copy(alpha = 0.2f),
        modifier = Modifier.padding(end = 4.dp)
    ) {
        Row(
            modifier           = Modifier.padding(horizontal = 10.dp, vertical = 4.dp),
            verticalAlignment  = Alignment.CenterVertically
        ) {
            Surface(
                shape    = RoundedCornerShape(50),
                color    = color,
                modifier = Modifier.size(8.dp)
            ) {}
            Spacer(Modifier.width(6.dp))
            Text(
                text  = label,
                style = MaterialTheme.typography.labelSmall,
                color = color
            )
        }
    }
}

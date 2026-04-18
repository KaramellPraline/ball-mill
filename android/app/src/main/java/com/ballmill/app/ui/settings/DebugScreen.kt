package com.ballmill.app.ui.settings

import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.filled.ArrowBack
import androidx.compose.material3.Button
import androidx.compose.material3.ButtonDefaults
import androidx.compose.material3.ExperimentalMaterial3Api
import androidx.compose.material3.HorizontalDivider
import androidx.compose.material3.Icon
import androidx.compose.material3.IconButton
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.Scaffold
import androidx.compose.material3.Text
import androidx.compose.material3.TopAppBar
import androidx.compose.runtime.Composable
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.lifecycle.viewmodel.compose.viewModel
import com.ballmill.app.notifications.NotificationHelper
import com.ballmill.app.viewmodel.ConnectionViewModel
import com.ballmill.app.viewmodel.MillViewModel

@OptIn(ExperimentalMaterial3Api::class)
@Composable
fun DebugScreen(
    onBack: () -> Unit,
    connVm: ConnectionViewModel = viewModel(),
    millVm: MillViewModel       = viewModel()
) {
    val context     = LocalContext.current
    val connState   by connVm.uiState.collectAsState()
    val millState   by millVm.uiState.collectAsState()
    val wsConnected by millVm.repository.wsConnected.collectAsState()
    val telemetry   = millState.telemetry
    var testResult  by remember { mutableStateOf("") }

    Scaffold(
        topBar = {
            TopAppBar(
                title = { Text("Debug") },
                navigationIcon = {
                    IconButton(onClick = onBack) {
                        Icon(Icons.Default.ArrowBack, contentDescription = "Back")
                    }
                }
            )
        }
    ) { padding ->
        Column(
            modifier = Modifier
                .fillMaxSize()
                .padding(padding)
                .verticalScroll(rememberScrollState())
                .padding(horizontal = 16.dp, vertical = 8.dp)
        ) {

            // ── Connection ────────────────────────────────────────────────────
            SectionHeader(title = "Connection")

            DebugRow("Host", millVm.repository.currentHost())
            DebugRow("WebSocket", if (wsConnected) "Connected" else "Disconnected",
                valueColor = if (wsConnected) MaterialTheme.colorScheme.primary
                             else MaterialTheme.colorScheme.error)
            DebugRow("App connection status", connState.status.name)
            if (connState.assignedIp.isNotEmpty()) DebugRow("Assigned IP", connState.assignedIp)

            Spacer(Modifier.height(12.dp))
            Button(
                onClick = { testResult = "Testing…"; connVm.testConnection(millVm.repository) { testResult = it } },
                modifier = Modifier.fillMaxWidth()
            ) { Text("Test /status") }
            if (testResult.isNotEmpty()) {
                Spacer(Modifier.height(6.dp))
                Text(
                    testResult,
                    style = MaterialTheme.typography.bodySmall.copy(fontFamily = FontFamily.Monospace),
                    color = if (testResult.startsWith("OK")) MaterialTheme.colorScheme.primary
                            else MaterialTheme.colorScheme.error
                )
            }

            // ── Live Telemetry ────────────────────────────────────────────────
            Spacer(Modifier.height(24.dp))
            HorizontalDivider()
            Spacer(Modifier.height(12.dp))
            SectionHeader(title = "Live Telemetry")

            DebugRow("Status",      telemetry.status.name)
            DebugRow("Elapsed",     telemetry.elapsedFormatted)
            DebugRow("Revolutions", telemetry.revolutions.toString())
            DebugRow("RPM",         "%.1f".format(telemetry.rpm))
            DebugRow("Hall RPM",    "%.1f".format(telemetry.hallRpm))
            DebugRow("Hall count",  telemetry.hallCount.toString())
            DebugRow("Position",    telemetry.position)
            DebugRow("Power",       "%.1f W".format(telemetry.powerW))
            DebugRow("Voltage",     "%.2f V".format(telemetry.voltage))
            DebugRow("Current",     "%.2f A".format(telemetry.current))
            DebugRow("Energy",      "%.3f Wh".format(millState.accumulatedEnergyWh))

            // ── Notification Triggers ─────────────────────────────────────────
            Spacer(Modifier.height(24.dp))
            HorizontalDivider()
            Spacer(Modifier.height(12.dp))
            SectionHeader(title = "Trigger Notifications")

            Text(
                "Send test notifications manually to verify they work.",
                style = MaterialTheme.typography.bodySmall,
                color = MaterialTheme.colorScheme.onSurface.copy(alpha = 0.6f)
            )
            Spacer(Modifier.height(10.dp))

            Button(
                onClick  = { NotificationHelper.showCompletion(context, "Test run completed", 1.23f) },
                modifier = Modifier.fillMaxWidth()
            ) { Text("Test — Completion (with Energy)") }

            Spacer(Modifier.height(6.dp))
            OutlinedButton(
                onClick  = { NotificationHelper.showPaused(context) },
                modifier = Modifier.fillMaxWidth()
            ) { Text("Test — Paused") }

            Spacer(Modifier.height(6.dp))
            OutlinedButton(
                onClick  = { NotificationHelper.showError(context, "Simulated error from debug screen") },
                modifier = Modifier.fillMaxWidth(),
                colors   = ButtonDefaults.outlinedButtonColors(contentColor = MaterialTheme.colorScheme.error)
            ) { Text("Test — Error") }

            Spacer(Modifier.height(6.dp))
            OutlinedButton(
                onClick  = { NotificationHelper.showControllerAvailable(context) },
                modifier = Modifier.fillMaxWidth()
            ) { Text("Test — Controller Online") }

            Spacer(Modifier.height(16.dp))
        }
    }
}

@Composable
private fun DebugRow(
    label: String,
    value: String,
    valueColor: androidx.compose.ui.graphics.Color = MaterialTheme.colorScheme.onSurface
) {
    Row(
        modifier = Modifier
            .fillMaxWidth()
            .padding(vertical = 3.dp)
    ) {
        Text(
            label,
            style    = MaterialTheme.typography.bodySmall,
            color    = MaterialTheme.colorScheme.onSurface.copy(alpha = 0.6f),
            modifier = Modifier.weight(1f)
        )
        Text(
            value,
            style      = MaterialTheme.typography.bodySmall.copy(fontFamily = FontFamily.Monospace),
            color      = valueColor,
            fontWeight = FontWeight.Medium
        )
    }
}

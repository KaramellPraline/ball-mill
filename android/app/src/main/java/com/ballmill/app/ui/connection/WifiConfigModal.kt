package com.ballmill.app.ui.connection

import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.filled.Visibility
import androidx.compose.material.icons.filled.VisibilityOff
import androidx.compose.material3.Button
import androidx.compose.material3.ExperimentalMaterial3Api
import androidx.compose.material3.HorizontalDivider
import androidx.compose.material3.Icon
import androidx.compose.material3.IconButton
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.ModalBottomSheet
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.material3.rememberModalBottomSheetState
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.LocalUriHandler
import androidx.compose.ui.text.input.PasswordVisualTransformation
import androidx.compose.ui.text.input.VisualTransformation
import androidx.compose.ui.unit.dp
import com.ballmill.app.viewmodel.ConnectionStatus
import com.ballmill.app.viewmodel.ConnectionUiState

private const val DEFAULT_ESP_IP = "192.168.74.160"

@OptIn(ExperimentalMaterial3Api::class)
@Composable
fun WifiConfigModal(
    state: ConnectionUiState,
    onDismiss: () -> Unit,
    onSsid: (String) -> Unit,
    onPassword: (String) -> Unit,
    onConnect: () -> Unit,
    onUseIp: (String) -> Unit,
    onGetIpFromBle: () -> Unit = {}
) {
    val sheetState   = rememberModalBottomSheetState()
    val uriHandler   = LocalUriHandler.current
    var showPass     by remember { mutableStateOf(false) }
    var directIp     by remember { mutableStateOf(state.assignedIp.ifBlank { DEFAULT_ESP_IP }) }

    ModalBottomSheet(onDismissRequest = onDismiss, sheetState = sheetState) {
        Column(
            modifier = Modifier
                .fillMaxWidth()
                .padding(horizontal = 20.dp)
                .padding(bottom = 32.dp)
        ) {
            Text("WiFi Configuration", style = MaterialTheme.typography.titleLarge)
            Spacer(Modifier.height(16.dp))

            OutlinedTextField(
                value         = state.ssid,
                onValueChange = onSsid,
                label         = { Text("SSID") },
                singleLine    = true,
                modifier      = Modifier.fillMaxWidth()
            )
            Spacer(Modifier.height(8.dp))

            OutlinedTextField(
                value         = state.password,
                onValueChange = onPassword,
                label         = { Text("Password") },
                singleLine    = true,
                visualTransformation = if (showPass) VisualTransformation.None
                                       else PasswordVisualTransformation(),
                trailingIcon  = {
                    IconButton(onClick = { showPass = !showPass }) {
                        Icon(
                            if (showPass) Icons.Default.VisibilityOff else Icons.Default.Visibility,
                            contentDescription = null
                        )
                    }
                },
                modifier      = Modifier.fillMaxWidth()
            )

            if (state.wifiError.isNotEmpty()) {
                Spacer(Modifier.height(4.dp))
                Text(state.wifiError, color = MaterialTheme.colorScheme.error,
                    style = MaterialTheme.typography.labelSmall)
            }
            if (state.wifiInfo.isNotEmpty()) {
                Spacer(Modifier.height(4.dp))
                Text(state.wifiInfo, color = MaterialTheme.colorScheme.primary,
                    style = MaterialTheme.typography.labelSmall)
            }

            Spacer(Modifier.height(12.dp))

            Button(
                onClick  = onConnect,
                enabled  = state.ssid.isNotBlank() &&
                        state.status != ConnectionStatus.WIFI_CONNECTING,
                modifier = Modifier.fillMaxWidth()
            ) {
                Text(
                    if (state.status == ConnectionStatus.WIFI_CONNECTING) "Connecting…"
                    else "Connect via BLE"
                )
            }

            // Show IP + link after successful connection
            if (state.assignedIp.isNotEmpty()) {
                Spacer(Modifier.height(16.dp))
                Text("Connected — IP: ${state.assignedIp}",
                    style = MaterialTheme.typography.bodyMedium,
                    color = MaterialTheme.colorScheme.primary)
                Spacer(Modifier.height(4.dp))
                TextButton(onClick = { uriHandler.openUri("http://${state.assignedIp}") }) {
                    Text("Open http://${state.assignedIp}")
                }
            }

            Spacer(Modifier.height(16.dp))
            HorizontalDivider()
            Spacer(Modifier.height(12.dp))

            // Direct IP entry (no BLE needed)
            Text("Or connect directly by IP", style = MaterialTheme.typography.labelMedium,
                color = MaterialTheme.colorScheme.onSurface.copy(alpha = 0.6f))
            Spacer(Modifier.height(8.dp))
            Row(modifier = Modifier.fillMaxWidth()) {
                OutlinedTextField(
                    value         = directIp,
                    onValueChange = { directIp = it },
                    label         = { Text("ESP32 IP") },
                    singleLine    = true,
                    modifier      = Modifier.weight(1f)
                )
                Spacer(Modifier.width(8.dp))
                Button(
                    onClick  = { if (directIp.isNotBlank()) onUseIp(directIp) },
                    modifier = Modifier.padding(top = 8.dp)
                ) { Text("Use") }
            }

            Spacer(Modifier.height(8.dp))
            Button(
                onClick  = onGetIpFromBle,
                modifier = Modifier.fillMaxWidth()
            ) { Text("Get IP from BLE") }
        }
    }
}

package com.ballmill.app.ui.settings

import android.Manifest
import android.os.Build
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.filled.ArrowBack
import androidx.compose.material.icons.filled.Bluetooth
import androidx.compose.material.icons.filled.BluetoothConnected
import androidx.compose.material.icons.filled.Visibility
import androidx.compose.material.icons.filled.VisibilityOff
import androidx.compose.material.icons.filled.Wifi
import androidx.compose.material3.Button
import androidx.compose.material3.ButtonDefaults
import androidx.compose.material3.ExperimentalMaterial3Api
import androidx.compose.material3.HorizontalDivider
import androidx.compose.material3.Icon
import androidx.compose.material3.IconButton
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Scaffold
import androidx.compose.material3.Text
import androidx.compose.material3.TopAppBar
import androidx.compose.runtime.Composable
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.lifecycle.viewmodel.compose.viewModel
import com.ballmill.app.ble.BleConnectionState
import com.ballmill.app.ui.connection.BleDeviceSheet
import com.ballmill.app.viewmodel.ConnectionStatus
import com.ballmill.app.viewmodel.ConnectionViewModel
import com.ballmill.app.viewmodel.MillViewModel

@OptIn(ExperimentalMaterial3Api::class)
@Composable
fun ConnectionSettingsScreen(
    onBack: () -> Unit,
    connVm: ConnectionViewModel = viewModel(),
    millVm: MillViewModel       = viewModel()
) {
    val connState by connVm.uiState.collectAsState()
    val bleState  by connVm.bleState.collectAsState()

    val blePermissions = if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.S)
        arrayOf(Manifest.permission.BLUETOOTH_SCAN, Manifest.permission.BLUETOOTH_CONNECT)
    else
        arrayOf(Manifest.permission.ACCESS_FINE_LOCATION)

    val permissionLauncher = rememberLauncherForActivityResult(
        ActivityResultContracts.RequestMultiplePermissions()
    ) { grants -> if (grants.values.all { it }) connVm.startScan() }

    var showPass   by remember { mutableStateOf(false) }
    var directHost by remember { mutableStateOf(connState.assignedIp.ifBlank { "my-ball-mill.local" }) }

    Scaffold(
        topBar = {
            TopAppBar(
                title = { Text("WiFi & Bluetooth") },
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

            // ── Bluetooth ─────────────────────────────────────────────────────
            SectionHeader(icon = Icons.Default.Bluetooth, title = "Bluetooth")

            // Status row
            val (bleIcon, bleLabel, bleColor) = when {
                bleState == BleConnectionState.CONNECTED ->
                    Triple(Icons.Default.BluetoothConnected, "BLE Connected", MaterialTheme.colorScheme.primary)
                connState.status == ConnectionStatus.BLE_SCANNING ->
                    Triple(Icons.Default.Bluetooth, "Scanning…", MaterialTheme.colorScheme.tertiary)
                else ->
                    Triple(Icons.Default.Bluetooth, "Not connected", MaterialTheme.colorScheme.onSurface.copy(alpha = 0.4f))
            }
            Row(verticalAlignment = Alignment.CenterVertically) {
                Icon(bleIcon, null, tint = bleColor, modifier = Modifier.size(16.dp))
                Spacer(Modifier.padding(horizontal = 4.dp))
                Text(bleLabel, style = MaterialTheme.typography.bodyMedium, color = bleColor)
            }
            Spacer(Modifier.height(10.dp))

            Row(
                modifier = Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.spacedBy(8.dp)
            ) {
                Button(
                    onClick  = { permissionLauncher.launch(blePermissions) },
                    modifier = Modifier.weight(1f),
                    enabled  = connState.status != ConnectionStatus.BLE_SCANNING
                ) {
                    Text(if (connState.status == ConnectionStatus.BLE_SCANNING) "Scanning…" else "Scan for ESP32")
                }
                if (bleState == BleConnectionState.CONNECTED) {
                    OutlinedButton(
                        onClick  = connVm::disconnectBle,
                        modifier = Modifier.weight(1f),
                        colors   = ButtonDefaults.outlinedButtonColors(
                            contentColor = MaterialTheme.colorScheme.error
                        )
                    ) { Text("Disconnect") }
                }
            }

            // ── WiFi Provisioning via BLE ─────────────────────────────────────
            Spacer(Modifier.height(24.dp))
            SectionHeader(icon = Icons.Default.Wifi, title = "WiFi Provisioning")

            Text(
                "Send WiFi credentials to the ESP32 over BLE. BLE must be connected.",
                style = MaterialTheme.typography.bodySmall,
                color = MaterialTheme.colorScheme.onSurface.copy(alpha = 0.6f)
            )
            Spacer(Modifier.height(10.dp))

            OutlinedTextField(
                value         = connState.ssid,
                onValueChange = connVm::setSsid,
                label         = { Text("SSID") },
                singleLine    = true,
                modifier      = Modifier.fillMaxWidth()
            )
            Spacer(Modifier.height(8.dp))
            OutlinedTextField(
                value         = connState.password,
                onValueChange = connVm::setPassword,
                label         = { Text("Password") },
                singleLine    = true,
                visualTransformation = if (showPass) androidx.compose.ui.text.input.VisualTransformation.None
                                       else androidx.compose.ui.text.input.PasswordVisualTransformation(),
                trailingIcon  = {
                    IconButton(onClick = { showPass = !showPass }) {
                        Icon(if (showPass) Icons.Default.VisibilityOff else Icons.Default.Visibility, null)
                    }
                },
                modifier      = Modifier.fillMaxWidth()
            )
            Spacer(Modifier.height(10.dp))
            Button(
                onClick  = { connVm.connectWifi(millVm.repository) },
                enabled  = connState.ssid.isNotBlank()
                        && bleState == BleConnectionState.CONNECTED
                        && connState.status != ConnectionStatus.WIFI_CONNECTING,
                modifier = Modifier.fillMaxWidth()
            ) {
                Text(if (connState.status == ConnectionStatus.WIFI_CONNECTING) "Connecting…" else "Send WiFi via BLE")
            }

            StatusTexts(connState.wifiError, connState.wifiInfo)

            // ── Direct Connection ─────────────────────────────────────────────
            Spacer(Modifier.height(16.dp))
            HorizontalDivider()
            Spacer(Modifier.height(12.dp))
            Text(
                "Direct connection — no BLE required",
                style = MaterialTheme.typography.labelMedium,
                color = MaterialTheme.colorScheme.onSurface.copy(alpha = 0.6f)
            )
            Spacer(Modifier.height(8.dp))

            Row(
                modifier = Modifier.fillMaxWidth(),
                verticalAlignment = Alignment.CenterVertically,
                horizontalArrangement = Arrangement.spacedBy(8.dp)
            ) {
                OutlinedTextField(
                    value         = directHost,
                    onValueChange = { directHost = it },
                    label         = { Text("Host / IP") },
                    singleLine    = true,
                    modifier      = Modifier.weight(1f)
                )
                Button(
                    onClick  = { if (directHost.isNotBlank()) connVm.connectDirectIp(directHost.trim(), millVm.repository) },
                    modifier = Modifier.padding(top = 8.dp)
                ) { Text("Use") }
            }
            Spacer(Modifier.height(8.dp))
            Button(
                onClick  = { connVm.autoDiscover(millVm.repository) },
                enabled  = connState.status != ConnectionStatus.WIFI_CONNECTING,
                modifier = Modifier.fillMaxWidth()
            ) {
                Text(
                    if (connState.status == ConnectionStatus.WIFI_CONNECTING
                        && connState.wifiInfo.contains("Discover")) "Searching…"
                    else "Auto Discover"
                )
            }

            if (connState.assignedIp.isNotEmpty()) {
                Spacer(Modifier.height(8.dp))
                Text(
                    "Connected — ${connState.assignedIp}",
                    style = MaterialTheme.typography.bodySmall,
                    color = MaterialTheme.colorScheme.primary,
                    fontWeight = FontWeight.Medium
                )
            }

            Spacer(Modifier.height(16.dp))
        }
    }

    if (connState.showBleSheet) {
        BleDeviceSheet(
            state         = connState,
            onDismiss     = connVm::closeBleSheet,
            onDeviceClick = { connVm.connectBleDevice(it) }
        )
    }
}

@Composable
private fun StatusTexts(error: String, info: String) {
    if (error.isNotEmpty()) {
        Spacer(Modifier.height(4.dp))
        Text(error, color = MaterialTheme.colorScheme.error, style = MaterialTheme.typography.labelSmall)
    }
    if (info.isNotEmpty()) {
        Spacer(Modifier.height(4.dp))
        Text(info, color = MaterialTheme.colorScheme.primary, style = MaterialTheme.typography.labelSmall)
    }
}

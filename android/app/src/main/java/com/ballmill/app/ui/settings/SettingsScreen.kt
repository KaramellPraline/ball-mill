package com.ballmill.app.ui.settings

import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.text.KeyboardOptions
import androidx.compose.foundation.verticalScroll
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.filled.ArrowBack
import androidx.compose.material.icons.filled.History
import androidx.compose.material3.Button
import androidx.compose.material3.ExperimentalMaterial3Api
import androidx.compose.material3.Icon
import androidx.compose.material3.IconButton
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Scaffold
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.material3.TopAppBar
import androidx.compose.runtime.Composable
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.runtime.setValue
import kotlinx.coroutines.launch
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.text.input.KeyboardType
import androidx.compose.ui.unit.dp
import androidx.lifecycle.viewmodel.compose.viewModel
import com.ballmill.app.viewmodel.SettingsViewModel

@OptIn(ExperimentalMaterial3Api::class)
@Composable
fun SettingsScreen(
    onBack: () -> Unit,
    onNavigateToHistory: () -> Unit,
    settingsVm: SettingsViewModel = viewModel()
) {
    val settings by settingsVm.settings.collectAsState()
    var maxPowerInput by remember(settings.maxPowerW) {
        mutableStateOf(settings.maxPowerW.toInt().toString())
    }
    var maxRpmInput by remember(settings.maxRpm) { mutableStateOf(settings.maxRpm.toString()) }
    var pidKpInput by remember(settings.pidKp) { mutableStateOf(settings.pidKp.toString()) }
    var pidKiInput by remember(settings.pidKi) { mutableStateOf(settings.pidKi.toString()) }
    var pidKdInput by remember(settings.pidKd) { mutableStateOf(settings.pidKd.toString()) }
    var commitStatus by remember { mutableStateOf("") }
    val coroutineScope = rememberCoroutineScope()

    Scaffold(
        topBar = {
            TopAppBar(
                title = { Text("Settings") },
                navigationIcon = {
                    IconButton(onClick = onBack) {
                        Icon(Icons.Default.ArrowBack, contentDescription = "Back")
                    }
                },
                actions = {
                    IconButton(onClick = onNavigateToHistory) {
                        Icon(Icons.Default.History, contentDescription = "History")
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
            Text("Power Settings", style = MaterialTheme.typography.titleMedium)
            Spacer(Modifier.height(8.dp))

            Row(
                modifier = Modifier.fillMaxWidth(),
                verticalAlignment = Alignment.CenterVertically
            ) {
                OutlinedTextField(
                    value         = maxPowerInput,
                    onValueChange = { maxPowerInput = it.filter { c -> c.isDigit() } },
                    label         = { Text("Max Power (W)") },
                    singleLine    = true,
                    keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Number),
                    modifier      = Modifier.weight(1f)
                )
                TextButton(
                    onClick = {
                        val w = maxPowerInput.toFloatOrNull()
                        if (w != null && w > 0) settingsVm.setMaxPower(w)
                    },
                    modifier = Modifier.padding(start = 8.dp)
                ) { Text("Save") }
            }

            Spacer(Modifier.height(4.dp))
            Text(
                text  = "Used to calculate motor load percentage.",
                style = MaterialTheme.typography.bodySmall,
                color = MaterialTheme.colorScheme.onSurface.copy(alpha = 0.6f)
            )

            Spacer(Modifier.height(24.dp))
            Text("Motor Settings", style = MaterialTheme.typography.titleMedium)
            Spacer(Modifier.height(8.dp))

            OutlinedTextField(
                value         = maxRpmInput,
                onValueChange = { maxRpmInput = it.filter { c -> c.isDigit() } },
                label         = { Text("Max RPM") },
                singleLine    = true,
                keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Number),
                modifier      = Modifier.fillMaxWidth()
            )

            Spacer(Modifier.height(16.dp))
            Text("PID Settings", style = MaterialTheme.typography.titleMedium)
            Spacer(Modifier.height(8.dp))

            OutlinedTextField(
                value         = pidKpInput,
                onValueChange = { pidKpInput = it.filter { c -> c.isDigit() || c == '.' } },
                label         = { Text("Kp") },
                singleLine    = true,
                keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Number),
                modifier      = Modifier.fillMaxWidth()
            )
            Spacer(Modifier.height(8.dp))
            OutlinedTextField(
                value         = pidKiInput,
                onValueChange = { pidKiInput = it.filter { c -> c.isDigit() || c == '.' } },
                label         = { Text("Ki") },
                singleLine    = true,
                keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Number),
                modifier      = Modifier.fillMaxWidth()
            )
            Spacer(Modifier.height(8.dp))
            OutlinedTextField(
                value         = pidKdInput,
                onValueChange = { pidKdInput = it.filter { c -> c.isDigit() || c == '.' } },
                label         = { Text("Kd") },
                singleLine    = true,
                keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Number),
                modifier      = Modifier.fillMaxWidth()
            )

            Spacer(Modifier.height(16.dp))
            Row(
                modifier = Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.End
            ) {
                Button(onClick = {
                    val maxRpm = maxRpmInput.toIntOrNull()
                    val kp     = pidKpInput.toFloatOrNull()
                    val ki     = pidKiInput.toFloatOrNull()
                    val kd     = pidKdInput.toFloatOrNull()
                    if (maxRpm == null || kp == null || ki == null || kd == null) {
                        commitStatus = "Enter valid RPM and PID values"
                        return@Button
                    }
                    coroutineScope.launch {
                        commitStatus = "Saving…"
                        val result = settingsVm.commitSettings(maxRpm, kp, ki, kd)
                        commitStatus = result.fold(
                            { "Settings committed to ESP" },
                            { "Commit failed: ${it.message}" }
                        )
                    }
                }) {
                    Text("Commit")
                }
            }

            if (commitStatus.isNotEmpty()) {
                Spacer(Modifier.height(8.dp))
                Text(commitStatus, style = MaterialTheme.typography.bodySmall)
            }

            Spacer(Modifier.height(24.dp))
            Text("History", style = MaterialTheme.typography.titleMedium)
            Spacer(Modifier.height(8.dp))
            TextButton(onClick = onNavigateToHistory) {
                Icon(Icons.Default.History, contentDescription = null,
                    modifier = Modifier.padding(end = 8.dp))
                Text("View run history")
            }
        }
    }
}

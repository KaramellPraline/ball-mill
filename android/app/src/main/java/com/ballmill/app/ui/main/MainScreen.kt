package com.ballmill.app.ui.main

import android.Manifest
import android.os.Build
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.Scaffold
import androidx.compose.runtime.Composable
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import androidx.lifecycle.viewmodel.compose.viewModel
import com.ballmill.app.model.AppSettings
import com.ballmill.app.model.RunMode
import com.ballmill.app.ui.connection.BleDeviceSheet
import com.ballmill.app.ui.connection.WifiConfigModal
import com.ballmill.app.ui.presets.PresetCreationModal
import com.ballmill.app.viewmodel.ConnectionViewModel
import com.ballmill.app.viewmodel.MillViewModel
import com.ballmill.app.viewmodel.PresetViewModel
import com.ballmill.app.viewmodel.SettingsViewModel

@Composable
fun MainScreen(
    millVm: MillViewModel         = viewModel(),
    connVm: ConnectionViewModel   = viewModel(),
    presetVm: PresetViewModel     = viewModel(),
    settingsVm: SettingsViewModel = viewModel(),
    onNavigateToSettings: () -> Unit = {}
) {
    val millState  by millVm.uiState.collectAsState()
    val connState  by connVm.uiState.collectAsState()
    val presetForm by presetVm.form.collectAsState()
    val presets    by presetVm.presets.collectAsState()
    val settings   by settingsVm.settings.collectAsState(initial = AppSettings())

    // ── BLE permissions ───────────────────────────────────────────────────────
    val blePermissions = if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.S) {
        arrayOf(Manifest.permission.BLUETOOTH_SCAN, Manifest.permission.BLUETOOTH_CONNECT)
    } else {
        arrayOf(Manifest.permission.ACCESS_FINE_LOCATION)
    }

    val permissionLauncher = rememberLauncherForActivityResult(
        ActivityResultContracts.RequestMultiplePermissions()
    ) { grants ->
        if (grants.values.all { it }) connVm.startScan()
    }

    // ── Layout ────────────────────────────────────────────────────────────────
    Scaffold { innerPadding ->
        Column(
            modifier = Modifier
                .fillMaxSize()
                .padding(innerPadding)
                .verticalScroll(rememberScrollState())
                .padding(horizontal = 16.dp, vertical = 8.dp)
        ) {
            HeaderBar(
                connectionState   = connState,
                telemetryStatus   = millState.telemetry.status,
                flashlightOn      = millState.flashlightOn,
                onFlashlightClick = millVm::toggleFlashlight,
                onBleClick        = { permissionLauncher.launch(blePermissions) },
                onWifiClick       = { connVm.openWifiModal() },
                onSettingsClick   = onNavigateToSettings
            )

            StatusCard(
                telemetry  = millState.telemetry,
                maxPowerW  = settings.maxPowerW,
                modifier   = Modifier.padding(top = 12.dp)
            )

            RunModeTabs(
                millState         = millState,
                presets           = presets,
                onModeChange      = millVm::selectMode,
                onRpmChange       = millVm::setRpm,
                onDrumChange      = millVm::setDrum,
                onHoursChange     = millVm::setHours,
                onMinutesChange   = millVm::setMinutes,
                onRotationsChange = millVm::setTargetRotations,
                onPresetSelect    = { millVm.loadPreset(it); millVm.selectMode(RunMode.PRESETS) },
                onAddPreset       = { presetVm.openCreate() },
                onDeletePreset    = presetVm::deletePreset,
                modifier          = Modifier.padding(top = 12.dp)
            )

            RuntimeAdjustPanel(
                millState     = millState,
                onToggle      = millVm::toggleRuntimePanel,
                onRpmChange   = millVm::setRuntimeRpm,
                onValueChange = millVm::setRuntimeValue,
                onApply       = millVm::sendRuntimeUpdate,
                modifier      = Modifier.padding(top = 8.dp)
            )

            ControlButtons(
                status   = millState.telemetry.status,
                onStart  = millVm::start,
                onPause  = millVm::pause,
                onStop   = millVm::stop,
                modifier = Modifier.padding(top = 16.dp, bottom = 16.dp)
            )
        }

        // ── Modals / Sheets ───────────────────────────────────────────────────
        if (connState.showBleSheet) {
            BleDeviceSheet(
                state         = connState,
                onDismiss     = connVm::closeBleSheet,
                onDeviceClick = { connVm.connectBleDevice(it) }
            )
        }

        if (connState.showWifiModal) {
            WifiConfigModal(
                state          = connState,
                onDismiss      = connVm::closeWifiModal,
                onSsid         = connVm::setSsid,
                onPassword     = connVm::setPassword,
                onConnect      = { connVm.connectWifi(millVm.repository) },
                onUseIp        = { ip -> connVm.connectDirectIp(ip, millVm.repository) },
                onGetIpFromBle = { connVm.getIpFromBle(millVm.repository) }
            )
        }

        if (presetForm.showModal) {
            PresetCreationModal(
                form        = presetForm,
                onDismiss   = presetVm::closeModal,
                onName      = presetVm::setName,
                onMode      = presetVm::setMode,
                onHours     = presetVm::setHours,
                onMinutes   = presetVm::setMinutes,
                onRotations = presetVm::setRotations,
                onRpm       = presetVm::setRpm,
                onWeight    = presetVm::setWeight,
                onDrum      = presetVm::setDrum,
                onMaterial  = presetVm::setMaterial,
                onSave      = presetVm::savePreset
            )
        }
    }
}

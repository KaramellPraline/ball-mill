package com.ballmill.app.viewmodel

import android.app.Application
import androidx.lifecycle.AndroidViewModel
import androidx.lifecycle.viewModelScope
import com.ballmill.app.model.Drum
import com.ballmill.app.model.MillConfig
import com.ballmill.app.model.MillStatus
import com.ballmill.app.model.Preset
import com.ballmill.app.model.RunMode
import com.ballmill.app.model.RuntimeUpdate
import com.ballmill.app.model.TelemetryState
import com.ballmill.app.notifications.NotificationHelper
import com.ballmill.app.repository.MillRepository
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.flow.update
import kotlinx.coroutines.launch

data class MillUiState(
    val selectedMode: RunMode = RunMode.TIME,
    val rpm: Int = 60,
    val drum: Drum = Drum.A,
    // Time mode
    val hours: Int = 0,
    val minutes: Int = 30,
    // Rotations mode
    val targetRotations: Int = 1000,
    // Runtime adjust
    val runtimePanelExpanded: Boolean = false,
    val runtimeRpm: Int = 60,
    val runtimeValue: Int = 0,
    // Telemetry
    val telemetry: TelemetryState = TelemetryState(),
    // Active preset (Presets tab)
    val activePreset: Preset? = null
)

class MillViewModel(application: Application) : AndroidViewModel(application) {

    val repository = MillRepository(application)

    private val _uiState = MutableStateFlow(MillUiState())
    val uiState: StateFlow<MillUiState> = _uiState.asStateFlow()

    private var prevStatus: MillStatus = MillStatus.STOPPED

    init {
        viewModelScope.launch {
            repository.telemetry.collect { t ->
                _uiState.update { it.copy(telemetry = t) }
                val cur = t.status
                if (cur == MillStatus.STOPPED && prevStatus != MillStatus.STOPPED) {
                    fireCompletionNotification()
                }
                prevStatus = cur
            }
        }
    }

    // ── Mode / config setters ─────────────────────────────────────────────────

    fun selectMode(mode: RunMode) = _uiState.update { it.copy(selectedMode = mode) }
    fun setRpm(rpm: Int)          = _uiState.update { it.copy(rpm = rpm) }
    fun setDrum(drum: Drum)       = _uiState.update { it.copy(drum = drum) }
    fun setHours(h: Int)          = _uiState.update { it.copy(hours = h) }
    fun setMinutes(m: Int)        = _uiState.update { it.copy(minutes = m) }
    fun setTargetRotations(r: Int)= _uiState.update { it.copy(targetRotations = r) }
    fun loadPreset(p: Preset)     = _uiState.update {
        it.copy(
            activePreset    = p,
            rpm             = p.rpm,
            drum            = Drum.valueOf(p.drum),
            runtimeRpm      = p.rpm,
            runtimeValue    = p.value
        )
    }

    fun toggleRuntimePanel() =
        _uiState.update { it.copy(runtimePanelExpanded = !it.runtimePanelExpanded) }

    fun setRuntimeRpm(rpm: Int)     = _uiState.update { it.copy(runtimeRpm = rpm) }
    fun setRuntimeValue(v: Int)     = _uiState.update { it.copy(runtimeValue = v) }

    // ── Control ───────────────────────────────────────────────────────────────

    fun start() {
        val s = _uiState.value
        _uiState.update { it.copy(runtimePanelExpanded = false) }
        viewModelScope.launch {
            val config = buildConfig(s)
            repository.configure(config)
            repository.start()
        }
    }

    fun pause() = viewModelScope.launch { repository.pause() }

    fun stop() = viewModelScope.launch { repository.stop() }

    fun sendRuntimeUpdate() {
        val s = _uiState.value
        viewModelScope.launch {
            repository.runtimeUpdate(RuntimeUpdate(rpm = s.runtimeRpm, value = s.runtimeValue))
        }
    }

    // ── Private helpers ───────────────────────────────────────────────────────

    private fun buildConfig(s: MillUiState): MillConfig {
        val preset = s.activePreset
        if (s.selectedMode == RunMode.PRESETS && preset != null) {
            return MillConfig(
                mode     = preset.mode,
                value    = preset.value,
                rpm      = preset.rpm,
                drum     = preset.drum,
                weight   = preset.weight,
                material = preset.material
            )
        }
        val value = when (s.selectedMode) {
            RunMode.TIME       -> s.hours * 3600 + s.minutes * 60
            RunMode.ROTATIONS  -> s.targetRotations
            else               -> 0
        }
        return MillConfig(
            mode  = s.selectedMode.toApiString(),
            value = value,
            rpm   = s.rpm,
            drum  = s.drum.name
        )
    }

    private fun fireCompletionNotification() {
        val s = _uiState.value
        val label = s.activePreset?.let { "Preset '${it.name}' completed" }
            ?: when (s.selectedMode) {
                RunMode.TIME      -> "Time mode: ${s.hours}h ${s.minutes}min completed"
                RunMode.ROTATIONS -> "Rotations mode: ${s.targetRotations} rev completed"
                else              -> "Manual mode stopped"
            }
        NotificationHelper.showCompletion(getApplication(), label)
    }
}

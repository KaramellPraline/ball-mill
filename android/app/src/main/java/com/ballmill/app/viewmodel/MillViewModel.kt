package com.ballmill.app.viewmodel

import android.app.Application
import androidx.lifecycle.AndroidViewModel
import androidx.lifecycle.viewModelScope
import com.ballmill.app.model.Drum
import com.ballmill.app.model.HistoryEntry
import com.ballmill.app.model.MillConfig
import com.ballmill.app.model.MillStatus
import com.ballmill.app.model.Preset
import com.ballmill.app.model.RunMode
import com.ballmill.app.model.RuntimeUpdate
import com.ballmill.app.model.TelemetryState
import com.ballmill.app.notifications.NotificationHelper
import com.ballmill.app.repository.HistoryRepository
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
    val hours: Int = 0,
    val minutes: Int = 30,
    val targetRotations: Int = 1000,
    val runtimePanelExpanded: Boolean = false,
    val runtimeRpm: Int = 60,
    val runtimeValue: Int = 0,
    val telemetry: TelemetryState = TelemetryState(),
    val activePreset: Preset? = null,
    val flashlightOn: Boolean = false,
    val controlInfo: String = "",
    val controlError: String = ""
)

class MillViewModel(application: Application) : AndroidViewModel(application) {

    val repository = MillRepository(application)
    private val historyRepo = HistoryRepository(application)

    private val _uiState = MutableStateFlow(MillUiState())
    val uiState: StateFlow<MillUiState> = _uiState.asStateFlow()

    private var prevStatus: MillStatus = MillStatus.STOPPED
    private var runStartTime: Long = 0L
    private var runStartRevolutions: Int = 0

    init {
        viewModelScope.launch {
            repository.telemetry.collect { t ->
                _uiState.update { it.copy(telemetry = t) }
                val cur = t.status
                if (cur == MillStatus.RUNNING && prevStatus != MillStatus.RUNNING) {
                    runStartTime = System.currentTimeMillis()
                    runStartRevolutions = t.revolutions
                }
                if (cur == MillStatus.STOPPED && prevStatus != MillStatus.STOPPED) {
                    recordHistory(t, "completed")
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
        _uiState.update { it.copy(runtimePanelExpanded = false, controlError = "", controlInfo = "Sending config...") }
        viewModelScope.launch {
            val config = buildConfig(s)
            repository.configure(config)
                .onFailure { e ->
                    _uiState.update { it.copy(controlError = "Failed to send config: ${e.message}", controlInfo = "") }
                    return@launch
                }
                .onSuccess {
                    _uiState.update { it.copy(controlInfo = "Starting mill...") }
                }

            repository.start()
                .onSuccess {
                    _uiState.update { it.copy(controlInfo = "Start command sent", controlError = "") }
                }
                .onFailure { e ->
                    _uiState.update { it.copy(controlError = "Failed to start: ${e.message}", controlInfo = "") }
                }
        }
    }

    fun pause() = viewModelScope.launch {
        repository.pause()
            .onSuccess { _uiState.update { it.copy(controlInfo = "Paused", controlError = "") } }
            .onFailure { e -> _uiState.update { it.copy(controlError = "Pause failed: ${e.message}", controlInfo = "") } }
    }

    fun stop() = viewModelScope.launch {
        val t = _uiState.value.telemetry
        recordHistory(t, "stopped")
        repository.stop()
            .onSuccess { _uiState.update { it.copy(controlInfo = "Stopped", controlError = "") } }
            .onFailure { e -> _uiState.update { it.copy(controlError = "Stop failed: ${e.message}", controlInfo = "") } }
    }

    fun toggleFlashlight() {
        val newState = !_uiState.value.flashlightOn
        _uiState.update { it.copy(flashlightOn = newState, controlError = "", controlInfo = "Sending LED command...") }
        viewModelScope.launch {
            repository.setLed(newState)
                .onSuccess { _uiState.update { it.copy(controlInfo = "LED command sent", controlError = "") } }
                .onFailure { e -> _uiState.update { it.copy(controlError = "LED failed: ${e.message}", controlInfo = "") } }
        }
    }

    fun sendRuntimeUpdate() {
        val s = _uiState.value
        _uiState.update { it.copy(controlError = "", controlInfo = "Updating runtime...") }
        viewModelScope.launch {
            repository.runtimeUpdate(RuntimeUpdate(rpm = s.runtimeRpm, value = s.runtimeValue))
                .onSuccess { _uiState.update { it.copy(controlInfo = "Runtime updated", controlError = "") } }
                .onFailure { e -> _uiState.update { it.copy(controlError = "Runtime update failed: ${e.message}", controlInfo = "") } }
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

    private fun recordHistory(t: TelemetryState, reason: String) {
        val s = _uiState.value
        val duration = ((System.currentTimeMillis() - runStartTime) / 1000).toInt()
        val revs = t.revolutions - runStartRevolutions
        val preset = s.activePreset
        val entry = HistoryEntry(
            mode              = preset?.mode ?: s.selectedMode.toApiString(),
            targetValue       = preset?.value ?: when (s.selectedMode) {
                RunMode.TIME      -> s.hours * 3600 + s.minutes * 60
                RunMode.ROTATIONS -> s.targetRotations
                else              -> 0
            },
            rpm               = s.rpm,
            drum              = s.drum.name,
            weight            = preset?.weight ?: 0,
            material          = preset?.material ?: "",
            actualDuration    = duration.coerceAtLeast(0),
            actualRevolutions = revs.coerceAtLeast(0),
            completionReason  = reason
        )
        viewModelScope.launch { historyRepo.addEntry(entry) }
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

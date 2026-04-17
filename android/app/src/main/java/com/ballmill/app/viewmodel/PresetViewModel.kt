package com.ballmill.app.viewmodel

import android.app.Application
import androidx.lifecycle.AndroidViewModel
import androidx.lifecycle.viewModelScope
import com.ballmill.app.model.Preset
import com.ballmill.app.repository.PresetRepository
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.SharingStarted
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.flow.stateIn
import kotlinx.coroutines.flow.update
import kotlinx.coroutines.launch
import java.util.UUID

data class PresetFormState(
    val id: String = UUID.randomUUID().toString(),
    val name: String = "",
    val mode: String = "time",     // "time" | "rotations"
    val hours: Int = 0,
    val minutes: Int = 30,
    val rotations: Int = 1000,
    val rpm: Int = 60,
    val weight: Int = 0,
    val drum: String = "A",
    val material: String = "",
    val showModal: Boolean = false
)

class PresetViewModel(application: Application) : AndroidViewModel(application) {

    private val repo = PresetRepository(application)

    val presets: StateFlow<List<Preset>> = repo.presets
        .stateIn(viewModelScope, SharingStarted.WhileSubscribed(5_000), emptyList())

    private val _form = MutableStateFlow(PresetFormState())
    val form: StateFlow<PresetFormState> = _form.asStateFlow()

    // ── Form ──────────────────────────────────────────────────────────────────

    fun openCreate() = _form.update { PresetFormState(showModal = true) }

    fun openEdit(p: Preset) {
        val h = if (p.mode == "time") p.value / 3600 else 0
        val m = if (p.mode == "time") (p.value % 3600) / 60 else 30
        _form.update {
            PresetFormState(
                id        = p.id,
                name      = p.name,
                mode      = p.mode,
                hours     = h,
                minutes   = m,
                rotations = if (p.mode == "rotations") p.value else 1000,
                rpm       = p.rpm,
                weight    = p.weight,
                drum      = p.drum,
                material  = p.material,
                showModal = true
            )
        }
    }

    fun closeModal() = _form.update { it.copy(showModal = false) }

    fun setName(v: String)      = _form.update { it.copy(name = v) }
    fun setMode(v: String)      = _form.update { it.copy(mode = v) }
    fun setHours(v: Int)        = _form.update { it.copy(hours = v) }
    fun setMinutes(v: Int)      = _form.update { it.copy(minutes = v) }
    fun setRotations(v: Int)    = _form.update { it.copy(rotations = v) }
    fun setRpm(v: Int)          = _form.update { it.copy(rpm = v) }
    fun setWeight(v: Int)       = _form.update { it.copy(weight = v) }
    fun setDrum(v: String)      = _form.update { it.copy(drum = v) }
    fun setMaterial(v: String)  = _form.update { it.copy(material = v) }

    fun savePreset() {
        val f = _form.value
        val value = if (f.mode == "time") f.hours * 3600 + f.minutes * 60 else f.rotations
        val preset = Preset(
            id       = f.id,
            name     = f.name.ifBlank { "Preset" },
            mode     = f.mode,
            value    = value,
            rpm      = f.rpm,
            weight   = f.weight,
            drum     = f.drum,
            material = f.material
        )
        viewModelScope.launch {
            repo.save(preset)
            _form.update { it.copy(showModal = false) }
        }
    }

    fun deletePreset(id: String) = viewModelScope.launch { repo.delete(id) }
}

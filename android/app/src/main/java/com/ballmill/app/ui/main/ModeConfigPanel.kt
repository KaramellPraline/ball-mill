package com.ballmill.app.ui.main

import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.text.KeyboardOptions
import androidx.compose.material3.DropdownMenuItem
import androidx.compose.material3.ExperimentalMaterial3Api
import androidx.compose.material3.ExposedDropdownMenuBox
import androidx.compose.material3.ExposedDropdownMenuDefaults
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Slider
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.text.input.KeyboardType
import androidx.compose.ui.unit.dp
import com.ballmill.app.model.Drum
import com.ballmill.app.model.Preset
import com.ballmill.app.model.RunMode
import com.ballmill.app.ui.presets.PresetGrid
import com.ballmill.app.viewmodel.MillUiState

@Composable
fun ModeConfigPanel(
    mode: RunMode,
    millState: MillUiState,
    presets: List<Preset>,
    onRpmChange: (Int) -> Unit,
    onDrumChange: (Drum) -> Unit,
    onHoursChange: (Int) -> Unit,
    onMinutesChange: (Int) -> Unit,
    onRotationsChange: (Int) -> Unit,
    onPresetSelect: (Preset) -> Unit,
    onAddPreset: () -> Unit,
    onDeletePreset: (String) -> Unit = {},
    maxRpm: Int = 120,
    modifier: Modifier = Modifier
) {
    Column(modifier = modifier.fillMaxWidth().padding(16.dp)) {

        // ── Common controls (all non-preset modes) ────────────────────────────
        if (mode != RunMode.PRESETS) {
            RpmSlider(rpm = millState.rpm, onRpmChange = onRpmChange, maxRpm = maxRpm)
            Spacer(Modifier.height(12.dp))
            DrumDropdown(selected = millState.drum, onSelect = onDrumChange)
            Spacer(Modifier.height(16.dp))
        }

        // ── Mode-specific inputs ──────────────────────────────────────────────
        when (mode) {
            RunMode.TIME -> {
                Row(modifier = Modifier.fillMaxWidth()) {
                    IntField(
                        label    = "Hours",
                        value    = millState.hours,
                        onChange = onHoursChange,
                        modifier = Modifier.weight(1f)
                    )
                    Spacer(Modifier.width(12.dp))
                    IntField(
                        label    = "Minutes",
                        value    = millState.minutes,
                        onChange = onMinutesChange,
                        modifier = Modifier.weight(1f)
                    )
                }
            }
            RunMode.ROTATIONS -> {
                IntField(
                    label    = "Target Revolutions",
                    value    = millState.targetRotations,
                    onChange = onRotationsChange,
                    modifier = Modifier.fillMaxWidth()
                )
            }
            RunMode.MANUAL -> {
                Text(
                    "Manual mode — mill runs until STOP is pressed.",
                    style = MaterialTheme.typography.bodyMedium,
                    color = MaterialTheme.colorScheme.onSurface.copy(alpha = 0.6f)
                )
            }
            RunMode.PRESETS -> {
                PresetGrid(
                    presets        = presets,
                    activePresetId = millState.activePreset?.id,
                    onSelect       = onPresetSelect,
                    onDelete       = onDeletePreset,
                    onAdd          = onAddPreset
                )
            }
        }
    }
}

// ── Reusable sub-components ───────────────────────────────────────────────────

@Composable
fun RpmSlider(rpm: Int, onRpmChange: (Int) -> Unit, maxRpm: Int = 120) {
    val range = 10..maxRpm.coerceAtLeast(15)
    Column {
        Text("RPM: $rpm", style = MaterialTheme.typography.labelLarge)
        Slider(
            value         = rpm.coerceIn(range).toFloat(),
            onValueChange = { onRpmChange(it.toInt()) },
            valueRange    = range.first.toFloat()..range.last.toFloat(),
            steps         = ((range.last - range.first) / 5 - 1).coerceAtLeast(0)
        )
    }
}

@OptIn(ExperimentalMaterial3Api::class)
@Composable
fun DrumDropdown(selected: Drum, onSelect: (Drum) -> Unit) {
    var expanded by remember { mutableStateOf(false) }
    ExposedDropdownMenuBox(expanded = expanded, onExpandedChange = { expanded = it }) {
        OutlinedTextField(
            value         = selected.name,
            onValueChange = {},
            readOnly      = true,
            label         = { Text("Drum") },
            trailingIcon  = { ExposedDropdownMenuDefaults.TrailingIcon(expanded) },
            modifier      = Modifier.menuAnchor().fillMaxWidth()
        )
        ExposedDropdownMenu(expanded = expanded, onDismissRequest = { expanded = false }) {
            Drum.entries.forEach { drum ->
                DropdownMenuItem(
                    text    = { Text(drum.name) },
                    onClick = { onSelect(drum); expanded = false }
                )
            }
        }
    }
}

@Composable
fun IntField(label: String, value: Int, onChange: (Int) -> Unit, modifier: Modifier = Modifier) {
    OutlinedTextField(
        value         = if (value == 0) "" else value.toString(),
        onValueChange = { onChange(it.toIntOrNull() ?: 0) },
        label         = { Text(label) },
        singleLine    = true,
        keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Number),
        modifier      = modifier
    )
}

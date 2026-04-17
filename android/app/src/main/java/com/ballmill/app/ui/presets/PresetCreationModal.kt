package com.ballmill.app.ui.presets

import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.Button
import androidx.compose.material3.ExperimentalMaterial3Api
import androidx.compose.material3.FilterChip
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.ModalBottomSheet
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.material3.rememberModalBottomSheetState
import androidx.compose.runtime.Composable
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import com.ballmill.app.ui.main.DrumDropdown
import com.ballmill.app.ui.main.IntField
import com.ballmill.app.ui.main.RpmSlider
import com.ballmill.app.model.Drum
import com.ballmill.app.viewmodel.PresetFormState

@OptIn(ExperimentalMaterial3Api::class)
@Composable
fun PresetCreationModal(
    form: PresetFormState,
    onDismiss: () -> Unit,
    onName: (String) -> Unit,
    onMode: (String) -> Unit,
    onHours: (Int) -> Unit,
    onMinutes: (Int) -> Unit,
    onRotations: (Int) -> Unit,
    onRpm: (Int) -> Unit,
    onWeight: (Int) -> Unit,
    onDrum: (String) -> Unit,
    onMaterial: (String) -> Unit,
    onSave: () -> Unit
) {
    val sheetState = rememberModalBottomSheetState()

    ModalBottomSheet(
        onDismissRequest = onDismiss,
        sheetState       = sheetState
    ) {
        Column(
            modifier = Modifier
                .fillMaxWidth()
                .padding(horizontal = 20.dp)
                .padding(bottom = 32.dp)
                .verticalScroll(rememberScrollState())
        ) {
            Text("Save Preset", style = MaterialTheme.typography.titleLarge)
            Spacer(Modifier.height(16.dp))

            OutlinedTextField(
                value         = form.name,
                onValueChange = onName,
                label         = { Text("Name") },
                singleLine    = true,
                modifier      = Modifier.fillMaxWidth()
            )

            Spacer(Modifier.height(12.dp))

            // Mode selector
            Text("Mode", style = MaterialTheme.typography.labelLarge)
            Row {
                FilterChip(
                    selected = form.mode == "time",
                    onClick  = { onMode("time") },
                    label    = { Text("Time") }
                )
                Spacer(Modifier.width(8.dp))
                FilterChip(
                    selected = form.mode == "rotations",
                    onClick  = { onMode("rotations") },
                    label    = { Text("Rotations") }
                )
            }

            Spacer(Modifier.height(12.dp))

            if (form.mode == "time") {
                Row(modifier = Modifier.fillMaxWidth()) {
                    IntField("Hours",   form.hours,   onHours,   Modifier.weight(1f))
                    Spacer(Modifier.width(12.dp))
                    IntField("Minutes", form.minutes, onMinutes, Modifier.weight(1f))
                }
            } else {
                IntField("Target Rotations", form.rotations, onRotations, Modifier.fillMaxWidth())
            }

            Spacer(Modifier.height(12.dp))
            RpmSlider(rpm = form.rpm, onRpmChange = onRpm)

            Spacer(Modifier.height(12.dp))
            IntField("Weight (g)", form.weight, onWeight, Modifier.fillMaxWidth())

            Spacer(Modifier.height(12.dp))
            DrumDropdown(
                selected = Drum.valueOf(form.drum),
                onSelect = { onDrum(it.name) }
            )

            Spacer(Modifier.height(12.dp))
            OutlinedTextField(
                value         = form.material,
                onValueChange = onMaterial,
                label         = { Text("Material") },
                singleLine    = true,
                modifier      = Modifier.fillMaxWidth()
            )

            Spacer(Modifier.height(20.dp))

            Row(modifier = Modifier.fillMaxWidth()) {
                TextButton(onClick = onDismiss, modifier = Modifier.weight(1f)) {
                    Text("Cancel")
                }
                Spacer(Modifier.width(8.dp))
                Button(onClick = onSave, modifier = Modifier.weight(1f)) {
                    Text("Save")
                }
            }
        }
    }
}

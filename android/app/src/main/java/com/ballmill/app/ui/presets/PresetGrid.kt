package com.ballmill.app.ui.presets

import androidx.compose.foundation.BorderStroke
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.aspectRatio
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.lazy.grid.GridCells
import androidx.compose.foundation.lazy.grid.LazyVerticalGrid
import androidx.compose.foundation.lazy.grid.items
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.filled.Add
import androidx.compose.material3.Card
import androidx.compose.material3.CardDefaults
import androidx.compose.material3.Icon
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedCard
import androidx.compose.material3.Surface
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import com.ballmill.app.model.Preset

@Composable
fun PresetGrid(
    presets: List<Preset>,
    activePresetId: String?,
    onSelect: (Preset) -> Unit,
    onAdd: () -> Unit,
    modifier: Modifier = Modifier
) {
    // Fixed-height grid (not inside a scrollable parent column)
    LazyVerticalGrid(
        columns             = GridCells.Fixed(2),
        verticalArrangement = Arrangement.spacedBy(8.dp),
        horizontalArrangement = Arrangement.spacedBy(8.dp),
        modifier            = modifier
            .fillMaxWidth()
            .height(((presets.size / 2 + 1) * 160 + 16).dp.coerceAtMost(480.dp))
    ) {
        items(presets, key = { it.id }) { preset ->
            PresetCard(
                preset   = preset,
                selected = preset.id == activePresetId,
                onClick  = { onSelect(preset) }
            )
        }
        item {
            AddPresetCard(onClick = onAdd)
        }
    }
}

@Composable
private fun PresetCard(preset: Preset, selected: Boolean, onClick: () -> Unit) {
    Card(
        onClick = onClick,
        colors  = CardDefaults.cardColors(
            containerColor = if (selected)
                MaterialTheme.colorScheme.primaryContainer
            else
                MaterialTheme.colorScheme.surface
        ),
        border  = if (selected) BorderStroke(1.dp, MaterialTheme.colorScheme.primary) else null,
        modifier = Modifier.aspectRatio(1f)
    ) {
        Column(
            modifier = Modifier.padding(12.dp).fillMaxWidth(),
            verticalArrangement = Arrangement.SpaceBetween
        ) {
            Row(
                modifier = Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.SpaceBetween,
                verticalAlignment     = Alignment.CenterVertically
            ) {
                Text(
                    text     = preset.name,
                    style    = MaterialTheme.typography.titleSmall,
                    fontWeight = FontWeight.Bold,
                    maxLines = 1,
                    overflow = TextOverflow.Ellipsis,
                    modifier = Modifier.weight(1f)
                )
                ModeBadge(preset.mode)
            }

            Spacer(Modifier.height(4.dp))
            LabelRow("Value",    preset.displayValue)
            LabelRow("RPM",      "${preset.rpm}")
            LabelRow("Drum",     preset.drum)
            LabelRow("Weight",   "${preset.weight} g")
            LabelRow("Material", preset.material)
        }
    }
}

@Composable
private fun AddPresetCard(onClick: () -> Unit) {
    OutlinedCard(
        onClick  = onClick,
        modifier = Modifier.aspectRatio(1f)
    ) {
        Column(
            modifier = Modifier.fillMaxWidth().padding(12.dp),
            verticalArrangement   = Arrangement.Center,
            horizontalAlignment   = Alignment.CenterHorizontally
        ) {
            Icon(Icons.Default.Add, contentDescription = "Add preset",
                tint = MaterialTheme.colorScheme.primary)
            Spacer(Modifier.height(4.dp))
            Text("Add", style = MaterialTheme.typography.labelMedium,
                color = MaterialTheme.colorScheme.primary)
        }
    }
}

@Composable
private fun ModeBadge(mode: String) {
    val label = if (mode == "time") "T" else "R"
    Surface(
        shape = MaterialTheme.shapes.small,
        color = MaterialTheme.colorScheme.secondaryContainer
    ) {
        Text(
            text     = label,
            style    = MaterialTheme.typography.labelSmall,
            modifier = Modifier.padding(horizontal = 6.dp, vertical = 2.dp)
        )
    }
}

@Composable
private fun LabelRow(label: String, value: String) {
    Row {
        Text(
            text  = "$label: ",
            style = MaterialTheme.typography.labelSmall,
            color = MaterialTheme.colorScheme.onSurface.copy(alpha = 0.5f)
        )
        Text(
            text  = value,
            style = MaterialTheme.typography.labelSmall,
            maxLines = 1,
            overflow = TextOverflow.Ellipsis
        )
    }
}

package com.ballmill.app.ui.main

import androidx.compose.animation.AnimatedVisibility
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.filled.ExpandLess
import androidx.compose.material.icons.filled.ExpandMore
import androidx.compose.material3.Button
import androidx.compose.material3.Card
import androidx.compose.material3.CardDefaults
import androidx.compose.material3.Icon
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import com.ballmill.app.model.RunMode
import com.ballmill.app.viewmodel.MillUiState

@Composable
fun RuntimeAdjustPanel(
    millState: MillUiState,
    onToggle: () -> Unit,
    onRpmChange: (Int) -> Unit,
    onValueChange: (Int) -> Unit,
    onApply: () -> Unit,
    maxRpm: Int = 120,
    modifier: Modifier = Modifier
) {
    Card(
        modifier = modifier.fillMaxWidth(),
        colors   = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surface)
    ) {
        Column(modifier = Modifier.padding(horizontal = 16.dp, vertical = 8.dp)) {
            TextButton(
                onClick  = onToggle,
                modifier = Modifier.fillMaxWidth()
            ) {
                Row(
                    verticalAlignment = Alignment.CenterVertically,
                    modifier          = Modifier.fillMaxWidth()
                ) {
                    Text(
                        text     = "Change on Runtime",
                        style    = MaterialTheme.typography.titleSmall,
                        modifier = Modifier.weight(1f)
                    )
                    Icon(
                        imageVector = if (millState.runtimePanelExpanded) Icons.Default.ExpandLess
                                      else Icons.Default.ExpandMore,
                        contentDescription = null
                    )
                }
            }

            AnimatedVisibility(visible = millState.runtimePanelExpanded) {
                Column(modifier = Modifier.padding(bottom = 12.dp)) {
                    RpmSlider(
                        rpm         = millState.runtimeRpm,
                        onRpmChange = onRpmChange,
                        maxRpm      = maxRpm
                    )

                    when (millState.selectedMode) {
                        RunMode.TIME -> {
                            Spacer(Modifier.height(12.dp))
                            val h = millState.runtimeValue / 3600
                            val m = (millState.runtimeValue % 3600) / 60
                            Row(modifier = Modifier.fillMaxWidth()) {
                                IntField(
                                    label    = "Remaining h",
                                    value    = h,
                                    onChange = { newH -> onValueChange(newH * 3600 + m * 60) },
                                    modifier = Modifier.weight(1f)
                                )
                                Spacer(Modifier.width(12.dp))
                                IntField(
                                    label    = "Remaining min",
                                    value    = m,
                                    onChange = { newM -> onValueChange(h * 3600 + newM * 60) },
                                    modifier = Modifier.weight(1f)
                                )
                            }
                        }
                        RunMode.ROTATIONS -> {
                            Spacer(Modifier.height(12.dp))
                            IntField(
                                label    = "New target revolutions",
                                value    = millState.runtimeValue,
                                onChange = onValueChange,
                                modifier = Modifier.fillMaxWidth()
                            )
                        }
                        else -> { /* manual — RPM slider only */ }
                    }

                    Spacer(Modifier.height(12.dp))
                    Button(onClick = onApply, modifier = Modifier.fillMaxWidth()) {
                        Text("Apply")
                    }
                }
            }
        }
    }
}

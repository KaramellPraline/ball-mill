package com.ballmill.app.ui.main

import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.material3.Button
import androidx.compose.material3.ButtonDefaults
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import com.ballmill.app.model.MillStatus
import com.ballmill.app.ui.theme.StatusRunning

@Composable
fun ControlButtons(
    status: MillStatus,
    onStart: () -> Unit,
    onPause: () -> Unit,
    onStop: () -> Unit,
    modifier: Modifier = Modifier
) {
    val isRunning  = status == MillStatus.RUNNING
    val isAligning = status == MillStatus.ALIGNING

    Row(
        modifier = modifier.fillMaxWidth(),
        horizontalArrangement = Arrangement.spacedBy(8.dp)
    ) {
        Button(
            onClick  = onStart,
            enabled  = !isRunning && !isAligning,
            colors   = ButtonDefaults.buttonColors(containerColor = StatusRunning),
            modifier = Modifier.weight(1f).height(52.dp)
        ) {
            Text("START", style = MaterialTheme.typography.labelLarge)
        }

        OutlinedButton(
            onClick  = onPause,
            enabled  = isRunning,
            modifier = Modifier.weight(1f).height(52.dp)
        ) {
            Text("PAUSE", style = MaterialTheme.typography.labelLarge)
        }

        OutlinedButton(
            onClick  = onStop,
            enabled  = isRunning || status == MillStatus.PAUSED,
            colors   = ButtonDefaults.outlinedButtonColors(
                contentColor = MaterialTheme.colorScheme.error
            ),
            modifier = Modifier.weight(1f).height(52.dp)
        ) {
            Text("STOP", style = MaterialTheme.typography.labelLarge)
        }
    }
}

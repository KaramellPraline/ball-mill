package com.ballmill.app.ui.theme

import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.darkColorScheme
import androidx.compose.runtime.Composable
import androidx.compose.ui.graphics.Color

private val ColorScheme = darkColorScheme(
    primary          = Color(0xFF4FC3F7),
    onPrimary        = Color(0xFF003352),
    primaryContainer = Color(0xFF004A72),
    secondary        = Color(0xFF80CBC4),
    onSecondary      = Color(0xFF00363B),
    background       = Color(0xFF1A1C1E),
    surface          = Color(0xFF232629),
    onBackground     = Color(0xFFE2E2E6),
    onSurface        = Color(0xFFE2E2E6),
    error            = Color(0xFFCF6679),
)

val StatusRunning  = Color(0xFF4CAF50)
val StatusPaused   = Color(0xFFFFC107)
val StatusStopped  = Color(0xFF757575)
val StatusAligning = Color(0xFF4FC3F7)

@Composable
fun BallMillTheme(content: @Composable () -> Unit) {
    MaterialTheme(
        colorScheme = ColorScheme,
        content     = content
    )
}

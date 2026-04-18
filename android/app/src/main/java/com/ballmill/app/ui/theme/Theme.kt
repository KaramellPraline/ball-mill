package com.ballmill.app.ui.theme

import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Shapes
import androidx.compose.material3.Typography
import androidx.compose.material3.darkColorScheme
import androidx.compose.runtime.Composable
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.TextStyle
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp

private val ColorScheme = darkColorScheme(
    primary          = Color(0xFF4FC3F7),   // light blue accent
    onPrimary        = Color(0xFF003352),
    primaryContainer = Color(0xFF004A72),
    onPrimaryContainer = Color(0xFFBBE9FF),
    secondary        = Color(0xFF80CBC4),   // teal
    onSecondary      = Color(0xFF00363B),
    secondaryContainer = Color(0xFF004F55),
    tertiary         = Color(0xFFFFB74D),   // amber — used for warnings / highlights
    onTertiary       = Color(0xFF3E2800),
    background       = Color(0xFF111315),
    surface          = Color(0xFF1E2124),
    surfaceVariant   = Color(0xFF252B30),
    onBackground     = Color(0xFFE1E3E8),
    onSurface        = Color(0xFFE1E3E8),
    onSurfaceVariant = Color(0xFFA8AEBC),
    outline          = Color(0xFF3A404A),
    error            = Color(0xFFCF6679),
    onError          = Color(0xFF680020),
)

val StatusRunning  = Color(0xFF4CAF50)
val StatusPaused   = Color(0xFFFFC107)
val StatusStopped  = Color(0xFF757575)
val StatusAligning = Color(0xFF4FC3F7)

private val AppShapes = Shapes(
    extraSmall = RoundedCornerShape(6.dp),
    small      = RoundedCornerShape(10.dp),
    medium     = RoundedCornerShape(16.dp),
    large      = RoundedCornerShape(20.dp),
    extraLarge = RoundedCornerShape(28.dp),
)

private val AppTypography = Typography(
    headlineLarge  = TextStyle(fontSize = 28.sp, fontWeight = FontWeight.Bold,   letterSpacing = (-0.5).sp),
    headlineMedium = TextStyle(fontSize = 22.sp, fontWeight = FontWeight.SemiBold),
    headlineSmall  = TextStyle(fontSize = 18.sp, fontWeight = FontWeight.SemiBold),
    titleLarge     = TextStyle(fontSize = 18.sp, fontWeight = FontWeight.SemiBold),
    titleMedium    = TextStyle(fontSize = 15.sp, fontWeight = FontWeight.Medium),
    titleSmall     = TextStyle(fontSize = 13.sp, fontWeight = FontWeight.Medium,  letterSpacing = 0.1.sp),
    bodyLarge      = TextStyle(fontSize = 15.sp, fontWeight = FontWeight.Normal),
    bodyMedium     = TextStyle(fontSize = 13.sp, fontWeight = FontWeight.Normal),
    bodySmall      = TextStyle(fontSize = 11.sp, fontWeight = FontWeight.Normal),
    labelLarge     = TextStyle(fontSize = 13.sp, fontWeight = FontWeight.Medium,  letterSpacing = 0.1.sp),
    labelMedium    = TextStyle(fontSize = 11.sp, fontWeight = FontWeight.Medium,  letterSpacing = 0.5.sp),
    labelSmall     = TextStyle(fontSize = 10.sp, fontWeight = FontWeight.Medium,  letterSpacing = 0.5.sp),
)

@Composable
fun BallMillTheme(content: @Composable () -> Unit) {
    MaterialTheme(
        colorScheme = ColorScheme,
        shapes      = AppShapes,
        typography  = AppTypography,
        content     = content
    )
}

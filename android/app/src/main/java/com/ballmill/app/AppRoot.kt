package com.ballmill.app

import androidx.compose.animation.AnimatedContent
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import com.ballmill.app.ui.history.HistoryScreen
import com.ballmill.app.ui.main.MainScreen
import com.ballmill.app.ui.settings.SettingsScreen

private sealed class AppScreen {
    object Main     : AppScreen()
    object Settings : AppScreen()
    object History  : AppScreen()
}

@Composable
fun AppRoot() {
    var screen by remember { mutableStateOf<AppScreen>(AppScreen.Main) }

    AnimatedContent(targetState = screen, label = "screen") { target ->
        when (target) {
            AppScreen.Main -> MainScreen(
                onNavigateToSettings = { screen = AppScreen.Settings }
            )
            AppScreen.Settings -> SettingsScreen(
                onBack              = { screen = AppScreen.Main },
                onNavigateToHistory = { screen = AppScreen.History }
            )
            AppScreen.History -> HistoryScreen(
                onBack = { screen = AppScreen.Settings }
            )
        }
    }
}

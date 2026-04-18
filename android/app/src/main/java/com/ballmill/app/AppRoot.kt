package com.ballmill.app

import androidx.compose.animation.AnimatedContent
import androidx.compose.animation.AnimatedContentTransitionScope
import androidx.compose.animation.core.tween
import androidx.compose.animation.togetherWith
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import com.ballmill.app.ui.history.HistoryScreen
import com.ballmill.app.ui.main.MainScreen
import com.ballmill.app.ui.settings.ConnectionSettingsScreen
import com.ballmill.app.ui.settings.DebugScreen
import com.ballmill.app.ui.settings.SettingsScreen
import com.ballmill.app.ui.settings.TuningSettingsScreen

private sealed class AppScreen {
    object Main               : AppScreen()
    object Settings           : AppScreen()
    object ConnectionSettings : AppScreen()
    object TuningSettings     : AppScreen()
    object Debug              : AppScreen()
    object History            : AppScreen()
}

// Screens deeper in the nav stack = slide from right; going back = slide from left
private val SCREEN_DEPTH = mapOf(
    AppScreen.Main               to 0,
    AppScreen.Settings           to 1,
    AppScreen.ConnectionSettings to 2,
    AppScreen.TuningSettings     to 2,
    AppScreen.Debug              to 2,
    AppScreen.History            to 2,
)

@Composable
fun AppRoot() {
    var screen    by remember { mutableStateOf<AppScreen>(AppScreen.Main) }
    var prevDepth by remember { mutableStateOf(0) }

    AnimatedContent(
        targetState = screen,
        label       = "screen",
        transitionSpec = {
            val targetDepth = SCREEN_DEPTH[targetState] ?: 0
            val forward     = targetDepth >= prevDepth
            val dur         = 280
            if (forward) {
                slideIntoContainer(AnimatedContentTransitionScope.SlideDirection.Start, tween(dur)) togetherWith
                slideOutOfContainer(AnimatedContentTransitionScope.SlideDirection.Start, tween(dur))
            } else {
                slideIntoContainer(AnimatedContentTransitionScope.SlideDirection.End, tween(dur)) togetherWith
                slideOutOfContainer(AnimatedContentTransitionScope.SlideDirection.End, tween(dur))
            }
        }
    ) { target ->
        prevDepth = SCREEN_DEPTH[target] ?: 0
        when (target) {
            AppScreen.Main -> MainScreen(
                onNavigateToSettings = { screen = AppScreen.Settings }
            )
            AppScreen.Settings -> SettingsScreen(
                onBack                 = { screen = AppScreen.Main },
                onNavigateToHistory    = { screen = AppScreen.History },
                onNavigateToConnection = { screen = AppScreen.ConnectionSettings },
                onNavigateToTuning     = { screen = AppScreen.TuningSettings },
                onNavigateToDebug      = { screen = AppScreen.Debug }
            )
            AppScreen.ConnectionSettings -> ConnectionSettingsScreen(
                onBack = { screen = AppScreen.Settings }
            )
            AppScreen.TuningSettings -> TuningSettingsScreen(
                onBack = { screen = AppScreen.Settings }
            )
            AppScreen.Debug -> DebugScreen(
                onBack = { screen = AppScreen.Settings }
            )
            AppScreen.History -> HistoryScreen(
                onBack = { screen = AppScreen.Settings }
            )
        }
    }
}

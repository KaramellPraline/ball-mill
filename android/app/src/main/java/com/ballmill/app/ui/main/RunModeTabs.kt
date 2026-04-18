package com.ballmill.app.ui.main

import androidx.compose.foundation.ExperimentalFoundationApi
import androidx.compose.foundation.pager.HorizontalPager
import androidx.compose.foundation.pager.rememberPagerState
import androidx.compose.material3.Tab
import androidx.compose.material3.TabRow
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.ui.Modifier
import com.ballmill.app.model.Drum
import com.ballmill.app.model.Preset
import com.ballmill.app.model.RunMode
import com.ballmill.app.viewmodel.MillUiState
import kotlinx.coroutines.launch

private val TABS = listOf(
    RunMode.TIME      to "Time",
    RunMode.ROTATIONS to "Rotations",
    RunMode.PRESETS   to "Presets",
    RunMode.MANUAL    to "Manual"
)

@OptIn(ExperimentalFoundationApi::class)
@Composable
fun RunModeTabs(
    millState: MillUiState,
    presets: List<Preset>,
    onModeChange: (RunMode) -> Unit,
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
    val scope = rememberCoroutineScope()
    val pagerState = rememberPagerState(
        initialPage = TABS.indexOfFirst { it.first == millState.selectedMode }.coerceAtLeast(0),
        pageCount   = { TABS.size }
    )

    // Keep tab selection and pager in sync
    LaunchedEffect(pagerState.currentPage) {
        onModeChange(TABS[pagerState.currentPage].first)
    }
    LaunchedEffect(millState.selectedMode) {
        val idx = TABS.indexOfFirst { it.first == millState.selectedMode }
        if (idx >= 0 && idx != pagerState.currentPage) {
            pagerState.animateScrollToPage(idx)
        }
    }

    TabRow(
        selectedTabIndex = pagerState.currentPage,
        modifier         = modifier
    ) {
        TABS.forEachIndexed { i, (_, label) ->
            Tab(
                selected = pagerState.currentPage == i,
                onClick  = { scope.launch { pagerState.animateScrollToPage(i) } },
                text     = { Text(label) }
            )
        }
    }

    HorizontalPager(state = pagerState) { page ->
        ModeConfigPanel(
            mode       = TABS[page].first,
            millState  = millState,
            presets    = presets,
            onRpmChange       = onRpmChange,
            onDrumChange      = onDrumChange,
            onHoursChange     = onHoursChange,
            onMinutesChange   = onMinutesChange,
            onRotationsChange = onRotationsChange,
            onPresetSelect    = onPresetSelect,
            onAddPreset       = onAddPreset,
            onDeletePreset    = onDeletePreset,
            maxRpm            = maxRpm
        )
    }
}

package com.ballmill.app.repository

import android.content.Context
import androidx.datastore.preferences.core.edit
import androidx.datastore.preferences.core.floatPreferencesKey
import androidx.datastore.preferences.preferencesDataStore
import com.ballmill.app.model.AppSettings
import kotlinx.coroutines.flow.Flow
import kotlinx.coroutines.flow.map

private val Context.appSettingsStore by preferencesDataStore(name = "app_settings")

class SettingsRepository(private val context: Context) {

    private val maxPowerKey = floatPreferencesKey("max_power_w")

    val settings: Flow<AppSettings> = context.appSettingsStore.data.map { prefs ->
        AppSettings(maxPowerW = prefs[maxPowerKey] ?: 100f)
    }

    suspend fun setMaxPower(watts: Float) {
        context.appSettingsStore.edit { it[maxPowerKey] = watts.coerceAtLeast(1f) }
    }
}

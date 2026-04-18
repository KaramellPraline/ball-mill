package com.ballmill.app.repository

import android.content.Context
import androidx.datastore.preferences.core.edit
import androidx.datastore.preferences.core.floatPreferencesKey
import androidx.datastore.preferences.core.intPreferencesKey
import androidx.datastore.preferences.preferencesDataStore
import com.ballmill.app.model.AppSettings
import kotlinx.coroutines.flow.Flow
import kotlinx.coroutines.flow.map

private val Context.appSettingsStore by preferencesDataStore(name = "app_settings")

class SettingsRepository(private val context: Context) {

    private val maxPowerKey = floatPreferencesKey("max_power_w")
    private val maxRpmKey   = intPreferencesKey("max_rpm")
    private val pidKpKey    = floatPreferencesKey("pid_kp")
    private val pidKiKey    = floatPreferencesKey("pid_ki")
    private val pidKdKey    = floatPreferencesKey("pid_kd")

    val settings: Flow<AppSettings> = context.appSettingsStore.data.map { prefs ->
        AppSettings(
            maxPowerW = prefs[maxPowerKey] ?: 100f,
            maxRpm    = prefs[maxRpmKey]   ?: 160,
            pidKp     = prefs[pidKpKey]    ?: 2.0f,
            pidKi     = prefs[pidKiKey]    ?: 0.8f,
            pidKd     = prefs[pidKdKey]    ?: 0.05f
        )
    }

    suspend fun setMaxPower(watts: Float) {
        context.appSettingsStore.edit { it[maxPowerKey] = watts.coerceAtLeast(1f) }
    }

    suspend fun setMaxRpm(rpm: Int) {
        if (rpm > 0) context.appSettingsStore.edit { it[maxRpmKey] = rpm }
    }

    suspend fun setPidKp(kp: Float) {
        context.appSettingsStore.edit { it[pidKpKey] = kp }
    }

    suspend fun setPidKi(ki: Float) {
        context.appSettingsStore.edit { it[pidKiKey] = ki }
    }

    suspend fun setPidKd(kd: Float) {
        context.appSettingsStore.edit { it[pidKdKey] = kd }
    }
}

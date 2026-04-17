package com.ballmill.app.repository

import android.content.Context
import androidx.datastore.preferences.core.edit
import androidx.datastore.preferences.core.stringPreferencesKey
import androidx.datastore.preferences.preferencesDataStore
import com.ballmill.app.model.Preset
import kotlinx.coroutines.flow.Flow
import kotlinx.coroutines.flow.map
import kotlinx.serialization.encodeToString
import kotlinx.serialization.json.Json

private val Context.dataStore by preferencesDataStore(name = "presets")

class PresetRepository(private val context: Context) {

    private val key = stringPreferencesKey("presets_json")
    private val json = Json { ignoreUnknownKeys = true }

    val presets: Flow<List<Preset>> = context.dataStore.data.map { prefs ->
        runCatching {
            json.decodeFromString<List<Preset>>(prefs[key] ?: "[]")
        }.getOrDefault(emptyList())
    }

    suspend fun save(preset: Preset) {
        context.dataStore.edit { prefs ->
            val current = runCatching {
                json.decodeFromString<List<Preset>>(prefs[key] ?: "[]")
            }.getOrDefault(emptyList())
            val updated = current.filterNot { it.id == preset.id } + preset
            prefs[key] = json.encodeToString(updated)
        }
    }

    suspend fun delete(id: String) {
        context.dataStore.edit { prefs ->
            val current = runCatching {
                json.decodeFromString<List<Preset>>(prefs[key] ?: "[]")
            }.getOrDefault(emptyList())
            prefs[key] = json.encodeToString(current.filterNot { it.id == id })
        }
    }
}

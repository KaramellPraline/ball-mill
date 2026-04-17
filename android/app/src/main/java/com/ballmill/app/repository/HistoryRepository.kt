package com.ballmill.app.repository

import android.content.Context
import androidx.datastore.preferences.core.edit
import androidx.datastore.preferences.core.stringPreferencesKey
import androidx.datastore.preferences.preferencesDataStore
import com.ballmill.app.model.HistoryEntry
import kotlinx.coroutines.flow.Flow
import kotlinx.coroutines.flow.map
import kotlinx.serialization.encodeToString
import kotlinx.serialization.json.Json

private val Context.historyStore by preferencesDataStore(name = "app_history")

class HistoryRepository(private val context: Context) {

    private val historyKey = stringPreferencesKey("history_json")
    private val json = Json { ignoreUnknownKeys = true }

    val history: Flow<List<HistoryEntry>> = context.historyStore.data.map { prefs ->
        prefs[historyKey]?.let { runCatching { json.decodeFromString<List<HistoryEntry>>(it) }.getOrNull() }
            ?: emptyList()
    }

    suspend fun addEntry(entry: HistoryEntry) {
        context.historyStore.edit { prefs ->
            val current = prefs[historyKey]
                ?.let { runCatching { json.decodeFromString<List<HistoryEntry>>(it) }.getOrNull() }
                ?: emptyList()
            val updated = (listOf(entry) + current).take(100)
            prefs[historyKey] = json.encodeToString(updated)
        }
    }

    suspend fun deleteEntry(id: String) {
        context.historyStore.edit { prefs ->
            val current = prefs[historyKey]
                ?.let { runCatching { json.decodeFromString<List<HistoryEntry>>(it) }.getOrNull() }
                ?: emptyList()
            prefs[historyKey] = json.encodeToString(current.filter { it.id != id })
        }
    }
}

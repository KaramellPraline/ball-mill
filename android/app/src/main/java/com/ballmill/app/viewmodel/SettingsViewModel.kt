package com.ballmill.app.viewmodel

import android.app.Application
import androidx.lifecycle.AndroidViewModel
import androidx.lifecycle.viewModelScope
import com.ballmill.app.model.AppSettings
import com.ballmill.app.repository.MillRepository
import com.ballmill.app.repository.SettingsRepository
import kotlinx.coroutines.flow.SharingStarted
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.first
import kotlinx.coroutines.flow.stateIn
import kotlinx.coroutines.launch

class SettingsViewModel(application: Application) : AndroidViewModel(application) {

    private val repo = SettingsRepository(application)
    private val millRepo = MillRepository(application)

    val settings: StateFlow<AppSettings> = repo.settings
        .stateIn(viewModelScope, SharingStarted.WhileSubscribed(5_000), AppSettings())

    fun setMaxPower(watts: Float) = viewModelScope.launch { repo.setMaxPower(watts) }
    fun setMaxRpm(rpm: Int) = viewModelScope.launch { repo.setMaxRpm(rpm) }
    fun setPidKp(kp: Float) = viewModelScope.launch { repo.setPidKp(kp) }
    fun setPidKi(ki: Float) = viewModelScope.launch { repo.setPidKi(ki) }
    fun setPidKd(kd: Float) = viewModelScope.launch { repo.setPidKd(kd) }

    suspend fun commitSettings(maxRpm: Int, kp: Float, ki: Float, kd: Float): Result<Unit> {
        return runCatching {
            repo.setMaxRpm(maxRpm)
            repo.setPidKp(kp)
            repo.setPidKi(ki)
            repo.setPidKd(kd)

            if (!millRepo.initBaseUrlFromSavedIp()) {
                throw IllegalStateException("No saved ESP IP configured")
            }
            millRepo.sendSettings(maxRpm, kp, ki, kd).getOrThrow()
        }
    }
}

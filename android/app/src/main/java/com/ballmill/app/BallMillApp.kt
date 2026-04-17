package com.ballmill.app

import android.app.Application
import com.ballmill.app.notifications.NotificationHelper

class BallMillApp : Application() {
    override fun onCreate() {
        super.onCreate()
        NotificationHelper.createChannel(this)
    }
}

package com.ballmill.app.service

import android.app.Service
import android.content.Intent
import android.os.IBinder
import com.ballmill.app.notifications.NotificationHelper

class MillForegroundService : Service() {

    override fun onBind(intent: Intent?): IBinder? = null

    override fun onStartCommand(intent: Intent?, flags: Int, startId: Int): Int {
        startForeground(
            NotificationHelper.NOTIF_ID_FOREGROUND,
            NotificationHelper.buildForegroundNotification(this)
        )
        return START_STICKY
    }

    override fun onDestroy() {
        super.onDestroy()
        stopForeground(STOP_FOREGROUND_REMOVE)
    }
}

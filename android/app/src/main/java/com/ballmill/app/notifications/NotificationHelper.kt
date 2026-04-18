package com.ballmill.app.notifications

import android.Manifest
import android.app.Notification
import android.app.NotificationChannel
import android.app.NotificationManager
import android.app.PendingIntent
import android.content.Context
import android.content.Intent
import android.content.pm.PackageManager
import android.os.Build
import androidx.core.app.ActivityCompat
import androidx.core.app.NotificationCompat
import androidx.core.app.NotificationManagerCompat
import com.ballmill.app.MainActivity

object NotificationHelper {

    private const val CHANNEL_ID            = "ball_mill_channel"
    private const val CHANNEL_ID_FOREGROUND = "ball_mill_foreground"

    const val NOTIF_ID_FOREGROUND = 1000
    const val NOTIF_ID_DONE       = 1001
    const val NOTIF_ID_PAUSE      = 1002
    const val NOTIF_ID_ERROR      = 1003
    const val NOTIF_ID_AVAILABLE  = 1004

    fun createChannel(context: Context) {
        val manager = context.getSystemService(NotificationManager::class.java)

        manager.createNotificationChannel(
            NotificationChannel(
                CHANNEL_ID,
                context.getString(com.ballmill.app.R.string.notification_channel_name),
                NotificationManager.IMPORTANCE_DEFAULT
            ).apply {
                description = context.getString(com.ballmill.app.R.string.notification_channel_desc)
            }
        )

        manager.createNotificationChannel(
            NotificationChannel(
                CHANNEL_ID_FOREGROUND,
                "Ball Mill Monitoring",
                NotificationManager.IMPORTANCE_LOW
            ).apply {
                description = "Shown while an active run is monitored in the background"
            }
        )
    }

    fun buildForegroundNotification(context: Context): Notification =
        NotificationCompat.Builder(context, CHANNEL_ID_FOREGROUND)
            .setSmallIcon(android.R.drawable.ic_dialog_info)
            .setContentTitle("Ball Mill Monitoring")
            .setContentText("Monitoring active run…")
            .setPriority(NotificationCompat.PRIORITY_LOW)
            .setOngoing(true)
            .setContentIntent(openAppIntent(context))
            .build()

    fun showCompletion(context: Context, label: String, energyWh: Float = 0f) {
        val body = if (energyWh >= 0.01f)
            "$label — ${"%.2f".format(energyWh)} Wh"
        else
            label
        notify(context, NOTIF_ID_DONE, "Ball Mill Finished", body)
    }

    fun showPaused(context: Context) =
        notify(context, NOTIF_ID_PAUSE, "Ball Mill Paused", "The mill has been paused.")

    fun showError(context: Context, reason: String) =
        notify(context, NOTIF_ID_ERROR, "Ball Mill Error", reason)

    fun showControllerAvailable(context: Context) =
        notify(context, NOTIF_ID_AVAILABLE, "Ball Mill Controller Online", "ESP32 is now reachable on the network.")

    // ── Private helpers ───────────────────────────────────────────────────────

    private fun openAppIntent(context: Context): PendingIntent {
        val intent = Intent(context, MainActivity::class.java).apply {
            flags = Intent.FLAG_ACTIVITY_NEW_TASK or Intent.FLAG_ACTIVITY_CLEAR_TOP
        }
        return PendingIntent.getActivity(
            context, 0, intent,
            PendingIntent.FLAG_IMMUTABLE or PendingIntent.FLAG_UPDATE_CURRENT
        )
    }

    private fun notify(context: Context, id: Int, title: String, body: String) {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU &&
            ActivityCompat.checkSelfPermission(context, Manifest.permission.POST_NOTIFICATIONS)
            != PackageManager.PERMISSION_GRANTED
        ) return

        val notif = NotificationCompat.Builder(context, CHANNEL_ID)
            .setSmallIcon(android.R.drawable.ic_dialog_info)
            .setContentTitle(title)
            .setContentText(body)
            .setStyle(NotificationCompat.BigTextStyle().bigText(body))
            .setPriority(NotificationCompat.PRIORITY_DEFAULT)
            .setAutoCancel(true)
            .setContentIntent(openAppIntent(context))
            .build()

        NotificationManagerCompat.from(context).notify(id, notif)
    }
}

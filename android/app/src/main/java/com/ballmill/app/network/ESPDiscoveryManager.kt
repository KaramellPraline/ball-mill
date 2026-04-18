package com.ballmill.app.network

import android.content.Context
import android.net.wifi.WifiManager
import kotlinx.coroutines.CancellationException
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.Job
import kotlinx.coroutines.isActive
import kotlinx.coroutines.launch
import kotlinx.coroutines.sync.Semaphore
import kotlinx.coroutines.sync.withPermit
import kotlinx.coroutines.withContext
import kotlinx.coroutines.withTimeoutOrNull
import okhttp3.OkHttpClient
import okhttp3.Request
import java.net.DatagramPacket
import java.net.DatagramSocket
import java.net.InetAddress
import java.util.concurrent.TimeUnit
import java.util.concurrent.atomic.AtomicReference

/**
 * Auto-discovers the ESP32 on the local network using a three-step strategy:
 *
 *  1. UDP broadcast  — sends "DISCOVER_ESP" to 255.255.255.255 and waits for
 *                      the ESP to reply with its IP (~100–200 ms when online).
 *  2. Cached IP      — validates the last known IP via HTTP fingerprint check.
 *  3. Subnet scan    — parallel HTTP scan of all 254 addresses on the current
 *                      WiFi subnet, limited to MAX_PARALLEL concurrent requests.
 *
 * All network operations are non-blocking (suspend funs on Dispatchers.IO).
 */
class ESPDiscoveryManager(private val context: Context) {

    companion object {
        const val FINGERPRINT       = "ESP_KUGELMUEHLE_V1"
        private const val UDP_PORT  = 4242
        private const val BROADCAST = "DISCOVER_ESP"

        private const val HTTP_TIMEOUT_MS = 400L
        private const val UDP_TIMEOUT_MS  = 1_500L
        private const val SCAN_TIMEOUT_MS = 6_000L
        private const val MAX_PARALLEL    = 30

        private const val PREFS_NAME = "esp_discovery"
        private const val KEY_IP     = "cached_ip"
    }

    private val prefs = context.getSharedPreferences(PREFS_NAME, Context.MODE_PRIVATE)

    // Short-timeout client used during scanning so each host fails fast.
    private val scanClient = OkHttpClient.Builder()
        .connectTimeout(HTTP_TIMEOUT_MS, TimeUnit.MILLISECONDS)
        .readTimeout(HTTP_TIMEOUT_MS, TimeUnit.MILLISECONDS)
        .callTimeout(HTTP_TIMEOUT_MS + 100, TimeUnit.MILLISECONDS)
        .build()

    // ── Public API ─────────────────────────────────────────────────────────────

    /**
     * Returns the ESP32 IP address, or null if not found within the time budget.
     * Automatically caches the result for faster future lookups.
     */
    suspend fun findESP(): String? {
        // Step 0: UDP broadcast — fastest path (skips scanning entirely)
        tryUdpBroadcast()?.let { ip ->
            saveCachedIp(ip)
            return ip
        }

        // Step 1: Cached IP validation
        tryCachedIp()?.let { return it }

        // Step 2: Full subnet scan
        val subnet = getSubnet() ?: return null
        return scanSubnet(subnet)?.also { saveCachedIp(it) }
    }

    /**
     * Returns true if the device at [ip] responds with the expected fingerprint.
     * Safe to call concurrently; never throws.
     */
    suspend fun verifyESP(ip: String): Boolean = withContext(Dispatchers.IO) {
        runCatching {
            val req = Request.Builder().url("http://$ip/identify").get().build()
            scanClient.newCall(req).execute().use { resp ->
                resp.isSuccessful && resp.body?.string()?.contains(FINGERPRINT) == true
            }
        }.getOrDefault(false)
    }

    // ── Step 0: UDP Broadcast ──────────────────────────────────────────────────

    private suspend fun tryUdpBroadcast(): String? = withContext(Dispatchers.IO) {
        runCatching {
            DatagramSocket().use { socket ->
                socket.broadcast = true
                socket.soTimeout = UDP_TIMEOUT_MS.toInt()

                val msg   = BROADCAST.toByteArray(Charsets.UTF_8)
                val bcast = InetAddress.getByName("255.255.255.255")
                socket.send(DatagramPacket(msg, msg.size, bcast, UDP_PORT))

                val buf  = ByteArray(64)
                val resp = DatagramPacket(buf, buf.size)
                socket.receive(resp) // blocks until reply or soTimeout

                String(resp.data, 0, resp.length, Charsets.UTF_8).trim()
                    .takeIf { Regex("""\d{1,3}(\.\d{1,3}){3}""").matches(it) }
            }
        }.getOrNull()
    }

    // ── Step 1: Cached IP ──────────────────────────────────────────────────────

    private suspend fun tryCachedIp(): String? {
        val cached = loadCachedIp() ?: return null
        return if (verifyESP(cached)) cached else null
    }

    // ── Step 2: Subnet Scan ────────────────────────────────────────────────────

    /**
     * Scans all 254 hosts on [subnet] in parallel (capped at MAX_PARALLEL
     * concurrent requests). Cancels remaining work as soon as the first match
     * is found. Total time budget: SCAN_TIMEOUT_MS.
     */
    private suspend fun scanSubnet(subnet: String): String? {
        val found  = AtomicReference<String?>(null)
        val sem    = Semaphore(MAX_PARALLEL)
        val parent = Job()
        val scope  = CoroutineScope(Dispatchers.IO + parent)

        (1..254).forEach { host ->
            scope.launch {
                sem.withPermit {
                    // Skip if another coroutine already found the ESP
                    if (!parent.isActive || found.get() != null) return@withPermit
                    val ip = "$subnet.$host"
                    if (verifyESP(ip) && found.compareAndSet(null, ip)) {
                        parent.cancel() // cancel all remaining scan coroutines
                    }
                }
            }
        }

        // Wait for first match (CancellationException) or all hosts scanned, with hard cap
        withTimeoutOrNull(SCAN_TIMEOUT_MS) {
            try {
                parent.join()
            } catch (_: CancellationException) {
                // Normal exit: ESP was found and parent was cancelled
            }
        }
        parent.cancel() // ensure cleanup if we hit the timeout
        return found.get()
    }

    // ── Helpers ────────────────────────────────────────────────────────────────

    /**
     * Returns the /24 subnet of the device's WiFi IP, e.g. "192.168.74".
     * Uses the deprecated WifiManager API which works on all supported API levels.
     */
    private fun getSubnet(): String? {
        @Suppress("DEPRECATION")
        val wm = context.applicationContext
            .getSystemService(Context.WIFI_SERVICE) as? WifiManager ?: return null
        @Suppress("DEPRECATION")
        val ip = wm.connectionInfo.ipAddress
        if (ip == 0) return null
        // Android stores the WiFi IP little-endian: LSB = first IP octet.
        return "%d.%d.%d".format(
            ip and 0xFF,
            (ip shr 8) and 0xFF,
            (ip shr 16) and 0xFF
        )
    }

    fun saveCachedIp(ip: String) = prefs.edit().putString(KEY_IP, ip).apply()
    private fun loadCachedIp()   = prefs.getString(KEY_IP, null)
}

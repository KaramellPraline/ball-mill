#pragma once
// Sends Discord webhook messages on boot, start, and finish.
// Requires DISCORD_WEBHOOK_URL to be defined (in credentials/discord.h).
// Without it every function is a no-op stub — no code is compiled in.

#ifdef DISCORD_WEBHOOK_URL

#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <time.h>
#include "motor.h"

// ── Internal helpers ──────────────────────────────────────────────────────────

static String _durStr(uint32_t sec) {
    uint32_t h = sec / 3600, m = (sec % 3600) / 60, s = sec % 60;
    String r;
    if (h) { r += String(h); r += "h "; }
    if (m || h) { r += String(m); r += "m "; }
    r += String(s); r += "s";
    return r;
}

// Returns current local time as HH:MM:SS, or "--:--" if NTP not synced yet.
// offsetSec: add this many seconds to the current time (for finish estimate).
static String _clockAt(uint32_t offsetSec = 0) {
    time_t t; time(&t);
    if (t < 1000000000UL) return "--:--";   // NTP not synced (epoch ~2001)
    t += (time_t)offsetSec;
    struct tm* ti = localtime(&t);
    char buf[10]; strftime(buf, sizeof(buf), "%H:%M:%S", ti);
    return String(buf);
}

// Posts a Discord embed. color is a 24-bit RGB integer.
static void _discordPost(const char* title, const String& desc,
                          uint32_t color = 0xCC0018) {
    if (WiFi.status() != WL_CONNECTED) return;

    WiFiClientSecure client;
    client.setInsecure();           // Discord cert is valid; skipping local verify

    HTTPClient http;
    http.begin(client, DISCORD_WEBHOOK_URL);
    http.addHeader("Content-Type", "application/json");
    http.setTimeout(4000);

    StaticJsonDocument<768> doc;
    JsonArray  embeds = doc.createNestedArray("embeds");
    JsonObject embed  = embeds.createNestedObject();
    embed["title"]       = title;
    embed["description"] = desc;
    embed["color"]       = (int)color;

    String body;
    serializeJson(doc, body);
    int code = http.POST(body);
    http.end();
    Serial.printf("[Discord] %s → HTTP %d\n", title, code);
}

// ── Public API ────────────────────────────────────────────────────────────────

inline void discordOnBoot(const String& ip) {
    String desc = "IP: http://" + ip + "\nTime: " + _clockAt();
    _discordPost("⚙ Ball Mill Online", desc);
}

inline void discordOnStart() {
    String dir  = (motorState.direction == Direction::CW) ? "CW ↻" : "CCW ↺";
    String desc;

    switch (motorState.mode) {

        case RunMode::CONTINUOUS:
            desc  = "Mode: **Continuous**\n";
            desc += "Speed: **" + String(motorState.speed_rpm) + " RPM**  |  ";
            desc += "Dir: " + dir;
            break;

        case RunMode::BY_REVOLUTIONS: {
            uint32_t estSec = (motorState.speed_rpm > 0)
                ? (uint32_t)((float)motorState.target_revs / motorState.speed_rpm * 60.f)
                : 0;
            desc  = "Mode: **Revolutions** (" + String(motorState.target_revs) + " rev)\n";
            desc += "Speed: **" + String(motorState.speed_rpm) + " RPM**  |  Dir: " + dir + "\n";
            desc += "Est. duration: **" + _durStr(estSec) + "**\n";
            desc += "Est. finish:   **" + _clockAt(estSec) + "**";
            break;
        }

        case RunMode::BY_TIMER:
            desc  = "Mode: **Timer** (" + _durStr(motorState.duration_sec) + ")\n";
            desc += "Speed: **" + String(motorState.speed_rpm) + " RPM**  |  Dir: " + dir + "\n";
            desc += "Est. finish: **" + _clockAt(motorState.duration_sec) + "**";
            break;
    }
    _discordPost("▶ Ball Mill Started", desc);
}

inline void discordOnFinish(uint32_t elapsedSec, uint32_t revolutions) {
    String desc;
    switch (motorState.mode) {
        case RunMode::BY_REVOLUTIONS: desc = "Target reached! ✓\n"; break;
        case RunMode::BY_TIMER:       desc = "Timer completed! ✓\n"; break;
        default:                      desc = "Stopped.\n"; break;
    }
    desc += "Duration:      **" + _durStr(elapsedSec)     + "**\n";
    desc += "Revolutions:   **" + String(revolutions)     + "**\n";
    desc += "Finished at:   **" + _clockAt()              + "**";
    _discordPost("✅ Ball Mill Finished", desc, 0x00A040);
}

#else
// ── Stubs (no webhook URL defined) ───────────────────────────────────────────
inline void discordOnBoot(const String&) {}
inline void discordOnStart() {}
inline void discordOnFinish(uint32_t, uint32_t) {}
#endif

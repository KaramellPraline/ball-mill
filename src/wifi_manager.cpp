#include "wifi_manager.h"
#include "credentials.h"
#include <WiFi.h>
#include <Preferences.h>

static Preferences s_prefs;
static String s_ip;
static unsigned long s_lastReconnectMs = 0;
static const unsigned long RECONNECT_INTERVAL_MS = 10000;

static bool tryConnect(const char* ssid, const char* pass) {
    if (!ssid || strlen(ssid) == 0) return false;
    Serial.printf("[WiFi] Connecting to %s …\n", ssid);
    WiFi.begin(ssid, pass);

    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) {
        delay(200);
    }

    if (WiFi.status() == WL_CONNECTED) {
        s_ip = WiFi.localIP().toString();
        Serial.printf("[WiFi] Connected — IP: %s\n", s_ip.c_str());
        return true;
    }
    Serial.println("[WiFi] Connection failed");
    return false;
}

void wifiManager_init() {
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);

    s_prefs.begin("wifi", false);
    String savedSsid = s_prefs.getString("ssid", DEFAULT_WIFI_SSID);
    String savedPass = s_prefs.getString("pass", DEFAULT_WIFI_PASSWORD);

    if (savedSsid.length() > 0) {
        tryConnect(savedSsid.c_str(), savedPass.c_str());
    }
}

bool wifiManager_connect(const char* ssid, const char* password) {
    WiFi.disconnect(true);
    bool ok = tryConnect(ssid, password);
    if (ok) {
        s_prefs.putString("ssid", ssid);
        s_prefs.putString("pass", password);
    }
    return ok;
}

bool wifiManager_isConnected() { return WiFi.status() == WL_CONNECTED; }

String wifiManager_getIp() { return s_ip; }

void wifiManager_loop() {
    if (WiFi.status() == WL_CONNECTED) return;

    unsigned long now = millis();
    if (now - s_lastReconnectMs > RECONNECT_INTERVAL_MS) {
        s_lastReconnectMs = now;
        Serial.println("[WiFi] Disconnected — retrying …");
        WiFi.reconnect();
    }
}

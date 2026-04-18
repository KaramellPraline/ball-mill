#include "wifi_manager.h"
#include "credentials.h"
#include <WiFi.h>
#include <ESPmDNS.h>
#include <WiFiUDP.h>
#include <Preferences.h>

static Preferences  s_prefs;
static String       s_ip;
static WiFiUDP      s_udp;
static bool         s_udpStarted       = false;
static unsigned long s_lastReconnectMs = 0;
static const unsigned long RECONNECT_INTERVAL_MS = 10000;
static const uint16_t      UDP_DISCOVERY_PORT    = 4242;

// Starts mDNS + UDP discovery after a successful WiFi connection.
static void startNetworkServices() {
    s_ip = WiFi.localIP().toString();
    if (MDNS.begin("my-ball-mill")) {
        Serial.println("[WiFi] mDNS: my-ball-mill.local");
    }
    s_udp.begin(UDP_DISCOVERY_PORT);
    s_udpStarted = true;
    Serial.printf("[WiFi] UDP discovery on port %u\n", UDP_DISCOVERY_PORT);
}

static bool tryConnect(const char* ssid, const char* pass) {
    if (!ssid || strlen(ssid) == 0) return false;
    Serial.printf("[WiFi] Connecting to %s …\n", ssid);
    WiFi.begin(ssid, pass);

    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) {
        delay(200);
    }

    if (WiFi.status() == WL_CONNECTED) {
        startNetworkServices();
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
    s_udpStarted = false;
    bool ok = tryConnect(ssid, password);
    if (ok) {
        s_prefs.putString("ssid", ssid);
        s_prefs.putString("pass", password);
    }
    return ok;
}

bool   wifiManager_isConnected() { return WiFi.status() == WL_CONNECTED; }
String wifiManager_getIp()       { return s_ip; }

// Handles reconnect and restarts network services after WiFi recovery.
void wifiManager_loop() {
    if (WiFi.status() == WL_CONNECTED) {
        if (!s_udpStarted) {
            // WiFi.setAutoReconnect() recovered the link — restart services
            startNetworkServices();
            Serial.printf("[WiFi] Reconnected — IP: %s\n", s_ip.c_str());
        }
        return;
    }

    if (s_udpStarted) s_udpStarted = false;

    unsigned long now = millis();
    if (now - s_lastReconnectMs > RECONNECT_INTERVAL_MS) {
        s_lastReconnectMs = now;
        Serial.println("[WiFi] Disconnected — retrying …");
        WiFi.reconnect();
    }
}

// Answers "DISCOVER_ESP" UDP broadcasts with the device IP.
void wifiManager_udpLoop() {
    if (!s_udpStarted) return;
    int pkt = s_udp.parsePacket();
    if (pkt <= 0) return;

    char buf[32] = {};
    int  len = s_udp.read(buf, sizeof(buf) - 1);
    buf[len] = '\0';

    if (strcmp(buf, "DISCOVER_ESP") == 0) {
        s_udp.beginPacket(s_udp.remoteIP(), s_udp.remotePort());
        s_udp.print(s_ip);
        s_udp.endPacket();
        Serial.printf("[UDP] Discovery reply → %s: %s\n",
            s_udp.remoteIP().toString().c_str(), s_ip.c_str());
    }
}

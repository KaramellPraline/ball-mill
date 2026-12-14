#include "mqtt_client.h"
#include "config.h"
#include "settings_manager.h"
#include "state_machine.h"
#include "led_control.h"
#include "telemetry.h"
#include "server.h"
#include <WiFi.h>
#include <PubSubClient.h>

static WiFiClient   s_net;
static PubSubClient s_mqtt(s_net);
static String       s_base, s_clientId, s_willTopic;
static unsigned long s_lastTryMs = 0, s_lastPubMs = 0;
static bool         s_enabled = false;

static String topic(const char* suffix) { return s_base + "/" + suffix; }

static void onMessage(char* t, uint8_t* payload, unsigned int len) {
    String cmd = String(t).substring(s_base.length() + 5);   // after "<base>/cmd/"
    String body; body.reserve(len);
    for (unsigned i = 0; i < len; i++) body += (char)payload[i];
    body.trim();
    Serial.printf("[MQTT] cmd %s = %s\n", cmd.c_str(), body.c_str());

    if      (cmd == "start")  stateMachine_start();
    else if (cmd == "pause")  stateMachine_pause();
    else if (cmd == "stop")   stateMachine_stop();
    else if (cmd == "config") server_parseConfig(body);
    else if (cmd == "rpm")    stateMachine_setRpm(body.toInt());
    else if (cmd == "led") {
        if      (body == "on")   ledControl_setMode(LedMode::WHITE);
        else if (body == "off")  ledControl_setMode(LedMode::OFF);
        else if (body == "auto") ledControl_setMode(LedMode::AUTO);
    }
    else if (cmd == "brightness") ledControl_setBrightness(constrain(body.toInt(), 1, 255));
}

static bool connectNow() {
    String user = settings_manager_getMqttUser();
    String pass = settings_manager_getMqttPass();
    bool ok = user.length()
        ? s_mqtt.connect(s_clientId.c_str(), user.c_str(), pass.c_str(),
                         s_willTopic.c_str(), 1, true, "offline")
        : s_mqtt.connect(s_clientId.c_str(), nullptr, nullptr,
                         s_willTopic.c_str(), 1, true, "offline");
    if (!ok) { Serial.printf("[MQTT] connect failed rc=%d\n", s_mqtt.state()); return false; }
    s_mqtt.publish(s_willTopic.c_str(), "online", true);
    s_mqtt.subscribe(topic("cmd/#").c_str());
    Serial.println("[MQTT] connected");
    return true;
}

void mqttClient_reconfigure() {
    if (s_mqtt.connected()) s_mqtt.disconnect();
    String host = settings_manager_getMqttHost();
    s_base = settings_manager_getMqttBase();
    s_enabled = host.length() > 0;
    s_willTopic = topic("status");
    s_mqtt.setServer(host.c_str(), settings_manager_getMqttPort());
    s_lastTryMs = 0;
}

void mqttClient_init() {
    uint64_t mac = ESP.getEfuseMac();
    s_clientId = "ballmill-" + String((uint32_t)(mac >> 24), HEX);
    s_mqtt.setBufferSize(768);
    s_mqtt.setCallback(onMessage);
    s_mqtt.setSocketTimeout(2);
    mqttClient_reconfigure();
}

bool mqttClient_isConnected() { return s_mqtt.connected(); }

void mqttClient_loop() {
    if (!s_enabled || WiFi.status() != WL_CONNECTED) return;
    unsigned long now = millis();
    if (!s_mqtt.connected()) {
        if (now - s_lastTryMs > 5000 || s_lastTryMs == 0) {
            s_lastTryMs = now ? now : 1;
            connectNow();
        }
        return;
    }
    s_mqtt.loop();
    if (now - s_lastPubMs >= MQTT_TELEMETRY_MS) {
        s_lastPubMs = now;
        s_mqtt.publish(topic("telemetry").c_str(), telemetry_buildJson().c_str());
    }
}

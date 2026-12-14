#include "server.h"
#include "config.h"
#include "motor.h"
#include "state_machine.h"
#include "settings_manager.h"
#include "telemetry.h"
#include "led_control.h"
#include "mqtt_client.h"
#include "webui.h"
#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>

static AsyncWebServer s_server(80);
static AsyncWebSocket s_ws("/ws");

// ── Helpers ───────────────────────────────────────────────────────────────────

static void addCors(AsyncWebServerResponse* res) {
    res->addHeader("Access-Control-Allow-Origin", "*");
}

static void sendOk(AsyncWebServerRequest* req) {
    auto* res = req->beginResponse(200, "application/json", "{\"ok\":true}");
    addCors(res);
    req->send(res);
}

static void sendErr(AsyncWebServerRequest* req, const char* msg) {
    String body = String("{\"error\":\"") + msg + "\"}";
    auto* res = req->beginResponse(400, "application/json", body);
    addCors(res);
    req->send(res);
}

struct BodyCtx {
    String body;
    bool   parsed = false;
    bool   ok     = false;
};

static BodyCtx* getOrCreate(AsyncWebServerRequest* req) {
    if (!req->_tempObject)
        req->_tempObject = new BodyCtx();
    return static_cast<BodyCtx*>(req->_tempObject);
}

static void onBodyChunk(AsyncWebServerRequest* req,
                        uint8_t* data, size_t len,
                        size_t index, size_t total,
                        std::function<bool(const String&)> processor)
{
    BodyCtx* ctx = getOrCreate(req);
    if (index == 0) ctx->body = "";
    ctx->body += String(reinterpret_cast<char*>(data), len);
    if (index + len == total) {
        ctx->ok     = processor(ctx->body);
        ctx->parsed = true;
    }
}

// ── Route handlers ────────────────────────────────────────────────────────────

bool server_parseConfig(const String& body) {
    StaticJsonDocument<256> doc;
    if (deserializeJson(doc, body) != DeserializationError::Ok) return false;

    MillConfig cfg;
    String mode = doc["mode"] | "manual";
    cfg.mode  = (mode == "time")      ? RunMode::TIME      :
                (mode == "rotations") ? RunMode::ROTATIONS : RunMode::MANUAL;
    cfg.value  = doc["value"]    | 0;
    cfg.rpm    = doc["rpm"]      | 60;
    String drum = doc["drum"]    | "A";
    cfg.drum   = drum[0];
    cfg.weight = doc["weight"]   | 0;
    strlcpy(cfg.material, doc["material"] | "", sizeof(cfg.material));
    stateMachine_setConfig(cfg);
    return true;
}

bool server_parseRuntimeUpdate(const String& body) {
    StaticJsonDocument<128> doc;
    if (deserializeJson(doc, body) != DeserializationError::Ok) return false;
    if (doc.containsKey("rpm"))   stateMachine_setRpm(doc["rpm"]);
    if (doc.containsKey("value")) stateMachine_adjustValue(doc["value"]);
    return true;
}

static bool parseSettings(const String& body) {
    StaticJsonDocument<256> doc;
    if (deserializeJson(doc, body) != DeserializationError::Ok) return false;

    int   maxRpm = doc["max_rpm"] | MOTOR_MAX_RPM;
    float kp     = doc["pid_kp"]  | PID_KP;
    float ki     = doc["pid_ki"]  | PID_KI;
    float kd     = doc["pid_kd"]  | PID_KD;

    settings_manager_setMaxRpm(maxRpm);
    settings_manager_setPidKp(kp);
    settings_manager_setPidKi(ki);
    settings_manager_setPidKd(kd);
    motor_setMaxRpm(settings_manager_getMaxRpm());
    return true;
}

// ── WebSocket ─────────────────────────────────────────────────────────────────

static void onWsEvent(AsyncWebSocket*, AsyncWebSocketClient* client,
                      AwsEventType type, void*, uint8_t*, size_t)
{
    if (type == WS_EVT_CONNECT) {
        Serial.printf("[WS] Client #%u connected\n", client->id());
        client->text(telemetry_buildJson());
    } else if (type == WS_EVT_DISCONNECT) {
        Serial.printf("[WS] Client #%u disconnected\n", client->id());
    }
}

// ── Init ──────────────────────────────────────────────────────────────────────

void server_init() {
    s_ws.onEvent(onWsEvent);
    s_server.addHandler(&s_ws);

    s_server.on("/*", HTTP_OPTIONS, [](AsyncWebServerRequest* req) {
        auto* res = req->beginResponse(204);
        addCors(res);
        req->send(res);
    });

    s_server.on("/control/config", HTTP_POST,
        [](AsyncWebServerRequest* req) {
            auto* ctx = static_cast<BodyCtx*>(req->_tempObject);
            if (ctx && ctx->ok) sendOk(req);
            else sendErr(req, "invalid json");
            delete ctx; req->_tempObject = nullptr;
        },
        nullptr,
        [](AsyncWebServerRequest* req, uint8_t* data, size_t len, size_t index, size_t total) {
            onBodyChunk(req, data, len, index, total, server_parseConfig);
        }
    );

    s_server.on("/control/start", HTTP_POST, [](AsyncWebServerRequest* req) {
        stateMachine_start();
        sendOk(req);
    });

    s_server.on("/control/pause", HTTP_POST, [](AsyncWebServerRequest* req) {
        stateMachine_pause();
        sendOk(req);
    });

    s_server.on("/control/stop", HTTP_POST, [](AsyncWebServerRequest* req) {
        stateMachine_stop();
        sendOk(req);
    });

    s_server.on("/control/runtime_update", HTTP_POST,
        [](AsyncWebServerRequest* req) {
            auto* ctx = static_cast<BodyCtx*>(req->_tempObject);
            if (ctx && ctx->ok) sendOk(req);
            else sendErr(req, "invalid json");
            delete ctx; req->_tempObject = nullptr;
        },
        nullptr,
        [](AsyncWebServerRequest* req, uint8_t* data, size_t len, size_t index, size_t total) {
            onBodyChunk(req, data, len, index, total, server_parseRuntimeUpdate);
        }
    );

    s_server.on("/control/settings", HTTP_POST,
        [](AsyncWebServerRequest* req) {
            auto* ctx = static_cast<BodyCtx*>(req->_tempObject);
            if (ctx && ctx->ok) sendOk(req);
            else sendErr(req, "invalid json");
            delete ctx; req->_tempObject = nullptr;
        },
        nullptr,
        [](AsyncWebServerRequest* req, uint8_t* data, size_t len, size_t index, size_t total) {
            onBodyChunk(req, data, len, index, total, parseSettings);
        }
    );

    s_server.on("/control/led", HTTP_POST,
        [](AsyncWebServerRequest* req) {
            auto* ctx = static_cast<BodyCtx*>(req->_tempObject);
            if (ctx && ctx->ok) sendOk(req);
            else sendErr(req, "invalid json");
            delete ctx; req->_tempObject = nullptr;
        },
        nullptr,
        [](AsyncWebServerRequest* req, uint8_t* data, size_t len, size_t index, size_t total) {
            onBodyChunk(req, data, len, index, total, [](const String& body) {
                StaticJsonDocument<64> doc;
                if (deserializeJson(doc, body) != DeserializationError::Ok) return false;
                String state = doc["state"] | "auto";
                if (doc.containsKey("brightness")) ledControl_setBrightness(constrain((int)doc["brightness"], 1, 255));
                if      (state == "on")   ledControl_setMode(LedMode::WHITE);
                else if (state == "off")  ledControl_setMode(LedMode::OFF);
                else                      ledControl_setMode(LedMode::AUTO);
                return true;
            });
        }
    );

    // GET /identify — fingerprint for auto-discovery
    s_server.on("/", HTTP_GET, [](AsyncWebServerRequest* req) {
        req->send_P(200, "text/html; charset=utf-8", WEBUI_HTML);
    });

    s_server.on("/control/settings", HTTP_GET, [](AsyncWebServerRequest* req) {
        StaticJsonDocument<384> doc;
        doc["max_rpm"] = settings_manager_getMaxRpm();
        doc["pid_kp"]  = settings_manager_getPidKp();
        doc["pid_ki"]  = settings_manager_getPidKi();
        doc["pid_kd"]  = settings_manager_getPidKd();
        doc["pulses_per_rev"] = HALL_PULSES_PER_REV;
        doc["mqtt_host"] = settings_manager_getMqttHost();
        doc["mqtt_port"] = settings_manager_getMqttPort();
        doc["mqtt_user"] = settings_manager_getMqttUser();
        doc["mqtt_base"] = settings_manager_getMqttBase();
        String out; serializeJson(doc, out);
        auto* res = req->beginResponse(200, "application/json", out);
        addCors(res); req->send(res);
    });

    s_server.on("/control/mqtt", HTTP_POST,
        [](AsyncWebServerRequest* req) {
            auto* ctx = static_cast<BodyCtx*>(req->_tempObject);
            if (ctx && ctx->ok) sendOk(req);
            else sendErr(req, "invalid json");
            delete ctx; req->_tempObject = nullptr;
        },
        nullptr,
        [](AsyncWebServerRequest* req, uint8_t* data, size_t len, size_t index, size_t total) {
            onBodyChunk(req, data, len, index, total, [](const String& body) {
                StaticJsonDocument<256> doc;
                if (deserializeJson(doc, body) != DeserializationError::Ok) return false;
                settings_manager_setMqtt(doc["host"] | "", doc["port"] | MQTT_DEFAULT_PORT,
                                         doc["user"] | "", doc["pass"] | "",
                                         doc["base"] | MQTT_DEFAULT_BASE);
                mqttClient_reconfigure();
                return true;
            });
        }
    );

    s_server.on("/identify", HTTP_GET, [](AsyncWebServerRequest* req) {
        auto* res = req->beginResponse(200, "text/plain", "ESP_KUGELMUEHLE_V1");
        addCors(res);
        req->send(res);
    });

    s_server.on("/status", HTTP_GET, [](AsyncWebServerRequest* req) {
        auto* res = req->beginResponse(200, "application/json", telemetry_buildJson());
        addCors(res);
        req->send(res);
    });

    s_server.onNotFound([](AsyncWebServerRequest* req) { req->send(404); });
}

void server_begin() {
    s_server.begin();
    Serial.println("[HTTP] Server started on port 80");
}

void server_broadcastTelemetry(const String& json) {
    s_ws.textAll(json);
}

void server_loop() {
    s_ws.cleanupClients();
}

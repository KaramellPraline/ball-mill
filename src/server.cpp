#include "server.h"
#include "state_machine.h"
#include "settings_manager.h"
#include "telemetry.h"
#include "led_control.h"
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

// Per-request body accumulation using _tempObject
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

static bool parseConfig(const String& body) {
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

static bool parseRuntimeUpdate(const String& body) {
    StaticJsonDocument<128> doc;
    if (deserializeJson(doc, body) != DeserializationError::Ok) return false;
    if (doc.containsKey("rpm"))   stateMachine_setRpm(doc["rpm"]);
    if (doc.containsKey("value")) stateMachine_adjustValue(doc["value"]);
    return true;
}
static bool parseSettings(const String& body) {
    StaticJsonDocument<256> doc;
    if (deserializeJson(doc, body) != DeserializationError::Ok) return false;
    if (!doc.containsKey("max_rpm") || !doc.containsKey("pid_kp") ||
        !doc.containsKey("pid_ki")  || !doc.containsKey("pid_kd")) {
        return false;
    }

    int maxRpm   = doc["max_rpm"] | MOTOR_MAX_RPM;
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


static bool parseSettings(const String& body) {
    StaticJsonDocument<256> doc;
    if (deserializeJson(doc, body) != DeserializationError::Ok) return false;
    if (!doc.containsKey("max_rpm") || !doc.containsKey("pid_kp") ||
        !doc.containsKey("pid_ki")  || !doc.containsKey("pid_kd")) {
        return false;
    }

    int maxRpm   = doc["max_rpm"] | MOTOR_MAX_RPM;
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

    // OPTIONS preflight
    s_server.on("/*", HTTP_OPTIONS, [](AsyncWebServerRequest* req) {
        auto* res = req->beginResponse(204);
        addCors(res);
        req->send(res);
    });

    // POST /control/config
    s_server.on("/control/config", HTTP_POST,
        [](AsyncWebServerRequest* req) {
            auto* ctx = static_cast<BodyCtx*>(req->_tempObject);
            if (ctx && ctx->ok) sendOk(req);
            else sendErr(req, "invalid json");
            delete ctx; req->_tempObject = nullptr;
        },
        nullptr,
        [](AsyncWebServerRequest* req, uint8_t* data, size_t len, size_t index, size_t total) {
            onBodyChunk(req, data, len, index, total, parseConfig);
        }
    );

    // POST /control/start
    s_server.on("/control/start", HTTP_POST, [](AsyncWebServerRequest* req) {
        stateMachine_start();
        sendOk(req);
    });

    // POST /control/pause
    s_server.on("/control/pause", HTTP_POST, [](AsyncWebServerRequest* req) {
        stateMachine_pause();
        sendOk(req);settings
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

    // POST /control/
    });

    // POST /control/stop
    s_server.on("/control/stop", HTTP_POST, [](AsyncWebServerRequest* req) {
        stateMachine_stop();
        sendOk(req);
    });

    // POST /control/runtime_update
    s_server.on("/control/runtime_update", HTTP_POST,
        [](AsyncWebServerRequest* req) {
            auto* ctx = static_cast<BodyCtx*>(req->_tempObject);
            if (ctx && ctx->ok) sendOk(req);
            else sendErr(req, "invalid json");
            delete ctx; req->_tempObject = nullptr;
        },
        nullptr,
        [](AsyncWebServerRequest* req, uint8_t* data, size_t len, size_t index, size_t total) {
            onBodyChunk(req, data, len, index, total, parseRuntimeUpdate);
        }
    );

    // POST /control/settings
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

    // POST /control/led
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
                String state = doc["state"] | "off";
                uint8_t brightness = doc["brightness"] | 255;
                ledControl_set(state == "on", brightness);
                return true;
            });
        }
    );

    // GET /status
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

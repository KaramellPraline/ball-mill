#include "telemetry.h"
#include "config.h"
#include "state_machine.h"
#include "hall_sensor.h"
#include "server.h"
#include "ble_service.h"
#include <ArduinoJson.h>

static unsigned long s_lastPushMs = 0;

String telemetry_buildJson() {
    StaticJsonDocument<256> doc;
    doc["time"]        = stateMachine_getElapsed();
    doc["revolutions"] = hallSensor_getCount();
    doc["rpm"]         = stateMachine_getTargetRpm();
    doc["status"]      = stateMachine_getStatusString();
    doc["hall_rpm"]    = hallSensor_getRpm();
    doc["hall_count"]  = hallSensor_getCount();
    doc["position"]    = stateMachine_isAligned() ? "aligned" : "unknown";

    String out;
    serializeJson(doc, out);
    return out;
}

void telemetry_push() {
    unsigned long now = millis();
    if (now - s_lastPushMs < TELEMETRY_INTERVAL_MS) return;
    s_lastPushMs = now;

    String json = telemetry_buildJson();
    server_broadcastTelemetry(json);
    bleService_sendTelemetry(json);
}

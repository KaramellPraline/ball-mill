#include "telemetry.h"
#include "config.h"
#include "state_machine.h"
#include "hall_sensor.h"
#include "power_monitor.h"
#include "motor.h"
#include "server.h"
#include "ble_service.h"
#include "led_control.h"
#include "mqtt_client.h"
#include <WiFi.h>
#include <ArduinoJson.h>

static unsigned long s_lastPushMs = 0;

String telemetry_buildJson() {
    StaticJsonDocument<768> doc;
    doc["time"]        = stateMachine_getElapsed();
    doc["revolutions"] = hallSensor_getRevolutions();
    doc["rpm"]         = stateMachine_getTargetRpm();
    doc["status"]      = stateMachine_getStatusString();
    doc["hall_rpm"]    = hallSensor_getRpm();
    doc["hall_count"]  = hallSensor_getCount();
    const RunMode m = stateMachine_getMode();
    doc["mode"]        = (m == RunMode::TIME) ? "time" : (m == RunMode::ROTATIONS) ? "rotations" : "manual";
    doc["target"]      = stateMachine_getValue();
    doc["eta_s"]       = stateMachine_getEtaSeconds();
    doc["progress"]    = stateMachine_getProgress();
    doc["fault"]       = stateMachine_getFault();
    doc["pid_active"]  = stateMachine_isPidActive();
    doc["duty"]        = motor_getCurrentDuty();
    doc["led_mode"]    = (ledControl_getMode() == LedMode::AUTO) ? "auto" : (ledControl_getMode() == LedMode::WHITE) ? "on" : "off";
    doc["led_bright"]  = ledControl_getBrightness();
    doc["mqtt"]        = mqttClient_isConnected();
    doc["rssi"]        = WiFi.RSSI();
    doc["position"]    = stateMachine_isAligned() ? "aligned" : "unknown";
    doc["power_w"]     = powerMonitor_getPower();
    doc["voltage"]     = powerMonitor_getVoltage();
    doc["current"]     = powerMonitor_getCurrent();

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

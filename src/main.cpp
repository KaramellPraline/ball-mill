#include <Arduino.h>
#include "config.h"
#include "state_machine.h"
#include "motor.h"
#include "hall_sensor.h"
#include "settings_manager.h"
#include "wifi_manager.h"
#include "server.h"
#include "ble_service.h"
#include "telemetry.h"
#include "power_monitor.h"
#include "led_control.h"
#include "mqtt_client.h"

void setup() {
    Serial.begin(115200);
    Serial.println("\n[Boot] Ball Mill Controller starting…");
    settings_manager_init();    motor_init();
    Serial.println("[Boot] Motor OK");

    hallSensor_init();
    Serial.println("[Boot] Hall sensor OK");

    stateMachine_init();
    Serial.println("[Boot] State machine OK");

    ledControl_init();
    Serial.println("[Boot] LED OK");

    powerMonitor_init();
    Serial.println("[Boot] Power monitor OK");

    bleService_init();
    Serial.println("[Boot] BLE OK");

    wifiManager_init();
    if (wifiManager_isConnected()) {
        server_init();
        server_begin();
    } else {
        Serial.println("[Boot] No WiFi — waiting for BLE provisioning");
    }

    mqttClient_init();
    Serial.println("[Boot] Ready");
}

void loop() {
    motor_update();
    hallSensor_update();
    stateMachine_tick();
    powerMonitor_update();

    wifiManager_loop();
    wifiManager_udpLoop();

    static bool serverStarted = false;
    if (!serverStarted && wifiManager_isConnected()) {
        server_init();
        server_begin();
        serverStarted = true;
        bleService_sendWifiStatus(true, wifiManager_getIp());
    }

    ledControl_update();
    mqttClient_loop();
    telemetry_push();
    server_loop();
}

#include <Arduino.h>
#include "config.h"
#include "state_machine.h"
#include "motor.h"
#include "hall_sensor.h"
#include "wifi_manager.h"
#include "server.h"
#include "ble_service.h"
#include "telemetry.h"

void setup() {
    Serial.begin(115200);
    Serial.println("\n[Boot] Ball Mill Controller starting…");

    motor_init();
    Serial.println("[Boot] Motor OK");

    hallSensor_init();
    Serial.println("[Boot] Hall sensor OK");

    stateMachine_init();
    Serial.println("[Boot] State machine OK");

    // BLE starts first — allows WiFi provisioning via app even before WiFi is set up
    bleService_init();
    Serial.println("[Boot] BLE OK");

    // Try to connect to saved WiFi; if successful, start HTTP+WS server
    wifiManager_init();
    if (wifiManager_isConnected()) {
        server_init();
        server_begin();
    } else {
        Serial.println("[Boot] No WiFi — waiting for BLE provisioning");
    }

    Serial.println("[Boot] Ready");
}

void loop() {
    // Core logic
    motor_update();
    hallSensor_update();
    stateMachine_tick();

    // Network
    wifiManager_loop();

    // Start server as soon as WiFi connects (first time)
    static bool serverStarted = false;
    if (!serverStarted && wifiManager_isConnected()) {
        server_init();
        server_begin();
        serverStarted = true;
        // Notify connected BLE clients of the assigned IP
        bleService_sendWifiStatus(true, wifiManager_getIp());
    }

    // Telemetry (rate-limited inside)
    telemetry_push();

    // WebSocket cleanup
    server_loop();
}

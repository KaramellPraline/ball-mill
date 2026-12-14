#pragma once
#include <Arduino.h>

void mqttClient_init();            // after WiFi is up
void mqttClient_loop();            // non-blocking, call every loop
bool mqttClient_isConnected();
void mqttClient_reconfigure();     // re-read settings, reconnect

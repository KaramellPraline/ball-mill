#pragma once
#include <Arduino.h>

void        wifiManager_init();
bool        wifiManager_connect(const char* ssid, const char* password);
bool        wifiManager_isConnected();
String      wifiManager_getIp();
void        wifiManager_loop();    // call in loop() for reconnect logic

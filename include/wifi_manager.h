#pragma once
#include <Arduino.h>

void        wifiManager_init();
bool        wifiManager_connect(const char* ssid, const char* password);
bool        wifiManager_isConnected();
String      wifiManager_getIp();
void        wifiManager_loop();     // reconnect logic
void        wifiManager_udpLoop();  // UDP discovery responder — call every loop()

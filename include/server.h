#pragma once
#include <Arduino.h>

void server_init();
void server_begin();
void server_broadcastTelemetry(const String& json);
void server_loop();   // call in loop() for WS cleanup
bool server_parseConfig(const String& body);         // shared by REST + MQTT
bool server_parseRuntimeUpdate(const String& body);

#pragma once
#include <Arduino.h>

void server_init();
void server_begin();
void server_broadcastTelemetry(const String& json);
void server_loop();   // call in loop() for WS cleanup

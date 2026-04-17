#pragma once
#include <Arduino.h>

void bleService_init();
void bleService_sendTelemetry(const String& json);
void bleService_sendWifiStatus(bool ok, const String& ip);
bool bleService_isClientConnected();

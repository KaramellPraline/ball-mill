#pragma once
#include <Arduino.h>

String telemetry_buildJson();
void   telemetry_push();   // broadcast over WS + BLE (rate-limited internally)

#pragma once
#include <Arduino.h>

void  powerMonitor_init();
void  powerMonitor_update();   // call every loop; internally rate-limited
float powerMonitor_getVoltage();
float powerMonitor_getCurrent();
float powerMonitor_getPower();
bool  powerMonitor_isAvailable();

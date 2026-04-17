#pragma once
#include <Arduino.h>

void     hallSensor_init();
void     hallSensor_update();               // call every loop; updates EMA RPM
void     hallSensor_resetCount();
uint32_t hallSensor_getCount();
float    hallSensor_getRpm();
bool     hallSensor_checkAndClearAlignFlag(); // returns true once per pulse
bool     hallSensor_isError();              // true if no pulse > HALL_TIMEOUT_MS while running

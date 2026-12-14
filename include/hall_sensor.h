#pragma once
#include <Arduino.h>

void     hallSensor_init();
void     hallSensor_update();               // call every loop; updates EMA RPM
void     hallSensor_resetCount();
uint32_t hallSensor_getCount();             // raw pulses
uint32_t hallSensor_getRevolutions();       // pulses / HALL_PULSES_PER_REV
float    hallSensor_getRpm();               // smoothed (display)
float    hallSensor_getInstantRpm();        // from the last pulse interval (control)
uint32_t hallSensor_getPulseSeq();          // increments with every valid pulse
uint32_t hallSensor_getIntervalUs();        // last pulse interval
uint32_t hallSensor_msSinceLastPulse();     // UINT32_MAX if no pulse since reset
bool     hallSensor_checkAndClearAlignFlag(); // returns true once per pulse
bool     hallSensor_isError();              // true if no pulse > HALL_TIMEOUT_MS while running

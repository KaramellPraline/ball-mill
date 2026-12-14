#pragma once
#include <Arduino.h>

enum class LedMode { AUTO, WHITE, OFF };   // AUTO = status display

void    ledControl_init();
void    ledControl_update();                       // call every loop (animations)
void    ledControl_set(bool on, uint8_t brightness); // manual lamp: on = WHITE, off = OFF
void    ledControl_setMode(LedMode m);
void    ledControl_setBrightness(uint8_t b);
bool    ledControl_getState();                     // true unless OFF
LedMode ledControl_getMode();
uint8_t ledControl_getBrightness();

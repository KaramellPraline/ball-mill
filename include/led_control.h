#pragma once
#include <Arduino.h>

void ledControl_init();
void ledControl_set(bool on, uint8_t brightness = 255);
bool ledControl_getState();

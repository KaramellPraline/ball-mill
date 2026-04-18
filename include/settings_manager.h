#pragma once
#include <Arduino.h>

void settings_manager_init();
int  settings_manager_getMaxRpm();
float settings_manager_getPidKp();
float settings_manager_getPidKi();
float settings_manager_getPidKd();

void settings_manager_setMaxRpm(int rpm);
void settings_manager_setPidKp(float kp);
void settings_manager_setPidKi(float ki);
void settings_manager_setPidKd(float kd);

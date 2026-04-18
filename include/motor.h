#pragma once
#include <Arduino.h>

void motor_init();
void motor_update();               // call every loop iteration (handles ramp)
void motor_setRpm(int rpm);        // open-loop: converts RPM → duty
void motor_setMaxRpm(int rpm);     // runtime maximum RPM limit
void motor_setTargetDuty(int duty);// PID: set duty directly (clamped)
void motor_stop();                 // immediate duty=0
void motor_setDirection(bool forward);
int  motor_getCurrentDuty();
int  motor_getTargetDuty();
int  motor_getMaxRpm();

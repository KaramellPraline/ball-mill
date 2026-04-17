#pragma once
#include <Arduino.h>

void motor_init();
void motor_update();           // call every loop iteration (handles ramp)
void motor_setRpm(int rpm);    // sets target; ramp applied in motor_update()
void motor_stop();             // immediate duty=0
void motor_setDirection(bool forward);
int  motor_getCurrentDuty();

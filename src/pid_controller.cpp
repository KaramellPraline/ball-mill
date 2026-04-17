#include "pid_controller.h"
#include <Arduino.h>

void pid_init(PidController& pid, float kp, float ki, float kd, float outMin, float outMax) {
    pid.kp       = kp;
    pid.ki       = ki;
    pid.kd       = kd;
    pid.outMin   = outMin;
    pid.outMax   = outMax;
    pid_reset(pid);
}

void pid_reset(PidController& pid) {
    pid.integral  = 0.0f;
    pid.prevError = 0.0f;
}

void pid_seedIntegral(PidController& pid, float value) {
    pid.integral = constrain(value, pid.outMin, pid.outMax);
}

float pid_compute(PidController& pid, float setpoint, float feedback, float dt) {
    if (dt <= 0.0f) dt = 0.001f;

    float error = setpoint - feedback;

    // Proportional
    float p = pid.kp * error;

    // Integral with anti-windup clamp
    pid.integral += pid.ki * error * dt;
    pid.integral   = constrain(pid.integral, pid.outMin, pid.outMax);

    // Derivative on error
    float d = pid.kd * (error - pid.prevError) / dt;
    pid.prevError = error;

    return constrain(p + pid.integral + d, pid.outMin, pid.outMax);
}

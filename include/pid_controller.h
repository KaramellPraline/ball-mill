#pragma once

struct PidController {
    float kp, ki, kd;
    float integral;
    float prevError;
    float outMin, outMax;
};

void  pid_init(PidController& pid, float kp, float ki, float kd, float outMin, float outMax);
float pid_compute(PidController& pid, float setpoint, float feedback, float dt);
void  pid_reset(PidController& pid);
void  pid_seedIntegral(PidController& pid, float value);

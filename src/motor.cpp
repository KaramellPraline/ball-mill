#include "motor.h"
#include "config.h"
#include "settings_manager.h"

static int  s_currentDuty  = 0;
static int  s_targetDuty   = 0;
static int  s_maxRpm       = MOTOR_MAX_RPM;
static bool s_forward       = true;
static unsigned long s_lastRampMs = 0;

static int rpmToDuty(int rpm) {
    int maxRpm = max(s_maxRpm, MOTOR_MIN_RPM + 1);
    rpm = constrain(rpm, MOTOR_MIN_RPM, maxRpm);
    return map(rpm, MOTOR_MIN_RPM, maxRpm, MOTOR_MIN_DUTY, MOTOR_MAX_DUTY);
}

void motor_init() {
    pinMode(MOTOR_DIR_PIN, OUTPUT);
    digitalWrite(MOTOR_DIR_PIN, HIGH);

    ledcSetup(0, PWM_FREQ_HZ, PWM_RESOLUTION);
    ledcAttachPin(MOTOR_PWM_PIN, 0);
    ledcWrite(0, 0);
}

void motor_update() {
    if (s_currentDuty == s_targetDuty) return;
    unsigned long now = millis();
    if (now - s_lastRampMs < RAMP_STEP_MS) return;
    s_lastRampMs = now;

    if (s_currentDuty < s_targetDuty)
        s_currentDuty = min(s_currentDuty + RAMP_STEP_SIZE, s_targetDuty);
    else
        s_currentDuty = max(s_currentDuty - RAMP_STEP_SIZE, s_targetDuty);

    ledcWrite(0, s_currentDuty);
}

void motor_setRpm(int rpm) {
    s_targetDuty = (rpm <= 0) ? 0 : rpmToDuty(rpm);
}

void motor_setMaxRpm(int rpm) {
    if (rpm > MOTOR_MIN_RPM) {
        s_maxRpm = rpm;
    }
}

int motor_getMaxRpm() {
    return max(s_maxRpm, MOTOR_MIN_RPM + 1);
}

void motor_stop() {
    s_targetDuty  = 0;
    s_currentDuty = 0;
    ledcWrite(0, 0);
}

void motor_setDirection(bool forward) {
    s_forward = forward;
    digitalWrite(MOTOR_DIR_PIN, forward ? HIGH : LOW);
}

void motor_setTargetDuty(int duty) {
    s_targetDuty = constrain(duty, 0, MOTOR_MAX_DUTY);
}

int motor_getCurrentDuty() { return s_currentDuty; }
int motor_getTargetDuty()  { return s_targetDuty;  }

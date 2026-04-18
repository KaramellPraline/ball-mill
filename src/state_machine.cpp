#include "state_machine.h"
#include "config.h"
#include "motor.h"
#include "hall_sensor.h"
#include "pid_controller.h"
#include "settings_manager.h"

static MillState  s_state            = MillState::IDLE;
static MillConfig s_config;
static bool       s_aligned          = false;
static unsigned long s_elapsedAtPause = 0;
static unsigned long s_runStart      = 0;
static unsigned long s_alignStart    = 0;

static PidController s_pid;
static unsigned long s_lastPidMs = 0;
static bool          s_pidActive = false;

// ── Internal helpers ──────────────────────────────────────────────────────────

static unsigned long elapsedMs() {
    if (s_state == MillState::RUNNING) {
        return s_elapsedAtPause + (millis() - s_runStart);
    }
    return s_elapsedAtPause;
}

static int elapsed() {
    return (int)(elapsedMs() / 1000);
}

static bool targetReached() {
    switch (s_config.mode) {
        case RunMode::TIME:
            return elapsed() >= s_config.value;
        case RunMode::ROTATIONS:
            return (int)hallSensor_getCount() >= s_config.value;
        default:
            return false;
    }
}

static void enterAligning() {
    s_state       = MillState::ALIGNING;
    s_aligned     = false;
    s_alignStart  = millis();
    hallSensor_checkAndClearAlignFlag(); // clear any stale flag
    motor_setRpm(ALIGN_RPM);
    Serial.println("[SM] → ALIGNING");
}

// ── Public API ────────────────────────────────────────────────────────────────

void stateMachine_init() {
    s_state = MillState::IDLE;
    motor_stop();
}

void stateMachine_tick() {
    switch (s_state) {

        case MillState::IDLE:
            break;

        case MillState::RUNNING: {
            if (targetReached()) {
                Serial.println("[SM] Target reached");
                enterAligning();
                break;
            }
            // PID speed control — engage once hall sensor has feedback
            unsigned long now = millis();
            if (now - s_lastPidMs >= (unsigned long)PID_SAMPLE_MS) {
                float hallRpm = hallSensor_getRpm();
                float dt = (now - s_lastPidMs) / 1000.0f;
                s_lastPidMs = now;

                if (!s_pidActive && hallRpm >= PID_ACTIVATE_RPM) {
                    pid_seedIntegral(s_pid, motor_getTargetDuty());
                    s_pidActive = true;
                }
                if (s_pidActive && hallRpm > 0.0f) {
                    float out = pid_compute(s_pid, (float)s_config.rpm, hallRpm, dt);
                    motor_setTargetDuty((int)out);
                }
            }
            break;
        }

        case MillState::PAUSED:
            break;

        case MillState::ALIGNING:
            if (hallSensor_checkAndClearAlignFlag()) {
                motor_stop();
                s_aligned = true;
                s_state   = MillState::IDLE;
                s_elapsedAtPause = 0;
                Serial.println("[SM] → IDLE (aligned)");
            } else if (millis() - s_alignStart > ALIGN_TIMEOUT_MS) {
                motor_stop();
                s_aligned = false;
                s_state   = MillState::IDLE;
                s_elapsedAtPause = 0;
                Serial.println("[SM] → IDLE (align timeout)");
            }
            break;
    }
}

void stateMachine_setConfig(const MillConfig& cfg) {
    s_config = cfg;
    Serial.printf("[SM] Config: mode=%d value=%d rpm=%d drum=%c\n",
        (int)cfg.mode, cfg.value, cfg.rpm, cfg.drum);
}

void stateMachine_start() {
    if (s_state == MillState::IDLE || s_state == MillState::PAUSED) {
        if (s_state == MillState::IDLE) {
            hallSensor_resetCount();
            s_elapsedAtPause = 0;
        }
        s_runStart  = millis();
        s_aligned   = false;
        s_state     = MillState::RUNNING;
        s_pidActive = false;
        s_lastPidMs = millis();
        pid_init(s_pid,
            settings_manager_getPidKp(),
            settings_manager_getPidKi(),
            settings_manager_getPidKd(),
            MOTOR_MIN_DUTY,
            MOTOR_MAX_DUTY
        );
        motor_setRpm(s_config.rpm);   // open-loop start; PID takes over once running
        Serial.println("[SM] → RUNNING");
    }
}

void stateMachine_pause() {
    if (s_state == MillState::RUNNING) {
        s_elapsedAtPause = elapsedMs();
        s_state = MillState::PAUSED;
        motor_setRpm(0);
        Serial.println("[SM] → PAUSED");
    }
}

void stateMachine_stop() {
    if (s_state == MillState::RUNNING || s_state == MillState::PAUSED) {
        s_elapsedAtPause = elapsedMs();
        enterAligning();
    }
}

void stateMachine_setRpm(int rpm) {
    s_config.rpm = constrain(rpm, MOTOR_MIN_RPM, settings_manager_getMaxRpm());
    if (s_state == MillState::RUNNING) {
        pid_reset(s_pid);
        s_pidActive = false;
        motor_setRpm(s_config.rpm);
    }
}

void stateMachine_adjustValue(int newValue) {
    s_config.value = newValue;
}

MillState   stateMachine_getState()      { return s_state; }
int         stateMachine_getElapsed()    { return elapsed(); }
int         stateMachine_getTargetRpm()  { return s_config.rpm; }
bool        stateMachine_isAligned()     { return s_aligned; }

const char* stateMachine_getStatusString() {
    switch (s_state) {
        case MillState::RUNNING:  return "running";
        case MillState::PAUSED:   return "paused";
        case MillState::ALIGNING: return "aligning";
        default:                  return "stopped";
    }
}

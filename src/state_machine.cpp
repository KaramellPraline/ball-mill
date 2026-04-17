#include "state_machine.h"
#include "config.h"
#include "motor.h"
#include "hall_sensor.h"

static MillState s_state       = MillState::IDLE;
static MillConfig s_config;
static bool  s_aligned          = false;
static int   s_elapsedAtPause   = 0;
static unsigned long s_runStart = 0;
static unsigned long s_alignStart = 0;

// ── Internal helpers ──────────────────────────────────────────────────────────

static int elapsed() {
    if (s_state == MillState::RUNNING)
        return s_elapsedAtPause + (int)((millis() - s_runStart) / 1000);
    return s_elapsedAtPause;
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

        case MillState::RUNNING:
            if (targetReached()) {
                Serial.println("[SM] Target reached");
                enterAligning();
            }
            break;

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
        s_runStart = millis();
        s_aligned  = false;
        s_state    = MillState::RUNNING;
        motor_setRpm(s_config.rpm);
        Serial.println("[SM] → RUNNING");
    }
}

void stateMachine_pause() {
    if (s_state == MillState::RUNNING) {
        s_elapsedAtPause = elapsed();
        s_state = MillState::PAUSED;
        motor_setRpm(0);
        Serial.println("[SM] → PAUSED");
    }
}

void stateMachine_stop() {
    if (s_state == MillState::RUNNING || s_state == MillState::PAUSED) {
        s_elapsedAtPause = elapsed();
        enterAligning();
    }
}

void stateMachine_setRpm(int rpm) {
    s_config.rpm = constrain(rpm, MOTOR_MIN_RPM, MOTOR_MAX_RPM);
    if (s_state == MillState::RUNNING)
        motor_setRpm(s_config.rpm);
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

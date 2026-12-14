#pragma once
#include <Arduino.h>

enum class MillState { IDLE, RUNNING, PAUSED, ALIGNING };
enum class RunMode  { TIME, ROTATIONS, MANUAL };

struct MillConfig {
    RunMode mode     = RunMode::MANUAL;
    int     value    = 0;        // seconds (TIME) or count (ROTATIONS)
    int     rpm      = 60;
    char    drum     = 'A';
    int     weight   = 0;
    char    material[32] = {};
};

void       stateMachine_init();
void       stateMachine_tick();

void       stateMachine_setConfig(const MillConfig& cfg);
void       stateMachine_start();
void       stateMachine_pause();
void       stateMachine_stop();
void       stateMachine_setRpm(int rpm);
void       stateMachine_adjustValue(int newValue);

MillState  stateMachine_getState();
int        stateMachine_getElapsed();
int        stateMachine_getTargetRpm();
bool       stateMachine_isAligned();
const char* stateMachine_getStatusString();
const char* stateMachine_getFault();       // "" or e.g. "hall_timeout"
RunMode     stateMachine_getMode();
int         stateMachine_getValue();
float       stateMachine_getProgress();    // 0..1, -1 = manual
int         stateMachine_getEtaSeconds();  // remaining (running) / planned (idle), -1 = manual
bool        stateMachine_isPidActive();

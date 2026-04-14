#pragma once
#include <Arduino.h>

// ── Pin assignments ───────────────────────────────────────────────────────────
//   ESP32 GPIO → A4988 / DRV8825
//   PIN_STEP  → STEP
//   PIN_DIR   → DIR
//   PIN_EN    → EN   (active LOW)
//   PIN_LICHT → Lichtschranke signal (FALLING edge = one full revolution)
//
constexpr uint8_t PIN_STEP  = 18;
constexpr uint8_t PIN_DIR   = 19;
constexpr uint8_t PIN_EN    = 21;   // active LOW
constexpr uint8_t PIN_LICHT = 22;   // photointerrupter

// ── Stepper config ────────────────────────────────────────────────────────────
constexpr uint16_t STEPS_PER_REV  = 200;   // 1.8° motor full steps
constexpr uint8_t  MICROSTEP_DIV  = 8;     // 1/8 microstepping (MS1=H, MS2=L, MS3=L on A4988)
constexpr uint32_t USTEPS_PER_REV = (uint32_t)STEPS_PER_REV * MICROSTEP_DIV;  // 1600

constexpr uint32_t RPM_MIN = 5;
constexpr uint32_t RPM_MAX = 300;

// ── Enumerations ──────────────────────────────────────────────────────────────
enum class Direction : uint8_t { CW = 0, CCW = 1 };
enum class RunMode   : uint8_t {
    CONTINUOUS     = 0,  // run until manually stopped
    BY_REVOLUTIONS = 1,  // stop after N detected revolutions (Lichtschranke)
    BY_TIMER       = 2   // stop after N seconds
};

// ── Motor state (accessed from web handler + main loop) ───────────────────────
struct MotorState {
    bool      running      = false;
    uint32_t  speed_rpm    = 60;
    Direction direction    = Direction::CW;
    RunMode   mode         = RunMode::CONTINUOUS;
    uint32_t  target_revs  = 10;    // used by BY_REVOLUTIONS
    uint32_t  duration_sec = 60;    // used by BY_TIMER
    uint32_t  start_ms     = 0;     // millis() at last motorStart()
};

// Defined in main.cpp
extern MotorState motorState;

// ── ISR-shared variables (DRAM, volatile) ────────────────────────────────────
extern volatile uint32_t g_revCount;    // revolutions since last start
extern volatile float    g_measuredRpm; // instantaneous RPM from Lichtschranke
extern volatile uint32_t g_lastRevUs;   // micros() of last pulse (for RPM calc)

// ── Hardware step timer ───────────────────────────────────────────────────────
extern hw_timer_t *g_stepTimer;

// ── API ───────────────────────────────────────────────────────────────────────
void motorSetup();
void motorStart();
void motorStop();
void motorSetSpeed(uint32_t rpm);   // change speed while running
bool motorCheckDone();              // returns true when run-mode target is met
uint32_t motorElapsedSec();

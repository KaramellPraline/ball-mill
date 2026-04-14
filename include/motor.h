#pragma once
#include <Arduino.h>

// ── Pin assignment (change to match your wiring) ─────────────────────────────
// Assumes an L298N (or compatible H-bridge) with separate PWM + direction pins.
//
//   ESP32 GPIO → L298N
//   MOTOR_PWM  → ENA   (PWM speed control)
//   MOTOR_IN1  → IN1   |  direction
//   MOTOR_IN2  → IN2   |
//
constexpr uint8_t MOTOR_PWM_PIN = 18;
constexpr uint8_t MOTOR_IN1_PIN = 19;
constexpr uint8_t MOTOR_IN2_PIN = 21;

// LEDC channel & PWM settings
constexpr uint8_t  PWM_CHANNEL    = 0;
constexpr uint32_t PWM_FREQ_HZ    = 25000;  // 25 kHz — above audible range
constexpr uint8_t  PWM_RESOLUTION = 8;      // 0–255

// ── Direction enum ────────────────────────────────────────────────────────────
enum class Direction : uint8_t { CW = 0, CCW = 1 };

// ── Motor state (shared between web handler and control loop) ─────────────────
struct MotorState {
    bool      running   = false;
    uint8_t   speed_pct = 50;      // 0–100 %
    Direction direction = Direction::CW;
};

inline MotorState motorState;

// ── Helper: apply current state to hardware ───────────────────────────────────
inline void motorApply() {
    if (!motorState.running) {
        ledcWrite(PWM_CHANNEL, 0);
        digitalWrite(MOTOR_IN1_PIN, LOW);
        digitalWrite(MOTOR_IN2_PIN, LOW);
        return;
    }

    uint32_t duty = map(motorState.speed_pct, 0, 100, 0, 255);
    ledcWrite(PWM_CHANNEL, duty);

    if (motorState.direction == Direction::CW) {
        digitalWrite(MOTOR_IN1_PIN, HIGH);
        digitalWrite(MOTOR_IN2_PIN, LOW);
    } else {
        digitalWrite(MOTOR_IN1_PIN, LOW);
        digitalWrite(MOTOR_IN2_PIN, HIGH);
    }
}

inline void motorSetup() {
    pinMode(MOTOR_IN1_PIN, OUTPUT);
    pinMode(MOTOR_IN2_PIN, OUTPUT);
    ledcSetup(PWM_CHANNEL, PWM_FREQ_HZ, PWM_RESOLUTION);
    ledcAttachPin(MOTOR_PWM_PIN, PWM_CHANNEL);
    motorApply();
}

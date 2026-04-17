#pragma once
#include <Arduino.h>

// ── GPIO pins ─────────────────────────────────────────────────────────────────
#define MOTOR_PWM_PIN   16
#define MOTOR_DIR_PIN   17
#define HALL_PIN        18

// ── Motor PWM ─────────────────────────────────────────────────────────────────
#define PWM_FREQ_HZ     5000
#define PWM_RESOLUTION  8          // 8-bit → 0-255
#define MOTOR_MIN_DUTY  50         // Minimum duty to overcome friction
#define MOTOR_MAX_DUTY  255
#define MOTOR_MIN_RPM   10
#define MOTOR_MAX_RPM   120
#define ALIGN_RPM       12         // Slow crawl for drum alignment
#define RAMP_STEP_MS    20         // Ramp update interval
#define RAMP_STEP_SIZE  3          // Duty units per ramp step

// ── Hall sensor ───────────────────────────────────────────────────────────────
#define GEAR_RATIO          1.0f   // Drum RPM = hall_rpm / GEAR_RATIO
#define HALL_TIMEOUT_MS     5000   // Max silence before reporting sensor error
#define RPM_EMA_ALPHA       0.25f  // Smoothing factor (0=no change, 1=instant)

// ── State machine ─────────────────────────────────────────────────────────────
#define ALIGN_TIMEOUT_MS    5000   // Max time in ALIGNING before force-stop

// ── Telemetry ─────────────────────────────────────────────────────────────────
#define TELEMETRY_INTERVAL_MS  100 // 10 Hz push rate

// ── BLE UUIDs (must match Android app) ───────────────────────────────────────
#define BLE_SERVICE_UUID    "12345678-1234-1234-1234-1234567890AB"
#define BLE_CMD_UUID        "12345678-1234-1234-1234-1234567890A1"
#define BLE_TELEMETRY_UUID  "12345678-1234-1234-1234-1234567890A2"
#define BLE_WIFI_CFG_UUID   "12345678-1234-1234-1234-1234567890A3"
#define BLE_WIFI_STAT_UUID  "12345678-1234-1234-1234-1234567890A4"

#define BLE_DEVICE_NAME     "BallMill"

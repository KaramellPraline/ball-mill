#pragma once
#include <Arduino.h>

// ── GPIO pins ─────────────────────────────────────────────────────────────────
#define MOTOR_PWM_PIN       16
#define MOTOR_DIR_PIN       17
#define HALL_PIN            18
#define LED_ONBOARD_PIN     2     // Built-in LED
#define LED_STRIP_PIN       19    // WS2812B data (3.3 V -> 5 V level shifter, e.g. 74HCT125, recommended)
#define LED_COUNT           8     // number of WS2812B pixels

// ── Motor PWM (LEDC channel 0) ────────────────────────────────────────────────
#define PWM_FREQ_HZ         5000
#define PWM_RESOLUTION      8
#define MOTOR_MIN_DUTY      50
#define MOTOR_MAX_DUTY      255
#define MOTOR_MIN_RPM       10
#define MOTOR_MAX_RPM       160         // 5840-31ZY max output RPM
#define ALIGN_RPM           12
#define RAMP_STEP_MS        20
#define RAMP_STEP_SIZE      3

// ── LED strip (WS2812B) ──────────────────────────────────────────
#define LED_UPDATE_MS       30
#define LED_DEFAULT_BRIGHT  60          // 0-255, status mode

// ── Hall sensor ───────────────────────────────────────────────────────────────
#define GEAR_RATIO          1.0f
#define HALL_TIMEOUT_MS     5000        // minimum stall timeout (scaled up for slow RPM)
#define HALL_PULSES_PER_REV 1           // magnets in the drum (more magnets = faster PID feedback)
#define HALL_DEBOUNCE_US    5000        // ignore pulses closer than this
#define RPM_EMA_ALPHA       0.25f

// ── PID speed controller ──────────────────────────────────────────────────────
#define PID_KP              0.8f        // duty per RPM; PID runs once per hall pulse
#define PID_KI              0.4f
#define PID_KD              0.0f
#define PID_SAMPLE_MS       50          // 20 Hz update rate
#define PID_ACTIVATE_RPM    5.0f        // Engage PID once hall RPM exceeds this

// ── INA226 power monitor (I2C: SDA=21, SCL=22) ───────────────────────────────
#define INA226_ADDR         0x40
#define INA226_SHUNT_OHM    0.1f        // 0.1 Ω shunt resistor
#define INA226_MAX_CURRENT  3.0f        // A
#define POWER_SAMPLE_MS     100         // 10 Hz

// ── MQTT ─────────────────────────────────────────────────────────
#define MQTT_DEFAULT_HOST   "192.168.74.90"
#define MQTT_DEFAULT_PORT   1883
#define MQTT_DEFAULT_BASE   "ballmill"
#define MQTT_TELEMETRY_MS   1000

// Build-time credentials from KP Vault (generated include/credentials.h, git-ignored)
#if __has_include("credentials.h")
#include "credentials.h"
#endif
#ifndef DEFAULT_WIFI_SSID
#define DEFAULT_WIFI_SSID ""
#endif
#ifndef DEFAULT_WIFI_PASSWORD
#define DEFAULT_WIFI_PASSWORD ""
#endif
#ifndef DEFAULT_MQTT_HOST
#define DEFAULT_MQTT_HOST MQTT_DEFAULT_HOST
#endif
#ifndef DEFAULT_MQTT_PORT
#define DEFAULT_MQTT_PORT MQTT_DEFAULT_PORT
#endif
#ifndef DEFAULT_MQTT_USER
#define DEFAULT_MQTT_USER ""
#endif
#ifndef DEFAULT_MQTT_PASSWORD
#define DEFAULT_MQTT_PASSWORD ""
#endif
#ifndef CREDENTIALS_REV
#define CREDENTIALS_REV ""
#endif

// ── State machine ─────────────────────────────────────────────────────────────
#define ALIGN_TIMEOUT_MS    5000

// ── Telemetry ─────────────────────────────────────────────────────────────────
#define TELEMETRY_INTERVAL_MS  100

// ── BLE UUIDs (must match Android app) ───────────────────────────────────────
#define BLE_SERVICE_UUID    "12345678-1234-1234-1234-1234567890AB"
#define BLE_CMD_UUID        "12345678-1234-1234-1234-1234567890A1"
#define BLE_TELEMETRY_UUID  "12345678-1234-1234-1234-1234567890A2"
#define BLE_WIFI_CFG_UUID   "12345678-1234-1234-1234-1234567890A3"
#define BLE_WIFI_STAT_UUID  "12345678-1234-1234-1234-1234567890A4"

#define BLE_DEVICE_NAME     "BallMill"

#pragma once
#include <FastLED.h>
#include <WiFi.h>
#include "motor.h"

// ── Strip configuration ───────────────────────────────────────────────────────
constexpr uint8_t LED_PIN        = 23;
constexpr uint8_t NUM_LEDS       = 7;
constexpr uint8_t LED_BRIGHTNESS = 110;

#define LED_TYPE    WS2812B
#define COLOR_ORDER GRB

// ── Physical layout ───────────────────────────────────────────────────────────
//  [0]      WiFi status  — solid blue = connected, amber blink = connecting/lost
//  [1]–[5]  5-LED progress bar / animation area
//  [6]      Motor indicator — orange pulse when running, off when idle
constexpr uint8_t WIFI_LED  = 0;
constexpr uint8_t BAR_START = 1;
constexpr uint8_t BAR_COUNT = 5;
constexpr uint8_t MOTOR_LED = 6;

CRGB leds[NUM_LEDS];

// ── Animation state ───────────────────────────────────────────────────────────
namespace LedState {
    static float    phase       = 0.0f;
    static float    cylPos      = 0.0f;
    static int8_t   cylDir      = 1;
    static bool     wasRunning  = false;
    static uint32_t stopMs      = 0;
    static uint32_t lastMs      = 0;
    static uint32_t wifiBlinkMs = 0;
    static bool     wifiBlinkOn = false;
}

// ── Helpers ───────────────────────────────────────────────────────────────────

// Anti-aliased progress bar over the 5-LED bar section. filled: 0.0 → BAR_COUNT.
// reverse=true fills right→left (CCW direction).
static void drawBar(float filled, CRGB onCol, CRGB offCol, bool reverse = false) {
    for (int i = 0; i < (int)BAR_COUNT; i++) {
        float f = (float)i;
        CRGB  col;
        if      (f + 1.0f <= filled) col = onCol;
        else if (f < filled)         col = blend(offCol, onCol,
                                         (uint8_t)((filled - f) * 255.0f));
        else                         col = offCol;
        leds[BAR_START + (reverse ? (BAR_COUNT - 1 - i) : i)] = col;
    }
}

// ── Setup ─────────────────────────────────────────────────────────────────────
inline void ledsSetup() {
    FastLED.addLeds<LED_TYPE, LED_PIN, COLOR_ORDER>(leds, NUM_LEDS)
           .setCorrection(TypicalLEDStrip);
    FastLED.setBrightness(LED_BRIGHTNESS);
    fill_solid(leds, NUM_LEDS, CRGB::Black);
    FastLED.show();
}

// Called from wifiConnect() each 500 ms tick to animate the WiFi LED
// while the connection loop blocks setup().
inline void ledsWifiConnecting(uint8_t step) {
    fill_solid(leds, NUM_LEDS, CRGB::Black);
    leds[WIFI_LED] = (step & 1) ? CRGB(255, 140, 0) : CRGB::Black;
    FastLED.show();
}

// ── Main update — call every ~20 ms ──────────────────────────────────────────
inline void ledsUpdate() {
    using namespace LedState;

    uint32_t now = millis();
    float dt = (float)(now - lastMs) * 0.001f;
    if (dt <= 0.0f || dt > 0.2f) dt = 0.02f;
    lastMs = now;

    phase += dt * 3.0f;   // shared phase for all sine animations

    // ── Detect motor-stop transition ──────────────────────────────────────────
    if (wasRunning && !motorState.running) stopMs = now;
    wasRunning = motorState.running;

    // ── LED 0: WiFi status — always updated independently ─────────────────────
    if (WiFi.status() == WL_CONNECTED) {
        leds[WIFI_LED] = CRGB(0, 0, 180);                            // solid blue
    } else {
        if (now - wifiBlinkMs >= 400) {
            wifiBlinkMs = now; wifiBlinkOn = !wifiBlinkOn;
        }
        leds[WIFI_LED] = wifiBlinkOn ? CRGB(255, 140, 0) : CRGB::Black;  // amber blink
    }

    // ── LED 6: Motor indicator ────────────────────────────────────────────────
    if (motorState.running) {
        uint8_t mv = (uint8_t)(120 + 80 * sinf(phase * 1.4f));
        leds[MOTOR_LED] = CRGB(mv, mv >> 3, 0);                      // orange pulse
    } else {
        leds[MOTOR_LED] = CRGB::Black;
    }

    // ── LEDs 1–5: Bar section ─────────────────────────────────────────────────

    // Just stopped — white flash fading over 1.5 s
    if (!motorState.running && (now - stopMs) < 1500) {
        float   t = 1.0f - (float)(now - stopMs) / 1500.0f;
        uint8_t v = (uint8_t)(t * t * 255.0f);
        for (int i = 0; i < (int)BAR_COUNT; i++) leds[BAR_START + i] = CRGB(v, v, v);
        FastLED.show();
        return;
    }

    if (motorState.running) {

        switch (motorState.mode) {

        // Continuous: green cylon, speed tracks measured RPM ──────────────────
        case RunMode::CONTINUOUS: {
            float rpm   = g_measuredRpm > 1.0f ? g_measuredRpm
                                                : (float)motorState.speed_rpm * 0.15f;
            float speed = 2.0f + rpm / 25.0f;       // ~2–14 steps/s over 5–300 RPM
            cylPos += (float)cylDir * speed * dt;
            if (cylPos >= BAR_COUNT - 1) { cylPos = BAR_COUNT - 1; cylDir = -1; }
            if (cylPos <= 0.0f)          { cylPos = 0.0f;           cylDir =  1; }

            for (int i = 0; i < (int)BAR_COUNT; i++) leds[BAR_START + i].nscale8(160);
            int h = BAR_START + (int)roundf(cylPos);
            leds[h] = CRGB(0, 255, 0);
            if (h > BAR_START)                       leds[h - 1] += CRGB(0, 60, 0);
            if (h < BAR_START + (int)BAR_COUNT - 1)  leds[h + 1] += CRGB(0, 60, 0);
            break;
        }

        // By revolutions: green bar, direction-aware ──────────────────────────
        case RunMode::BY_REVOLUTIONS: {
            float pct = motorState.target_revs > 0
                ? (float)g_revCount / (float)motorState.target_revs : 0.0f;
            bool  rev = (motorState.direction == Direction::CCW);
            drawBar(pct * BAR_COUNT, CRGB(0, 220, 55), CRGB(0, 12, 2), rev);
            int raw = (int)(pct * BAR_COUNT);
            int tip = BAR_START + (rev ? (BAR_COUNT - 1 - raw) : raw);
            tip = constrain(tip, (int)BAR_START, (int)(BAR_START + BAR_COUNT - 1));
            uint8_t p = (uint8_t)(128 + 127 * sinf(phase));
            leds[tip] = CRGB(0, p, p >> 3);
            break;
        }

        // By timer: cyan bar ───────────────────────────────────────────────────
        case RunMode::BY_TIMER: {
            float pct = motorState.duration_sec > 0
                ? (float)motorElapsedSec() / (float)motorState.duration_sec : 0.0f;
            drawBar(pct * BAR_COUNT, CRGB(0, 160, 255), CRGB(0, 5, 18));
            int tip = constrain(BAR_START + (int)(pct * BAR_COUNT),
                                (int)BAR_START, (int)(BAR_START + BAR_COUNT - 1));
            uint8_t p = (uint8_t)(128 + 127 * sinf(phase));
            leds[tip] = CRGB(0, p >> 1, p);
            break;
        }
        }

    } else {
        // Idle — slow blue breathing on bar LEDs
        uint8_t b = (uint8_t)(35 + 55 * sinf(phase * 0.45f));
        for (int i = 0; i < (int)BAR_COUNT; i++) leds[BAR_START + i] = CRGB(0, 0, b);
    }

    FastLED.show();
}

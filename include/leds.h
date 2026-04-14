#pragma once
#include <FastLED.h>
#include <WiFi.h>
#include "motor.h"

// ── Strip configuration ───────────────────────────────────────────────────────
constexpr uint8_t LED_PIN        = 23;
constexpr uint8_t NUM_LEDS       = 12;   // change to match your strip
constexpr uint8_t LED_BRIGHTNESS = 110;  // 0–255 global brightness

// WS2812B (NeoPixel). Change LED_TYPE / COLOR_ORDER for other strips.
#define LED_TYPE    WS2812B
#define COLOR_ORDER GRB

CRGB leds[NUM_LEDS];

// ── Animation state ───────────────────────────────────────────────────────────
namespace LedState {
    static float   phase      = 0.0f;   // general-purpose sine phase
    static float   cylPos     = 0.0f;   // cylon head position
    static int8_t  cylDir     = 1;      // cylon direction
    static float   spinPos    = 0.0f;   // spinner position
    static bool    wasRunning = false;
    static uint32_t stopMs   = 0;       // millis() when motor last stopped
    static uint32_t lastMs   = 0;
}

// ── Helpers ───────────────────────────────────────────────────────────────────

// Anti-aliased progress bar. filled: 0.0 → NUM_LEDS.
// reverse=true fills right→left (CCW direction).
static void drawBar(float filled, CRGB onCol, CRGB offCol, bool reverse = false) {
    for (int i = 0; i < NUM_LEDS; i++) {
        float f = (float)i;
        CRGB col;
        if (f + 1.0f <= filled)      col = onCol;
        else if (f < filled)         col = blend(offCol, onCol,
                                         (uint8_t)((filled - f) * 255.0f));
        else                         col = offCol;
        leds[reverse ? (NUM_LEDS - 1 - i) : i] = col;
    }
}

// ── Setup ─────────────────────────────────────────────────────────────────────
inline void ledsSetup() {
    // RMT driver is used automatically on ESP32 — no WiFi conflict
    FastLED.addLeds<LED_TYPE, LED_PIN, COLOR_ORDER>(leds, NUM_LEDS)
           .setCorrection(TypicalLEDStrip);
    FastLED.setBrightness(LED_BRIGHTNESS);
    fill_solid(leds, NUM_LEDS, CRGB::Black);
    FastLED.show();
}

// ── Main update — call every ~20 ms ──────────────────────────────────────────
inline void ledsUpdate() {
    using namespace LedState;

    uint32_t now = millis();
    float dt = (float)(now - lastMs) * 0.001f;
    if (dt <= 0.0f || dt > 0.2f) dt = 0.02f;
    lastMs = now;

    // ── Detect motor-stop transitions ─────────────────────────────────────────
    if (wasRunning && !motorState.running) stopMs = now;
    wasRunning = motorState.running;

    // ── 1 · WiFi connecting: amber spinner ───────────────────────────────────
    if (WiFi.status() != WL_CONNECTED) {
        spinPos += dt * 7.0f;
        if (spinPos >= NUM_LEDS) spinPos -= NUM_LEDS;
        fill_solid(leds, NUM_LEDS, CRGB::Black);
        int h = (int)spinPos;
        leds[h]                              = CRGB(255, 140,  0);
        leds[(h + 1)           % NUM_LEDS]   = CRGB( 60,  33,  0);
        leds[(h + NUM_LEDS-1)  % NUM_LEDS]   = CRGB( 60,  33,  0);
        FastLED.show();
        return;
    }

    // ── 2 · Just stopped — white flash fading over 1.5 s ─────────────────────
    if (!motorState.running && (now - stopMs) < 1500) {
        float t   = 1.0f - (float)(now - stopMs) / 1500.0f;  // 1→0
        uint8_t v = (uint8_t)(t * t * 255.0f);               // quadratic fade
        fill_solid(leds, NUM_LEDS, CRGB(v, v, v));
        FastLED.show();
        return;
    }

    // ── 3 · Running ───────────────────────────────────────────────────────────
    if (motorState.running) {

        switch (motorState.mode) {

        // ── 3a · Continuous: green cylon, speed tracks measured RPM ──────────
        case RunMode::CONTINUOUS: {
            float rpm   = g_measuredRpm > 1.0f ? g_measuredRpm
                                                : (float)motorState.speed_rpm * 0.15f;
            float speed = 4.0f + rpm / 18.0f;          // steps / s: ~4–20
            cylPos += cylDir * speed * dt;
            if (cylPos >= NUM_LEDS - 1) { cylPos = NUM_LEDS - 1; cylDir = -1; }
            if (cylPos <= 0.0f)         { cylPos = 0.0f;          cylDir =  1; }

            // Fade trail, then paint head + neighbours
            for (auto& c : leds) c.nscale8(160);
            int h = (int)roundf(cylPos);
            leds[h] = CRGB(0, 255, 0);
            if (h > 0)          leds[h - 1] += CRGB(0, 60, 0);
            if (h < NUM_LEDS-1) leds[h + 1] += CRGB(0, 60, 0);
            break;
        }

        // ── 3b · By revolutions: green bar (direction-aware) ─────────────────
        case RunMode::BY_REVOLUTIONS: {
            float pct    = motorState.target_revs > 0
                ? (float)g_revCount / (float)motorState.target_revs : 0.0f;
            float filled = pct * NUM_LEDS;
            bool  rev    = (motorState.direction == Direction::CCW);
            drawBar(filled, CRGB(0, 220, 55), CRGB(0, 12, 2), rev);

            // Pulsing tip
            phase += dt * 5.0f;
            uint8_t p = (uint8_t)(128 + 127 * sinf(phase));
            int tip = rev ? (NUM_LEDS - 1 - (int)filled) : (int)filled;
            tip = constrain(tip, 0, NUM_LEDS - 1);
            leds[tip] = CRGB(0, p, p >> 3);
            break;
        }

        // ── 3c · By timer: cyan bar ───────────────────────────────────────────
        case RunMode::BY_TIMER: {
            float pct    = motorState.duration_sec > 0
                ? (float)motorElapsedSec() / (float)motorState.duration_sec : 0.0f;
            float filled = pct * NUM_LEDS;
            drawBar(filled, CRGB(0, 160, 255), CRGB(0, 5, 18));

            // Pulsing tip
            phase += dt * 5.0f;
            uint8_t p = (uint8_t)(128 + 127 * sinf(phase));
            int tip = constrain((int)filled, 0, NUM_LEDS - 1);
            leds[tip] = CRGB(0, p >> 1, p);
            break;
        }
        }

    } else {
        // ── 4 · Idle: slow blue breathing ────────────────────────────────────
        phase += dt * 1.3f;
        uint8_t b = (uint8_t)(35 + 55 * sinf(phase));
        fill_solid(leds, NUM_LEDS, CRGB(0, 0, b));
    }

    FastLED.show();
}

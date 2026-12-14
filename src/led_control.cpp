#include "led_control.h"
#include "config.h"
#include "state_machine.h"
#include <Adafruit_NeoPixel.h>

static Adafruit_NeoPixel s_strip(LED_COUNT, LED_STRIP_PIN, NEO_GRB + NEO_KHZ800);
static LedMode s_mode       = LedMode::AUTO;
static uint8_t s_brightness = LED_DEFAULT_BRIGHT;
static unsigned long s_lastMs = 0;

void ledControl_init() {
    pinMode(LED_ONBOARD_PIN, OUTPUT);
    digitalWrite(LED_ONBOARD_PIN, LOW);
    s_strip.begin();
    s_strip.setBrightness(s_brightness);
    s_strip.clear();
    s_strip.show();
}

static uint8_t pulse(unsigned long ms, unsigned period) {   // triangle 0..255
    unsigned t = ms % period;
    unsigned h = period / 2;
    return (uint8_t)((t < h ? t : period - t) * 255UL / h);
}

static void fillScaled(uint32_t r, uint32_t g, uint32_t b, uint8_t scale) {
    s_strip.fill(s_strip.Color(r * scale / 255, g * scale / 255, b * scale / 255));
}

static void renderStatus(unsigned long ms) {
    s_strip.clear();
    const char* fault = stateMachine_getFault();
    if (fault[0]) {                                   // red blink
        fillScaled(255, 0, 0, ((ms / 300) % 2) ? 255 : 20);
        return;
    }
    switch (stateMachine_getState()) {
        case MillState::RUNNING: {
            float p = stateMachine_getProgress();
            if (p < 0) {                              // manual: green chase
                int pos = (ms / 120) % LED_COUNT;
                for (int i = 0; i < 3; i++)
                    s_strip.setPixelColor((pos + LED_COUNT - i) % LED_COUNT,
                                          s_strip.Color(0, 255 >> (i * 2), 0));
            } else {                                  // progress bar, head pixel pulses
                float lit = p * LED_COUNT;
                int full = (int)lit;
                for (int i = 0; i < full && i < LED_COUNT; i++) s_strip.setPixelColor(i, s_strip.Color(0, 200, 0));
                if (full < LED_COUNT) {
                    uint8_t f = (uint8_t)(40 + pulse(ms, 800) * 0.6f);
                    s_strip.setPixelColor(full, s_strip.Color(0, f, 0));
                }
            }
            break;
        }
        case MillState::PAUSED:
            fillScaled(255, 140, 0, ((ms / 700) % 2) ? 255 : 30);
            break;
        case MillState::ALIGNING: {
            int pos = (ms / 80) % LED_COUNT;
            s_strip.setPixelColor(pos, s_strip.Color(0, 200, 255));
            s_strip.setPixelColor((pos + LED_COUNT - 1) % LED_COUNT, s_strip.Color(0, 60, 80));
            break;
        }
        default:                                      // idle: blue breathing
            fillScaled(0, 40, 255, 30 + pulse(ms, 4000) / 3);
            break;
    }
}

void ledControl_update() {
    unsigned long now = millis();
    if (now - s_lastMs < LED_UPDATE_MS) return;
    s_lastMs = now;

    if (s_mode == LedMode::OFF)        s_strip.clear();
    else if (s_mode == LedMode::WHITE) s_strip.fill(s_strip.Color(255, 255, 255));
    else                               renderStatus(now);
    s_strip.setBrightness(s_brightness);
    s_strip.show();
    digitalWrite(LED_ONBOARD_PIN, stateMachine_getState() == MillState::RUNNING ? HIGH : LOW);
}

void ledControl_setMode(LedMode m)            { s_mode = m; }
void ledControl_setBrightness(uint8_t b)      { s_brightness = b; }
void ledControl_set(bool on, uint8_t brightness) {
    s_mode = on ? LedMode::WHITE : LedMode::OFF;
    if (brightness) s_brightness = brightness;
}
bool    ledControl_getState()      { return s_mode != LedMode::OFF; }
LedMode ledControl_getMode()       { return s_mode; }
uint8_t ledControl_getBrightness() { return s_brightness; }

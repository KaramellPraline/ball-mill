#include "led_control.h"
#include "config.h"

static bool s_on = false;

void ledControl_init() {
    // Onboard LED — simple GPIO
    pinMode(LED_ONBOARD_PIN, OUTPUT);
    digitalWrite(LED_ONBOARD_PIN, LOW);

    // LED strip — LEDC channel 1 for brightness control
    ledcSetup(1, LED_PWM_FREQ_HZ, LED_PWM_RESOLUTION);
    ledcAttachPin(LED_STRIP_PIN, 1);
    ledcWrite(1, 0);
}

void ledControl_set(bool on, uint8_t brightness) {
    s_on = on;
    digitalWrite(LED_ONBOARD_PIN, on ? HIGH : LOW);
    ledcWrite(1, on ? brightness : 0);
    Serial.printf("[LED] %s brightness=%d\n", on ? "ON" : "OFF", brightness);
}

bool ledControl_getState() { return s_on; }

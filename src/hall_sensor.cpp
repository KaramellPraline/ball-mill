#include "hall_sensor.h"
#include "config.h"

static volatile uint32_t s_count         = 0;
static volatile uint32_t s_lastPulseUs   = 0;
static volatile uint32_t s_intervalUs    = 0;
static volatile bool     s_alignFlag     = false;

static float         s_emaRpm            = 0.0f;
static unsigned long s_lastUpdateMs      = 0;
static bool          s_running           = false;  // set by state machine to enable error detection

void IRAM_ATTR hallISR() {
    uint32_t now = micros();
    s_intervalUs  = now - s_lastPulseUs;
    s_lastPulseUs = now;
    s_count++;
    s_alignFlag = true;
}

void hallSensor_init() {
    pinMode(HALL_PIN, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(HALL_PIN), hallISR, RISING);
}

void hallSensor_update() {
    // Smooth RPM using EMA; decay to zero if no recent pulse
    unsigned long now = millis();
    if (now - s_lastUpdateMs < 50) return;  // Update at ~20 Hz
    s_lastUpdateMs = now;

    noInterrupts();
    uint32_t interval = s_intervalUs;
    uint32_t lastTs   = s_lastPulseUs;
    interrupts();

    float instantRpm = 0.0f;
    if (interval > 0) {
        unsigned long silenceUs = (unsigned long)(micros() - lastTs);
        if (silenceUs < interval * 3UL) {
            // Sensor is still firing recently enough
            instantRpm = 60000000.0f / (float)interval / GEAR_RATIO;
        }
    }

    s_emaRpm = RPM_EMA_ALPHA * instantRpm + (1.0f - RPM_EMA_ALPHA) * s_emaRpm;
}

void     hallSensor_resetCount()  { noInterrupts(); s_count = 0; interrupts(); }
uint32_t hallSensor_getCount()    { noInterrupts(); uint32_t c = s_count; interrupts(); return c; }
float    hallSensor_getRpm()      { return s_emaRpm; }

bool hallSensor_checkAndClearAlignFlag() {
    noInterrupts();
    bool f = s_alignFlag;
    s_alignFlag = false;
    interrupts();
    return f;
}

bool hallSensor_isError() {
    // Error if motor is supposed to be running but no pulse for > HALL_TIMEOUT_MS
    noInterrupts();
    uint32_t last = s_lastPulseUs;
    interrupts();
    if (last == 0) return false;  // Never fired; not an error (motor just started)
    return (micros() - last) > (uint32_t)HALL_TIMEOUT_MS * 1000UL;
}

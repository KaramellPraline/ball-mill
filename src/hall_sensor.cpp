#include "hall_sensor.h"
#include "config.h"

static volatile uint32_t s_count         = 0;
static volatile uint32_t s_pulseSeq      = 0;
static volatile uint32_t s_lastPulseUs   = 0;   // 0 = no pulse since reset
static volatile uint32_t s_intervalUs    = 0;   // 0 = no interval yet
static volatile bool     s_alignFlag     = false;

static float         s_emaRpm            = 0.0f;
static unsigned long s_lastUpdateMs      = 0;

void IRAM_ATTR hallISR() {
    uint32_t now = micros();
    if (s_lastPulseUs != 0 && (now - s_lastPulseUs) < HALL_DEBOUNCE_US) return;
    if (s_lastPulseUs != 0) s_intervalUs = now - s_lastPulseUs;
    s_lastPulseUs = (now == 0) ? 1 : now;
    s_count = s_count + 1;
    s_pulseSeq = s_pulseSeq + 1;
    s_alignFlag = true;
}

void hallSensor_init() {
    pinMode(HALL_PIN, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(HALL_PIN), hallISR, RISING);
}

static float intervalToRpm(uint32_t intervalUs) {
    if (intervalUs == 0) return 0.0f;
    return 60000000.0f / (float)intervalUs / HALL_PULSES_PER_REV / GEAR_RATIO;
}

void hallSensor_update() {
    unsigned long now = millis();
    if (now - s_lastUpdateMs < 50) return;  // ~20 Hz
    s_lastUpdateMs = now;

    noInterrupts();
    uint32_t interval = s_intervalUs;
    uint32_t lastTs   = s_lastPulseUs;
    interrupts();

    float instantRpm = 0.0f;
    if (interval > 0 && lastTs != 0) {
        uint32_t silenceUs = micros() - lastTs;
        if (silenceUs < interval * 3UL) instantRpm = intervalToRpm(interval);
    }
    s_emaRpm = RPM_EMA_ALPHA * instantRpm + (1.0f - RPM_EMA_ALPHA) * s_emaRpm;
}

void hallSensor_resetCount() {
    noInterrupts();
    s_count = 0; s_lastPulseUs = 0; s_intervalUs = 0;
    interrupts();
    s_emaRpm = 0.0f;
}

uint32_t hallSensor_getCount()       { noInterrupts(); uint32_t c = s_count; interrupts(); return c; }
uint32_t hallSensor_getRevolutions() { return hallSensor_getCount() / HALL_PULSES_PER_REV; }
float    hallSensor_getRpm()         { return s_emaRpm; }
uint32_t hallSensor_getPulseSeq()    { return s_pulseSeq; }

uint32_t hallSensor_getIntervalUs() {
    noInterrupts(); uint32_t i = s_intervalUs; interrupts(); return i;
}

float hallSensor_getInstantRpm() { return intervalToRpm(hallSensor_getIntervalUs()); }

uint32_t hallSensor_msSinceLastPulse() {
    noInterrupts(); uint32_t last = s_lastPulseUs; interrupts();
    if (last == 0) return UINT32_MAX;
    return (micros() - last) / 1000UL;
}

bool hallSensor_checkAndClearAlignFlag() {
    noInterrupts();
    bool f = s_alignFlag;
    s_alignFlag = false;
    interrupts();
    return f;
}

bool hallSensor_isError() {
    uint32_t ms = hallSensor_msSinceLastPulse();
    if (ms == UINT32_MAX) return false;  // never fired; not an error (motor just started)
    return ms > (uint32_t)HALL_TIMEOUT_MS;
}

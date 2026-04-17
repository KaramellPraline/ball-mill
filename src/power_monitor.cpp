#include "power_monitor.h"
#include "config.h"
#include <Wire.h>
#include <INA226_WE.h>

static INA226_WE s_ina(INA226_ADDR);
static bool          s_available     = false;
static float         s_voltage       = 0.0f;
static float         s_current       = 0.0f;
static float         s_power         = 0.0f;
static unsigned long s_lastSampleMs  = 0;

void powerMonitor_init() {
    Wire.begin();
    s_available = s_ina.init();
    if (s_available) {
        s_ina.setResistorRange(INA226_SHUNT_OHM, INA226_MAX_CURRENT);
        s_ina.setCorrectionFactor(1.0f);
        Serial.println("[PWR] INA226 OK");
    } else {
        Serial.println("[PWR] INA226 not found — power monitoring disabled");
    }
}

void powerMonitor_update() {
    if (!s_available) return;
    unsigned long now = millis();
    if (now - s_lastSampleMs < POWER_SAMPLE_MS) return;
    s_lastSampleMs = now;

    s_voltage = s_ina.getBusVoltage_V();
    s_current = s_ina.getCurrent_mA() / 1000.0f;   // → A
    s_power   = s_ina.getBusPower() / 1000.0f;      // mW → W

    // Clamp negatives (reverse current / noise)
    if (s_current < 0.0f) s_current = 0.0f;
    if (s_power   < 0.0f) s_power   = 0.0f;
}

float powerMonitor_getVoltage()   { return s_voltage; }
float powerMonitor_getCurrent()   { return s_current; }
float powerMonitor_getPower()     { return s_power;   }
bool  powerMonitor_isAvailable()  { return s_available; }

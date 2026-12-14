#include "settings_manager.h"
#include "config.h"
#include <Preferences.h>

static Preferences s_prefs;
static int        s_maxRpm = MOTOR_MAX_RPM;
static float      s_pidKp  = PID_KP;
static float      s_pidKi  = PID_KI;
static float      s_pidKd  = PID_KD;

void settings_manager_init() {
    s_prefs.begin("settings", false);

    // Vault credentials baked into this build: apply once per new revision (rotation = rebuild + flash)
    if (strlen(CREDENTIALS_REV) > 0 && s_prefs.getString("cred_rev", "") != CREDENTIALS_REV) {
        if (strlen(DEFAULT_MQTT_USER) > 0) {
            s_prefs.putString("mq_host", DEFAULT_MQTT_HOST);
            s_prefs.putInt("mq_port", DEFAULT_MQTT_PORT);
            s_prefs.putString("mq_user", DEFAULT_MQTT_USER);
            if (strlen(DEFAULT_MQTT_PASSWORD) > 0) s_prefs.putString("mq_pass", DEFAULT_MQTT_PASSWORD);
        }
        if (strlen(DEFAULT_WIFI_SSID) > 0) {
            Preferences wifi;
            wifi.begin("wifi", false);
            wifi.putString("ssid", DEFAULT_WIFI_SSID);
            wifi.putString("pass", DEFAULT_WIFI_PASSWORD);
            wifi.end();
        }
        s_prefs.putString("cred_rev", CREDENTIALS_REV);
        Serial.println("[Settings] Vault credentials applied");
    }
    s_maxRpm = s_prefs.getInt("max_rpm", MOTOR_MAX_RPM);
    s_pidKp  = s_prefs.getFloat("pid_kp", PID_KP);
    s_pidKi  = s_prefs.getFloat("pid_ki", PID_KI);
    s_pidKd  = s_prefs.getFloat("pid_kd", PID_KD);

    if (s_maxRpm < MOTOR_MIN_RPM + 1) {
        s_maxRpm = MOTOR_MAX_RPM;
        s_prefs.putInt("max_rpm", s_maxRpm);
    }
}

int settings_manager_getMaxRpm() {
    return s_maxRpm;
}

float settings_manager_getPidKp() {
    return s_pidKp;
}

float settings_manager_getPidKi() {
    return s_pidKi;
}

float settings_manager_getPidKd() {
    return s_pidKd;
}

void settings_manager_setMaxRpm(int rpm) {
    if (rpm <= MOTOR_MIN_RPM) return;
    s_maxRpm = rpm;
    s_prefs.putInt("max_rpm", s_maxRpm);
}

void settings_manager_setPidKp(float kp) {
    s_pidKp = kp;
    s_prefs.putFloat("pid_kp", s_pidKp);
}

void settings_manager_setPidKi(float ki) {
    s_pidKi = ki;
    s_prefs.putFloat("pid_ki", s_pidKi);
}

void settings_manager_setPidKd(float kd) {
    s_pidKd = kd;
    s_prefs.putFloat("pid_kd", s_pidKd);
}

// ── MQTT ───────────────────────────────────────────────────────

String settings_manager_getMqttHost() { return s_prefs.getString("mq_host", DEFAULT_MQTT_HOST); }
int    settings_manager_getMqttPort() { return s_prefs.getInt("mq_port", DEFAULT_MQTT_PORT); }
String settings_manager_getMqttUser() { return s_prefs.getString("mq_user", DEFAULT_MQTT_USER); }
String settings_manager_getMqttPass() { return s_prefs.getString("mq_pass", DEFAULT_MQTT_PASSWORD); }
String settings_manager_getMqttBase() { return s_prefs.getString("mq_base", MQTT_DEFAULT_BASE); }

void settings_manager_setMqtt(const String& host, int port, const String& user,
                              const String& pass, const String& base) {
    s_prefs.putString("mq_host", host);
    s_prefs.putInt("mq_port", port);
    s_prefs.putString("mq_user", user);
    if (pass.length()) s_prefs.putString("mq_pass", pass);   // empty = keep existing
    s_prefs.putString("mq_base", base);
}

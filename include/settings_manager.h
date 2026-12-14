#pragma once
#include <Arduino.h>

void settings_manager_init();
int  settings_manager_getMaxRpm();
float settings_manager_getPidKp();
float settings_manager_getPidKi();
float settings_manager_getPidKd();

void settings_manager_setMaxRpm(int rpm);
void settings_manager_setPidKp(float kp);
void settings_manager_setPidKi(float ki);
void settings_manager_setPidKd(float kd);

// MQTT broker settings (NVS)
String settings_manager_getMqttHost();
int    settings_manager_getMqttPort();
String settings_manager_getMqttUser();
String settings_manager_getMqttPass();
String settings_manager_getMqttBase();
void   settings_manager_setMqtt(const String& host, int port, const String& user,
                                const String& pass, const String& base);

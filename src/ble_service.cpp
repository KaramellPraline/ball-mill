#include "ble_service.h"
#include "config.h"
#include "state_machine.h"
#include "wifi_manager.h"
#include "led_control.h"
#include <NimBLEDevice.h>
#include <ArduinoJson.h>

static NimBLEServer*         s_pServer      = nullptr;
static NimBLECharacteristic* s_pTelemetry   = nullptr;
static NimBLECharacteristic* s_pWifiStat    = nullptr;

// ── Server callbacks ──────────────────────────────────────────────────────────

class ServerCallbacks : public NimBLEServerCallbacks {
    void onConnect(NimBLEServer* pServer) override {
        Serial.println("[BLE] Client connected");
        // Don't stop advertising — allow second client
    }
    void onDisconnect(NimBLEServer* pServer) override {
        Serial.println("[BLE] Client disconnected — restarting advertising");
        NimBLEDevice::startAdvertising();
    }
};

// ── CMD characteristic callbacks ──────────────────────────────────────────────

class CmdCallbacks : public NimBLECharacteristicCallbacks {
    void onWrite(NimBLECharacteristic* pChar) override {
        String json = pChar->getValue().c_str();
        StaticJsonDocument<256> doc;
        if (deserializeJson(doc, json) != DeserializationError::Ok) return;

        const char* cmd = doc["cmd"] | "";
        if      (strcmp(cmd, "start")   == 0) stateMachine_start();
        else if (strcmp(cmd, "stop")    == 0) stateMachine_stop();
        else if (strcmp(cmd, "pause")   == 0) stateMachine_pause();
        else if (strcmp(cmd, "set_rpm") == 0) stateMachine_setRpm(doc["value"] | 60);
        else if (strcmp(cmd, "config")  == 0) {
            MillConfig cfg;
            String mode = doc["mode"] | "manual";
            cfg.mode  = (mode == "time")      ? RunMode::TIME      :
                        (mode == "rotations") ? RunMode::ROTATIONS : RunMode::MANUAL;
            cfg.value  = doc["value"]  | 0;
            cfg.rpm    = doc["rpm"]    | 60;
            String drum = doc["drum"]  | "A";
            cfg.drum   = drum[0];
            stateMachine_setConfig(cfg);
        }
        else if (strcmp(cmd, "get_ip") == 0) {
            bool connected = wifiManager_isConnected();
            String ip = connected ? wifiManager_getIp() : "";
            bleService_sendWifiStatus(connected, ip);
        }
        else if (strcmp(cmd, "led") == 0 || strcmp(doc["type"] | "", "led") == 0) {
            String state = doc["state"] | "off";
            uint8_t brightness = doc["brightness"] | 255;
            ledControl_set(state == "on", brightness);
        }
        Serial.printf("[BLE] CMD: %s\n", cmd);
    }
};

// ── WiFi config characteristic callbacks ─────────────────────────────────────

class WifiCfgCallbacks : public NimBLECharacteristicCallbacks {
    void onWrite(NimBLECharacteristic* pChar) override {
        String json = pChar->getValue().c_str();
        StaticJsonDocument<128> doc;
        if (deserializeJson(doc, json) != DeserializationError::Ok) {
            bleService_sendWifiStatus(false, "");
            return;
        }
        const char* ssid = doc["ssid"]     | "";
        const char* pass = doc["password"] | "";
        Serial.printf("[BLE] WiFi config received: SSID=%s\n", ssid);

        bool ok = wifiManager_connect(ssid, pass);
        String ip = ok ? wifiManager_getIp() : "";
        bleService_sendWifiStatus(ok, ip);
    }
};

// ── Public API ────────────────────────────────────────────────────────────────

void bleService_init() {
    NimBLEDevice::init(BLE_DEVICE_NAME);
    NimBLEDevice::setMTU(247);

    // No bonding/pairing required — prevents Android from showing the "Koppeln" dialog
    NimBLEDevice::setSecurityAuth(false, false, false);
    NimBLEDevice::setSecurityIOCap(BLE_HS_IO_NO_INPUT_OUTPUT);

    s_pServer = NimBLEDevice::createServer();
    s_pServer->setCallbacks(new ServerCallbacks());

    NimBLEService* pSvc = s_pServer->createService(BLE_SERVICE_UUID);

    // CMD — write only
    NimBLECharacteristic* pCmd = pSvc->createCharacteristic(
        BLE_CMD_UUID,
        NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR
    );
    pCmd->setCallbacks(new CmdCallbacks());

    // TELEMETRY — notify
    s_pTelemetry = pSvc->createCharacteristic(
        BLE_TELEMETRY_UUID,
        NIMBLE_PROPERTY::NOTIFY
    );

    // WIFI_CFG — write only
    NimBLECharacteristic* pWifiCfg = pSvc->createCharacteristic(
        BLE_WIFI_CFG_UUID,
        NIMBLE_PROPERTY::WRITE
    );
    pWifiCfg->setCallbacks(new WifiCfgCallbacks());

    // WIFI_STAT — notify
    s_pWifiStat = pSvc->createCharacteristic(
        BLE_WIFI_STAT_UUID,
        NIMBLE_PROPERTY::NOTIFY | NIMBLE_PROPERTY::READ
    );

    pSvc->start();

    NimBLEAdvertising* pAdv = NimBLEDevice::getAdvertising();
    pAdv->addServiceUUID(BLE_SERVICE_UUID);
    pAdv->setScanResponse(true);
    NimBLEDevice::startAdvertising();
    Serial.println("[BLE] Advertising started");
}

void bleService_sendTelemetry(const String& json) {
    if (!s_pTelemetry) return;
    if (s_pServer->getConnectedCount() == 0) return;
    s_pTelemetry->setValue(json.c_str());
    s_pTelemetry->notify();
}

void bleService_sendWifiStatus(bool ok, const String& ip) {
    if (!s_pWifiStat) return;
    StaticJsonDocument<128> doc;
    doc["ok"] = ok;
    doc["ip"] = ip;
    String out;
    serializeJson(doc, out);
    s_pWifiStat->setValue(out.c_str());
    s_pWifiStat->notify();
    Serial.printf("[BLE] WiFi status sent: ok=%d ip=%s\n", ok, ip.c_str());
}

bool bleService_isClientConnected() {
    return s_pServer && s_pServer->getConnectedCount() > 0;
}

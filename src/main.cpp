#include <Arduino.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>

#include "credentials.h"
#include "motor.h"

// ── Web server ────────────────────────────────────────────────────────────────
AsyncWebServer server(80);

// ── Embedded HTML/CSS/JS interface ───────────────────────────────────────────
static const char INDEX_HTML[] PROGMEM = R"rawhtml(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Ball Mill Control</title>
  <style>
    :root {
      --accent: #4f9cf9;
      --bg:     #1a1a2e;
      --card:   #16213e;
      --text:   #e0e0e0;
      --stop:   #e74c3c;
      --go:     #2ecc71;
    }
    * { box-sizing: border-box; margin: 0; padding: 0; }
    body {
      font-family: 'Segoe UI', sans-serif;
      background: var(--bg);
      color: var(--text);
      display: flex;
      flex-direction: column;
      align-items: center;
      min-height: 100vh;
      padding: 2rem 1rem;
    }
    h1 { font-size: 1.6rem; margin-bottom: 1.8rem; letter-spacing: 2px; }
    .card {
      background: var(--card);
      border-radius: 16px;
      padding: 2rem;
      width: 100%;
      max-width: 420px;
      box-shadow: 0 8px 32px rgba(0,0,0,.4);
      margin-bottom: 1.2rem;
    }
    .label { font-size: .85rem; text-transform: uppercase; letter-spacing: 1px; opacity: .7; margin-bottom: .5rem; }
    /* Speed */
    .speed-value { font-size: 3rem; font-weight: 700; color: var(--accent); text-align: center; margin-bottom: .5rem; }
    input[type=range] {
      -webkit-appearance: none;
      width: 100%; height: 8px;
      background: #2d4a7a; border-radius: 4px; outline: none;
    }
    input[type=range]::-webkit-slider-thumb {
      -webkit-appearance: none;
      width: 22px; height: 22px;
      background: var(--accent); border-radius: 50%; cursor: pointer;
    }
    /* Direction toggle */
    .dir-row { display: flex; gap: 1rem; margin-top: 1.2rem; }
    .dir-btn {
      flex: 1; padding: .75rem; border: 2px solid #2d4a7a;
      background: transparent; color: var(--text);
      border-radius: 10px; font-size: 1rem; cursor: pointer;
      transition: all .2s;
    }
    .dir-btn.active { border-color: var(--accent); background: #1a3460; color: var(--accent); font-weight: 600; }
    /* Start / Stop */
    #toggleBtn {
      width: 100%; padding: 1rem;
      font-size: 1.2rem; font-weight: 700; letter-spacing: 1px;
      border: none; border-radius: 12px; cursor: pointer;
      transition: background .2s, transform .1s;
    }
    #toggleBtn.stopped { background: var(--go);  color: #fff; }
    #toggleBtn.running { background: var(--stop); color: #fff; }
    #toggleBtn:active { transform: scale(.97); }
    /* Status bar */
    .status {
      font-size: .9rem; text-align: center; opacity: .6;
      margin-top: 1rem;
    }
    .dot {
      display: inline-block; width: 8px; height: 8px;
      border-radius: 50%; margin-right: 6px;
      background: #888;
    }
    .dot.on  { background: var(--go); box-shadow: 0 0 6px var(--go); }
    .dot.off { background: #555; }
  </style>
</head>
<body>
  <h1>&#9881; Ball Mill Control</h1>

  <div class="card">
    <div class="label">Speed</div>
    <div class="speed-value" id="speedDisplay">50%</div>
    <input type="range" id="speedSlider" min="0" max="100" value="50">
  </div>

  <div class="card">
    <div class="label">Rotation Direction</div>
    <div class="dir-row">
      <button class="dir-btn active" id="cwBtn"  onclick="setDir('CW')">&#8635; CW</button>
      <button class="dir-btn"       id="ccwBtn" onclick="setDir('CCW')">&#8634; CCW</button>
    </div>
  </div>

  <div class="card">
    <button id="toggleBtn" class="stopped" onclick="toggleRun()">START</button>
    <div class="status"><span class="dot off" id="statusDot"></span><span id="statusText">Stopped</span></div>
  </div>

  <script>
    let state = { running: false, speed_pct: 50, direction: 'CW' };

    const speedSlider  = document.getElementById('speedSlider');
    const speedDisplay = document.getElementById('speedDisplay');
    const toggleBtn    = document.getElementById('toggleBtn');
    const statusDot    = document.getElementById('statusDot');
    const statusText   = document.getElementById('statusText');

    // Speed slider — debounced POST
    let speedTimer = null;
    speedSlider.addEventListener('input', () => {
      state.speed_pct = parseInt(speedSlider.value);
      speedDisplay.textContent = state.speed_pct + '%';
      clearTimeout(speedTimer);
      speedTimer = setTimeout(pushState, 150);
    });

    function setDir(dir) {
      state.direction = dir;
      document.getElementById('cwBtn').classList.toggle('active',  dir === 'CW');
      document.getElementById('ccwBtn').classList.toggle('active', dir === 'CCW');
      pushState();
    }

    function toggleRun() {
      state.running = !state.running;
      updateUI();
      pushState();
    }

    function updateUI() {
      toggleBtn.textContent = state.running ? 'STOP' : 'START';
      toggleBtn.className   = state.running ? 'running' : 'stopped';
      statusDot.className   = 'dot ' + (state.running ? 'on' : 'off');
      statusText.textContent = state.running
        ? 'Running — ' + state.speed_pct + '% — ' + state.direction
        : 'Stopped';
    }

    function pushState() {
      fetch('/api/control', {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify(state)
      }).catch(console.error);
    }

    // Poll status every 2 s (keeps UI in sync if the page is opened elsewhere)
    function pollStatus() {
      fetch('/api/status')
        .then(r => r.json())
        .then(data => {
          state = data;
          speedSlider.value     = data.speed_pct;
          speedDisplay.textContent = data.speed_pct + '%';
          document.getElementById('cwBtn').classList.toggle('active',  data.direction === 'CW');
          document.getElementById('ccwBtn').classList.toggle('active', data.direction === 'CCW');
          updateUI();
        })
        .catch(console.error);
    }
    setInterval(pollStatus, 2000);
    pollStatus();
  </script>
</body>
</html>
)rawhtml";

// ── WiFi connection ───────────────────────────────────────────────────────────
static void wifiConnect() {
    Serial.printf("\nConnecting to %s", WIFI_SSID);
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    uint8_t attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 30) {
        delay(500);
        Serial.print('.');
        attempts++;
    }

    if (WiFi.status() == WL_CONNECTED) {
        Serial.printf("\nConnected! IP: %s\n", WiFi.localIP().toString().c_str());
    } else {
        Serial.println("\nWiFi failed — rebooting in 5 s");
        delay(5000);
        ESP.restart();
    }
}

// ── Route handlers ────────────────────────────────────────────────────────────
static void handleRoot(AsyncWebServerRequest *req) {
    req->send_P(200, "text/html", INDEX_HTML);
}

static void handleStatus(AsyncWebServerRequest *req) {
    StaticJsonDocument<128> doc;
    doc["running"]   = motorState.running;
    doc["speed_pct"] = motorState.speed_pct;
    doc["direction"] = (motorState.direction == Direction::CW) ? "CW" : "CCW";

    String body;
    serializeJson(doc, body);
    req->send(200, "application/json", body);
}

static void handleControl(AsyncWebServerRequest *req, uint8_t *data, size_t len, size_t, size_t) {
    StaticJsonDocument<128> doc;
    if (deserializeJson(doc, data, len)) {
        req->send(400, "application/json", "{\"error\":\"bad json\"}");
        return;
    }

    motorState.running   = doc["running"]   | motorState.running;
    motorState.speed_pct = constrain((int)(doc["speed_pct"] | (int)motorState.speed_pct), 0, 100);

    const char* dir = doc["direction"] | "";
    if (strcmp(dir, "CCW") == 0) motorState.direction = Direction::CCW;
    else if (strcmp(dir, "CW") == 0) motorState.direction = Direction::CW;

    motorApply();

    StaticJsonDocument<64> resp;
    resp["ok"] = true;
    String body;
    serializeJson(resp, body);
    req->send(200, "application/json", body);
}

// ── Setup & loop ──────────────────────────────────────────────────────────────
void setup() {
    Serial.begin(115200);
    motorSetup();
    wifiConnect();

    server.on("/",           HTTP_GET,  handleRoot);
    server.on("/api/status", HTTP_GET,  handleStatus);
    server.on("/api/control", HTTP_POST, [](AsyncWebServerRequest *req){},
              nullptr, handleControl);

    // 404 catch-all
    server.onNotFound([](AsyncWebServerRequest *req) {
        req->send(404, "text/plain", "Not found");
    });

    server.begin();
    Serial.println("Web server started.");
}

void loop() {
    // Motor watchdog: if WiFi drops for > 10 s, stop the mill for safety
    static uint32_t lastWifiOk = 0;
    if (WiFi.status() == WL_CONNECTED) {
        lastWifiOk = millis();
    } else if (millis() - lastWifiOk > 10000 && motorState.running) {
        Serial.println("[SAFETY] WiFi lost — stopping motor");
        motorState.running = false;
        motorApply();
    }

    delay(500);
}

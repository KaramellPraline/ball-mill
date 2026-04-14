#include <Arduino.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>

#include "credentials.h"
#include "motor.h"
#include "leds.h"
#include "discord_notifier.h"

// ══════════════════════════════════════════════════════════════════════════════
//  Globals
// ══════════════════════════════════════════════════════════════════════════════
// MH-ET LIVE MiniKit ESP32 onboard LED — solid = WiFi OK, rapid blink = disconnected
static constexpr uint8_t PIN_ONBOARD_LED = 2;

MotorState motorState;
hw_timer_t *g_stepTimer = nullptr;

// ISR-safe variables — keep in DRAM, mark volatile
volatile uint32_t g_revCount    = 0;
volatile float    g_measuredRpm = 0.0f;
volatile uint32_t g_lastRevUs   = 0;

static volatile bool g_stepHigh = false;  // current STEP pin state

AsyncWebServer server(80);

// ══════════════════════════════════════════════════════════════════════════════
//  Interrupt service routines
// ══════════════════════════════════════════════════════════════════════════════

// Called at 2× step frequency — toggles STEP pin to produce square wave
void IRAM_ATTR stepTimerISR() {
    g_stepHigh = !g_stepHigh;
    digitalWrite(PIN_STEP, g_stepHigh ? HIGH : LOW);
}

// Called once per revolution (FALLING edge of Lichtschranke)
void IRAM_ATTR lichtschrankeISR() {
    uint32_t now = micros();
    uint32_t dt  = now - g_lastRevUs;
    if (dt < 50000UL) return;           // debounce: ignore pulses < 50 ms

    g_revCount++;
    if (g_lastRevUs > 0 && dt < 10000000UL) {   // valid period < 10 s
        g_measuredRpm = 60000000.0f / (float)dt;
    }
    g_lastRevUs = now;
}

// ══════════════════════════════════════════════════════════════════════════════
//  Motor control
// ══════════════════════════════════════════════════════════════════════════════

// Recalculate timer period from motorState.speed_rpm and (re)arm the alarm
void motorSetSpeed(uint32_t rpm) {
    rpm = constrain(rpm, RPM_MIN, RPM_MAX);
    motorState.speed_rpm = rpm;

    // step frequency [Hz] = RPM × µsteps/rev ÷ 60
    // half-period [µs]    = 500 000 ÷ step_Hz  (we toggle at 2× step_Hz)
    uint32_t stepHz      = (uint64_t)rpm * USTEPS_PER_REV / 60;
    uint32_t halfPeriodUs = 500000UL / stepHz;
    if (halfPeriodUs < 1) halfPeriodUs = 1;

    timerAlarmWrite(g_stepTimer, halfPeriodUs, true);
    if (motorState.running) timerAlarmEnable(g_stepTimer);
}

void motorStart() {
    // Reset counters
    g_revCount    = 0;
    g_measuredRpm = 0.0f;
    g_lastRevUs   = 0;
    g_stepHigh    = false;

    motorState.start_ms = millis();
    motorState.running  = true;

    // Set direction — hold for A4988 setup time before first step
    digitalWrite(PIN_DIR, motorState.direction == Direction::CW ? HIGH : LOW);
    delayMicroseconds(5);

    // Enable driver (active LOW)
    digitalWrite(PIN_EN, LOW);

    // Arm step timer
    motorSetSpeed(motorState.speed_rpm);
}

void motorStop() {
    timerAlarmDisable(g_stepTimer);
    digitalWrite(PIN_STEP, LOW);
    g_stepHigh = false;
    digitalWrite(PIN_EN, HIGH);   // de-energise coils
    motorState.running = false;
    Serial.println("[MOTOR] Stopped");
}

bool motorCheckDone() {
    if (!motorState.running) return false;
    switch (motorState.mode) {
        case RunMode::BY_REVOLUTIONS:
            return g_revCount >= motorState.target_revs;
        case RunMode::BY_TIMER:
            return motorElapsedSec() >= motorState.duration_sec;
        default:
            return false;
    }
}

uint32_t motorElapsedSec() {
    if (!motorState.running) return 0;
    return (millis() - motorState.start_ms) / 1000;
}

void motorSetup() {
    pinMode(PIN_STEP, OUTPUT);
    pinMode(PIN_DIR,  OUTPUT);
    pinMode(PIN_EN,   OUTPUT);
    digitalWrite(PIN_EN, HIGH);   // disabled at power-on

    // Lichtschranke: pullup, interrupt on FALLING edge
    pinMode(PIN_LICHT, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(PIN_LICHT), lichtschrankeISR, FALLING);

    // Hardware timer 0, prescaler 80 → 1 µs/tick
    g_stepTimer = timerBegin(0, 80, true);
    timerAttachInterrupt(g_stepTimer, &stepTimerISR, true);
    // Alarm pre-configured but NOT enabled until motorStart()
    timerAlarmWrite(g_stepTimer, 312, true);   // default 60 RPM, 1/8 step
}

// ══════════════════════════════════════════════════════════════════════════════
//  Embedded web UI
// ══════════════════════════════════════════════════════════════════════════════
static const char INDEX_HTML[] PROGMEM = R"HTMLEOF(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Ball Mill</title>
<style>
*{box-sizing:border-box;margin:0;padding:0}
:root{
  --bg:#07090f;--card:rgba(255,255,255,.04);--border:rgba(255,255,255,.09);
  --accent:#cc0018;--green:#00e87a;--red:#ff1a33;
  --text:#c4d4ee;--dim:#405070;--dim2:#253040;
}
body{font-family:'Segoe UI',system-ui,sans-serif;background:var(--bg);color:var(--text);
  min-height:100vh;padding:1.4rem 1rem 4rem;max-width:460px;margin:auto}

/* ── header ──────────────────────────────────────── */
header{display:flex;justify-content:space-between;align-items:center;margin-bottom:1.8rem}
.logo{font-size:1.1rem;font-weight:700;letter-spacing:4px;text-transform:uppercase;
  background:linear-gradient(90deg,var(--accent),var(--green));
  -webkit-background-clip:text;-webkit-text-fill-color:transparent}
.badge{display:flex;align-items:center;gap:.45rem;font-size:.78rem;color:var(--dim)}
.dot{width:9px;height:9px;border-radius:50%;background:#333;flex-shrink:0}
.dot.on {background:var(--green);box-shadow:0 0 8px var(--green);animation:blink 2s infinite}
.dot.run{background:var(--accent);box-shadow:0 0 8px var(--accent);animation:blink .8s infinite}
@keyframes blink{0%,100%{opacity:1}50%{opacity:.25}}

/* ── card ────────────────────────────────────────── */
.card{background:var(--card);border:1px solid var(--border);border-radius:18px;
  padding:1.4rem;margin-bottom:.9rem;backdrop-filter:blur(8px)}
.clabel{font-size:.68rem;letter-spacing:2px;color:var(--dim);text-transform:uppercase;margin-bottom:1rem}

/* ── gauge ───────────────────────────────────────── */
.gauge-wrap{display:flex;justify-content:center;margin-bottom:.5rem}
#arc{transition:stroke-dashoffset .3s ease}

/* ── slider + number input row ───────────────────── */
.row{display:flex;align-items:center;gap:.75rem}
input[type=range]{flex:1;-webkit-appearance:none;height:5px;
  background:var(--dim2);border-radius:3px;outline:none}
input[type=range]::-webkit-slider-thumb{-webkit-appearance:none;width:20px;height:20px;
  background:var(--accent);border-radius:50%;cursor:pointer;
  box-shadow:0 0 10px rgba(200,0,25,.45)}
.nbox{width:68px;background:rgba(255,255,255,.06);border:1px solid var(--border);
  border-radius:8px;color:var(--text);font-size:1rem;text-align:center;
  padding:.38rem .2rem;outline:none}
.nbox:focus{border-color:var(--accent)}
.nbox.wide{width:100%}
.unit{color:var(--dim);font-size:.85rem;flex-shrink:0}
.hms-row{display:flex;gap:.6rem;margin-top:.1rem}
.hms-col{display:flex;flex-direction:column;align-items:center;flex:1}
.hms-lbl{font-size:.72rem;color:var(--dim);margin-top:.25rem;letter-spacing:1px}

/* ── direction toggle ────────────────────────────── */
.dir-card{display:flex;align-items:center;justify-content:space-between;padding:.75rem 1.4rem}
.dir-card .clabel{margin:0}
.dir-btn{display:inline-flex;align-items:center;gap:.35rem;padding:.45rem .9rem;
  background:rgba(200,0,25,.1);border:1px solid var(--accent);
  border-radius:9px;color:var(--accent);font-size:1.1rem;font-weight:700;
  cursor:pointer;transition:all .18s;letter-spacing:1px}
.dir-btn:disabled{opacity:.35;cursor:not-allowed}
.dir-btn:hover:not(:disabled){background:rgba(200,0,25,.22)}

/* ── mode tabs ───────────────────────────────────── */
.tabs{display:flex;gap:.45rem;margin-bottom:1.1rem}
.tab{flex:1;padding:.55rem .25rem;background:rgba(255,255,255,.03);
  border:1px solid var(--border);color:var(--dim);
  border-radius:9px;font-size:.73rem;cursor:pointer;transition:all .18s;line-height:1.3}
.tab.on{background:rgba(200,0,25,.12);border-color:var(--accent);color:var(--accent)}
.panel{display:none}.panel.vis{display:block}
.hint{color:var(--dim);font-size:.88rem;line-height:1.5}
.field{margin-bottom:.9rem}
.field label{display:block;font-size:.78rem;color:var(--dim);margin-bottom:.38rem}

/* ── progress (5 segments = 5 LEDs) ─────────────── */
.prog-wrap{margin-top:.6rem}
.prog-head{display:flex;justify-content:space-between;font-size:.78rem;color:var(--dim);margin-bottom:.4rem}
.seg-bar{display:flex;gap:4px}
.seg{flex:1;height:9px;background:var(--dim2);border-radius:3px;transition:opacity .35s}

/* ── toast notification ──────────────────────────── */
.toast{position:fixed;bottom:2rem;left:50%;transform:translateX(-50%) translateY(150%);
  background:rgba(10,14,24,.93);border:1px solid var(--border);border-radius:12px;
  padding:.65rem 1.5rem;color:var(--text);font-size:.88rem;letter-spacing:1px;
  transition:transform .35s ease;pointer-events:none;white-space:nowrap;z-index:99}
.toast.show{transform:translateX(-50%) translateY(0)}

/* ── main button ─────────────────────────────────── */
#mainBtn{width:100%;padding:1.05rem;font-size:1.1rem;font-weight:700;
  letter-spacing:3px;border:none;border-radius:14px;cursor:pointer;
  transition:all .2s;margin-bottom:.9rem}
#mainBtn.go{background:linear-gradient(135deg,#8b0010,#cc0018);color:#fff;
  box-shadow:0 4px 22px rgba(200,0,25,.35)}
#mainBtn.stop{background:linear-gradient(135deg,#bb1a2e,#ff3d55);color:#fff;
  box-shadow:0 4px 22px rgba(255,50,80,.35)}
#mainBtn:active{transform:scale(.97)}

/* ── live stats grid ─────────────────────────────── */
.sgrid{display:grid;grid-template-columns:1fr 1fr 1fr;gap:.6rem}
.stat{background:rgba(255,255,255,.03);border:1px solid rgba(255,255,255,.06);
  border-radius:11px;padding:.85rem .5rem;text-align:center}
.sv{font-size:1.45rem;font-weight:700;color:var(--accent)}
.sl{font-size:.62rem;letter-spacing:1px;color:var(--dim);margin-top:.18rem;text-transform:uppercase}
</style>
</head>
<body>

<header>
  <div class="logo">&#9881; Ball Mill</div>
  <div class="badge">
    <div class="dot on" id="dot"></div>
    <span id="badge">Online</span>
  </div>
</header>

<!-- ── Speed ───────────────────────────────────────────────────── -->
<div class="card">
  <div class="clabel">Speed</div>
  <div class="gauge-wrap">
    <svg viewBox="0 0 220 132" width="100%" style="max-width:260px">
      <defs>
        <linearGradient id="gg" x1="0%" y1="0%" x2="100%" y2="0%">
          <stop offset="0%" stop-color="#cc0018"/>
          <stop offset="100%" stop-color="#ff5500"/>
        </linearGradient>
      </defs>
      <!-- bg arc: centre (110,112) r=85, from 210° to 330° = 240° sweep -->
      <path d="M22,112 A88,88 0 1,1 198,112"
            fill="none" stroke="#141e30" stroke-width="14" stroke-linecap="round"/>
      <path id="arc" d="M22,112 A88,88 0 1,1 198,112"
            fill="none" stroke="url(#gg)" stroke-width="14" stroke-linecap="round"
            stroke-dasharray="277" stroke-dashoffset="277"/>
      <text id="rpmVal" x="110" y="96" text-anchor="middle"
            fill="#ddeeff" font-size="40" font-weight="700"
            font-family="'Segoe UI',sans-serif">60</text>
      <text x="110" y="116" text-anchor="middle"
            fill="#405070" font-size="12"
            font-family="'Segoe UI',sans-serif">RPM TARGET</text>
    </svg>
  </div>
  <div class="row">
    <input type="range" id="sld" min="5" max="300" value="60">
    <input class="nbox" type="number" id="rpmBox" min="5" max="300" value="60">
    <span class="unit">rpm</span>
  </div>
</div>

<!-- ── Direction ───────────────────────────────────────────────── -->
<div class="card dir-card">
  <div class="clabel">Direction</div>
  <button class="dir-btn" id="dirBtn" onclick="toggleDir()">
    <span id="dirIcon">&#8635;</span>&nbsp;<span id="dirTxt">CW</span>
  </button>
</div>

<!-- ── Run mode ─────────────────────────────────────────────────── -->
<div class="card">
  <div class="clabel">Run Mode</div>
  <div class="tabs">
    <button class="tab on" id="t0" onclick="setMode('CONTINUOUS')">&#8734;<br>Continuous</button>
    <button class="tab"    id="t1" onclick="setMode('BY_REVOLUTIONS')">&#8635;<br>Revolutions</button>
    <button class="tab"    id="t2" onclick="setMode('BY_TIMER')">&#9201;<br>Timer</button>
  </div>

  <div class="panel vis" id="pCONTINUOUS">
    <p class="hint">Runs until manually stopped.</p>
  </div>

  <div class="panel" id="pBY_REVOLUTIONS">
    <div class="field">
      <label>Target revolutions (detected by Lichtschranke)</label>
      <input class="nbox wide" type="number" id="tRevs" min="1" value="100" oninput="syncParams()">
    </div>
    <div class="prog-wrap">
      <div class="prog-head"><span id="rLabel">0 / 100 rev</span><span id="rPct">0%</span></div>
      <div class="seg-bar">
        <div class="seg" id="rS0"></div><div class="seg" id="rS1"></div>
        <div class="seg" id="rS2"></div><div class="seg" id="rS3"></div>
        <div class="seg" id="rS4"></div>
      </div>
    </div>
  </div>

  <div class="panel" id="pBY_TIMER">
    <div class="field">
      <label>Duration</label>
      <div class="hms-row">
        <div class="hms-col">
          <input class="nbox" type="number" id="tH" min="0" max="99" value="1" oninput="syncParams()">
          <div class="hms-lbl">hours</div>
        </div>
        <div class="hms-col">
          <input class="nbox" type="number" id="tM" min="0" max="59" value="0" oninput="syncParams()">
          <div class="hms-lbl">min</div>
        </div>
        <div class="hms-col">
          <input class="nbox" type="number" id="tS" min="0" max="59" value="0" oninput="syncParams()">
          <div class="hms-lbl">sec</div>
        </div>
      </div>
    </div>
    <div class="prog-wrap">
      <div class="prog-head"><span id="tLabel">0:00 / 1:00:00</span><span id="tPct">0%</span></div>
      <div class="seg-bar">
        <div class="seg" id="tS0"></div><div class="seg" id="tS1"></div>
        <div class="seg" id="tS2"></div><div class="seg" id="tS3"></div>
        <div class="seg" id="tS4"></div>
      </div>
    </div>
  </div>
</div>

<!-- ── Control button ───────────────────────────────────────────── -->
<button id="mainBtn" class="go" onclick="toggleRun()">START</button>

<!-- ── Live data ────────────────────────────────────────────────── -->
<div class="card">
  <div class="clabel">Live Data</div>
  <div class="sgrid">
    <div class="stat"><div class="sv" id="lRpm">&#8212;</div><div class="sl">Meas. RPM</div></div>
    <div class="stat"><div class="sv" id="lRev">0</div><div class="sl">Revolutions</div></div>
    <div class="stat"><div class="sv" id="lTim">0:00</div><div class="sl">Elapsed</div></div>
  </div>
</div>

<div id="toast" class="toast"></div>

<script>
// ── State ─────────────────────────────────────────────────────────
const S = {running:false,speed_rpm:60,direction:'CW',
           mode:'CONTINUOUS',target_revs:100,duration_sec:3600};

// ── Gauge arc (path length ≈ 277 for the semicircle used) ─────────
const ARC = 277;
const arcEl   = document.getElementById('arc');
const rpmVal  = document.getElementById('rpmVal');

function setGauge(rpm) {
  const f = Math.max(0, Math.min(1, (rpm - 5) / 295));
  arcEl.setAttribute('stroke-dashoffset', (ARC*(1-f)).toFixed(1));
  rpmVal.textContent = rpm;
}

// ── Speed controls ────────────────────────────────────────────────
const sld    = document.getElementById('sld');
const rpmBox = document.getElementById('rpmBox');
let dTimer;

sld.oninput = () => {
  S.speed_rpm = +sld.value;
  rpmBox.value = S.speed_rpm;
  setGauge(S.speed_rpm);
  clearTimeout(dTimer); dTimer = setTimeout(push, 180);
};
rpmBox.onchange = () => {
  let v = Math.min(300, Math.max(5, +rpmBox.value || 5));
  S.speed_rpm = v; rpmBox.value = v; sld.value = v;
  setGauge(v); push();
};

// ── Direction ─────────────────────────────────────────────────────
function toggleDir() {
  if (S.running) return;
  S.direction = S.direction === 'CW' ? 'CCW' : 'CW';
  document.getElementById('dirIcon').textContent = S.direction === 'CW' ? '\u21BB' : '\u21BA';
  document.getElementById('dirTxt').textContent  = S.direction;
  push();
}

// ── Mode tabs ─────────────────────────────────────────────────────
function setMode(m) {
  S.mode = m;
  ['CONTINUOUS','BY_REVOLUTIONS','BY_TIMER'].forEach((x,i)=>{
    document.getElementById('t'+i).classList.toggle('on', x===m);
    const p = document.getElementById('p'+x);
    p.classList.toggle('vis', x===m);
  });
  push();
}

// ── Mode parameters ───────────────────────────────────────────────
function syncParams() {
  S.target_revs = +document.getElementById('tRevs').value || 100;
  const h = +document.getElementById('tH').value || 0;
  const m = +document.getElementById('tM').value || 0;
  const s = +document.getElementById('tS').value || 0;
  S.duration_sec = (h*3600 + m*60 + s) || 60;
  clearTimeout(dTimer); dTimer = setTimeout(push, 300);
}

// ── Start / Stop ──────────────────────────────────────────────────
function toggleRun() {
  S.running = !S.running;
  if (!S.running) showToast('Motor stopped');
  applyRunUI();
  push();
}
function applyRunUI() {
  const btn = document.getElementById('mainBtn');
  btn.textContent = S.running ? 'STOP' : 'START';
  btn.className   = S.running ? 'stop' : 'go';
  document.getElementById('dot').className   = 'dot '+(S.running?'run':'on');
  document.getElementById('badge').textContent = S.running ? 'Running' : 'Online';
  // Lock direction while running
  document.getElementById('dirBtn').disabled = S.running;
}

// ── Helpers ───────────────────────────────────────────────────────
function fmt(s) {
  const h=Math.floor(s/3600),m=Math.floor(s%3600/60),sc=s%60;
  return (h?h+':'+String(m).padStart(2,'0'):m)+':'+String(sc).padStart(2,'0');
}

// Segment bar — mirrors the 5-LED physical bar (partial fill via opacity)
function updateSegs(pfx, frac) {
  const f = Math.min(1, Math.max(0, frac)) * 5;
  for (let i = 0; i < 5; i++) {
    const el = document.getElementById(pfx+'S'+i);
    if (i+1 <= f)   { el.style.background='linear-gradient(90deg,#cc0018,#ff5500)'; el.style.opacity='1'; }
    else if (i < f) { el.style.background='linear-gradient(90deg,#cc0018,#ff5500)'; el.style.opacity=(f-i).toFixed(2); }
    else            { el.style.background='var(--dim2)'; el.style.opacity='1'; }
  }
}

// Toast notification
let _toastTmr;
function showToast(msg) {
  const el = document.getElementById('toast');
  el.textContent = msg;
  el.classList.add('show');
  clearTimeout(_toastTmr);
  _toastTmr = setTimeout(()=>el.classList.remove('show'), 3000);
}

function push() {
  fetch('/api/control',{method:'POST',
    headers:{'Content-Type':'application/json'},
    body:JSON.stringify(S)}).catch(()=>{});
}

// ── Poll server every second ──────────────────────────────────────
function poll() {
  fetch('/api/status').then(r=>r.json()).then(d=>{
    // server may auto-stop (timer / rev target reached)
    if (S.running && !d.running) {
      let msg = 'Motor stopped';
      if (S.mode==='BY_REVOLUTIONS' && d.rev_count >= S.target_revs) msg = 'Target reached \u2713';
      else if (S.mode==='BY_TIMER' && d.elapsed_sec >= S.duration_sec - 1) msg = 'Timer complete \u2713';
      showToast(msg);
    }
    if (S.running !== d.running) { S.running = d.running; applyRunUI(); }

    // live stats
    document.getElementById('lRpm').textContent = d.measured_rpm>0.5
      ? d.measured_rpm.toFixed(1) : '&#8212;';
    document.getElementById('lRev').textContent = d.rev_count;
    document.getElementById('lTim').textContent = fmt(d.elapsed_sec);

    // progress — BY_REVOLUTIONS
    if (S.mode==='BY_REVOLUTIONS' && S.target_revs>0) {
      const frac = d.rev_count/S.target_revs;
      updateSegs('r', frac);
      document.getElementById('rLabel').textContent = d.rev_count+' / '+S.target_revs+' rev';
      document.getElementById('rPct').textContent   = Math.min(100,Math.round(frac*100))+'%';
    }
    // progress — BY_TIMER
    if (S.mode==='BY_TIMER' && S.duration_sec>0) {
      const frac = d.elapsed_sec/S.duration_sec;
      updateSegs('t', frac);
      document.getElementById('tLabel').textContent = fmt(d.elapsed_sec)+' / '+fmt(S.duration_sec);
      document.getElementById('tPct').textContent   = Math.min(100,Math.round(frac*100))+'%';
    }
  }).catch(()=>{});
}
setInterval(poll, 1000);

// ── Init ──────────────────────────────────────────────────────────
setGauge(60);
setMode('CONTINUOUS');
poll();
</script>
</body>
</html>
)HTMLEOF";

// ══════════════════════════════════════════════════════════════════════════════
//  WiFi
// ══════════════════════════════════════════════════════════════════════════════
static void wifiConnect() {
    pinMode(PIN_ONBOARD_LED, OUTPUT);
    digitalWrite(PIN_ONBOARD_LED, LOW);

    Serial.printf("\nConnecting to %s", WIFI_SSID);
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    uint8_t tries = 0;
    while (WiFi.status() != WL_CONNECTED && tries < 30) {
        ledsWifiConnecting(tries);                  // amber blink on LED 0
        digitalWrite(PIN_ONBOARD_LED, tries & 1);   // onboard LED blink
        delay(500); Serial.print('.'); tries++;
    }
    if (WiFi.status() == WL_CONNECTED) {
        digitalWrite(PIN_ONBOARD_LED, HIGH);         // solid = connected
        Serial.printf("\nConnected — http://%s\n", WiFi.localIP().toString().c_str());
    } else {
        digitalWrite(PIN_ONBOARD_LED, LOW);
        Serial.println("\nWiFi failed — rebooting in 5 s");
        delay(5000); ESP.restart();
    }
}

// ══════════════════════════════════════════════════════════════════════════════
//  API handlers
// ══════════════════════════════════════════════════════════════════════════════
static void handleRoot(AsyncWebServerRequest *req) {
    req->send(200, "text/html", INDEX_HTML);
}

static void handleStatus(AsyncWebServerRequest *req) {
    StaticJsonDocument<192> doc;
    doc["running"]      = motorState.running;
    doc["speed_rpm"]    = motorState.speed_rpm;
    doc["direction"]    = (motorState.direction == Direction::CW) ? "CW" : "CCW";
    doc["mode"]         = (int)motorState.mode;
    doc["target_revs"]  = motorState.target_revs;
    doc["duration_sec"] = motorState.duration_sec;
    doc["rev_count"]    = (uint32_t)g_revCount;
    doc["elapsed_sec"]  = motorElapsedSec();
    doc["measured_rpm"] = round(g_measuredRpm * 10.0f) / 10.0f;

    String body; serializeJson(doc, body);
    req->send(200, "application/json", body);
}

static void handleControl(AsyncWebServerRequest *req,
                           uint8_t *data, size_t len, size_t, size_t) {
    StaticJsonDocument<256> doc;
    if (deserializeJson(doc, data, len)) {
        req->send(400, "application/json", "{\"error\":\"bad json\"}"); return;
    }

    bool  wantRunning = doc["running"]   | motorState.running;
    auto  newRpm      = (uint32_t)(doc["speed_rpm"] | (int)motorState.speed_rpm);
    const char* dir   = doc["direction"] | "";

    // Update non-locked parameters
    motorState.target_revs  = doc["target_revs"]  | motorState.target_revs;
    motorState.duration_sec = doc["duration_sec"] | motorState.duration_sec;
    // Mode is sent as a string from JS — parse explicitly (numeric cast silently fails)
    {
        const char* modeStr = doc["mode"] | "";
        if      (strcmp(modeStr, "BY_REVOLUTIONS") == 0) motorState.mode = RunMode::BY_REVOLUTIONS;
        else if (strcmp(modeStr, "BY_TIMER")       == 0) motorState.mode = RunMode::BY_TIMER;
        else if (strcmp(modeStr, "CONTINUOUS")     == 0) motorState.mode = RunMode::CONTINUOUS;
    }

    // Direction only changeable while stopped
    if (!motorState.running) {
        if      (strcmp(dir,"CW")  == 0) motorState.direction = Direction::CW;
        else if (strcmp(dir,"CCW") == 0) motorState.direction = Direction::CCW;
    }

    // Speed: apply immediately if running
    if (newRpm != motorState.speed_rpm) {
        motorSetSpeed(newRpm);
    }

    // Start / stop transitions
    if (wantRunning && !motorState.running) { motorStart(); discordOnStart(); }
    else if (!wantRunning && motorState.running) motorStop();

    req->send(200, "application/json", "{\"ok\":true}");
}

// ══════════════════════════════════════════════════════════════════════════════
//  Setup & loop
// ══════════════════════════════════════════════════════════════════════════════
void setup() {
    Serial.begin(115200);
    ledsSetup();      // LEDs on before WiFi so the spinner shows during connect
    motorSetup();
    wifiConnect();

    // NTP time sync — needed for accurate Discord finish-time estimates
    configTime(0, 0, "pool.ntp.org", "time.nist.gov");
    setenv("TZ", "CET-1CEST,M3.5.0,M10.5.0/3", 1);  // Central European Time + DST
    tzset();
    {
        struct tm ti; uint8_t n = 8;
        while (!getLocalTime(&ti) && n--) delay(500);
        char buf[12]; strftime(buf, sizeof(buf), "%H:%M:%S", &ti);
        Serial.printf("Time: %s\n", buf);
    }

    discordOnBoot(WiFi.localIP().toString());

    server.on("/",            HTTP_GET,  handleRoot);
    server.on("/api/status",  HTTP_GET,  handleStatus);
    server.on("/api/control", HTTP_POST,
        [](AsyncWebServerRequest *req){},
        nullptr, handleControl);
    server.onNotFound([](AsyncWebServerRequest *req){
        req->send(404, "text/plain", "Not found");
    });
    server.begin();
    Serial.println("Server ready.");
}

void loop() {
    // ── LED update — runs every iteration for smooth ~50 fps animation ───────
    ledsUpdate();

    // ── Onboard LED: solid = WiFi connected, rapid blink = disconnected ───────
    {
        static uint32_t wifiLedMs = 0;
        static bool     wifiLedOn = false;
        uint32_t n = millis();
        if (WiFi.status() == WL_CONNECTED) {
            if (!wifiLedOn) { wifiLedOn = true; digitalWrite(PIN_ONBOARD_LED, HIGH); }
        } else if (n - wifiLedMs >= 200) {
            wifiLedMs = n; wifiLedOn = !wifiLedOn;
            digitalWrite(PIN_ONBOARD_LED, wifiLedOn ? HIGH : LOW);
        }
    }

    // ── Slower checks every 500 ms ────────────────────────────────────────────
    static uint32_t lastSlowMs = 0;
    static uint32_t lastWifiOk = 0;
    uint32_t now = millis();

    if (now - lastSlowMs >= 500) {
        lastSlowMs = now;

        // WiFi watchdog
        if (WiFi.status() == WL_CONNECTED) {
            lastWifiOk = now;
        } else if (now - lastWifiOk > 10000 && motorState.running) {
            Serial.println("[SAFETY] WiFi lost — stopping motor");
            motorStop();
        }

        // Run-mode completion
        if (motorCheckDone()) {
            uint32_t elapsed = motorElapsedSec();
            uint32_t revs    = (uint32_t)g_revCount;
            Serial.printf("[DONE] Mode %d — rev=%lu elapsed=%lus\n",
                          (int)motorState.mode, (unsigned long)revs, (unsigned long)elapsed);
            discordOnFinish(elapsed, revs);
            motorStop();
        }

        // Decay measured RPM if no Lichtschranke pulse for 3 s
        if (!motorState.running || micros() - g_lastRevUs > 3000000UL)
            g_measuredRpm = 0.0f;
    }

    delay(20);   // ~50 fps for LED animations
}

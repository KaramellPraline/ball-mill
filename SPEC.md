# Ball Mill Control System — Technical Specification

**Version:** 1.0  
**Date:** 2026-04-17  
**Author:** Florian  

---

## Table of Contents

1. [Project Overview](#1-project-overview)
2. [Architecture Overview](#2-architecture-overview)
3. [Android App](#3-android-app)
   - 3.1 [Tech Stack](#31-tech-stack)
   - 3.2 [Screen & UI Structure](#32-screen--ui-structure)
   - 3.3 [Run Modes](#33-run-modes)
   - 3.4 [Presets](#34-presets)
   - 3.5 [Runtime Adjustment Panel](#35-runtime-adjustment-panel)
   - 3.6 [Notifications](#36-notifications)
   - 3.7 [MVVM Architecture & Data Flow](#37-mvvm-architecture--data-flow)
4. [Connection System](#4-connection-system)
   - 4.1 [BLE](#41-ble)
   - 4.2 [WiFi / HTTP + WebSocket](#42-wifi--http--websocket)
   - 4.3 [WiFi Config Modal](#43-wifi-config-modal)
   - 4.4 [Connection Fallback Logic](#44-connection-fallback-logic)
5. [Communication Protocol](#5-communication-protocol)
   - 5.1 [REST API (WiFi)](#51-rest-api-wifi)
   - 5.2 [WebSocket Telemetry](#52-websocket-telemetry)
   - 5.3 [BLE Protocol](#53-ble-protocol)
6. [ESP32 Firmware](#6-esp32-firmware)
   - 6.1 [Tech Stack](#61-tech-stack)
   - 6.2 [State Machine](#62-state-machine)
   - 6.3 [WiFi & Server](#63-wifi--server)
   - 6.4 [BLE Service](#64-ble-service)
   - 6.5 [Motor Control](#65-motor-control)
   - 6.6 [Hall Effect Sensor](#66-hall-effect-sensor)
   - 6.7 [Alignment Routine](#67-alignment-routine)
   - 6.8 [Error Handling & Watchdog](#68-error-handling--watchdog)
7. [Data Flow Diagram](#7-data-flow-diagram)
8. [Performance Targets](#8-performance-targets)
9. [File & Module Structure](#9-file--module-structure)
10. [Version History](#10-version-history)

---

 ## 1. Project Overview

A wireless control system for a laboratory ball mill consisting of two components:

| Component | Role |
|-----------|------|
| Android App | User interface, configuration, live telemetry display |
| ESP32 Firmware | Motor control, sensor reading, WiFi/BLE server |

**Primary communication:** WiFi (HTTP REST + WebSocket)  
**Fallback / setup:** BLE  

The system supports three automated run modes (Time, Rotations, Manual) plus saved Presets, live runtime adjustments, Hall-sensor-based revolution counting, and precise drum alignment on stop.

---

## 2. Architecture Overview

```
┌──────────────────────────────────────────────────────────┐
│                     Android App                          │
│                                                          │
│  ┌─────────────┐  ┌──────────────┐  ┌────────────────┐  │
│  │  Compose UI │  │  ViewModels  │  │  Repositories  │  │
│  └──────┬──────┘  └──────┬───────┘  └───────┬────────┘  │
│         └────────────────┴──────────────────┘            │
│                          │                               │
│          ┌───────────────┼───────────────┐               │
│          │               │               │               │
│   BLEManager     WebSocketClient    RestClient           │
└──────────┬───────────────┬───────────────┬───────────────┘
           │ BLE           │ WS            │ HTTP
           │               │               │
┌──────────▼───────────────▼───────────────▼───────────────┐
│                       ESP32                               │
│                                                           │
│  ┌──────────────┐  ┌──────────────┐  ┌───────────────┐   │
│  │  BLE Service │  │  WiFi Server │  │  State Machine│   │
│  └──────────────┘  │  (REST + WS) │  └───────┬───────┘   │
│                    └──────────────┘           │           │
│                                    ┌──────────▼────────┐  │
│                                    │   Motor Control   │  │
│                                    │   Hall Sensor ISR │  │
│                                    └───────────────────┘  │
└───────────────────────────────────────────────────────────┘
```

---

## 3. Android App

### 3.1 Tech Stack

| Layer | Technology |
|-------|-----------|
| Language | Kotlin |
| UI | Jetpack Compose |
| Architecture | MVVM |
| Async | Coroutines + Flow |
| HTTP | Ktor Client or OkHttp |
| WebSocket | OkHttp WebSocket |
| BLE | Android BLE API |
| Local Storage | DataStore (presets) |
| Notifications | NotificationManager / NotificationCompat |

---

### 3.2 Screen & UI Structure

#### Main Screen Layout (top to bottom)

```
┌──────────────────────────────────┐
│ Header                           │
│  "Ball Mill"   [BLE] [WiFi] [●]  │
├──────────────────────────────────┤
│ Status Card                      │
│  Elapsed:  00:00:00              │
│  Revs:     0                     │
│  RPM:      0                     │
├──────────────────────────────────┤
│ Run Mode Tabs                    │
│  [Time] [Rotations] [Manual] [Presets] │
│  (collapsed while machine is running or paused)        │
├──────────────────────────────────┤
│ Mode Configuration               │
│  (content changes per tab)       │
│  RPM Slider ──────────────       │
│  Drum: [A ▼]                     │
│  (mode-specific inputs)          │
├──────────────────────────────────┤
│ ▶ Change on Runtime  (collapsed) │
├──────────────────────────────────┤
│ [  START  ]  [ PAUSE ]  [ STOP ] │
└──────────────────────────────────┘
```

#### Header Elements

| Element | Description |
|---------|-------------|
| BLE button | Triggers BLE scan + connection dialog |
| WiFi button | Opens WiFi Config Modal |
| Status indicator | Pill badge: `Running` (green) / `Paused` (amber) / `Stopped` (grey) |

#### Status Card

| Field | Format | Source |
|-------|--------|--------|
| Elapsed Time | `HH:MM:SS` | WebSocket `time` field (seconds → formatted), stable across pause/resume |
| Revolutions | Integer | WebSocket `revolutions` |
| RPM | Decimal (1 dp) | WebSocket `rpm` |

---

### 3.3 Run Modes

All modes share two common controls:

- **RPM Slider** — range TBD per hardware spec (e.g., 10–120 RPM)
- **Drum Dropdown** — options: A, B, C

#### Time Mode

| Input | Type | Notes |
|-------|------|-------|
| Hours | Integer field | |
| Minutes | Integer field | |

Value sent to ESP32: `(hours × 3600) + (minutes × 60)` seconds.  
No seconds input — seconds appear only in the elapsed time display.

#### Rotations Mode

| Input | Type |
|-------|------|
| Target revolutions | Integer field |

#### Manual Mode

No target input. Only RPM slider + Drum selector. Runs until STOP is pressed.

#### Presets Mode

Grid layout (2 columns). Each preset card displays:

| Field | Display |
|-------|---------|
| Name | Card title |
| Mode | Badge (Time / Rotations) |
| Value | e.g., "45 min" or "1200 rev" |
| RPM | e.g., "60 RPM" |
| Weight | e.g., "250 g" |
| Drum | e.g., "B" |
| Material | Text string |

Last grid item is an **"+ Add"** card that opens the Preset Creation Modal.

Tapping a preset card loads all its values into the active configuration. User still presses START to begin.

---

### 3.4 Presets

#### Storage

Presets are stored locally using Jetpack DataStore (JSON serialization). Optionally synced to ESP32 on save.

#### Preset Data Model

```kotlin
data class Preset(
    val id: String,           // UUID
    val name: String,
    val mode: RunMode,        // TIME | ROTATIONS
    val value: Int,           // seconds or rotations
    val rpm: Int,
    val weight: Int,          // grams
    val drum: Drum,           // A | B | C
    val material: String
)
```

#### Preset Creation Modal Fields

| Field | Input Type |
|-------|-----------|
| Name | Text field |
| Mode | Radio / Toggle (Time / Rotations) |
| Value | Integer (hours+minutes OR rotations depending on mode) |
| Weight | Integer field (grams) |
| Drum | Dropdown (A / B / C) |
| Material | Text field |
| RPM | Slider |

Save action: persist locally → optionally POST to `/presets` on ESP32.

---

### 3.5 Runtime Adjustment Panel

- Positioned below the mode configuration section.
- Collapsed by default; user taps to expand.
- **Auto-collapses when START is pressed.**

Expanded content varies by active mode:

| Active Mode | Available Controls |
|-------------|-------------------|
| Time | RPM Slider + remaining time adjustment (HH:MM) |
| Rotations | RPM Slider + target revolutions adjustment |
| Manual | RPM Slider only |

Changes are sent immediately via `POST /control/runtime_update`.

---

### 3.6 Notifications

Triggered on program completion (ESP32 sends `status: stopped` after alignment):

| Field | Value |
|-------|-------|
| Title | "Ball Mill Finished" |
| Body | Mode + value, e.g. "Time mode: 45 min completed" or "Preset 'Fine Grind': 1200 rotations" |

Optional notifications:

| Event | Title |
|-------|-------|
| Pause | "Ball Mill Paused" |
| Error / lost connection | "Ball Mill Error" |

Notifications use a dedicated `NotificationChannel` (Android 8+).  
The app must request `POST_NOTIFICATIONS` permission (Android 13+).

---

### 3.7 MVVM Architecture & Data Flow

```
UI (Composables)
     │  collectAsState()
     ▼
ViewModel  ←──── StateFlow / SharedFlow
     │
     ├── MillRepository
     │       ├── RestClient       (HTTP commands)
     │       ├── WebSocketClient  (live telemetry)
     │       └── BleManager       (fallback + setup)
     │
     └── PresetRepository
             └── DataStore
```

**Key ViewModels:**

| ViewModel | Responsibilities |
|-----------|----------------|
| `MillViewModel` | Active mode, RPM, drum, start/pause/stop commands, telemetry state |
| `ConnectionViewModel` | BLE scan/connect, WiFi config, connection state, fallback logic |
| `PresetViewModel` | CRUD for presets, DataStore read/write |

---

## 4. Connection System

### 4.1 BLE

Used for:
1. Initial device discovery (scan by service UUID)
2. WiFi credential provisioning
3. Fallback control when WiFi is unavailable

**BLE Service UUID:** (assign project-specific UUID, e.g. `12345678-1234-1234-1234-1234567890AB`)

**Characteristics:**

| Characteristic | UUID | Properties | Purpose |
|---------------|------|-----------|---------|
| `CMD` | `...01` | Write | Send commands (JSON) |
| `TELEMETRY` | `...02` | Notify | Receive telemetry |
| `WIFI_CONFIG` | `...03` | Write | Send SSID + password |
| `WIFI_STATUS` | `...04` | Notify | Receive IP / status |

---

### 4.2 WiFi / HTTP + WebSocket

Primary communication once WiFi is configured.

- Base URL: `http://<ip>`
- WebSocket: `ws://<ip>/ws`
- No authentication in v1 (local network assumed safe)

---

### 4.3 WiFi Config Modal

Opened via the WiFi button in the header.

Fields:
- SSID (text input)
- Password (password input, toggle visibility)
- CONNECT button

Flow:
1. App sends credentials via BLE `WIFI_CONFIG` characteristic.
2. ESP32 attempts connection, notifies result on `WIFI_STATUS`.
3. On success: modal displays assigned IP and a tappable link `http://<ip>`.
4. App stores IP in DataStore for future sessions.

---

### 4.4 Connection Fallback Logic

```
App starts
   │
   ▼
Saved IP present?
   ├── YES → attempt WebSocket connect
   │           ├── Success → WiFi mode (primary)
   │           └── Fail    → scan BLE
   └── NO  → scan BLE
                 ├── Found → WiFi setup flow OR BLE-only mode
                 └── None  → show "No device found" banner, disable START
```

If WiFi drops during a session:
- App detects WebSocket disconnect.
- Attempts BLE reconnect automatically.
- Shows banner: "WiFi lost — using BLE fallback".
- START remains available if BLE is connected.

---

## 5. Communication Protocol

All messages are UTF-8 JSON.

---

### 5.1 REST API (WiFi)

#### POST `/control/config`

Set run configuration. Must be called before START (or combined with start).

```json
{
  "mode": "time | rotations | manual",
  "value": 2700,
  "rpm": 60,
  "drum": "A",
  "weight": 250,
  "material": "quartz"
}
```

| Field | Type | Notes |
|-------|------|-------|
| `mode` | string | `"time"`, `"rotations"`, or `"manual"` |
| `value` | integer | seconds (time mode) or revolution count (rotations mode); ignored for manual |
| `rpm` | integer | target RPM |
| `drum` | string | `"A"`, `"B"`, or `"C"` |
| `weight` | integer | grams |
| `material` | string | free text |

#### POST `/control/start`

No body. Transitions ESP32 to RUNNING.

#### POST `/control/pause`

No body. Transitions to PAUSED.

#### POST `/control/stop`

No body. Transitions to ALIGNING → IDLE.

#### POST `/control/runtime_update`

Adjust parameters while running. All fields optional.

```json
{
  "rpm": 75,
  "value": 1800
}
```

---

### 5.2 WebSocket Telemetry

Endpoint: `ws://<ip>/ws`  
Update rate: 5–10 Hz

ESP32 → App message:

```json
{
  "time": 137,
  "revolutions": 842,
  "rpm": 60.3,
  "status": "running",
  "hall_rpm": 60.1,
  "hall_count": 842,
  "position": "aligned | unknown"
}
```

| Field | Type | Description |
|-------|------|-------------|
| `time` | integer | Elapsed seconds since last START; reported consistently even after pause/resume |
| `revolutions` | integer | Total Hall pulses since START |
| `rpm` | float | Commanded / filtered RPM |
| `status` | string | `"running"`, `"paused"`, `"stopped"`, `"aligning"` |
| `hall_rpm` | float | RPM calculated from Hall sensor interval |
| `hall_count` | integer | Raw Hall pulse count |
| `position` | string | `"aligned"` after successful home stop; `"unknown"` otherwise |

---

### 5.3 BLE Protocol

Minimal JSON for fallback / low-bandwidth use.

**App → ESP32 (CMD characteristic):**

```json
{ "cmd": "start" }
{ "cmd": "stop" }
{ "cmd": "pause" }
{ "cmd": "set_rpm", "value": 60 }
{ "cmd": "config", "mode": "time", "value": 2700, "rpm": 60, "drum": "A" }
```

**ESP32 → App (TELEMETRY notify):**

```json
{ "t": 137, "r": 842, "rpm": 60.3, "s": "running" }
```

| Key | Full name | Type |
|-----|-----------|------|
| `t` | time (seconds elapsed) | integer |
| `r` | revolutions | integer |
| `rpm` | current RPM | float |
| `s` | status | string |

---

## 6. ESP32 Firmware

### 6.1 Tech Stack

| Item | Choice |
|------|--------|
| Framework | Arduino (PlatformIO) or ESP-IDF |
| WiFi | ESP32 WiFi library |
| HTTP Server | ESPAsyncWebServer |
| WebSocket | ESPAsyncWebServer AsyncWebSocket |
| BLE | NimBLE-Arduino |
| Motor PWM | LEDC peripheral |
| Hall ISR | GPIO interrupt + IRAM_ATTR |

---

### 6.2 State Machine

```
                    ┌────────────────────────────────┐
                    │                                │
                    ▼                                │
   ┌──────┐  START  ┌─────────┐  PAUSE  ┌────────┐  │
   │ IDLE │────────▶│ RUNNING │────────▶│ PAUSED │  │
   └──────┘         └────┬────┘         └───┬────┘  │
      ▲                  │ STOP              │ STOP  │
      │                  ▼                  ▼        │
      │            ┌──────────┐                      │
      └────────────│ ALIGNING │──── hall home ───────┘
                   └──────────┘   (→ IDLE)
```

| Transition | Trigger | Action |
|-----------|---------|--------|
| IDLE → RUNNING | `POST /control/start` | Start motor at configured RPM; reset counters |
| RUNNING → PAUSED | `POST /control/pause` | Hold motor at 0 RPM |
| PAUSED → RUNNING | `POST /control/start` | Resume motor |
| ANY → ALIGNING | `POST /control/stop` OR target reached | Enter alignment routine |
| ALIGNING → IDLE | Hall home detected OR timeout | Cut motor power; set `position = aligned` |

**Auto-stop conditions:**
- Time mode: `elapsed >= value`
- Rotations mode: `hall_count >= value`
- Manual: only via explicit STOP command

---

### 6.3 WiFi & Server

**Startup sequence:**
1. Load saved WiFi credentials from NVS.
2. Attempt STA connection. If fail (or no credentials): start BLE for provisioning.
3. On WiFi connect: start HTTP + WebSocket server on port 80.
4. Broadcast IP via BLE `WIFI_STATUS` notify.

**REST routes:**

| Method | Path | Handler |
|--------|------|---------|
| POST | `/control/config` | `handleConfig()` |
| POST | `/control/start` | `handleStart()` |
| POST | `/control/pause` | `handlePause()` |
| POST | `/control/stop` | `handleStop()` |
| POST | `/control/runtime_update` | `handleRuntimeUpdate()` |
| GET | `/status` | Return current state JSON (polling fallback) |

**WebSocket:**
- Path: `/ws`
- Server pushes telemetry JSON at 100ms interval (10 Hz target).
- Handles `onConnect`, `onDisconnect`, `onMessage` (optional client→server commands over WS).

---

### 6.4 BLE Service

Runs concurrently with WiFi (NimBLE supports coexistence).

**Service:** `BALL_MILL_SERVICE_UUID`

**Characteristics:**

| Name | Properties | Purpose |
|------|-----------|---------|
| `CMD` | Write | Receive commands from app |
| `TELEMETRY` | Notify | Push compressed telemetry |
| `WIFI_CONFIG` | Write | Receive SSID + password JSON |
| `WIFI_STATUS` | Notify | Push IP address after connect |

**WiFi config payload (app → ESP32 over BLE):**
```json
{ "ssid": "MyNetwork", "password": "secret123" }
```

**WiFi status payload (ESP32 → app):**
```json
{ "ok": true, "ip": "192.168.1.42" }
```

---

### 6.5 Motor Control

- Motor driven via PWM using ESP32 LEDC.
- Direction GPIO for forward / reverse (future use).
- RPM target mapped to duty cycle via calibration table or linear approximation.
- Soft-start ramp: increment duty cycle gradually over ~1 second to avoid mechanical shock.
- Soft-stop: decrement duty cycle before alignment crawl.

**Relevant pins (example, adjust per schematic):**

| Signal | GPIO |
|--------|------|
| Motor PWM | 16 |
| Motor DIR | 17 |
| Hall Sensor | 18 |

---

### 6.6 Hall Effect Sensor

**Interrupt Service Routine (ISR):**

```
On rising edge of Hall GPIO:
  1. Increment hall_count
  2. Compute interval = current_time - last_pulse_time
  3. Update last_pulse_time
  4. hall_rpm = 60,000 / interval_ms   (or calibrated ratio)
  5. If state == ALIGNING: set alignment_flag = true
```

ISR must be placed in IRAM (`IRAM_ATTR`).

**RPM filtering:** Apply exponential moving average to smooth `hall_rpm`.

**Calibration ratio:** If drum has gear reduction or belt ratio `N`, then:  
`actual_drum_rpm = hall_rpm / N`

---

### 6.7 Alignment Routine

Triggered when state transitions to ALIGNING.

```
1. Ramp motor down to alignment_rpm (low, e.g. 10% of normal speed).
2. Set alignment_timeout = millis() + ALIGN_TIMEOUT_MS (e.g. 5000 ms).
3. Wait for Hall ISR to set alignment_flag.
4. On flag:
     - Cut motor PWM to 0.
     - State = IDLE.
     - position = "aligned".
     - Notify via WebSocket.
5. On timeout:
     - Cut motor PWM to 0.
     - State = IDLE.
     - position = "unknown".
     - Log error. Notify via WebSocket with error flag.
```

---

### 6.8 Error Handling & Watchdog

| Error Condition | Response |
|----------------|----------|
| WiFi disconnected | Continue running; BLE telemetry active; attempt reconnect every 10 s |
| Hall sensor silent >5 s during RUNNING | Set error flag; safe stop (no alignment) |
| Alignment timeout | Stop motor; state = IDLE; position = "unknown" |
| Overcurrent / thermal (future) | STOP immediately; error notification |

Hardware watchdog timer (WDT) enabled — main loop must yield regularly.

---

## 7. Data Flow Diagram

```
User Input (App)
      │
      ├─ Start/Stop/Pause ──────────────────────────────▶ POST /control/start|stop|pause
      ├─ Config (mode/RPM/drum) ────────────────────────▶ POST /control/config
      └─ Runtime tweak ─────────────────────────────────▶ POST /control/runtime_update

ESP32 Processing
      │
      ├─ State machine update
      ├─ Motor PWM adjustment
      └─ Hall ISR counting

Telemetry (ESP32 → App)
      └─ WebSocket push @ 10 Hz ────────────────────────▶ ViewModel.telemetryFlow
                                                                │
                                                   UI recompose (Status Card)
                                                   Notification trigger on stop
```

---

## 8. Performance Targets

| Metric | Target |
|--------|--------|
| Telemetry latency | < 200 ms end-to-end |
| UI update rate | 5–10 Hz |
| RPM measurement accuracy | ± 1 RPM via Hall sensor |
| Alignment precision | Within 1 Hall pulse of home |
| Alignment timeout | 5 000 ms |
| BLE telemetry rate | ~2 Hz (bandwidth limited) |
| WiFi reconnect attempt | Every 10 s |

---

## 9. File & Module Structure

### Android App

```
app/
├── ui/
│   ├── main/
│   │   ├── MainScreen.kt          # Root composable
│   │   ├── HeaderBar.kt
│   │   ├── StatusCard.kt
│   │   ├── RunModeTabs.kt
│   │   ├── ModeConfigPanel.kt     # Switches per tab
│   │   ├── RuntimeAdjustPanel.kt  # Collapsible section
│   │   └── ControlButtons.kt
│   ├── presets/
│   │   ├── PresetGrid.kt
│   │   └── PresetCreationModal.kt
│   └── connection/
│       └── WifiConfigModal.kt
├── viewmodel/
│   ├── MillViewModel.kt
│   ├── ConnectionViewModel.kt
│   └── PresetViewModel.kt
├── repository/
│   ├── MillRepository.kt
│   └── PresetRepository.kt
├── network/
│   ├── RestClient.kt
│   └── WebSocketClient.kt
├── ble/
│   └── BleManager.kt
├── notifications/
│   └── NotificationHelper.kt
└── model/
    ├── Preset.kt
    ├── RunMode.kt
    ├── Drum.kt
    └── TelemetryState.kt
```

### ESP32 Firmware

```
src/
├── main.cpp                  # Setup + loop
├── wifi_manager.cpp/.h       # WiFi connect, NVS credential storage
├── server.cpp/.h             # ESPAsyncWebServer REST + WS handlers
├── ble_service.cpp/.h        # NimBLE service, characteristics, callbacks
├── motor.cpp/.h              # LEDC PWM, ramp, direction, setTargetDuty
├── hall_sensor.cpp/.h        # ISR, RPM calc, alignment flag
├── state_machine.cpp/.h      # IDLE/RUNNING/PAUSED/ALIGNING + PID integration
├── telemetry.cpp/.h          # Build + push WebSocket / BLE JSON (incl. power)
├── pid_controller.cpp/.h     # Discrete PID with anti-windup
├── power_monitor.cpp/.h      # INA226 I2C driver (graceful if absent)
├── led_control.cpp/.h        # Onboard LED + strip MOSFET (LEDC ch 1)
└── config.h                  # Pin defs, UUIDs, tuning constants
```

---

## 10. Hardware Wiring — V2

### Motor: 5840-31ZY (12 V, 160 RPM gearmotor with encoder)

```
Motor driver (H-bridge / MOSFET driver)
  PWM input  ← ESP32 GPIO 16  (LEDC channel 0, 5 kHz)
  DIR input  ← ESP32 GPIO 17  (HIGH = forward)
  Motor A    → Motor terminal +
  Motor B    → Motor terminal −
  Driver V+  ← 12 V supply
  Driver GND ← GND

Hall sensor (or encoder channel A)
  Signal     → ESP32 GPIO 18  (INPUT_PULLUP, interrupt RISING)
  VCC        ← 3.3 V
  GND        ← GND
```

### INA226 Power Monitor (I2C)

```
INA226 breakout board
  VCC  ← 3.3 V
  GND  ← GND
  SDA  → ESP32 GPIO 21  (I2C default SDA)
  SCL  → ESP32 GPIO 22  (I2C default SCL)
  IN+  → 12 V supply rail (before shunt, going to motor driver V+)
  IN−  → Motor driver V+ input (after shunt)

Shunt resistor: 0.1 Ω / 1 W between IN+ and IN−
  → Measures motor current up to ~3 A
  → I²C address: 0x40 (A0, A1 = GND)
```

### LED Strip (external, MOSFET-driven)

```
N-channel MOSFET (e.g. IRLZ44N or 2N7000)
  Gate   ← ESP32 GPIO 19 (via 100 Ω series resistor)  [LEDC ch 1, 1 kHz]
  Drain  → LED strip cathode (−)
  Source → GND

LED strip anode (+) → 12 V supply
Gate pull-down: 10 kΩ to GND (prevents floating gate on boot)
```

### Onboard LED

```
ESP32 GPIO 2  (built-in LED, active HIGH on most dev boards)
```

### Full GPIO Summary

| GPIO | Function             | Direction |
|------|----------------------|-----------|
| 2    | Onboard LED          | OUTPUT    |
| 16   | Motor PWM (LEDC 0)   | OUTPUT    |
| 17   | Motor DIR            | OUTPUT    |
| 18   | Hall sensor          | INPUT     |
| 19   | LED strip (LEDC 1)   | OUTPUT    |
| 21   | I2C SDA (INA226)     | I2C       |
| 22   | I2C SCL (INA226)     | I2C       |

---

## 11. V2 Feature Summary

### Android App (V2)

| Feature | Description |
|---------|-------------|
| Flashlight toggle | Header icon; toggles ESP32 onboard LED + strip simultaneously |
| Settings screen | Max power (W) input; link to history |
| History screen | Scrollable list of last 100 runs; long-press to delete |
| Power / Load in status | Power (W), Load (%), Current (A) shown when sensor available |
| Preset deletion | Long-press on preset card → confirmation dialog → delete |
| Tab order update | Time → Rotations → Presets → Manual |
| Get IP from BLE | Button in WiFi modal; sends `{"cmd":"get_ip"}` → receives IP |

### ESP32 Firmware (V2)

| Feature | Description |
|---------|-------------|
| PID speed control | Activates once hall_rpm > 5; open-loop start with feedforward seed |
| INA226 power monitor | Samples voltage, current, power at 10 Hz; graceful if absent |
| LED control | `POST /control/led` + BLE `{"type":"led","state":"on\|off","brightness":N}` |
| `get_ip` BLE command | Returns current WiFi IP via WIFI_STAT notify |
| Power telemetry | Adds `power_w`, `voltage`, `current` fields to every telemetry frame |

---

## 12. Version History

| Version | Date | Description |
|---------|------|-------------|
| 1.0 | 2026-04-17 | Initial full specification. All subsystems defined. |
| 2.0 | 2026-04-18 | V2 extension: PID speed control, INA226 power monitoring, LED control, history system, settings screen, preset deletion, tab reorder, BLE get_ip. |

---

*End of specification.*

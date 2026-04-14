# Ball Mill Controller

ESP32-based controller for a stepper-driven ball mill with a responsive web interface, WS2812B status LEDs, and Discord webhook notifications.

---

## Hardware

| Component | Details |
|---|---|
| Microcontroller | MH-ET LIVE MiniKit ESP32 |
| Motor driver | A4988 / DRV8825 (1/8 microstepping) |
| Revolution sensor | Photointerrupter (Lichtschranke) |
| Status LEDs | WS2812B strip, 12 LEDs |

### Pin assignments

| Pin | GPIO | Function |
|---|---|---|
| STEP | 18 | Stepper step pulse |
| DIR | 19 | Stepper direction |
| EN | 21 | Driver enable (active LOW) |
| Lichtschranke | 22 | Revolution counter (FALLING edge, pull-up) |
| LED strip | 23 | WS2812B data (RMT peripheral) |
| Onboard LED | 2 | WiFi status indicator |

Microstepping: 1/8 → 1 600 µsteps/revolution. Speed range: 5 – 300 RPM.

---

## Features

- **Web interface** — dark red theme, accessible from any browser on the local network
- **Three run modes**
  - *Continuous* — runs until manually stopped
  - *By Revolutions* — auto-stops after a set number of detected revolutions
  - *By Timer* — auto-stops after a set duration (hours / minutes / seconds)
- **Live data** — measured RPM (from photointerrupter period), revolution count, elapsed time, progress bars
- **WS2812B LEDs** — visual status inside the enclosure (see table below)
- **Discord notifications** — boot message with IP, start message with estimated finish time, finish confirmation
- **NTP time sync** — accurate finish-time estimates in Discord messages (CET/CEST, auto DST)
- **WiFi watchdog** — motor stops automatically if WiFi is lost for more than 10 seconds
- **Onboard LED** — solid = WiFi connected, rapid blink = disconnected

### LED states

| State | Animation | Colour |
|---|---|---|
| WiFi connecting | Spinning dot | Amber |
| Idle | Slow breathing | Blue |
| Running — Continuous | Cylon bounce (speed tracks measured RPM) | Green |
| Running — By Revolutions | Progress bar (direction-aware) | Green |
| Running — By Timer | Progress bar | Cyan |
| Just stopped | Full-strip flash, 1.5 s fade | White |

---

## Project structure

```
src/
  main.cpp                 — Setup, loop, web server, motor ISR, API handlers
include/
  motor.h                  — Pin definitions, stepper config, MotorState struct
  leds.h                   — WS2812B animation (header-only, FastLED)
  discord_notifier.h       — Discord webhook helpers (header-only)
  credentials.h            — Pulls WiFi + Discord credentials from external folder
  credentials_example.h    — Template for adding a new network
platformio.ini             — Board, libraries, include path for credentials
```

---

## Setup

### 1. Credentials

Credentials are stored **outside** this repository so they are never committed to git.
Create the following files in a shared folder (e.g. `C:/Users/<you>/Documents/GitHub/credentials/`):

**`Villa_OG_2.h`** (or any network name — copy from `include/credentials_example.h`):
```cpp
#pragma once
#define WIFI_SSID     "YourNetworkName"
#define WIFI_PASSWORD "YourPassword"
```

**`webhooks_dc/ball_mill.h`**:
```cpp
#pragma once
#define DISCORD_WEBHOOK_URL "https://discord.com/api/webhooks/..."
#define DISCORD_CHANNEL     "ball-mill"
```

Then update `include/credentials.h` to `#include` the right network file.
Additional Discord webhooks go alongside `ball_mill.h` in `webhooks_dc/`.

### 2. Include path

In `platformio.ini`, set `build_flags` to point at your credentials folder:

```ini
build_flags =
    -I"C:/Users/<you>/Documents/GitHub/credentials"
```

### 3. Build & upload

```bash
pio run --target upload
```

The board is detected automatically on the available COM port.
Serial monitor at 115 200 baud prints the assigned IP and NTP-synced time on boot.

---

## Libraries

| Library | Version |
|---|---|
| mathieucarbou/ESP Async WebServer | ^3.0.6 |
| ArduinoJson | ^6.21.0 |
| FastLED | ^3.7.0 |

`AsyncTCP_RP2040W` is excluded via `lib_ignore` to prevent the wrong TCP backend from being compiled on ESP32.

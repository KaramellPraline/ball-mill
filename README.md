# Ball Mill Controller

This repository contains an ESP32 firmware and an Android app for controlling a small ball mill.

## What it does
- Connects to the ESP32 over BLE and WiFi
- Sends run configurations for time-based, rotation-based, or manual operation
- Streams telemetry including elapsed time, RPM, revolutions, power and status
- Supports runtime adjustments and persisted motor/PID settings

## Web UI + MQTT (v2.3)
- Web UI on the ESP32: `http://<esp-ip>/` — mode Umdrehungen/Zeit/Manuell (revs <-> time linked via speed), ETA + finish time, live RPM chart, LED control, PID/MQTT settings.
- MQTT (default broker `192.168.74.90:1883`, configurable in the UI): `ballmill/telemetry` (1 s), `ballmill/status` (online/offline, retained), commands on `ballmill/cmd/{start,pause,stop,rpm,config,led,brightness}`.
- LEDs: WS2812B on GPIO19 (`LED_COUNT`, 3.3 V -> 5 V level shifter recommended). Blue = ready, green bar = progress, orange = paused, cyan = aligning, red = fault.
- PID runs once per hall pulse (`HALL_PULSES_PER_REV` magnets). Stall watchdog stops the motor if no hall pulse arrives.
- Local WiFi defaults: create `include/credentials.h` (git-ignored) with `DEFAULT_WIFI_SSID` / `DEFAULT_WIFI_PASSWORD` (may be empty; BLE provisioning).
- Motor MOSFET: low-side N-channel logic-level on GPIO16 (PWM 5 kHz), flyback diode across the motor.

## Repository structure
- `src/`, `include/` — ESP32 firmware source and headers
- `android/` — Android app project
- `SPEC.md` — protocol and UI design documentation

## Building

### Firmware
From the project root:

```powershell
platformio run --target upload --environment esp32dev
```

### Android
Open `android/` in Android Studio and run the app as normal, or use Gradle:

```powershell
cd android
./gradlew installDebug
```

## Usage notes
- The app collapses the run mode/time/rotation configuration panel while the mill is running or paused.
- Elapsed time is now calculated accurately in firmware and reported consistently through pause/resume cycles.
- Settings changes are tracked in `SPEC.md` and saved to the ESP when committed.

## Git commit guidance
- Use feature branches for work: `feature/description`
- Commit message style:
  - `feat:` for new functionality
  - `fix:` for bug fixes
  - `docs:` for documentation changes
- Keep each commit focused and descriptive.
- Update `SPEC.md` whenever the app or firmware behavior changes.

## Notes
- If you update the ESP behavior, also update `SPEC.md` with the new telemetry or control contract.
- If you update the Android UI, document the UI flow and any changed screens in `SPEC.md`.

## Zugangsdaten aus dem KP Vault
`vault-needs.json` listet die benötigten Werte (WLAN, MQTT). Beim Build erzeugt `tools/vault_credentials.py` (PlatformIO `extra_scripts`) daraus die git-ignorierte `include/credentials.h` aus `~/.secrets/env/*.env` bzw. Umgebungsvariablen; Werte werden nie ausgegeben. Beim ersten Start mit neuer `CREDENTIALS_REV` schreibt die Firmware sie in den NVS (WLAN + MQTT). Rotation = `pio run -t upload`. Fehlende Werte: `kpv_match_needs` / `kpv_request_human`. Für andere MCU-Projekte Skript + `vault-needs.json` kopieren.

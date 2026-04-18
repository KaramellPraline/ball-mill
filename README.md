# Ball Mill Controller

This repository contains an ESP32 firmware and an Android app for controlling a small ball mill.

## What it does
- Connects to the ESP32 over BLE and WiFi
- Sends run configurations for time-based, rotation-based, or manual operation
- Streams telemetry including elapsed time, RPM, revolutions, power and status
- Supports runtime adjustments and persisted motor/PID settings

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

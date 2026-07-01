# WiFi Provisioning + ThingSpeak Integration (system2)

## Goal
Add WiFi provisioning via captive portal and push sensor data to ThingSpeak channel 3350278, while keeping the admin page available for configuration.

## Channel Mapping
- Field 1: Soil moisture (%)
- Field 2: Soil temperature (°C)
- Field 3: Valve status (hardcode 0 for now)
- Field 4: Dry calibration value (DRY_VALUE = 4095)
- Field 5: Wet calibration value (WET_VALUE = 2250)
- Field 6: Light intensity (raw ADC)
- Field 7: Air temperature (°C)
- Field 8: Humidity (%)

## Mode Design
- Dual mode: AP (+ STA) always active.
- AP SSID: `HydraCrop-Setup`, password: `hydracrop123`, IP: `192.168.4.1`.
- Admin portal reachable at `http://192.168.4.1` when AP is up.
- Provisioning: If no WiFi credentials stored (Preferences/NVS), stay in AP mode; portal collects SSID/password and saves to NVS, then reboots.
- Reboot after save ensures clean STA connection.
- Optional: if STA fails to connect after reboot, fallback to AP after timeout.

## Data Upload
- Target: `https://api.thingspeak.com/update?api_key=NVR5J6L7NMLH5W97&field1=...`
- Interval: 15s fixed delay (ThingSpeak free-tier safe).
- ThingSpeak API key stored as const string.
- On failure (WiFi drop or HTTP non-200), skip upload and retry next interval. No buffering.

## Libraries
- Built-in ESP32 Arduino core only: `WiFi.h`, `WebServer.h`, `Preferences.h`, `HTTPClient.h`.

## Admin Page HTML
- Minimal page: form with SSID, password fields; POST `/save` stores to Preferences, reboots.
- `/status` returns WiFi state, IP, RSSI, last ThingSpeak HTTP code.

## Validation
- Serial log at 115200 baud.
- Steps:
  1. Boot without stored creds → AP visible, portal at 192.168.4.1.
  2. Enter SSID/pass → ESP32 reboots, connects, pushes data (check ThingSpeak channel feed).
  3. Remove WiFi → after STA timeout, returns to AP for reconfig.
  4. Confirm ThingSpeak fields update every 15s.

## Implementation Notes for Agent
- Edit `system2/system2.ino`.
- Keep existing sensor reading logic intact.
- Add WiFi/WebServer/Preferences/HTTPClient includes and global objects.
- Structure:
  - `setup()`: init serial, sensors, load creds; if creds present, connect STA + start AP; else start AP only.
  - `loop()`: handle web clients, sensor reads every ~2s, ThingSpeak POST every 15s.
- Use Preferences namespace `hydracrop`.
- No captive portal DNS captive-portal redirect — just static IP page for simplicity.

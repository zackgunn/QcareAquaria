# Changelog

All notable changes to the **Qcare** project are documented here.

> **Note:** This changelog follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/) conventions. Because the Google Drive archive did not include Git commits or full diffs for every sketch, entries marked *(Inferred)* or *(TODO)* are reconstructed from visible file headers, includes, constants, and comments.

## [Unreleased]

### Added
- GitHub `README.md` with project overview, hardware pinout, setup steps, and `Documentation/Illustration Final Design .JPEG` preview.
- Repository structure planning for `secrets.example.h` and `.gitignore` *(TODO: add sanitized headers before public release)*.

### Security
- Flagged hardcoded Wi-Fi/WPA2-Enterprise credentials, ThingSpeak write keys, MQTT topics, camera relay API key, and web UI credentials for rotation prior to public publishing.

---

## ESP32-S3 System Firmware (`Coding ESP32-S3`)

### [v6.5] — `SourceCodev6.5.ino` *(Minor / Patch — Inferred)*
- **Added:** `esp_eap_client.h` support and multi-network fallback order (`HOME_SSID` → `HOTSPOT_SSID` → `UTeM-Net`).
- **Addresses:** Connectivity on WPA2-Enterprise campus networks where single-SSID WPA2-Personal fails *(unconfirmed)*.

### [v6.0] — `SourceCodev6.ino` *(Major — Inferred)*
- **Added:** `HTTPClient`, `WiFiClientSecure`, and `PubSubClient` for ThingSpeak telemetry logging (fields 1–4: pH, turbidity, feeder, pump status) and real-time MQTT control (`qcare-47b17f17ddfb/cmd` & `/state`).
- **Addresses:** Remote cloud logging and off-LAN command control beyond local `WebServer` access *(unconfirmed)*.

### [v5.5] — `SourceCodev5.5.ino` *(Minor — Inferred)*
- **Changed:** Retains `Preferences.h` and `v5` OLED/IO layout *(TODO: verify full diff from truncated archive)*.

### [v5.0] — `SourceCodev5.ino` *(Minor — Inferred)*
- **Changed:** Retains `Preferences.h` and `v4.5` structure *(TODO: verify full diff from truncated archive)*.

### [v4.5] — `SourceCodev4.5.ino` *(Minor — Inferred)*
- **Added:** `Preferences.h` (NVS) alongside `v4` hardware/OLED layout.
- **Addresses:** Persisting state or configuration across reboots *(unconfirmed)*.

### [v4.0] — `SourceCodev4.ino` *(Minor — Inferred)*
- **Added:** `phVoltage`, `phAdc`, and divider ratio (`NISBAH_DIVID...`) diagnostic fields.
- **Addresses:** ADC and voltage-divider calibration visibility *(unconfirmed)*.

### [v3.5] — `SourceCodev3.5.ino` *(Minor — Inferred)*
- **Added:** `ESPmDNS`, `oledReady` initialization guard, and explicit pH calibration voltage constants (`V_pH4`, `V_pH7`, `V_pH10`).
- **Addresses:** Local hostname discovery, OLED init safety, and calibration consistency *(unconfirmed)*.

### [v3.0] — `SourceCodev3.ino` *(Major — Inferred)*
- **Added:** Basic web authentication (`AUTH_ENABLED`, `Group5`), `pumpMode` (`AUTO` / manual), non-blocking timer, and servo `FeedState` machine.
- **Addresses:** Unprotected local web UI, lack of manual pump override, and blocking delays during feeding *(unconfirmed)*.

### [v2.5] — `SourceCodev2.5.ino` *(Minor — Inferred)*
- **Changed:** Reorganized comment banners while keeping GPIO `4/7/2/1/9/10` and NTP GMT+8 setup *(TODO: verify exact delta)*.

### [v2.0] — `SourceCodev2.ino` *(Minor — Inferred)*
- **Added:** Localized Malay OLED labels/bitmaps (`Titisan Air`, `Gelombang`) and morning/evening feed tracking flags.

### [v1.5] — `SourceCodev1.5.ino` *(Minor — Inferred)*
- **Changed:** Sectioned code headers and feeding state flag updates *(TODO: verify exact delta)*.

### [v1.0] — `SourceCodev1.ino` *(Baseline / Major)*
- **Added:** Initial ESP32-S3 control sketch with `WiFi`, `WebServer`, SSD1306 OLED, `ESP32Servo`, NTP GMT+8, `VREF = 3.3`, and pin mapping (`pH: 4`, `Turbidity: 7`, `Relay: 2`, `Servo: 1`, `SDA: 9`, `SCL: 10`).

---

## ESP32-CAM Firmware (`Coding ESP32-CAM`)

### [v1.5] — `esp32cam_pushV1.5.ino` *(Minor / Patch — Inferred)*
- **Added:** `esp_eap_client.h` and multi-SSID fallback (`HOME` → `HOTSPOT` → `UTeM-Net`) aligned with `SourceCodev6.5.ino`.
- **Addresses:** Camera uplink reliability on WPA2-Enterprise networks *(unconfirmed)*.

### [v1.0] — `esp32cam_push.ino` *(Baseline / Major)*
- **Added:** AI-Thinker ESP32-CAM outbound HTTPS JPEG push to `cam-relay-2lln.onrender.com/upload`, `FLIP_180` orientation option, and MQTT flash control comments.
- **Addresses:** Inbound NAT/port-forwarding limitations for remote aquarium viewing *(unconfirmed)*.

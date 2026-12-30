# Qcare — IoT Smart Aquarium Automation & Monitoring System

**Qcare** (by Group 5) is an IoT smart aquarium project combining an **ESP32-S3** controller with an **AI-Thinker ESP32-CAM** module for automated feeding, water quality monitoring, pump control, local OLED/web status, ThingSpeak telemetry, MQTT remote commands, and HTTPS camera frame pushing.

> **Security Note:** Before pushing to GitHub, remove hardcoded Wi-Fi/WPA2-Enterprise credentials, MQTT topics, ThingSpeak write keys, camera relay API keys, and web login passwords from your `.ino` files. Use `secrets.example.h` templates and rotate any keys that were previously shared.

---

## Features

- **Automated & Manual Feeding:** Servo-driven feeder with NTP time sync (Malaysia `GMT+8`), designed for daily 8:00 AM and 6:00 PM schedules plus manual control.
- **Water Quality Monitoring:** Reads pH and turbidity (kekeruhan) sensors; supports ThingSpeak logging (`Qcare Aquaria`).
- **Pump Automation & Override:** Relay-controlled water pump supporting automatic and manual operating modes.
- **Local Interface:** SSD1306 128×64 I2C OLED display and ESP32-S3 `WebServer` with basic authentication.
- **Cloud & Remote Control:** ThingSpeak telemetry upload (pH, turbidity, feeder, pump status) and MQTT command/state topics.
- **Camera Monitoring:** ESP32-CAM pushes JPEG frames outbound over HTTPS to a relay endpoint (with 180° flip support).
- **Multi-Network Fallback (`v6.5` / `v1.5`):** Supports home Wi-Fi, hotspot, and WPA2-Enterprise fallback where configured.

---

## Hardware & Pinout (ESP32-S3)

Based on `Circuit Diagram.pdf` in the project folder:

| Component | ESP32-S3 Pin / Bus | Notes |
| :--- | :--- | :--- |
| pH Sensor | `GPIO 4` | Check analog reference / divider scaling |
| Turbidity Sensor | `GPIO 7` | Water clarity (`kekeruhan`) |
| Relay Module (Water Pump) | `GPIO 2` | Mains/pump switching — verify isolation & ratings |
| Servo Motor (Feeder) | `GPIO 1` | Auto & manual feeding |
| OLED Display (SDA) | `GPIO 9` | I2C (`Adafruit_SSD1306`, 128×64) |
| OLED Display (SCL) | `GPIO 10` | I2C (`Adafruit_SSD1306`, 128×64) |

Reference diagrams and calibration notes in the Drive folder:
- `hardware/Circuit Diagram.pdf`
- `hardware/Illustration Final Design.jpeg` (pH buffer powders: 4.00, 6.86, 9.18 @ 25°C)
- `docs/assets/pH Sensor Graf Reading.png`
- `docs/assets/Turbidity Sensor Graf Reading.png`

---

## Repository Structure

```text
qcare-iot-aquarium/
├── README.md
├── .gitignore
├── firmware/
│   ├── esp32-s3/
│   │   ├── SourceCodev6.5.ino
│   │   └── secrets.example.h
│   └── esp32-cam/
│       ├── esp32cam_pushV1.5.ino
│       └── secrets.example.h
├── hardware/
│   ├── Circuit Diagram.pdf
│   └── Illustration Final Design.jpeg
└── docs/
    ├── Project Briefing.txt
    └── assets/
        ├── pH Sensor Graf Reading.png
        └── Turbidity Sensor Graf Reading.png
```

---

## Setup & Flashing (Arduino IDE / ESP32 Core)

1. Install **ESP32 Arduino Core** (3.x recommended for WPA2-Enterprise EAP APIs used in `v6.5` / `v1.5`).
2. Install required libraries for ESP32-S3:
   - `Adafruit GFX Library`
   - `Adafruit SSD1306`
   - `ESP32Servo`
   - `PubSubClient`
3. Copy `secrets.example.h` to `secrets.h` in each firmware folder and fill in your local credentials/keys (ignored by Git).
4. Select your board (`ESP32-S3` for the controller; `AI Thinker ESP32-CAM` for the camera) and upload.

---

## Version History Summary

Exact line-by-line diffs are not included in the Drive snapshot; prior builds (`v1`–`v6`) are summarized from file headers and visible configuration:

- **ESP32-S3:** `SourceCodev1.ino` → `v1.5` → `v2` → `v2.5` → `v3` (auth, pump modes, non-blocking feeder) → `v3.5` (mDNS, calibration) → `v4` → `v4.5` / `v5` / `v5.5` (`Preferences`) → `v6` (ThingSpeak + MQTT) → `v6.5` (WPA2-Enterprise & multi-network fallback).
- **ESP32-CAM:** `esp32cam_push.ino` (HTTPS relay upload) → `esp32cam_pushV1.5.ino` (WPA2-Enterprise & multi-network fallback).

---

## License

Add a `LICENSE` file (for example, MIT) if you want others to reuse or modify this project.

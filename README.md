<div align="center">

# Qcare Mini Aquaria CareTaker #
**your aquarium, now smart and automated**

### Qcare: IoT smart aquarium automation & monitoring system

[![Firmware](https://img.shields.io/badge/firmware-v6.5%20%2F%20CAM%20v1.5-blue?style=flat-square)](#version-history)
[![Platform](https://img.shields.io/badge/MCU-ESP32--S3%20%2B%20ESP32--CAM-brightgreen?style=flat-square)](#hardware--pinout)
[![Telemetry](https://img.shields.io/badge/cloud-ThingSpeak%20%2B%20MQTT-orange?style=flat-square)](#architecture)
[![Auth](https://img.shields.io/badge/web%20auth-enabled-informational?style=flat-square)](#security)
## Project Design

<div align="center">
  <img src="Documentation/Illustration%20Final%20Design%20.JPEG" alt="Qcare Final Design" width="750" />
</div>

[English](#features) · [Bahasa Melayu](#ringkasan-bahasa-melayu)

[Circuit Diagram](Documentation/Circuit%20Diagram.pdf) · [Final Design](hardware/Illustration%20Final%20Design.jpeg) · [Project Briefing](docs/Project%20Briefing.txt) · [Changelog](CHANGELOG.md)

</div>

That aquarium setup still has a tank, water, and daily upkeep—and it can do more than rely on manual reminders. **Qcare** turns a standard aquarium into a connected IoT system: scheduled and manual feeding, real-time pH and turbidity monitoring, automatic/manual pump control, live ESP32-CAM video with flash toggle, ThingSpeak logging, and a protected web dashboard.

Built on **ESP32-S3** (`SourceCodev6.5.ino`) and **ESP32-CAM** (`esp32cam_pushV1.5.ino`), with multi-network Wi-Fi fallback (home Wi-Fi, hotspot, and WPA2-Enterprise) and MQTT command routing.

## Features

- **Automated & manual feeding.** Servo feeder (`GPIO 1`) with NTP time sync (GMT+8), planned for 08:00 and 18:00 daily plus one-click manual triggers (*Beri Makan Sekarang*).
- **Water quality telemetry.** Reads pH (`GPIO 4`, e.g., `7.50` / `2443 mV`) and turbidity/kekeruhan (`GPIO 7`, e.g., `0%` / `1384 mV`) with ThingSpeak channel charts.
- **Smart pump control.** Relay-driven water pump (`GPIO 2`) supporting **Auto** (turbidity-based threshold logic), **Buka** (manual ON), and **Tutup** (manual OFF).
- **Live ESP32-CAM stream.** Outbound HTTPS JPEG relay (`cam-relay-2lln.onrender.com/stream`) with live preview, stop/start streaming, and flash control.
- **Local OLED + Web Dashboard.** SSD1306 128×64 OLED readout (`GPIO 9/10`) paired with a login-gated web UI (`Log Masuk QCare`) showing server/database status, Wi-Fi RSSI, IP, and uptime.
- **Multi-network fallback.** Sequential connection order (`HOME` → `HOTSPOT` → `UTeM-Net`) so the rig stays reachable across home and campus networks.

<div align="center">

| Login Gate | Live Dashboard & Controls | Telemetry & ThingSpeak |
| :---: | :---: | :---: |
| *Log Masuk QCare* | *pH, Turbidity, Pump & CAM* | *Status & Live Graphs* |

</div>

> **Note:** Replace the placeholder captions above with your actual screenshots in `docs/assets/` (for example, `login.png`, `dashboard.png`, and `telemetry.png`) once exported from your `.heic` captures[span_0](start_span)[span_0](end_span)[span_1](start_span)[span_1](end_span)[span_2](start_span)[span_2](end_span).

## Hardware & Pinout

| Component | Pin / Interface | Notes |
| :--- | :--- | :--- |
| pH Sensor | `GPIO 4` | Calibrate with buffer powders (pH 4.00, 6.86, 9.18 @ 25°C) |
| Turbidity Sensor | `GPIO 7` | Kekeruhan / water clarity sensing |
| Water Pump Relay | `GPIO 2` | Mains/pump switching — verify isolation before powering |
| Feeder Servo | `GPIO 1` | Non-blocking feed state machine in newer builds |
| OLED SDA / SCL | `GPIO 9` / `GPIO 10` | SSD1306 128×64 I2C display |

> **Safety Note:** Mains wiring (`Live`, `Neutral`, relay pump) and aquarium electronics carry shock and water-damage risks. Disconnect power before changing wiring or enclosures.

## Repository Structure

```text
├── README.md
├── CHANGELOG.md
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

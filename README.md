# QBit

[![Latest Release](https://img.shields.io/github/v/release/aquaclasher/qbit?style=flat-square&color=38BDF8)](https://github.com/aquaclasher/qbit/releases/latest)
[![CI](https://img.shields.io/github/actions/workflow/status/aquaclasher/qbit/ci.yml?style=flat-square&label=build)](https://github.com/aquaclasher/qbit/actions/workflows/ci.yml)
[![License: CC BY-NC-SA 4.0](https://img.shields.io/badge/Hardware-CC%20BY--NC--SA%204.0-A855F7?style=flat-square)](LICENSE)

A custom-remixed **QBit** desktop & keychain companion bot built around an **ESP32-C3 SuperMini**, **1.3" SH1106 OLED**, **MPU-6050 IMU**, **TTP223 capacitive touch sensor**, and a native **Android Companion App**.

---

## Features at a Glance

- **Organic Procedural Eye Engine:** Smooth spring-interpolated animations with natural blinking, saccadic look-around darts, tilt gaze, shake-to-dizzy, upside-down sleepy detection, gentle yawn wake-up vs angry shake wake-up, and 12 expressions (`Idle`, `Happy`, `Angry`, `Sus`, `Love`, `Surprised`, `Dizzy`, `Sleepy`, `Crying`, `Wink`, `Shy`, `Hungry/Eating`).
- **Animated Comic Speech Bubbles & Companions:** Inflate/deflate comic panels beside the centered mouth, multi-beat feeding (`NOM...` → `CRUNCH!` → `NOM NOM!` → `YUM! <3`), expanding water glass hydration reminders (`DRINK H2O!` → `GULP!` → `AHH! <3`), low/full battery buddy animations, **Karaoke singing mode** (bobbing mic + floating `♪`/`♫` notes), and 6 emote macros (`Wake Up`, `Tsundere`, `Sugar Rush`, `Sus Scan`, `Cheer`, `Peek`).
- **6 On-Device Mini-Games:** *Mochi Jump*, *Reaction Reflex*, *Flappy Mochi*, *Tower Stacker*, *Tilt Breakout*, and *Space Shooter* — with NVS-persisted high scores across reboots.
- **New User Experience (First-Boot Intro & Touch Tutorial):** Boots straight into the intro with **Wi-Fi OFF**, plays the awakening cinematic, guides you through every top-pad gesture (`1× Tap`, direct `Hold to Pet`, `2× Tap`, `4× Tap`, `Tap→Hold Menu Open`), tours the **6 key OLED menu sections**, prompts **Scan QR on Box** (while phone has internet), then **`3× Tap` to turn Wi-Fi ON** and shows a **real scannable `64×64` OLED Wi-Fi Join QR** (`MochiBot-Setup`) that auto-detects when your phone connects. Replay anytime from the OLED menu (`Replay Intro`) or reset for next power-on (`Reset First Boot`) from the Android app.
- **Desk Utilities & Power Smarts:** Built-in NTP Clock & Weather screen, **Pomodoro timer digits inside QBit's eyes** (with blinking colon + minimal bottom progress bar), optional TP4056 + GPIO 0 battery telemetry, and automatic STA Wi-Fi modem-sleep when idle.
- **Native Android Companion App (`android-app/`):**
  - Auto-discovery via `mochi.local` (mDNS) with auto-connect or SoftAP (`MochiBot-Setup` / `192.168.4.1`), IoT-style **Scan Nearby Wi-Fi & Tap-to-Connect** provisioning, full offline mode, **5 saved Wi-Fi networks**, and **Any-Network Cloud Access** via any standard **MQTT-TLS broker (port 8883, e.g. self-hosted Mosquitto or EMQX Cloud Serverless)** with automatic LAN ↔ Cloud failover.
  - **Fresh-Start Onboarding Wizard & Zero-Touch Cloud Claim:** Guided 4-step setup (`Link QBit` → `Scan Home Wi-Fi` → `Create Cloud Account` via MQTT-TLS provisioning API → `Personalize & Quick Tour`), replayable from *System → Replay App Setup Wizard*, with independent **Reset Wi-Fi to AP** and **Reset Cloud Account** buttons.
  - Pure-Canvas launch splash animation, pinned **Live OLED Face Preview**, zero-polling **Auto Song Sniffer** (`MediaSessionManager` → Karaoke), collapsible **System** cards, live **Latency (ms)** meter, and **Stats for Nerds** telemetry toggle.
  - **OLED Image Studio:** 7 1-bit dithering/edge engines (*Atkinson*, *Serpentine Floyd-Steinberg*, *Bayer 4×4 & 8×8*, *Adaptive Manga*, *Sobel Neon Outline*, *Otsu Logo*), unsharp mask sharpening, local contrast enhancement, sticky pinch/drag framing, lockable pixel brush/eraser with undo/redo, and **Offline Vault** (with custom SAF folder & PNG export).
  - **Live Video / GIF Streamer:** One-time decode with real-time pinch/zoom/pan framing and 24-frame buffered UDP streaming (`port 4210`), plus low-latency **Phone IMU Tilt** & **Bluetooth/Xbox Gamepad** control.
  - **Built-In Updates:** 1-tap App self-update and wireless ESP32-C3 firmware OTA from [GitHub Releases](https://github.com/aquaclasher/qbit/releases/latest).

---

## Hardware & Pinout

| Component | Connection / Spec | Notes |
|---|---|---|
| **MCU** | ESP32-C3 SuperMini | 80 MHz CPU target for battery efficiency |
| **Display** | 1.3" SH1106 128×64 I2C OLED | `SDA = GPIO 8`, `SCL = GPIO 9`, Addr `0x3C` |
| **Motion Sensor** | MPU-6050 6-Axis IMU | Shared I2C (`GPIO 8 / 9`, Addr `0x68`), auto-recovery |
| **Touch Sensor** | TTP223 Capacitive Pad | `GPIO 3` (active HIGH) |
| **Power (Optional)** | TP4056 USB-C + LiPo + 2× 100kΩ Divider + 100nF Cap | Midpoint to `GPIO 0` (25% trimmed-mean + median-3 ADC filter) |

---

## Enclosure Modifications (Option C Remix)

- **4-Rail Electronics Carrier:** Symmetrical 2-bottom + 2-upper slide-on rail system (`0.20 mm` slip clearance) with solidified walls/shelves and open `3.0 × 2.5 mm` wire-routing U-notches.
- **Hand-Pin Locking System:** Dedicated hand-pin locking interface and stepped friction lip for secure enclosure assembly.
- **Lowered Exterior Visor:** Watertight, deeply fused exterior visor shading the top OLED flex ribbon while preserving internal clearance.
- **Cleaned Manifold Geometry:** Audited and repaired meshes (`0` non-manifold edges across all exported printable STLs in `parts/QBit/export/`), restored OLED standoff posts, and refined TTP223 wire-routing clearance.

---

## Touch Controls (TTP223)

| Context | Gesture | Action |
|---|---|---|
| **Face Screen** | **Direct Hold** (`>= 450 ms`) | Pet Mochi (`LOVE` + `"PURR~"`) |
| **Face Screen** | **1× Tap** | Feed if hungry / Wake if sleepy / Configured mode |
| **Face Screen** | **2× Tap** | Next mood |
| **Face Screen** | **3× Tap** | Toggle Wi-Fi ON / OFF |
| **Face Screen** | **4× Tap** | Open Games Menu |
| **Face Screen** | **Tap → Release → Hold** (`>= 550 ms`) | Open On-Device OLED Menu |
| **OLED Menu** | **1× Tap / 2× Tap / Hold** | Down / Up (circular wrap) / Select |
| **Mini-Games / Stream** | **1× Tap / Hold** (`>= 800 ms`) | Action / Exit back to Face |

---

## Downloads

Grab the latest pre-built **Android APK** (`MochiCompanion-v*.apk`) and **ESP32-C3 OTA Binary** (`mochi-firmware-v*.bin`) from **[GitHub Releases](https://github.com/aquaclasher/qbit/releases/latest)**.

---

## Building from Source

### Firmware (`main/`)
1. Install **ESP32 Arduino Core** (`esp32:esp32`) plus the **`U8g2`** and **`PubSubClient`** libraries.
2. Select board **`ESP32C3 Dev Module`** (`USB CDC On Boot: Enabled`, `Partition Scheme: Minimal SPIFFS (1.9MB APP with OTA/128KB SPIFFS)`) and upload [main/main.ino](main/main.ino).

### Android Companion App (`android-app/`)
Requires JDK 21 and Android SDK (`compileSdk 34`):
```bash
cd android-app
./gradlew assembleDebug
```

---

## Repository Layout

- `main/` — ESP32-C3 firmware, animation engine, mini-games, UDP stream receiver & embedded WebApp
- `android-app/` — Native Kotlin + Jetpack Compose Android Companion App
- `parts/QBit/export/printable/` — Ready-to-slice Option C STL/3MF enclosure files
- `scripts/` — CAD / mesh verification utilities

## Attribution

This project is a remix based on the original **QBIT** design by [SeanChangX](https://github.com/SeanChangX/QBIT), licensed under **CC BY-NC-SA 4.0**. Unmodified original STL files are omitted from this repository and can be obtained from the upstream project; remixed Option C STL/3MF files are in `parts/QBit/export/printable/` (and `parts/QBit/export/`).

## License

- **Hardware & Derivative Files (`LICENSE`):** All remixed 3D models, CAD/Blender files, and assets derived from `SeanChangX/QBIT` are licensed under the **Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International (CC BY-NC-SA 4.0)** license.
- **Original Scripts (`scripts/LICENSE`):** All original scripts in `scripts/` are licensed under the **Apache License 2.0** (Copyright © 2026 Swapnil).

## Disclaimer

This hardware project and LiPo battery integration are provided **as-is** with **no warranty**—verify polarity, thermal clearance, and battery protection circuitry before powering or charging.

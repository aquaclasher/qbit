# QBit Option C

A custom-remixed **QBit** desktop/keychain companion enclosure and firmware build (**Option C**), engineered for clean 3D printability, modular internal assembly, and reliable electronics packaging.

## Hardware Overview

- **MCU:** ESP32-C3 SuperMini
- **Display:** 1.3" SH1106 OLED
- **IMU:** MPU6050 6-axis motion sensor
- **Touch Input:** TTP223 capacitive touch sensor
- **Power:** TP4056 USB-C charger + LiPo battery

## Hardware Modifications (Over Original Design)

- **4-Rail Electronics Carrier:** Symmetrical 2-bottom + 2-upper slide-on rail system (`0.20 mm` slip clearance) with solidified walls/shelves and open `3.0 × 2.5 mm` wire-routing U-notches.
- **Hand-Pin Locking System:** Dedicated hand-pin locking interface and stepped friction lip for secure enclosure assembly.
- **Lowered Exterior Visor:** Watertight, deeply fused exterior visor shading the top OLED flex ribbon while preserving internal clearance.
- **Cleaned Manifold Geometry:** Audited and repaired meshes (`0` non-manifold edges across all exported printable STLs in `parts/QBit/export/`), restored OLED standoff posts, and refined TTP223 wire-routing clearance.

## Attribution

This project is a remix based on the original **QBIT** design by [SeanChangX](https://github.com/SeanChangX/QBIT), licensed under **CC BY-NC-SA 4.0**. Unmodified original STL files are omitted from this repository and can be obtained from the upstream project; remixed Option C STL/3MF files are in `parts/QBit/export/printable/` (and `parts/QBit/export/`).

## License

- **Hardware & Derivative Files (`LICENSE`):** All remixed 3D models, CAD/Blender files, and assets derived from `SeanChangX/QBIT` are licensed under the **Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International (CC BY-NC-SA 4.0)** license.
- **Original Scripts (`scripts/LICENSE`):** All original scripts in `scripts/` are licensed under the **Apache License 2.0** (Copyright © 2026 Swapnil).

## Firmware (`main/`)

Modular procedural companion-bot eye animation engine targeting the **ESP32-C3 SuperMini** + **1.3" SH1106 I2C OLED (`0x3C`, `SDA = GPIO 8`, `SCL = GPIO 9`)** + **MPU-6050 (`0x68`)** + **TTP223 Touch (`GPIO 3`)**, plus optional **TP4056 + 100k/100k voltage divider battery sensing (`GPIO 0`)**.

- **12 Expressions + Living Beats:** Idle (with blinks & saccades), Happy, Angry, Sus, Love, Surprised, Dizzy, Sleepy (`Zzz`), Crying, Wink, Shy blush, Hungry/Eating comic sequence (`NOM...` → `CRUNCH!` → `NOM NOM!` → `YUM! <3`).
- **TTP223 Touch Gestures (Face screen):**
  - `Direct Hold (>= 450 ms)`: Affectionate Pet (`LOVE` + `"PURR~"`)
  - `1× Tap`: Contextual (Feed if hungry / Wake if sleepy / Configured mode)
  - `2× Tap`: Next mood | `3× Tap`: Wi-Fi ON/OFF | `4× Tap`: Games Menu
  - `Tap → Release → Hold (>= 550 ms)`: Open On-Device OLED Menu (`1× Tap = Down`, `2× Tap = Up`, `Hold = Select`, circular wrap)
- **Dual Wireless Streaming & Power Management:** Built-in WebApp + OTA server (`mochi.local`), automatic STA Wi-Fi modem-sleep when no client is active (15s idle timeout), and 4-frame buffered UDP OLED streaming on port `4210`.

## Android Companion App (`android-app/`)

Native Kotlin + Jetpack Compose `.apk` (`com.mochi.companion`) pre-configured to check **`aquaclasher/qbit`** GitHub Releases for 1-tap APK self-updates and wireless ESP32 `.bin` OTA updates:

- **OLED Image Studio:** 7 1-bit dithering/edge engines (Atkinson, Serpentine Floyd-Steinberg, Bayer 4×4 & 8×8, Adaptive Manga, Sobel Neon Outline, Otsu Logo), unsharp mask, CLAHE-lite local contrast, sticky OLED preview with pinch/drag framing, lockable pixel brush/eraser, and Offline Vault.
- **Video / GIF Live Streamer:** One-time compact decode with live zero-reencode pinch/zoom/pan framing and buffered UDP streaming (`MCHV` packets) to the OLED.

## Automated GitHub Releases & Signing Keystore Setup

Pushing any tag matching `v*` (for example `v2.7.1`) runs [.github/workflows/release.yml](.github/workflows/release.yml) to compile and attach both `MochiCompanion-v<ver>.apk` and `mochi-firmware-v<ver>.bin` to GitHub Releases.

1. Generate a one-time Android release keystore locally (**do not commit `.jks` files** — ignored by `.gitignore`):
   ```bash
   keytool -genkey -v -keystore mochi-release.jks -alias mochi -keyalg RSA -keysize 2048 -validity 10000
   ```
2. Base64-encode `mochi-release.jks` and add these 4 Repository Secrets under **GitHub → Settings → Secrets and variables → Actions**:
   - `MOCHI_KEYSTORE_BASE64` (base64 contents of `mochi-release.jks`)
   - `MOCHI_KEYSTORE_PASS`
   - `MOCHI_KEY_ALIAS` (`mochi`)
   - `MOCHI_KEY_PASS`
3. Tag and push a release:
   ```bash
   git tag v2.7.1
   git push origin main v2.7.1
   ```

## Disclaimer

This hardware project and LiPo battery integration are provided **as-is** with **no warranty**—verify polarity, thermal clearance, and battery protection circuitry before powering or charging.

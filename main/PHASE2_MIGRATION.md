# Phase 2 Migration Plan (ESP32-C3 SuperMini + 1.3" SH1106 + MPU-6050 + Battery/OTA)

Updated specification for the portable, battery-powered QBit build using the **ESP32-C3 SuperMini** and **1.3" SH1106 OLED**.

## Target Hardware
- **MCU:** ESP32-C3 SuperMini
- **Display:** 1.3" 128×64 I2C `SH1106` (`0x3C`) on `SDA = GPIO 8`, `SCL = GPIO 9` (using `U8g2`, already configured in `platformio.ini`)
- **IMU:** `MPU-6050` (`0x68`) sharing the same I2C bus (`GPIO 8` / `GPIO 9`) at `400 kHz`
- **Touch Input:** `TTP223` capacitive touch sensor on `GPIO 3` (replaces mechanical tactile switch; configure active-HIGH or active-LOW in `Config.h`)
- **Charging & Power:** `TP4056` USB-C LiPo charger + `500–800 mAh` LiPo cell + rear ON/OFF slider switch
  - *Charging safety note:* Standard TP4056 boards ship with a `1.2 kΩ` `Rprog` resistor (`1 A` charge current). If using a `500–600 mAh` LiPo, swap `Rprog` to `2.4 kΩ` (`500 mA`) or `3.0 kΩ` (`400 mA`) to stay at ≤ 1C.
  - *Power routing:* Battery `+` → Slide Switch → TP4056 `OUT+` / ESP32-C3 `5V` (or `BAT+` through switch to `5V` LDO input).

## Migration Checklist
1. **Keep `U8g2` for the 1.3" SH1106 OLED:**
   - Retain `olikraus/U8g2` in `platformio.ini` and existing `EyeRenderer` drawing primitives (no `Adafruit_SSD1306` rewrite needed).
   - Initialize `U8G2_SH1106_128X64_NONAME_F_HW_I2C` (or `Wire.begin(8, 9)` before `u8g2.begin()`).
2. **Share I2C Bus Safely with `MPU-6050`:**
   - Call `Wire.begin(8, 9);` and `Wire.setClock(400000);` before initializing `U8g2` and `MPU-6050`.
   - Read `MPU-6050` accelerometer/gyro data in `loop()` to drive tilt/shake/pickup reactions in `EmotionEngine`.
3. **Update Input Handling (`InputProvider` / `Config.h`):**
   - Replace `INPUT_PULLUP` tactile button logic with `TTP223` touch sensor polarity (default `INPUT`, active `HIGH` for standard TTP223).
4. **Add On-Demand Wireless OTA (`ArduinoOTA`):**
   - Flash initial firmware once over USB-C before sealing the enclosure.
   - Use a dual-OTA partition scheme (`default.csv` on 4 MB flash).
   - Keep Wi-Fi **off** during normal battery operation; enter **Wi-Fi + ArduinoOTA mode** only on a specific touch gesture (e.g., 5-second hold or triple-tap at boot) so battery life is preserved.
   - Add an `espota` environment in `platformio.ini` for wireless uploads.

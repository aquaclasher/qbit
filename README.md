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

## Disclaimer

This hardware project and LiPo battery integration are provided **as-is** with **no warranty**—verify polarity, thermal clearance, and battery protection circuitry before powering or charging.

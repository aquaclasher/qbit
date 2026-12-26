# QBit Custom Enclosure & Hardware Build Notes

**Print Status: `GO` FOR 3D PRINTING (Revision 4 — Final Cleanup Pass Audited & Verified)**

Summary of all 3D enclosure engineering, hardware mockups, `bmesh`/BVH verification, Revision 2–4 upgrades, and print/assembly instructions for **Option C** (`1 unit = 1 mm`).

---

## 1. Saved Blender Files & Exported STLs
All files are located in `parts/QBit/`:
- **`QBit_OptionA_Vertical.blend`** — Initial vertical `Electronics_Carrier` concept.
- **`QBit_OptionB_Horizontal.blend`** — Dual-tier horizontal carrier concept.
- **`QBit_OptionC_Cosmetic.blend`** *(Revision 4 — Production-Ready Verified)* — Final Option C enclosure with cleaned `Body_Front` upper bezel + lowered deeply-fused exterior visor, 4-rail `Electronics_Carrier` ↔ `Body_Back` support (`2` bottom + `2` upper rails), solidified carrier walls/shelves, and open `3.0 × 2.5 mm` U-notches. `QBit_Original` reference objects and root `parts/QBit/*.stl` files remain untouched.
- **Exported Binary STLs (`parts/QBit/export/`):**
  - `Body_Back.stl` — `28,046` tris (`42.69 × 40.11 × 65.28 mm`, `0` non-manifold edges)
  - `Body_Front.stl` — `13,840` tris (`43.76 × 43.90 × 54.02 mm`, `0` non-manifold edges)
  - `Electronics_Carrier.stl` — `1,514` tris (`34.36 × 29.30 × 37.35 mm`, `0` non-manifold edges)
  - `Touch_Hold.stl` — `548` tris (`35.16 × 17.48 × 5.04 mm`, `0` non-manifold edges)
  - `Hand_Left.stl` — `21,604` tris (`11.74 × 33.99 × 26.52 mm`, `0` non-manifold edges)
  - `Hand_Right.stl` — `21,864` tris (`11.74 × 33.99 × 26.52 mm`, `0` non-manifold edges)
  - `Foot_Left.stl` — `36,214` tris (`10.67 × 27.75 × 13.34 mm`, `0` non-manifold edges)
  - `Foot_Right.stl` — `32,642` tris (`10.67 × 27.86 × 13.46 mm`, `0` non-manifold edges)

---

## 2. Revision 4 Final Cleanup Pass
1. **Part A — `Body_Front` Visor & OLED Cutout Cleanup:**
   - **Removed Paper-Thin Hanging Wall:** Eliminated the `0.015 mm` hanging membrane (`dn = [-21.860, -21.845]`) across the top of the OLED cutout (`du <= 47.880` between posts and `du <= 47.480` outboard) so the upper bezel edge is solid (`5.34–8.60 mm` thick) and matches `Body_Front.stl` depth.
   - **Lowered & Deeply Fused Exterior Visor:** Lowered the exterior visor `~1.75 mm` along `-u_up` (`du_tip_bot ~ 45.55 mm`, shading the top OLED flex ribbon naturally from normal viewing angles) and extended its rear mounting face deeper into `Body_Front` (`dn_root_top = -25.20 mm`, `dn_root_bot = -24.80 mm`, still `>= 2.95 mm` short of the `-21.85 mm` internal OLED pocket), eliminating any rear-bottom visor gap or crease in side (`X`) view while keeping `>= 0.3525 mm` clearance to `OLED 1.3_With_Holes.stl` (no-pins).
2. **Part B — `Electronics_Carrier` Strength & Wire-Routing Cleanup:**
   - **4-Point Rail Support (`2` Bottom + `2` Upper Rails):** Added 2 symmetrical upper slide-on rail tabs (`2.200 mm >= 2.0 mm` thick, `Z = [35.000, 37.200]`, `-X: [-17.980, -16.000]`, `+X: [+13.800, +16.380]`, above the `Z = [15.5, 26.0]` hand socket holes) engaging matching symmetrical upper U-groove slots on `Body_Back` (`Z = [34.800, 37.400]`, `0.200 mm` slip clearance, `45°` print-safe underside support slopes).
   - **Removed Enclosed Tunnels & Fragile Bottom-Right Strip:** Removed the cantilevered bottom-right protruding strip (`X = [13.90, 16.20], Y = [1.60, 12.50], Z = [12.00, 14.00]`), filled the 2 enclosed rectangular holes in the ESP32 bottom shelf (thickened to `1.50 mm` solid at `Z = [22.70, 24.20]`), and filled the enclosed tunnel in the ESP32 top bridge (`1.50 mm` solid at `Z = [46.90, 48.40]`).
   - **Clean Open U-Notches (`3.0 × 2.5 mm`):** Cut a clean open U-shaped notch (`X = [9.60, 12.60], Y = [3.00, 5.50]`, `3.00 × 2.50 mm`, `1.95 mm` solid on both sides) on the rear edge of the ESP32 top bridge and widened the 2 rear LiPo-floor U-notches (`X = [-15.50, -12.50]` and `[-4.30, -1.30]`, `Y = [10.05, 12.55]`) to `3.00 × 2.50 mm` (`>= 2.10 mm` solid edges).

---

## 3. Revision 3 Fixes (Retained)
1. **Imported `OLED 1.3_With_Holes.stl` & Restored Inner Top Bezel / Pocket:**
   - Replaced the box placeholder with `OLED 1.3_With_Holes.stl` (`Mockup_OLED_1_3_STL`), aligned via its 4 mounting holes (`30.48 × 27.94 mm`) directly onto `Body_Front`'s 4 standoff posts (`dn_pad = -19.820 mm`, `0.028 mm` flush clearance to post tips, flex ribbon at the top `+u_up` edge).
   - Removed Revision 2's downward-extruded ribbon bar cleanly using a beveled rounded-top cutout prism matching `Body_Front_ORIG`'s window throat (`du = 47.898 mm`) and `30°` top bevel, plus `0.55 mm` glass-shoulder corner relief (`du = 23.60..24.30 mm`, clear of bottom standoff bosses).
   - Verified `0` collisions and **`>= 0.3525 mm`** clearance (`0.8271 mm` at top flex ribbon/posts) around `OLED 1.3_With_Holes.stl` (excluding its 4 vertical header pins, to be desoldered/flush).
2. **Clean Exterior-Only Curved Visor:**
   - Removed Revision 2's cap crown dome (`du > 53.628 mm`) and old protruding brim, and unioned a sleek watertight lofted **exterior-only visor** strictly outside `Body_Front`'s `-27.185 mm` front face above the `du = 48.92 mm` brow (`6.25 mm` forward center projection, `1.75 mm` brim tapering smoothly into the upper bezel edge, naturally shading the upper ribbon area with **zero** internal wall and **zero** mating-interface modification).
   - `Body_Back` ceiling thickness directly above `Mockup_Touch_TTP223` remains strictly **`1.510–1.513 mm`** (`1.20–2.00 mm` spec).
3. **Clean Symmetrical Slide-On Rails (`Electronics_Carrier` ↔ `Body_Back`, `0.20 mm` Slip Clearance):**
   - Pruned the two floating legacy ledge islands on `Body_Back` and added **2 mirror-symmetric captured U-groove rail guides** (`Y = [-13.000, +2.100]`, slot `Z = [12.000, 13.900]`, `45°` print-safe underside support slope, integral `Y = [+1.800, +2.100]` rear end-stop) anchored solidly into `Body_Back`'s inner walls (`X = -19.665 / +18.027`).
   - Removed the cantilevered/asymmetric legacy rails on `Electronics_Carrier` and added **2 symmetrical `1.500 mm` thick slide-on rail wings** (`Z = [12.200, 13.700]`, `Y = [-12.600, +1.600]`, outer X `[-19.440, +17.802]` with `0.40 mm × 45°` rear insertion chamfers) solidly integral along their entire `14.20 mm` length with the central MPU-6050 base deck (`comps = 1`, exact **`0.200 mm`** slip clearance in `Body_Back`'s U-grooves on top, bottom, outer wall, inner shoulder, and rear end-stop), while keeping `>= 1.030 mm` 6-face LiPo clearance and `2.5 × 2.5 mm` chamfered anti-pinch wire notches intact.
4. **`Touch_Hold` Shorter-Edge (`+X`) Wire-Routing Notch (Unrotated TTP223):**
   - Kept `Mockup_Touch_TTP223` (`15.0 × 11.0 × 2.0 mm`) in its exact original orientation.
   - Cut a flared **`8.20 mm -> 9.00 mm` wide (`>= 7.5 mm` spec, `dn = [-12.10, -3.90]`) × `2.000 mm` deep (`du = [49.900, 51.900]`, flush within `0.02 mm` of the `du = 49.920 mm` pocket floor)** wire-routing notch through `Touch_Hold`'s `+X` shorter-edge wall facing `Mockup_ESP32_C3`, preserving **`1.290 mm >= 1.20 mm`** solid bottom floor beneath the notch and `2.100 mm` vertical clearance below `Body_Back`'s roof.

---

## 3. Revision 2 Baseline Features Retained (Approved Mating Interface Untouched)
1. **Priority 1 — Restored Original 1.3" SH1106 OLED Alignment & Standoffs:**
   - Preserved the exact molded inner glass/ribbon recess (`X = [-19.02, +17.38]`, `du = [23.07, 49.85]`), bottom/side window offset (`X = [-16.90, +15.30]`, `W = 32.20 mm`, `du_bot = 23.10 mm`), and all 4 standoff post XY/du coordinates from unmodified `Body_Front.stl`:
     - `TL = (-16.021, du = 49.553)` / `TR = (+14.179, du = 49.553)` (matches unmodified `Touch_Hold.stl` holes `X = -16.021 / +14.179, du = 49.555` to `0.002 mm`)
     - `BL = (-16.021, du = 21.152)` / `BR = (+14.179, du = 21.152)`
   - Re-drilled all 4 posts cleanly with **`1.480 mm` pilot ID** (`4.00 mm` OD, **`4.025 mm` blind depth**, leaving `3.300 mm` bottom / `4.566–4.756 mm` top solid front bezel wall) for `M2 × 6 mm` pointed self-tapping screws.
2. **Priority 2 — Verified Hand-Pin Lock + Stepped Friction Lip:**
   - Kept the **`2.50 mm` deep Stepped Friction Lip** (`0.15 mm` radial clearance, `1.30 mm` walls, `0.35 mm` top/bottom rounded detent bumps into `0.40 mm` dimples).
   - Updated `Body_Front` `1.25 mm` thick Hand-Pin Lock tabs (`X = [+17.630, +18.880]` and `[-20.518, -19.268]`) with **`5.720 mm` coaxial bores**, giving **`0.246 mm` radial shaft clearance** (`0.2–0.3 mm` spec) around the `5.227 mm` hand shafts for smooth rotation.
   - Added a **`5.960 mm` OD chamfered flared snap barb** at the tip of `Hand_Left` and `Hand_Right` (`1.10 mm` flex slot preserved) whose catch shoulder clears the inner face of the `Body_Front` lock tabs by **`0.250 mm`** (`>= 0.20 mm` spec) and clears all internal boards/LiPo/OLED.
3. **Priority 3 — Moved Rear Slide Switch to Right (`-X`) + Added TP4056 LED Viewing Hole:**
   - Moved the SS12D00 `4.40 × 2.40 mm` actuator slot (`X = [-17.65, -13.25], Z = [8.25, 10.65]`) and `9.00 × 4.00 × 2.50 mm` internal retention pocket (`X = [-19.95, -10.95], Y = [12.864, 15.364], Z = [7.45, 11.45]`) to the **right side (`-X`) of USB-C** (as viewed from outside looking at the rear wall), leaving `26.70 mm` front clearance to `Body_Front` and shortening `Body_Back`'s `-X` carrier ledge (`Y <= 7.80 mm`) so switch soldering has unobstructed access.
   - Added a **`2.80 × 1.80 mm` rounded stadium LED viewing hole** (`X = [+5.80, +8.60], Z = [8.75, 10.55]`, `45°` internal light-gathering flare) on the **left side (`+X`) of USB-C** where the switch used to sit, aligned directly with the TP4056's `+X` charging status LEDs (`Mockup_TP4056` LED at `X = [+6.20, +7.40], Z = [8.85, 9.45]`).
   - Mirrored `Body_Front`'s bottom TP4056 cradle side walls (`WallR` stopped at `Y = 8.00 mm` for `-X` switch clearance; `WallL` stopped at `Y = 11.50 mm` so the `+X` LED corner stays open).
4. **Priority 4 — `2.5 × 2.5 mm` Chamfered Anti-Pinch Wire-Routing Notches on `Electronics_Carrier`:**
   - Cut 9 disjoint **`2.50 × 2.50 mm` (`0.35–0.40 mm` chamfered) anti-pinch wire notches** along `Electronics_Carrier` deck/shelf/rail edges:
     - `TP4056 -> LiPo & -X Switch`: rear-right notch above switch pins (`X=[-15.50,-13.00]`), rear-center notch above `B+/B-` (`X=[-4.25,-1.75]`), and `-X` side rail notch (`Y=[4.00,6.50]`).
     - `TP4056 -> ESP32-C3`: `+X` side rail notch (`Y=[4.50,7.00]`), `BridgeR` pass-through notch (`X=[11.35,13.85]`), and `ESP32` shelf inner front/rear notches (`X=[5.65,8.15]`).
     - `ESP32-C3 -> MPU6050, TTP223 & OLED`: `+X` MPU6050 trench-exit notch (`X=[9.75,11.20], Y=[-15.20,-12.70]`) and upper top-clip wire notch (`X=[9.80,12.30], Z=[46.80,48.30]`).
5. **Replaced in Revision 3:** The Revision 2 downward ribbon bar, cap crown dome, and legacy brim were replaced by the restored inner OLED pocket + exterior-only curved visor in Section 2, and the legacy asymmetric rail ledges were replaced by the symmetrical captured U-groove rail system.

---

## 4. Final Verified Hardware List & Clearances (`Hardware_Mockups`)

| Component | Verified Dimensions (mm) | Mounting & Verified Clearances |
| :--- | :--- | :--- |
| **1.3" SH1106 I2C OLED** (`Mockup_OLED_1_3_STL`) | `35.65 × 33.60 mm` PCB (`OLED 1.3_With_Holes.stl`, `3.00 mm` mounting holes, top flex ribbon) | Aligned to `Body_Front`'s 4× `5.576°`-tilted original posts (`dn_pad = -19.820 mm`); `0` overlaps and `>= 0.3525 mm` glass/pocket clearance (`0.8271 mm` at top ribbon/posts, ignoring desoldered 4 header pins). |
| **3.7V 1000mAh LiPo Cell** (`Mockup_LiPo_1000mAh`) | `33.0 × 20.0 × 9.2` (vertical cell w/ Kapton board & rigid casing) | Seated vertically behind `Electronics_Carrier`'s `1.30 mm` smooth barrier walls (`X=[-16.80, +3.20], Y=[+3.20, +12.40], Z=[13.75, 46.75]`). Min clearances **`>= 1.024 mm`** to `Body_Back` & **`>= 1.030 mm`** to `Electronics_Carrier`; rear grille sealed internally (`1.40 mm` wall). |
| **ESP32-C3 SuperMini** (`Mockup_ESP32_C3`) | `22.5 × 18.0 × 4.0` (no header pins) | Vertical `+X` cradle (`X=[+9.10, +13.10], Y=[-6.50, +11.50], Z=[24.30, 46.80]`), held along central `Y=[-3.80, +8.80]` rails; USB-C end inside; `>= 1.652 mm` to `Body_Back`, `>= 2.702 mm` to `Electronics_Carrier`. |
| **TP4056 Type-C Charger** (`Mockup_TP4056`) | `28.2 × 17.3 × 4.2` (`27.0 mm` PCB + `1.2 mm` USB-C overhang + `+X` LEDs) | Flat on `Body_Front` `Z = 7.20 mm` deck; USB-C flush with `Body_Back` `1.20 mm` rear wall (`Y = 16.564`); `+X` LEDs visible through `Body_Back`'s `+X` LED viewing hole. **Swap `Rprog` (`1.2 kΩ` -> `2.4–3.0 kΩ`) for `400–500 mA` charge rate.** |
| **GY-521 MPU-6050 IMU** (`Mockup_MPU6050`) | `21.0 × 16.0 × 3.0` | Screwless `21.30 × 16.30 mm` pocket (`1.50 mm` walls) on `Electronics_Carrier` (`Z = 14.50 mm`), `1.00 × 3.00 mm` pin-header solder-relief trench + `+X` exit wire notch, and `2× 0.40 mm` snap-over detent nubs. |
| **TTP223 Capacitive Touch** (`Mockup_Touch_TTP223`) | `15.0 × 11.0 × 2.0` | Kept unrotated; held `0.04 mm` flush against `Body_Back`'s inner ceiling (`1.510–1.513 mm` roof thickness). **`8.20->9.00 × 2.00 mm` `+X` shorter-edge notch** flush with pocket floor (`1.290 mm` solid bottom floor preserved) routes wires cleanly toward ESP32-C3. |
| **SS12D00 Mini Slide Switch** (`Mockup_SlideSwitch`) | `8.7 × 4.0 × 3.7` body + toggle | Seated on **right side (`-X`) of USB-C** in `Body_Back` pocket (`X=[-19.95, -10.95], Z=[7.45, 11.45]`), `4.40 × 2.40 mm` slot (`X=[-17.65, -13.25], Z=[8.25, 10.65]`), `26.70 mm` open front clearance for soldering. |

---

## 5. `bmesh` & BVH-Tree Audit Summary (All Passed — `GO`)
- **Manifoldness & Topology:** All 8 printable parts in Blender (`comps == 1`, `nm == 0`, `bd == 0`, `sx == 0`) AND all 8 exported binary `.stl` files on disk (`parts/QBit/export/*.stl`) verified **`0` non-manifold edges**, **`0` boundary edges**, **`0` loose vertices**, and **`0` self-intersecting triangle pairs**.
- **Interference (`< 0.05 mm` tolerance):** **`0` volumetric collisions** across all printable parts and hardware mockups (including `Mockup_OLED_1_3_STL` excluding its 4 vertical header pins).
- **TTP223 Roof Wall Thickness (`9`-point grid over `Mockup_Touch_TTP223`):** `1.510–1.513 mm` (`1.20–2.00 mm` spec).
- **Keychain Eyelet (`Body_Back`):** `(X = -0.819, Y = 14.00, Z = 54.20)` behind TTP223, `4.400 mm` chamfered bore, `3.400 mm` min ring wall.
- **Leg/Hip Axle:** `3.200 mm` coaxial bores on `Body_Back`, `Foot_Left`, `Foot_Right`; `5.600 mm` across-flats (`2.50 mm` deep) hex-nut recess on `Foot_Right`.

---

## 6. Recommended 3D Print & Assembly Guide

### Print Settings (PLA+ or PETG; `0.4 mm` nozzle)
- **Layer height:** `0.16 mm` (`0.12 mm` optional for `Hand_Left`/`Hand_Right` barb tips & `Body_Front` exterior visor)
- **Perimeters / Walls:** `3` walls (`1.20 mm` wall thickness)
- **Infill:** `20–25%` Gyroid (`100%` on `Electronics_Carrier` and `Touch_Hold`)
- **Orientations & Supports:**
  1. **`Body_Back`:** Rear wall (`Y = +16.56 mm`) flat on plate; tree supports only under Keychain Eyelet & upper arm sockets (captured U-groove guides have `45°` print-safe underside slopes; keep `0.40 mm` dimples, LED hole, & `3.20 mm` hip bore support-free).
  2. **`Body_Front`:** Screen face DOWN on PEI plate with tree supports under the exterior curved Visor overhang & rear Hand-Pin Lock tabs (`1.48 mm` blind pilot holes print clean without supports).
  3. **`Electronics_Carrier`:** MPU-6050 deck (`Z = 12.20 mm`) down on plate (symmetrical `Z = [12.20, 13.70]` rail wings sit flat on the build plate!); small tree support under the elevated `Z = 22.80 mm` ESP32-C3 shelf & top bridge.
  4. **`Touch_Hold`, `Foot_Left`, `Foot_Right`:** Flat flange / soles down (**no supports**).
  5. **`Hand_Left`, `Hand_Right`:** Outer arm face down or upright with minimal tree support under the split-prong barb (keep `1.10 mm` flex slot clean).

### Assembly Order
1. **Solder Harness (`30AWG` silicone wire):** Desolder OLED 4-pin header flush, swap TP4056 `Rprog` (`2.4–3.0 kΩ`), and pre-solder TTP223 shorter-edge leads exiting toward the `+X` notch.
2. **Front Stack (`Body_Front`):** Seat OLED into the restored pocket, align `Touch_Hold` + TTP223 over top 2 posts (wires exiting the `+X` notch straight down toward ESP32-C3), drive 4× `M2 × 6 mm` pointed screws (`>= 2.5 mm` thread bite), and seat TP4056 in bottom tray (`+X` LED facing rear).
3. **Carrier Stack (`Electronics_Carrier`):** Snap MPU-6050 onto thin acrylic tape in pocket (pin bumps in front trench, wires exiting `+X` trench notch), slide ESP32-C3 into `+X` guides, wrap `33 × 20 × 9.2 mm` LiPo in Kapton/foam behind `1.30 mm` barrier, and route `30AWG` wires cleanly through the `2.5 × 2.5 mm` chamfered notches.
4. **Switch & Final Closure (`Body_Back`):** Press SS12D00 switch into right-side (`-X`) rear pocket, slide `Electronics_Carrier`'s symmetrical side rails smoothly along `+Y` into `Body_Back`'s captured U-grooves until reaching the `Y = +1.80 mm` rear end-stop, bolt `Foot_Left`/`Foot_Right` with `M3` bolt + nut (`Foot_Right` hex recess), snap `Body_Front` into `Body_Back` (verifying USB-C flush & LED sightline), and press `Hand_Left`/`Hand_Right` split-pin barbs through the `5.72 mm` lock tabs until they click home (`0.25 mm` catch clearance).

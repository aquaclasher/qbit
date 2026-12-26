# QBit Custom Enclosure & Hardware Build Notes — **v2.2.6**

**Print Status: `GO` FOR 3D PRINTING (v2.2.6 — Real `TTP223_touch.stl` Integrated, `+0.78 mm` Riser Seat & Full-Travel Zero-Collision `Touch_Hold`)**

## v2.2.6 Real `TTP223_touch.stl` Integration & Precision `Touch_Hold` Refit (`parts/QBit/v2/QBit_v2.blend`)
1. **Replaced Placeholder Box with `TTP223_touch.stl` (`Hardware_Mockups/Mockup_Touch_TTP223`):**
   - `14.00 × 11.00 × 0.80 mm` PCB + `1.00 mm` SMD components on the underside (`4,614` tris), oriented with touch pad UP, SMD components DOWN inside the pocket, and all 3 `VCC/I/O/GND` solder holes facing **`+X` straight toward the wire-routing notch**.
   - **Critical finding:** Because the real PCB is `0.80 mm` thick (vs the old `2.00 mm` box placeholder), the original `Z_local = 49.92` floor left a **`+1.264 mm` air gap** below `Body_Back`'s ceiling (`2.78 mm` total air + ASA).
2. **`Touch_Hold` Precision Riser Seat, Larger Center Pad & Narrowed Crossbar:**
   - **Raised 4 corner ledges + center sticking pad by `+0.78 mm`** (from `Z_local = 49.92` → **`50.70 mm`**): closes the capacitive-touch air gap down to **`+0.480–0.482 mm` bare** (`~0.18–0.33 mm` with thin double-sided tape, and `0.05–0.15 mm` for `1.0–1.2 mm` PCB batches!), while suspending all `1.00 mm` SMD parts **`+1.11 mm` protected inside** `Touch_Hold` above `Z_local = 48.61`.
   - **Larger center sticking pad (`5.00 × 4.00 mm` = `20.0 mm²`):** `X = [-2.30, +2.70]`, `Y = [-10.00, -6.00]`, `Z = [48.61, 50.70]` — sits cleanly inside the real board's component-free center zone.
   - **Narrowed recessed crossbar (`1.40 mm` wide):** `X = [-2.50, -1.10]`, `Y = [-13.80, -2.20]`, `Z = [48.61, 50.10]` (stepped **`0.60 mm` below** the `50.70` PCB seat) — threads cleanly between the SOT-23-6 IC and the LED/`102`/capacitor banks.
   - **`+X` wire-routing notch** kept wide open down to `Z_local = 49.90 mm` (`1.29 mm` solid bridge floor preserved).
3. **Strict Verification (All Passed):**
   - `Touch_Hold` health: **`comps=1, nm=0, bd=0, loose=0`** (`574` faces).
   - **Full-travel 5-position BVH sweep vs real `TTP223_touch.stl`:** `dX = -0.60, -0.50, 0.00, +0.50, +0.60 mm` → **ALL `0` collisions!**
   - `Touch_Hold` / real `TTP223` vs `Body_Back` & `Body_Front`: **ALL `0` collisions!**
   - Visually verified **2-object** bottom-up render (`Touch_Hold` + real `TTP223_touch.stl`).
4. **Updated Files (All Verified `nm=0, bd=0, loose=0` on Disk):**
   - `export/Touch_Hold.stl` — `1,206` tris
   - `print_ready/Touch_Hold.stl` — `1,200` tris (`zmin = 0.0000`)
   - `print_ready/QBit_v2_AllParts_Plate.3mf` — `1,747,392` bytes (`8` named objects, `8` build items, `152,194` tris, `11.00 mm` min gap, `43.91 cm³`)
   - `print_ready/QBit_v2_AllParts_Plate.stl` — `7,609,784` bytes (`152,180` tris, `comps=8, nm=0, bd=0, loose=0, zmin=0.0000`)

---

# QBit Custom Enclosure & Hardware Build Notes — **v2.2.5**

**Print Status: `GO` FOR 3D PRINTING (v2.2.5 — `Touch_Hold` Center Sticking Pad + Single-Plate `.3mf`/`.stl` for Robu FDM)**

## v2.2.5 Changes (`parts/QBit/v2/QBit_v2.blend`)
1. **`Touch_Hold` Center Sticking Pad & Recessed Crossbar:**
   - Added a flat **`4.40 × 3.60 mm` center sticking pad** (`X = [-3.02, +1.38]`, `Y = [-9.80, -6.20]`, `Z = [48.61, 49.92]`, `1.31 mm` thick, flush with the 4 corner ledges) right inside the HW-763's component-free center zone for double-sided tape/adhesive.
   - Supported by a **`2.00 mm` wide recessed crossbar** (`X = [-2.50, -0.50]`, `Y = [-13.80, -2.20]`, `Z = [48.61, 49.47]`, `0.86 mm` thick — stepped **`0.45 mm` below** the PCB underside for extra clearance between the `102` resistor/LED and capacitor!).
   - All 4 SMD zones (`+X` `VCC/I/O/GND` pads, `-X` SOT-23-6 IC, `-Y` resistor/LED, `+Y` capacitor/jumpers) stay wide open straight through.
   - Verified `comps=1, nm=0, bd=0, loose=0`, `0` collisions vs `Body_Back`/`Body_Front`/`Mockup_Touch_TTP223`.
   - Updated STLs (`nm=0, bd=0, loose=0`): `export/Touch_Hold.stl` (`868` tris), `print_ready/Touch_Hold.stl` (`866` tris, `zmin=0.0000`).
2. **Combined Single-Plate Exports (`parts/QBit/v2/print_ready/`):**
   - Total plate footprint: **`155.3 × 117.3 × 43.8 mm`** | Min pairwise gap across all 28 pairs: **`11.00 mm`** | Total solid volume: **`43.88 cm³`** | Every part grounded at **`Z_min = 0.0000 mm`**.
   - **`QBit_v2_AllParts_Plate.3mf`** (`1,750,263` bytes, `8` named objects, `8` build items, `151,860` tris, XML/ZIP validated).
   - **`QBit_v2_AllParts_Plate.stl`** (`7,593,084` bytes, `151,846` tris, `comps=8, nm=0, bd=0, loose=0, zmin=0.0000`) — use this fallback if Robu's quote tool splits `.3mf` objects into separate prices.

### Robu Single-Plate Ordering Guide
- **Upload:** `QBit_v2_AllParts_Plate.3mf` (or `QBit_v2_AllParts_Plate.stl` if `.3mf` splits pricing per body).
- **Recommended single-plate settings:**
  - **Material:** ASA
  - **Layer height:** `0.16 mm` (or `0.20 mm` if `0.16` isn't listed)
  - **Infill:** `40–50%` Gyroid/Grid *(total solid volume of all 8 parts is only `43.88 cm³`, so `40–50%` keeps `Touch_Hold`, `Electronics_Carrier`, and the solid bayonet arm pegs strong without spiking cost)*
- **Copy-paste Order Remarks:**
  > *"Please DO NOT auto-orient or rearrange this plate. All 8 parts are intentionally pre-oriented flat at Z=0 on their optimal faces (Body_Back & Body_Front laid on their flat +X sides to prevent visor/rear-wall scarring; Hands flat with pegs pointing up). Use 3–4 wall loops, 5–6 top layers, and Tree/minimal supports inside hollow cavities only."*

---

# QBit Custom Enclosure & Hardware Build Notes — **v2.2.4**

**Print Status: `GO` FOR 3D PRINTING (v2.2.4 — `Touch_Hold` Full Octagonal SMD-Relief Cutout for HW-763 TTP223 Underbody Components)**

## v2.2.4 `Touch_Hold` SMD-Relief Upgrade (`parts/QBit/v2/QBit_v2.blend`)
- Replaced the small centered rectangular floor hole with a full **octagonal 4-corner-support SMD-relief window** (`15.00 × 11.00 mm`, `1.85 mm × 45°` corner chamfers, cut completely through `Z = [48.61, 49.92]` in flat local frame).
- **4 crisp triangular corner ledges** (`~2.00 mm` legs, `1.31 mm` thick) support only the 4 bare corners of the HW-763 TTP223 PCB, while opening **100% of all 4 mid-edges** (`11.30 mm` long edges, `7.30 mm` short edges) straight through to open air so the SOT-23-6 IC, SMD LED, `102` resistor, capacitor, and `VCC/I/O/GND` wire solder joints drop through freely without pushing the sensor up.
- Outer `1.30 mm` perimeter walls, `+X` wire-notch bridge floor (`1.29 mm` thick), `M2` mounting holes, and the **`+0.040 mm`** capacitive pad-to-ceiling gap remain 100% intact.
- **Verification:** `Touch_Hold` (`comps=1, nm=0, bd=0, loose=0`, `512` faces), `0` collisions vs `Body_Back`/`Body_Front`/`Mockup_Touch_TTP223`; bottom-up Blender `look` render visually verified spotless.
- **Updated Binary STLs (re-imported & verified `nm=0, bd=0, loose=0` on disk):**
  - `export/Touch_Hold.stl` — `812` tris (`40,684` bytes)
  - `print_ready/Touch_Hold.stl` — `810` tris (`40,684` bytes, pre-oriented `+5.5757°` X, `zmin = 0.0000`)

---

# QBit Custom Enclosure & Hardware Build Notes — **v2.2.3**

**Print Status: `GO` FOR 3D PRINTING (v2.2.3 — Original Sleek Keychain Eyelet Restored, Touch-Sensor Cleared, `Foot_Right` Flattened & Pre-Oriented `print_ready/` Bed Folder)**

## v2.2.3 Changes (`parts/QBit/v2/QBit_v2.blend`)
1. **Restored Original Sleek TechTalkies Keychain Eyelet (`Body_Back`):**
   - Removed the blocky v2.2.2 eyelet and cleanly grafted the exact stepped/chamfered sleek TechTalkies keychain eyelet (`max Y = 19.600 mm`, `max Z = 59.800 mm`) from `v1/QBit_OptionC_Cosmetic.blend` (`MANIFOLD` boolean, `comps=1, nm=0, bd=0`).
   - Verified `TTP223` 9-pt roof thickness **`1.517–1.520 mm`**, `0` collisions vs `LiPo`/`TTP223`/`Electronics_Carrier`/`ESP32`, `0` `EC` swept-path collisions (`dY = -24..0 mm`).
   - Healed `1` zero-area degenerate seam triangle on export → both `export/Body_Back.stl` and `print_ready/Body_Back.stl` verified **`nm=0, bd=0, loose=0`** on disk (`30,374` tris).
2. **Touch-Sensor (`TTP223` + `Touch_Hold`) Clearance Verified & Hardened:**
   - **`Mockup_Touch_TTP223` → `Body_Back` inner ceiling:** exact **`+0.040 mm`** uniform air gap across the full pad (`0` overlaps vs `Body_Back`, `Touch_Hold`, `Body_Front`). Roof directly above pad: **`1.517–1.520 mm`**.
   - **`Touch_Hold` front top rim:** previously sat at `0.000 mm` tangent kiss (`52` BVH pairs at `Y = [-12.72, -11.64]`). Shaved **`0.25 mm`** along the `5.5757°` ceiling slope off ONLY the front top rim (`M2` screw holes, `TTP223` pocket, `+0.040 mm` pad spacing, and `+X` wire notch untouched).
   - Verified **`Body_Back ↔ Touch_Hold = 0`**, `Touch_Hold ↔ Body_Front = 0`, `Touch_Hold ↔ TTP223 = 0`, `comps=1, nm=0, bd=0`.
3. **`Foot_Right` Sole Flattened:**
   - Shaved the `0.114 mm` bottom bump so `Foot_Right` sits dead-flat at **`Z = -6.0120 mm`** (`218.2 mm²` sole contact), matching `Foot_Left` (`217.0 mm²`). `3.60 mm` M3 bore & `5.90 mm` AF hex recess untouched.
4. **Why `Body_Front` Printed Thready Below Visor Even Upright:**
   - Cross-section audit showed the visor brim dips **`-1.44 mm` downward** (`Z = 49.70` at root → `48.26` at tip). Printed upright, its front edge hangs in mid-air as a floating island for ~9 layers with no bed or model connection, forcing sparse/thready bridging.
   - **Solution:** Print **both `Body_Front` AND `Body_Back` laid flat on their `+X` side walls**! The visor arch prints as a clean self-supporting `<= 36°` sweep with **zero floating tip**, `Body_Back`'s rear wall prints vertically (zero eyelet bed-lift!), and the sleek keychain bore prints round.

## Pre-Oriented `parts/QBit/v2/print_ready/` Bed Folder & OrcaSlicer Settings
Every file in `parts/QBit/v2/print_ready/` is **already rotated onto its optimal flat face**, centered at **`XY = (0, 0)`**, grounded at **`Z_min = 0.0000 mm`**, and verified **`nm=0, bd=0, loose=0`** on disk — just drag & drop onto your build plate and slice!

| File (`print_ready/`) | Orientation (`Z_min = 0`) | Bed Area (`mm²`) | Tris | Recommended Infill / Walls / Supports |
| :--- | :--- | ---: | ---: | :--- |
| **`Body_Back.stl`** | `+X` side wall DOWN (`+90°` Y) | `1,561.5` | `30,374` | `3–4` walls (`Outer/Inner`), `20–25%` Gyroid, `5–6` top layers; Tree Slim supports **inside hollow cavity only** |
| **`Body_Front.stl`** | `+X` side wall DOWN (`+90°` Y) | `299.8` | `15,500` | `3–4` walls (`Outer/Inner`), `20–25%` Gyroid, `5–6` top layers; light Tree Slim inside pocket if needed — visor prints smooth! |
| **`Electronics_Carrier.stl`** | Flat `Z=12.20` base DOWN (`0°`) | `862.0` | `1,582` | **`100%` rectilinear infill** (`4` walls); Tree Slim under ESP32 shelf & top bridge |
| **`Touch_Hold.stl`** | Flat bottom DOWN (`+5.5757°` X), pocket UP | `49.2` | `746` | **`100%` rectilinear infill**; **no supports** |
| **`Hand_Left.stl`** | `+X` outer face DOWN (`+90°` Y), peg UP | `145.5` | `16,956` | `4+` walls / **`100%` infill on peg**, minimal support under ear |
| **`Hand_Right.stl`** | `-X` outer face DOWN (`-90°` Y), peg UP | `145.5` | `16,454` | `4+` walls / **`100%` infill on peg**, minimal support under ear |
| **`Foot_Left.stl`** | Flat sole DOWN (`0°`) | `217.0` | `36,910` | `3–4` walls, `25%` Gyroid; **no supports** |
| **`Foot_Right.stl`** | Flat sole DOWN (`0°`) | `218.2` | `33,218` | `3–4` walls, `25%` Gyroid; **no supports** |

*Assembled-coordinate STLs also updated in `parts/QBit/v2/export/`: `Body_Back.stl` (`30,374` tris), `Touch_Hold.stl` (`744` tris), `Foot_Right.stl` (`33,010` tris) — all verified `nm=0, bd=0, loose=0`.*

---

# QBit Custom Enclosure & Hardware Build Notes — **v2.2.2**

**Print Status: `GO` FOR 3D PRINTING (v2.2.2 — Visibility Fix, Flat-Bed `Electronics_Carrier`, Flush-Back Keychain Eyelet & OrcaSlicer Finish Guide)**

## v2.2.2 Printability, Cleanup & Visibility Pass (`parts/QBit/v2/QBit_v2.blend`)
1. **Outliner "Eye" Visibility Bug Fixed:**
   - Cleared stuck `hide_viewport = True` (Monitor icon) flags on `Body_Front`, `Electronics_Carrier`, `Foot_Right`, `Mockup_OLED_1_3_STL`, `Mockup_SlideSwitch`, `Mockup_Touch_TTP223`, and `Hardware_Mockups`'s layer collection. All `QBit` and `Hardware_Mockups` objects now toggle normally with the Outliner Eye icon (`QBit_Original` kept hidden).
2. **`Electronics_Carrier` Battery-Side Cleanup & Dead-Flat Bed Base:**
   - Removed the leftover v1 `-X` outboard strip behind the lower rail wing (`X = [-20.0, -16.20], Y = [1.60, 13.50]`), keeping the `-X` lower rail wing (`Y = [-12.60, +1.60]`) 100% intact.
   - Planed the uneven `Z = 11.05 / 11.52 mm` hanging underside dead flat at **`Z = 12.200 mm`** (`862.0 mm²` flat bed contact area), preserving a solid **`1.42–1.52 mm` battery floor** (`Z = [12.20, 13.62]`) and gaining `+0.75 mm` clearance above `TP4056` and `+0.90 mm` above `SlideSwitch`.
   - Verified `comps=1, nm=0, bd=0, loose=0`, `1,272 → 800` faces, `0` swept-path collisions (`dY = -24..0 mm`), and `0` collisions vs `LiPo`/`ESP32`/`MPU6050`/`TP4056`/`SlideSwitch`.
3. **`Body_Back` Keychain Eyelet Relocated Flush With Rear Wall (`max Y <= 16.564 mm`):**
   - Previously, the eyelet protruded to `Y = 19.600 mm` (**`3.036 mm` past the flat rear wall**), lifting the entire `1,553 mm²` rear wall into mid-air onto supports/bridges when printed rear-face-down!
   - Removed the old eyelet cleanly using `Body_Back_ORIG`'s roof envelope (`MANIFOLD` difference) and unioned a new **`4.40 mm` chamfered eyelet** (`r_out = 5.60 mm`, `7.20 mm` wide) centered at **`(X = -0.819, Y = 10.900, Z = 54.600)`** (`Y = [5.300, 16.500]`, **`0.064 mm` shy of `Y = 16.564`**). Bottom pedestal clipped strictly above the inner ceiling (`>= 0.70 mm` margin; `0` cavity intrusion, `0` `LiPo`/`TTP223` collisions, `TTP223` 9-pt roof thickness **`1.517–1.520 mm`**).
   - Verified `comps=1, nm=0, bd=0, loose=0`, **`max Y = 16.56400 mm`**, **`1,552.9 mm²`** dead-flat rear wall contact on the build plate. *(Note: the pre-existing `52` `Body_Back ↔ Touch_Hold` overlap pairs are at `Y = [-12.36, -7.29]` against the intentionally thickened front ceiling, `12.6 mm` clear of the eyelet.)*
   - *Visual note:* A hairline `~0.05 mm` seam remains at the base of the removed eyelet along the rear chamfer (smaller than one `0.16 mm` print layer).
4. **Updated Binary STLs (`parts/QBit/v2/export/` — re-imported & verified `nm=0, bd=0, loose=0` on disk):**
   - `Body_Back.stl` — `29,054` tris (`1,452,784` bytes)
   - `Electronics_Carrier.stl` — `1,590` tris (`79,584` bytes)

## Corrected OrcaSlicer Orientation & ASA Surface-Finish Guide
*(Root cause of rough textures found in audit: (1) `Body_Back`'s old eyelet lifted its rear wall `3.04 mm` off the bed onto supports — **fixed in v2.2.2**; (2) `Body_Front` printed **face-down** put supports directly on the below-visor bezel; (3) the `5.55°` front tilt creates stair-stepping on near-horizontal/near-vertical surfaces without Adaptive Layer Height; (4) `Body_Back` has a thin `0.745 mm` spot around the rear `+X` LED hole (`X = 6.4..8.0, Z = 9.2..9.8`) and `Body_Front` has `0.72–0.99 mm` edges around the visor tips.)*

| Part | Recommended Bed Orientation | Supports |
| :--- | :--- | :--- |
| **`Body_Back`** | **Rear wall (`Y = 16.564 mm`) flat DOWN** *(now `1,553 mm²` flush!)* | Tree Slim only inside upper arm sockets / rear-top if needed; keep LED hole & M3 bore clear |
| **`Body_Front`** | **UPRIGHT on flat bottom (`Z = 1.99 mm`, `221.5 mm²`)** — *do NOT print face-down!* | Tree Slim / Snug **only under the exterior visor underside** (`Z = 48.35–49.73`) |
| **`Electronics_Carrier`** | **Dead-flat base (`Z = 12.20 mm`, `862 mm²`) flat DOWN** | Tree Slim under elevated ESP32 shelf (`Z = 22.70`) & top bridge (`Z = 46.95`) |
| **`Touch_Hold`**, **`Foot_Left`**, **`Foot_Right`** | Flat flange / soles DOWN | None |
| **`Hand_Left`**, **`Hand_Right`** | Flat outer side DOWN (`~190–200 mm²`) | Minimal under bayonet ear |

**Recommended OrcaSlicer ASA Settings for Smooth Outer Finish:**
- **Wall printing order:** `Outer/Inner` (crisper, smoother exterior walls on ASA)
- **Wall loops:** `3–4` (prevents sparse infill telegraphing through `1.3–1.5 mm` walls)
- **Top shell layers:** `5–6` (eliminates pillowing/infill texture showing through sloped/flat outer skins)
- **Layer height:** **`0.16 mm`** with **Variable / Adaptive Layer Height** enabled on `Body_Back` (roof/rear chamfer) and `Body_Front` (visor & `5.55°` sloped bezel)
- **Sparse infill:** `Gyroid` `20–25%` (`100%` on `Electronics_Carrier` & `Touch_Hold`)
- **Support Z-distance (below visor):** `0.20–0.24 mm` with `3` dense interface layers for clean release

---

# QBit Custom Enclosure & Hardware Build Notes — **v2.2.1**

**Print Status: `GO` FOR 3D PRINTING (v2.2.1 — Upper-Rail Artifact Cleanup & `45°` Gusseted Mortise Bosses)**

## v2.2.1 `Body_Back` Polish (`parts/QBit/v2/QBit_v2.blend`)
1. **Removed Leftover Slivers Below Both Upper Guide Rails:**
   - Boolean-`DIFFERENCE` (`MANIFOLD`) cleaned the legacy v1 rail-slope wedges and `0.01 mm` seam slivers directly beneath both `+X` (`X = [16.080, 16.600]`) and `-X` (`X = [-18.200, -17.700]`) upper guide rails (`Y = [-5.600, +10.200]`, `Z = [31.989, 33.250]`), leaving `0` stray vertices below the uniform `45°` underside slopes.
2. **Added Symmetrical `45°` Front Gussets & Hipped Mitered Top Caps on Both Mortise Bosses:**
   - Added exact `45°` front gussets (`Z = [27.25, 29.50]`, connecting boss face `Y = 1.80` forward to inner side wall `Y = 0.25`) directly above both hand-rail mortise openings (`+X` and `-X`).
   - Added matching `45°` hipped mitered top caps (`Z = [29.50, 31.05]` at wall, flush with both front `45°` gussets and rear `45°` chamfers, clearing the upper guide rails at `Z = 33.25` by `2.20 mm`) and re-cut clean mortise tracks (`+X: [16.430, 19.130]`, `-X: [-20.768, -18.068]`, `Y = [-15.50, +5.00]`, `Z = [15.15, 27.25]`).
- **Verification:** `Body_Back` (`comps=1, nm=0, bd=0, loose=0`), `0` EC swept-path collisions (`dY = -24..0 mm`), `0` `BF` rail/mortise collisions (`Y >= -5.0 mm`), `0` `Hand_Left`/`Hand_Right` inboard collisions, `0` LiPo/ESP32/TTP223 collisions. Both `+X` and `-X` visually verified in Blender `look` renders.
- **Re-exported Binary STL (re-imported & verified `nm=0, bd=0, loose=0` on disk):**
  - `Body_Back.stl` — `28,850` tris (`1,442,584` bytes)

---

# QBit Custom Enclosure & Hardware Build Notes — **v2.2**

**Print Status: `GO` FOR 3D PRINTING (v2.2 — Structural Cleanup, Buttressed Mortise & Tactile Bayonet Detents)**

## v2.2 Structural & Visual Cleanup (`parts/QBit/v2/QBit_v2.blend`)
1. **`Electronics_Carrier` Battery-Side Cleanup & Fused Floor:**
   - Removed the leftover v1 divider membrane sliver (`X = [4.05, 5.79]`) and `-X` side slivers above the lower rail.
   - Bridged and fused a solid base floor (`X = [-16.20, +7.00], Y = [2.00, 12.55], Z = [12.20, 13.62]`) directly into the shifted `X = [5.80, 7.00]` LiPo divider wall and front barrier (eliminating the `0.98 mm` gap found in v2.1), preserving both rear `3.0 × 2.5 mm` wire U-notches.
2. **Uniform Identical Upper Rail Wings (`Electronics_Carrier`):**
   - Removed the stepped old wings and rebuilt BOTH `+X` (`[14.40, 16.25]`) and `-X` (`[-17.85, -16.00]`) upper rail wings as **identical uniform `2.20 mm` tall × `12.60 mm` long (`Y = [-3.80, +8.80]`)** bars with `0.60 mm × 45°` rear insertion chamfers.
3. **Uniform Symmetrical Upper Guides (`Body_Back`):**
   - Shaved off all stair-stepped legacy guide geometry on both sides and rebuilt **mirror-symmetrical uniform U-groove guides** (`Y = [-5.60, +10.20]`, slot `Y = [-5.80, +9.20]`, `Z = [34.65, 37.55]`, `1.40 mm` top/bottom walls, `1.00 mm` solid rear end-stop) with continuous smooth `45°` underside print slopes and `0.60 mm × 45°` flared entry mouths.
4. **Buttressed Monolithic Hand-Rail Mortise Pockets (`Body_Back`):**
   - Fused the mortise bosses solidly into `Body_Back` on **TOP (`Z = 27.25–29.50`)**, **BOTTOM (`Z = 14.05–15.15`, straight onto the lower carrier rail!)**, and **BACK (`Y = [5.00, 7.20]`, `2.20 mm` solid rear wall with `45°` rear taper into the side wall)**, keeping `>= 0.45 mm` clearance to `Electronics_Carrier` and `>= 1.45 mm` to `Mockup_LiPo_1000mAh`.
5. **Anti-Accidental-Removal Tactile Detent Bumps (`Body_Front`):**
   - Kept the solid, unsplit bayonet twist-lock pegs 100% untouched for maximum strength.
   - Added **4 smooth rounded tactile detent bumps** per side on the inboard face of `Body_Front`'s lock rails (`r = 3.60 mm`, `±35°` above/below the horizontal removal keyway, protruding **`0.35 mm`** inward → gentle **`0.10 mm` click** against the bayonet ear): smooth `0.25 mm` free clearance during normal posing (`0–35°`), positive tactile click guarding the `90°` removal slot (`55°`), and `0` collisions during straight-in insertion (`90°`).

### v2.2 Verification & Updated STLs (`parts/QBit/v2/export/`)
- **Swept-path tests:** `Electronics_Carrier` (`dY = -24..0 mm`): **`0` colliding steps**; `Body_Front` rails into buttressed mortise (`dY = -12..0 mm`): **`0` colliding steps**; `Hand_Left`/`Hand_Right` `90°` insertion sweep & `0°` locked pose: **`0` collisions**; detent bump check (`0° = 0`, `35° = 0`, `55° = tactile click`, `90° = 0`).
- **Updated binary STLs (re-imported & verified `nm = 0, bd = 0` on disk):**
  - `Body_Back.stl` — `28,790` tris
  - `Body_Front.stl` — `15,500` tris
  - `Electronics_Carrier.stl` — `2,272` tris

---

# QBit Custom Enclosure & Hardware Build Notes — **v2.1**

**Print Status: `GO` FOR 3D PRINTING (v2.1 — Clean Rebuild from v1, Swept-Path Verified, Manifold STLs)**

All v1 files remain archived untouched in `parts/QBit/v1/`. Active v2.1 design files live in `parts/QBit/v2/`.

## v2.1 Rebuild Changelog (`parts/QBit/v2/QBit_v2.blend`)

Rebuilt cleanly from `v1/QBit_OptionC_Cosmetic.blend` using Blender 5.3's `MANIFOLD` boolean solver:

1. **Top Lip & Positive Snap-Catch (Zero Slivers, Tighter Vertical Fit):**
   - Shaved off the old v1 `0.13 mm` center bump cleanly before building the new lip.
   - Raised the full-width top stepped lip by `+0.15 mm` (`0.191 mm` gap to `Body_Back` ceiling at `X = -9.0` / `+7.4`, down from `0.35 mm`).
   - Extended the center top lip tongue (`X: [-6.02, +4.38]`, clear of OLED PCB ears) rearward to **`Y = -13.686 mm`** (`3.018 mm` Y overlap into `Body_Back`, `0.206 mm` clear of `Touch_Hold`).
   - Added a **downward trapezoidal snap-catch ridge** (`8.0 mm` wide, `0.60 mm` proud, `45°` ramps, crest `Z = 53.150 mm`) to `Body_Back`'s ceiling (`2.153 mm` solid thickness at ridge — zero roof thinning!). Cut a clean matching catch groove (`8.80 × 1.30 mm`, floor `Z = 52.750 mm`) through the top of `Body_Front`'s tongue (`1.585 mm` solid floor beneath, `1.46 mm` solid rear hook wall behind).
   - `Body_Back` ceiling thickness directly above `Mockup_Touch_TTP223` remains **`1.517–1.520 mm`** (9-point grid).

2. **Full-Length Thick Hand-Pin Lock Rails + Monolithic Mortise Anti-Flex Block:**
   - Removed the thin v1 `1.25 mm` lock rails and replaced them with **continuous `2.20 mm` thick × `11.60 mm` tall rails** (`+X: [16.680, 18.880]`, `-X: [-20.518, -18.318]`, `Z = [15.40, 27.00]`) running from `Y = -15.50 mm` (fused straight into `Body_Front`'s bezel wall) back to **`Y = +4.60 mm`** (`2.60 mm` extra-deep rear anti-flex tail with `0.50 mm × 45°` lead-in chamfers).
   - On `Body_Back`, replaced the disconnected guide pieces with **one single monolithic solid mortise block per side** (`Y = [+1.80, +5.40]`, `Z = [14.40, 28.00]`) anchored deep into the outer shell walls, with a clean **`0.25 mm` ASA slip-fit mortise slot** (`Y = [+1.60, +5.00]`) and full-length unobstructed clearance tracks (`Y = [-15.50, +5.00]`, `Z = [15.15, 27.25]`) so X- and Z-axis flex are physically blocked.

3. **Unbreakable Solid Bayonet Twist-Lock Arm Pegs (Zero Flex Slots!):**
   - Replaced all fragile split-prong snap pegs with **100% solid, unsplit bayonet twist-lock pegs** on `Hand_Left` and `Hand_Right`:
     - **`5.80 mm` OD solid shaft** (`0.50 mm` diametral ASA clearance in `6.30 mm` keyhole bores) with a smooth root fillet (`r = 2.90 → 3.10 mm`).
     - **Solid locking ear bar** (`1.48 mm` axial thickness × `2.10 mm` wide × `8.00 mm` tip-to-tip span, vertical along `Z` in the normal resting pose), catching `0.85 mm` radially behind `Body_Front`'s solid `2.65 mm` top/bottom bore rims.
   - Matching coaxial keyhole bores (`6.30 mm` round + `8.60 × 2.70 mm` horizontal `Y` keyway) cut in both `Body_Front` lock rails and `Body_Back` outer walls.
   - **Assembly:** Rotate each arm **`90°` forward/backward** so the locking ear aligns horizontally with the keyway, push it straight in until flush, then twist **`90°` back upright** to lock mechanically — **zero bending stress, zero snap-off risk!**

4. **`Electronics_Carrier` Symmetrical Unobstructed Rails & Compact USB-C Cutout:**
   - Shifted `Mockup_LiPo_1000mAh` `+1.60 mm` in `+X` (`[-15.20, +4.80]`) and moved the carrier's LiPo `+X` divider wall to `X = [5.80, 7.00]` (`1.00 mm` clear of LiPo, `1.60 mm` wire gap to ESP32 inner wall).
   - Trimmed `Electronics_Carrier`'s entire `-X` side body inward to **`X = -16.20`** (`0.60 mm` clear of `Body_Back`'s `-16.80` rail lip) so **only the rail wing engages the groove** — nothing above or below blocks insertion!
   - Rebuilt **100% mirror-symmetrical upper rail wings** (`Y = [-3.80, +8.80]`, `Z = [35.00, 37.20]`) on `Electronics_Carrier` and **symmetrical upper U-grooves** (`Y = [-5.60, +9.20]`, rear stops `[9.20, 9.50]`, `Z = [34.65, 37.55]`) on `Body_Back` with `0.35 mm` ASA slip clearance in `X` and `Z`, `45°` print-safe underside support slopes, flared entry mouths, and `0.60 mm × 45°` rear insertion chamfers on all 4 carrier rail tips.
   - **Compact USB-C Overhang Cutout:** Added the `9.0 × 3.2 × 1.6 mm` downward USB-C overhang to `Mockup_ESP32_C3`, widened the ESP32 `X` channel to `5.00 mm` (`[8.60, 13.60]`), and cut a tight, strong **`9.60 × 4.00 mm`** relief slot (`Y = [-2.30, +7.30]`, `X = [9.10, 13.10]`, just `+0.30 mm`/side around the port), preserving **`1.50 mm` thick solid front and rear shelf bridges**.

5. **Leg Hinge Holes (True ASA-Ready M3):**
   - Coaxially re-bored **`Body_Back`**, **`Foot_Left`**, and **`Foot_Right`** at `(Y = -2.966, Z = -2.276)` from `3.20` → **`3.60 mm` diameter** (`+0.60 mm` diametral ASA clearance for `M3 × 30 mm` socket head cap screw; measured `3.592–3.600 mm`).
   - Filled the old off-center `Foot_Right` hex recess cleanly and re-cut one centered **`5.90 mm` AF** hex-nut recess (`3.00 mm` deep, `6.813 mm` point-to-point) with zero double-hex artifacts.

### Swept-Path & Mesh Health Verification (All Passed)
- **Carrier slide-in (`dY = -24..0 mm` in `1 mm` steps):** **`0` colliding steps** (`[]`).
- **Body_Front full-length rails into Body_Back mortise (`dY = -12..0 mm` in `1 mm` steps):** **`0` colliding steps** (`[]`).
- **Bayonet arm insertion (`90°` rotated, swept inward) & locked `0°` pose:** **`0` peg collisions** against `Body_Back`, `Body_Front`, `Electronics_Carrier`, and mockups.
- **Hardware mockups:** `0` collisions on `Electronics_Carrier ↔ LiPo/ESP32/MPU6050`, `Body_Front ↔ OLED/Touch_Hold`, `Body_Back ↔ TTP223`.
- **Exported Binary STLs (`parts/QBit/v2/export/` — re-imported & verified `nm=0, bd=0` on disk):**
  - `Body_Back.stl` — `28,714` tris (`42.69 × 40.11 × 65.28 mm`)
  - `Body_Front.stl` — `14,090` tris (`43.76 × 44.17 × 54.02 mm`)
  - `Electronics_Carrier.stl` — `2,282` tris (`36.94 × 29.30 × 37.35 mm`)
  - `Touch_Hold.stl` — `548` tris (`35.16 × 17.48 × 5.04 mm`)
  - `Hand_Left.stl` — `16,956` tris (`13.05 × 33.99 × 26.52 mm`)
  - `Hand_Right.stl` — `16,454` tris (`13.05 × 33.99 × 26.52 mm`)
  - `Foot_Left.stl` — `36,910` tris (`10.67 × 27.75 × 13.34 mm`)
  - `Foot_Right.stl` — `33,160` tris (`10.67 × 27.86 × 13.46 mm`)

---

*(Earlier v2.0 & v1 notes preserved below for reference.)*

# QBit Custom Enclosure & Hardware Build Notes — **v2**

**Print Status: `GO` FOR 3D PRINTING (v2 — All 5 Real-World ASA Print Bugs Fixed & Verified)**

All v1 files have been archived untouched to `parts/QBit/v1/`. Active v2 design files live in `parts/QBit/v2/`.

## v2 Changelog & Verification (`parts/QBit/v2/QBit_v2.blend`)

1. **Bug 1 — Top Lip Opening (ASA Shrinkage) — Fixed:**
   - **Extended `Body_Front` center top lip tongue** (`X = [-6.00, +4.36]`, clear of OLED top PCB corners) rearward from `Y = -14.72` to **`Y = -13.68 mm`** (`3.02 mm` Y overlap into `Body_Back`, `0.20 mm` clear of `Touch_Hold` at `Y = -13.48 mm`) with a `0.60 mm × 45°` rear-top lead-in chamfer.
   - **Added downward trapezoidal snap-catch ridge** onto the underside of `Body_Back`'s front ceiling (`X = [-4.82, +3.18]`, `Y = -15.90 mm`, protruding **`0.60 mm` downward** to `Z = 53.20 mm` with `45°` ramps). Roof thickness stays **`2.11 mm`** at the ridge (**zero thinning** of `Body_Back`'s `1.52 mm` ceiling!).
   - **Cut matching catch groove** into `Body_Front`'s extended top lip (`X = [-5.22, +3.58]`, `Y = [-16.55, -15.20]`, floor `Z = 52.72 mm`, `>= 1.62 mm` solid lip thickness remaining below the groove, `1.45 mm` solid rear hook wall behind it).
   - `Body_Back` ceiling thickness directly above `Mockup_Touch_TTP223` remains **`1.517–1.520 mm`** (9-point grid).

2. **Bug 2 — Hand-Pin Lock Rail Flexing & Tearing — Fixed:**
   - Thickened both `Body_Front` side lock tabs inward from `1.25 mm` → **`2.20 mm`** (`+X: [16.68, 18.88]`, `-X: [-20.52, -18.32]`), taller **`Z = [15.40, 27.00]`**, extended rearward to **`Y = +2.35 mm`**, and coaxially re-bored to **`6.50 mm`**.
   - Added **anti-flex guide rails, rear stops, and inner backing lips** on `Body_Back`'s inner walls framing both tabs (trimmed cleanly to clear `Electronics_Carrier`'s `-X` LiPo barrier wall and `Mockup_LiPo_1000mAh`).

3. **Bug 3 — Fragile Arm Snap-Pegs Breaking — Fixed:**
   - Re-bored `Body_Back`'s outer arm holes from `5.335 mm` → **`6.50 mm`** (eliminating brutal snap-in interference).
   - Rebuilt `Hand_Left` and `Hand_Right` pegs with **`6.10 mm` shaft OD** (`0.40 mm` diametral ASA clearance), subtle root taper inside the bore, **`1.24 mm` horizontal flex slot** with rounded `R = 0.62 mm` relief base (**`~2.43 mm` thick prongs** vs `1.37 mm` in v1!), and **`6.90 mm` snap barb OD** (`0.20 mm` deflection per prong, `30°` lead-in chamfer, `60°` catch shoulder `0.25 mm` inboard of `Body_Front`'s inner tab face).

4. **Bug 4 — `Electronics_Carrier` ESP32 USB-C Overhang & `-X` Upper Rail Binding — Fixed:**
   - **4a (USB-C Overhang):** Updated `Mockup_ESP32_C3` with the `9.0 × 3.2 × 1.6 mm` downward USB-C overhang (`Z = [22.70, 24.30]`, total thickness `4.6 mm`). Cut a **`5.2 × 11.0 mm` USB-C relief cutout** through the ESP32 bottom shelf (keeping solid front/rear PCB corner ledges) and widened the ESP32 `X` channel from `4.30 mm` → **`5.15 mm`** (`X = [8.30, 13.45]`).
   - **4b (`-X` Upper Rail Blocking Wall & Tight Rails):** Extended `Body_Back`'s `-X` (battery-side) upper rail groove unobstructed to **`Y = +2.55 mm`** (rear stop `[2.55, 2.85]`, clear of `Mockup_LiPo_1000mAh` at `Y = 3.20`) and notched `Electronics_Carrier`'s `-X` barrier edge below the upper rail tab (`Z = [33.20, 34.70]`) for zero interference (`0` hits!). Extended `+X` upper groove rear end to **`Y = +9.20 mm`** (stop `[9.20, 9.50]`). Widened all 4 rail grooves/wings to **`0.35 mm` ASA slip clearance** in `X` and `Z` with `0.60 mm × 45°` rear insertion chamfers on all 4 carrier rail tips.

5. **Bug 5 — Leg Hinge Holes Too Tight for M3 in ASA — Fixed:**
   - Coaxially re-bored **`Body_Back`**, **`Foot_Left`**, and **`Foot_Right`** at `(Y = -2.966, Z = -2.276)` from `3.20 mm` → **`3.60 mm` diameter** (`+0.60 mm` diametral clearance for `M3 × 30 mm` socket head screw in ASA).
   - Enlarged `Foot_Right`'s outer hex-nut recess from `5.60 mm` AF → **`5.90 mm` AF** (`3.00 mm` deep).

### v2 Exported Binary STLs (`parts/QBit/v2/export/`) — All Verified Manifold (`nm=0, bd=0, sx=0`)
- `Body_Back.stl` — `28,870` tris (`42.69 × 40.11 × 65.28 mm`)
- `Body_Front.stl` — `14,312` tris (`43.76 × 44.17 × 54.02 mm`)
- `Electronics_Carrier.stl` — `2,244` tris (`36.94 × 29.30 × 37.35 mm`)
- `Touch_Hold.stl` — `548` tris (`35.16 × 17.48 × 5.04 mm`)
- `Hand_Left.stl` — `16,886` tris (`12.90 × 33.99 × 26.52 mm`)
- `Hand_Right.stl` — `17,134` tris (`12.90 × 33.99 × 26.52 mm`)
- `Foot_Left.stl` — `36,910` tris (`10.67 × 27.75 × 13.34 mm`)
- `Foot_Right.stl` — `33,408` tris (`10.67 × 27.86 × 13.46 mm`)

### ASA Print Tip
- Print `Hand_Left` / `Hand_Right` with layers running **along the peg shaft** if possible (or **flat on the outer arm side** with `4+` walls / `100%` infill on the peg and ~`0.15 mm` horizontal expansion compensation off) so the prongs flex cleanly without splitting along layer lines.

---

*(Original v1 Build Notes preserved below for reference.)*

# QBit Custom Enclosure & Hardware Build Notes (v1 Reference)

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

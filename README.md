# HartKey40 ZMK Config

ZMK user config for **HartKey40**, a handwired 40-key wireless split keyboard.

- **Firmware:** ZMK `v0.3` (Zephyr `3.5.0`)
- **Board target:** `nice_nano_v2` (do **not** use `nice_nano` v1 — `P0.13` external VCC gating is inverted)
- **MCU:** Pro Micro–footprint SuperMini nRF52840 clones (black PCB, raw silkscreen pads like `022`, `104`)
- **Matrix:** `col2row`, 20 keys per half, 5×5 electrical matrix per MCU

## Hardware

### Controllers & power

| Half | Role | Extras | Power |
| --- | --- | --- | --- |
| Left | Central | Elegoo 0.96" 128×64 SSD1306 OLED @ `0x3c` | 3.7 V 500 mAh LiPo → `B-`, SPDT on `B+`; reset across `RST`/`GND` |
| Right | Peripheral | — | Same LiPo / SPDT / reset scheme |

### SuperMini clone quirks

1. Onboard LEDs are swapped vs nice!nano: **Blue** = USB charging, **Red** = status/BLE.
2. The external 32.768 kHz crystal is out of spec and drops BLE pairing unless **both** halves set:
   - `CONFIG_CLOCK_CONTROL_NRF_K32SRC_RC=y`
   - `CONFIG_CLOCK_CONTROL_NRF_K32SRC_500PPM=y`
3. Keep matrix wires and LiPo cells clear of the red ceramic BLE antenna on the bottom edge.

### Switches & diodes

40× MX switches + 40× 1N4148 through-hole diodes, wired **`col2row`** (cathode stripe toward the horizontal row bus; vertical column bus on the bare switch pins).

## Pinout (USB-C up, chip facing user)

I2C uses `&pro_micro_i2c` (`P0.17` / `P0.20`).

### Left edge (top → bottom)

| Pad | Nexus | Left (central + OLED) | Right (peripheral) |
| --- | --- | --- | --- |
| `B-` | — | LiPo − | LiPo − |
| `006` | `&pro_micro 1` | Free | Free |
| `008` | `&pro_micro 0` | Free | Free |
| `GND` | — | OLED GND | Spare |
| `GND` | — | Spare | Spare |
| `017` | `&pro_micro 2` | OLED SDA | Free |
| `020` | `&pro_micro 3` | OLED SCL | Free |
| `022` | `&pro_micro 4` | Row 0 | Row 0 |
| `024` | `&pro_micro 5` | Row 1 | Row 1 |
| `100` | `&pro_micro 6` | Row 2 | Row 2 |
| `011` | `&pro_micro 7` | Row 3 | Row 3 |
| `104` | `&pro_micro 8` | Row 4 | Row 4 |
| `106` | `&pro_micro 9` | Free (near antenna) | Free (near antenna) |

### Right edge (top → bottom)

| Pad | Nexus | Left (central + OLED) | Right (peripheral) |
| --- | --- | --- | --- |
| `B+` | — | LiPo + via SPDT | LiPo + via SPDT |
| `RAW` | — | Leave empty | Leave empty |
| `GND` | — | Reset | Reset |
| `RST` | — | Reset | Reset |
| `VCC` | — | OLED VCC (3.3 V) | Free |
| `031` | `&pro_micro 21` | Free | Free |
| `029` | `&pro_micro 20` | Col 0 (`Q A Z`) | Col 4 (`P ; /`) |
| `002` | `&pro_micro 19` | Col 1 (`W S X`) | Col 3 (`O L .`) |
| `115` | `&pro_micro 18` | Col 2 (`E D C` + Row 4) | Col 2 (`I K ,` + Row 4) |
| `113` | `&pro_micro 15` | Col 3 (`R F V` + Rows 3–4) | Col 1 (`U J M` + Rows 3–4) |
| `111` | `&pro_micro 14` | Col 4 (`T G B` + Rows 3–4) | Col 0 (`Y H N` + Rows 3–4) |
| `010` | `&pro_micro 16` | Free (near antenna) | Free (near antenna) |
| `009` | `&pro_micro 10` | Free (near antenna) | Free (near antenna) |

Underside pads `P1.01`, `P1.02`, `P1.07` are unused.

## Matrix & layout

Each half is a **3×5** main grid plus inner-aligned lower rows (**1×2** on Row 3, **1×3** on Row 4) = 20 keys / half.

Right-half columns are mirrored in hardware and remapped with `col-offset = <5>` so the shared keymap stays left-to-right **Colemak**.

```
Row0  Q W E R T    Y U I O P
Row1  A S D F G    H J K L ;
Row2  Z X C V B    N M , . /
Row3      Esc Tab  Caps '
Row4    Ctrl Mo1 Shift  Spc Bspc Ret
```

Home-row mods on the base layer: GUI / Alt / Ctrl / Shift (mirrored).

## Build

GitHub Actions builds on every push (`.github/workflows/build.yml` → ZMK `v0.3` user-config workflow).

Artifacts:

| Artifact | Board | Shield |
| --- | --- | --- |
| Left / central | `nice_nano_v2` | `hartkey40_left` (+ `studio-rpc-usb-uart`, `CONFIG_ZMK_STUDIO=y`) |
| Right / peripheral | `nice_nano_v2` | `hartkey40_right` |
| Settings reset | `nice_nano_v2` | `settings_reset` |

## Display

The left half uses a **landscape** custom status screen on the Elegoo **128×64** dual-color SSD1306 (`segment-remap`, `com-invdir`, `inversion-on`, plus `CONFIG_ZMK_DISPLAY_INVERT` for lit glyphs on a dark background). Montserrat 16/12 is the LVGL default so host/link/battery **symbols** (LVGL Font Awesome, not a desktop Nerd Font) render correctly:

- **Yellow band (top ~16px):** host USB / BT connectivity (left) and right-half link (`Wi‑Fi` OK / close, right)
- **Blue band:** left/right battery (`L` / `R`) and active layer / profile (bottom)

Right battery / link require the halves to be bonded; the left fetches peripheral SoC over BLE (`CONFIG_ZMK_SPLIT_BLE_CENTRAL_BATTERY_LEVEL_FETCHING`).

## Keymap

Default base layer is **Colemak** with home-row mods on **R** `LOPT`, **S** `LGUI`, **E** `RGUI`, **I** `ROPT`.

Upper thumbs (L→R): `Shift` · `Tab` · `Nav/BT` (`mo 1`) · `Space`  
Lower thumbs (L→R): `Esc` · `Ctrl` · `Caps Word` · `Backspace` · `Enter` · `Delete`

## ZMK Studio

Studio is enabled on the **left / central** half only.

1. Flash `settings_reset`, then `hartkey40_left` (and `hartkey40_right` when wired).
2. Open [zmk.studio](https://zmk.studio/) over **USB** (Chrome/Edge) or the native app.
3. When Studio asks to unlock, hold **Nav/BT** (`mo 1`, upper-right inner thumb) and tap **Shift** (upper-left outer thumb — `&studio_unlock` on that layer). Unlock is also on the lower-left caps-word thumb on Nav/BT and Plain.

If Studio no longer unlocks (keymap saved without `&studio_unlock`), flash **`settings_reset`** then **`hartkey40_left`** again — that clears Studio’s stored keymap and restores the unlock keys from firmware.

Reserved empty layers (`extra1`–`extra4`) are available for Studio to populate. After you start editing in Studio, further `.keymap` file changes will not apply unless you use **Restore Stock Settings** in the Studio UI or flash `settings_reset`.

### Local build (optional)

```bash
west init -l config
west update
west build -d build/left  -b nice_nano_v2 -- -DSHIELD=hartkey40_left  -DZMK_EXTRA_MODULES=$PWD
west build -d build/right -b nice_nano_v2 -- -DSHIELD=hartkey40_right -DZMK_EXTRA_MODULES=$PWD
```

Flash the resulting `zephyr/zmk.uf2` by double-tapping reset and copying onto the USB mass-storage drive.

## Repo layout

```
boards/shields/hartkey40/   # shield DT + Kconfig
config/                     # keymap, per-half .conf, west.yml
build.yaml                  # CI matrix
```


<div align="center">

# SYBR — Save Your Bluetooth Remotes

**Standalone BLE HID Remote Cloner & Emulator for M5Stack Cardputer ADV**

[English](README.md) | [简体中文](docs/README.zh-CN.md) | [繁體中文](docs/README.zh-TW.md) | [日本語](docs/README.ja.md)

</div>

---

**SYBR** (*Save Your Bluetooth Remotes*) turns your **M5Stack Cardputer ADV** (`ESP32-S3FN8`) into a standalone Bluetooth Low Energy (BLE) HID remote cloner, manager, and multi-device emulator — powered strictly by **NimBLE 2.x** (no IR hardware required).

Learn buttons directly from real Bluetooth TV/streaming remotes (Android TV, Google TV / Chromecast, Fire TV, ONN, unencrypted BLE clickers, etc.), bind them to any key on the Cardputer ADV keyboard, and emulate multiple independent remotes — each isolated with its own per-profile BLE MAC address so your TV sticks never fight over the same Cardputer.

---

## Screenshots

> Built-in screenshot capture is included right inside SYBR! Press **`Fn + P`** on any screen to save a crisp `240×135` `.bmp` screenshot directly to `/sybr/screenshots/` on your microSD card (or LittleFS), then convert & upscale it for documentation using `scripts/upscale_screenshots.py`:
> ```bash
> python scripts/upscale_screenshots.py E:\sybr\screenshots docs\images 3
> ```
> <!-- Once you capture and convert screenshots into docs/images/, replace or uncomment:
> | Main Menu | Learn Mode | Emulate Mode |
> | :---: | :---: | :---: |
> | ![Main Menu](docs/images/sybr_001.png) | ![Learn Mode](docs/images/sybr_002.png) | ![Emulate Mode](docs/images/sybr_003.png) |
> -->

---

## Key Features

- **Mode 1 — Learn Remote (BLE Central):**
  - Scans nearby BLE devices (highlighting HID `0x1812` devices first, sorted by RSSI).
  - **Adaptive Encryption:** Attempts BLE `"Just Works"` pairing/bonding (`secureConnection()`) required by Chromecast, Fire TV, and ONN remotes — and automatically falls back to unencrypted GATT discovery if the remote does not use pairing.
  - Captures Device Name, Appearance, Manufacturer Specific Data, PnP ID (`0x2A50`), full HID Report Map (`0x2A4B`), and subscribes to all HID Input Report characteristics (`0x2A4D` + `0x2908` Report Reference IDs).
  - Interactive learning loop: press a button on your physical remote, name it on the Cardputer keyboard, and bind it to any Cardputer key.
- **Mode 2 — Emulate Remote (BLE Peripheral):**
  - Exposes clean standard BLE HID (`0x1812`), Device Information (`0x180A`), and Battery (`0x180F`) services (strips non-standard vendor OTA/voice services that often break pairing).
  - Includes a built-in **Standard HID Fallback** profile (Keyboard + Consumer Control) for generic pairing or Fire TV's *"Other Bluetooth Devices"* menu.
  - Robust Android TV / Fire TV pairing support (pre-populated report payloads, Output/Feature descriptors, proactive security request, connection parameter negotiation).
  - Two live control modes (toggle with **`OPT`**):
    - **`[KEYS]` Mode:** Press bound Cardputer keys directly to send press & automatic zero-fill release reports.
    - **`[LIST]` Mode:** Scroll through all learned buttons with Up/Down and press **`Enter`** to trigger any button (even unbound ones).
- **Multi-Device Isolation (Per-Profile Static Random MACs):**
  - Every remote profile automatically gets its own persistent **Static Random BLE MAC address** stored locally in ESP32 NVS.
  - Switching from *Living Room TV* to *Bedroom Stick* changes the active BLE identity — the first TV box won't silently hijack the connection while you use another profile.
- **Privacy-Safe Profile Sharing:**
  - Saved JSON profiles (`/sybr/remotes/*.json`) store **zero MAC addresses and zero bonding keys**.
  - When you share a `.json` remote profile with a friend, their Cardputer ADV automatically generates its own fresh Static Random MAC address and bonds independently.
- **Full On-Device Management (`Tab` Actions Menu):**
  - **Remap** any remote button to another Cardputer keyboard key (available both offline and while emulating).
  - **Rename** buttons anytime with full uppercase support (**`Aa`** for Shift, **`Tab`** or **`Fn + Aa`** for **CAPS Lock**).
  - **Reorder** buttons (`Move Up`, `Move Down`, `Sort A–Z`, `Sort Last Added`) and sort the remote list (**`S`** to toggle `A–Z` vs `Last Changed`).
  - **Unpair This Profile** (`Fn + Backspace` held 3s) or **New MAC & Unpair** without affecting your other remotes.
- **Storage & Migration:**
  - Uses **microSD first** (`/sybr/remotes/*.json`, pins `SCK=40, MISO=39, MOSI=14, CS=12`), falling back seamlessly to internal **LittleFS** when no SD card is inserted.
  - Automatically migrates any existing `/remotebox/remotes/*.json` profiles and legacy NVS MAC/bond keys on first boot.

---

## Hardware Requirements

- **M5Stack Cardputer ADV** (`ESP32-S3FN8` / StampS3A, 8 MB Flash)
- Optional: **microSD card** formatted as FAT32 (recommended for easy profile sharing and screenshots; internal LittleFS works automatically if no SD card is inserted)
- USB-C cable (only needed for initial flashing if not using Cardputer-Adv Launcher)

---

## Quick Start for Normal Users

Choose whichever installation method is easiest for you:

### Option 1: Cardputer-Adv Launcher / M5Launcher (Easiest — No PC Flashing Needed)
If you already run **bmorcelli's Launcher** on your Cardputer ADV:
1. Download **`SYBR-CardputerADV-Launcher.bin`** from the [GitHub Releases](https://github.com/tmeng94/SYBR/releases) page.
2. Copy the `.bin` file onto your microSD card (for example into `/apps/` or the root folder), or install it from the OTA Firmware Catalog once listed.
3. Insert the microSD card into your Cardputer ADV, open Launcher, select `SYBR-CardputerADV-Launcher.bin`, and launch!

### Option 2: Browser Web Flasher or `esptool` (Standalone Install)
To flash SYBR directly over USB-C:
1. Download **`SYBR-CardputerADV-Merged-8MB.bin`** from the [GitHub Releases](https://github.com/tmeng94/SYBR/releases) page.
2. Put your Cardputer ADV into **Download Mode**:
   - Slide power switch **OFF** -> Hold the **`G0`** button -> Slide power switch **ON** -> Release **`G0`**.
3. Flash at address **`0x0`** using [ESP Web Tool / ESPTool-JS](https://espressif.github.io/esptool-js/) (connect at `921600` or `115200` baud, erase flash if desired, upload `SYBR-CardputerADV-Merged-8MB.bin` at offset `0x0`), **or** via CLI:
   ```bash
   esptool --chip esp32s3 --baud 921600 write-flash 0x0 SYBR-CardputerADV-Merged-8MB.bin
   ```
4. Reset or power-cycle the Cardputer ADV.

### Option 3: Build from Source (PlatformIO)
```bash
git clone https://github.com/tmeng94/SYBR.git
cd SYBR
pio run -t upload
pio device monitor -b 115200
```

---

## Step-by-Step User Guide

### 1. Learn a Real BLE Remote (Mode 1)
1. Put your real TV/streaming remote into **pairing mode** (consult your remote's manual — typically holding `Home + Back` or `Left + Menu` for a few seconds until its LED blinks).
2. On SYBR's Main Menu, press **`1`** (or select **1. Learn Remote**).
3. Wait for the BLE scan to complete (HID `0x1812` devices appear at the top). Use **`Up (;) / Down (.)`** to highlight your remote and press **`Enter`**.
4. SYBR connects, attempts `"Just Works"` encryption (and falls back cleanly if the remote is unencrypted), and reads its HID Report Map.
5. On *"Press a button on the real remote..."*:
   - Press a button on the physical remote.
   - Type a clear button name (e.g., `Power`, `Up`, `OK`, `Back`, `Vol+`). Hold **`Aa`** for Shift or press **`Tab` / `Fn+Aa`** for CAPS Lock, then press **`Enter`**.
   - Press the Cardputer ADV key you want to bind it to (for example Arrow Up `;`, `Enter`, `Backspace`, etc.).
   - Repeat for every button you want to clone.
6. Press **`Fn + S`** to save the remote profile. Give it a name (e.g., `LivingRoomTV`) and press **`Enter`**.

### 2. Emulate a Remote & Pair with Your TV / Device (Mode 2)
1. On the Main Menu, press **`2`** (or select **2. Emulate Remote**).
2. Choose your saved profile (or **Standard HID Fallback**) and press **`Enter`**.
3. On your TV / streaming stick / phone / PC, open Bluetooth settings -> **Add accessory / Pair new device** and select the advertised remote name.
4. Once status shows **`Bonded`** + **`Enc`**, you can press bound keys in **`[KEYS]`** mode or press **`OPT`** to switch to **`[LIST]`** mode and send any button with **`Enter`**.

> **Tip:** Press **`Tab`** on the Profile List screen to edit a saved profile offline (Remap keys, Rename buttons, Reorder buttons) before starting BLE advertising.

### 3. Manage Buttons, Sort Lists & Switch Devices
- While emulating, press **`Tab`** (or **`Fn + Tab`**) to open the **Actions Menu**:
  - **Remap Key:** Pick any learned button and press its new Cardputer key.
  - **Rename Button:** Edit the button label using Shift/CAPS Lock.
  - **Move Button Up / Down**, **Sort A–Z**, **Sort Last Added**.
  - **Unpair This Profile** or **New MAC & Unpair** (generates a fresh Static Random BLE MAC if a TV box caches old device info).
  - **Clear ALL Bonds** (resets every SYBR bond in NVS).
- On the Profile List screen, press **`S`** to toggle between **A–Z** and **Last Changed** sorting.

### 4. Sharing Remote Profiles Safely
All saved remotes live in `/sybr/remotes/<name>.json` (on microSD if inserted). These JSON files contain only HID descriptors and button mappings — **no MAC addresses and no pairing keys**. You can share `.json` files freely on GitHub or with friends; each Cardputer ADV creates its own private BLE MAC automatically.

---

## Keyboard Shortcuts Reference

| Context | Key Combination | Action |
| :--- | :--- | :--- |
| **Global (Any Screen)** | **`Fn + P`** | Capture `240×135` `.bmp` screenshot to `/sybr/screenshots/` |
| **Main Menu** | **`1`** / **`2`** | Quick-enter Learn Mode / Emulate Mode |
| **Navigation** | **`;` `.` `,` `/`** | Up / Down / Left / Right |
| **Navigation** | **`Enter`** / **`Esc (\`)`** | Confirm / Back |
| **Text Prompts** | Hold **`Aa`** | Shift (temporary uppercase / symbols) |
| **Text Prompts** | **`Tab`** or **`Fn + Aa`** | Toggle **`[CAPS]`** Lock |
| **Learn Mode** | **`Fn + S`** | Save learned profile to JSON |
| **Learn Mode** | **`Fn + Esc`** | Exit Learn Mode cleanly (deinit BLE) |
| **Profile List** | **`S`** | Toggle sort order (`A–Z` / `Last Changed`) |
| **Profile List** | **`Tab`** | Edit saved profile buttons offline |
| **Emulate Mode** | **`OPT`** | Toggle between **`[KEYS]`** and **`[LIST]`** mode |
| **Emulate Mode** | **`Tab`** or **`Fn + Tab`** | Open Actions Menu (Remap, Rename, Reorder, MAC, Help) |
| **Emulate Mode** | Hold **`Fn + Bksp`** (3s) | Unpair current profile only & re-enter pairing mode |
| **Emulate Mode** | **`Fn + Esc`** | Disconnect and return to Profile List |

---

## Troubleshooting

- **TV Stick stalls during first pairing (e.g., Android TV / Fire TV):**
  SYBR proactively triggers security requests and pre-populates HID reports, which resolves most stalls automatically. If a TV box still hangs on the first attempt, press **`Fn + Esc`** once and re-enter the profile, or try **Actions -> New MAC & Unpair** to give the TV box a clean address, and delete the old accessory from the TV's Bluetooth menu first.
- **Upload fails over USB-C:**
  Enter **Download Mode**: Power **OFF** -> Hold **`G0`** -> Power **ON** -> Release **`G0`**, then flash again.
- **Need diagnostic logs:**
  Connect via USB-C at **115200 baud** (`monitor_dtr = 0`, `monitor_rts = 0`) to inspect detailed NimBLE GAP/GATT/SMP events (`[LEARN]`, `[EMU +Xms]`, `[STORAGE]`, `[SCREENSHOT]`).

---

## Cardputer-Adv Launcher Catalog

Interested in Launcher / M5Launcher packaging details or submitting SYBR to the Firmware Catalog? See [docs/LAUNCHER_CATALOG.md](docs/LAUNCHER_CATALOG.md).

## License

Licensed under the [MIT License](LICENSE). Copyright (c) 2026 Te Meng.

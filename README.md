<div align="center">

# SYBR — Save Your Bluetooth Remotes

**Standalone BLE HID Remote Cloner & Emulator for M5Stack Cardputer ADV**

[English](README.md) | [简体中文](docs/README.zh-Hans.md) | [繁體中文](docs/README.zh-Hant.md) | [日本語](docs/README.ja.md)

</div>

---

**SYBR** (*Save Your Bluetooth Remotes*) turns your **M5Stack Cardputer ADV** (`ESP32-S3FN8`) into a standalone Bluetooth Low Energy (BLE) remote cloner, manager, and multi-device emulator — built purely on **NimBLE 2.x** (no IR hardware required).

Learn buttons directly from real Bluetooth TV and streaming remotes (Android TV, Google TV / Chromecast, Fire TV, ONN, BLE presentation clickers, etc.), bind them to any key on the Cardputer ADV keyboard, and emulate multiple independent remotes — each isolated with its own per-profile BLE identity so your TV sticks never fight over the same Cardputer.

<p align="center">
  <img src="assets/screenshots/home.png" alt="SYBR Home Screen" width="320" />
</p>

---

## Key Features

- **Mode 1 — Learn Remote (BLE Central):**
  - Scans nearby Bluetooth devices (highlighting remote/HID devices first, sorted by signal strength).
  - Automatically pairs with remotes that require pairing and smoothly continues with remotes that don't.
  - Captures full remote capabilities and all button report streams automatically.
  - Interactive learning loop: press a button on your physical remote, type a name on the Cardputer keyboard, and press the Cardputer key you want to bind it to.
- **Mode 2 — Emulate Remote (BLE Peripheral):**
  - Presents clean standard Bluetooth remote services (removes vendor OTA/voice extras that often cause TV pairing issues).
  - Includes a built-in **Standard HID Fallback** profile (Keyboard + Media Controls) for generic pairing or Fire TV's *"Other Bluetooth Devices"* menu.
  - Smooth pairing and quick reconnection with Android TV, Google TV, Fire TV, PCs, phones, and tablets.
  - Two live control modes (toggle with **`OPT`**):
    - **`[KEYS]` Mode:** Press bound Cardputer keys directly to send press & automatic release events.
    - **`[LIST]` Mode:** Wrap-scroll through all learned buttons with Up/Down and press **`Enter`** to trigger any button (even unbound ones).
- **Multi-Device Isolation (Per-Profile BLE Address):**
  - Every remote profile automatically gets its own persistent **Static Random BLE MAC address** stored locally on the device.
  - Switching from *Living Room TV* to *Bedroom Stick* switches the active Bluetooth identity — the first TV box won't hijack the connection while you use another profile.
- **Privacy-Safe Profile Sharing:**
  - Saved JSON profiles (`/sybr/remotes/*.json`) store **zero MAC addresses and zero pairing keys**.
  - When you share a `.json` profile with a friend, their Cardputer ADV automatically creates its own private BLE address and pairs independently.
- **Move Profiles Between microSD & Built-in Flash:**
  - View saved profiles from **both microSD (`[SD]`) and built-in Flash (`[FL]`)** in one unified list.
  - Press **`m`** on the Profile List (or use **Move to Flash / Move to microSD** inside the **`Tab`** Actions Menu) to move any profile between SD card and built-in Flash — keeping its pairing intact.
  - Built-in Flash space protection ensures moves never fill internal storage past safe limits (important when running inside **Cardputer-Adv Launcher**, where internal storage space may be smaller).
- **On-Device Management & Wrap-Around Menus:**
  - **Remap** any remote button to another Cardputer key (available both offline and while emulating).
  - **Rename** buttons anytime with full uppercase support (**`Aa`** for Shift, **`Tab`** or **`Fn + Aa`** for **CAPS Lock**).
  - **Reorder** buttons (`Move Up`, `Move Down`, `Sort A–Z`, `Sort Last Added`) and sort the remote list (**`S`** to toggle `A–Z` vs `Last Changed`).
  - **Wrap-Around Navigation:** Pressing **Up** on the first item jumps to the last item, and pressing **Down** on the last item jumps back to the first item across every menu.
  - **Unpair This Profile** (`Fn + Backspace` held 3s), **New MAC & Unpair**, or **Forget ALL Devices** anytime.

---

## Hardware Requirements

- **M5Stack Cardputer ADV** (`ESP32-S3FN8` / StampS3A, 8 MB Flash)
- Optional: **FAT32 microSD card** (recommended for storing/sharing extra profiles; internal Flash storage works automatically when no SD card is inserted, and profiles can be moved freely between SD and Flash)
- USB-C cable (only needed for initial PC flashing if not using Cardputer-Adv Launcher)

---

## Quick Start for Normal Users

Choose whichever installation method is easiest for you:

### Option 1: Cardputer-Adv Launcher / M5Launcher (Easiest — No PC Flashing Needed)
If you already run **bmorcelli's Launcher** on your Cardputer ADV:
1. Download **`SYBR-CardputerADV-Launcher.bin`** from the [GitHub Releases](https://github.com/tmeng94/SYBR/releases) page.
2. Copy the `.bin` file onto your microSD card (for example into `/apps/` or the root folder).
3. Insert the microSD card into your Cardputer ADV, open Launcher, select `SYBR-CardputerADV-Launcher.bin`, and launch! You should see **SYBR v1.0.0** in the top bar.

### Option 2: Browser Web Flasher or `esptool` (Standalone Install)
To flash SYBR directly over USB-C:
1. Download **`SYBR-CardputerADV-Merged-8MB.bin`** from the [GitHub Releases](https://github.com/tmeng94/SYBR/releases) page.
2. Put your Cardputer ADV into **Download Mode**:
   - Slide power switch **OFF** -> Hold the **`G0`** button -> Slide power switch **ON** -> Release **`G0`**.
3. Flash at address **`0x0`** using [ESP Web Tool / ESPTool-JS](https://espressif.github.io/esptool-js/) (connect at `921600` or `115200` baud, upload `SYBR-CardputerADV-Merged-8MB.bin` at offset `0x0`), **or** via CLI:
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
1. Put your real TV/streaming remote into **pairing mode** (check your remote's manual — typically holding `Home + Back` or `Left + Menu` for a few seconds until its LED blinks).
2. On SYBR's home screen, press **`1`** (or select **1. Learn Remote**).
3. Wait for the scan to finish (HID remotes appear at the top). Use **`Up (;) / Down (.)`** to highlight your remote and press **`Enter`**.
4. SYBR connects, pairs if needed, and reads the remote layout.
5. On *"Press a button on the real remote..."*:
   - Press a button on the physical remote.
   - Type a clear button name (e.g., `Power`, `Up`, `OK`, `Back`, `Vol+`). Hold **`Aa`** for Shift or press **`Tab` / `Fn+Aa`** for CAPS Lock, then press **`Enter`**.
   - Press the Cardputer ADV key you want to bind it to (for example Arrow Up `;`, `Enter`, `Backspace`, etc.).
   - Repeat for every button you want to clone.
6. Press **`Fn + S`** to save the remote profile. Give it a name (e.g., `LivingRoomTV`) and press **`Enter`**.

| 1. Scan & Select Remote | 2. Connected & Waiting | 3. Name Button |
| :---: | :---: | :---: |
| <img src="assets/screenshots/learn-1-scan.png" alt="Learn Mode - Scan Devices" width="250" /> | <img src="assets/screenshots/learn-2-paired.png" alt="Learn Mode - Connected and Waiting" width="250" /> | <img src="assets/screenshots/learn-3-rename.png" alt="Learn Mode - Name Button" width="250" /> |

| 4. Bind Cardputer Key | 5. Button Learned (`Fn+S` to Save) |
| :---: | :---: |
| <img src="assets/screenshots/learn-4-mapping.png" alt="Learn Mode - Bind Cardputer Key" width="250" /> | <img src="assets/screenshots/learn-5-learned.png" alt="Learn Mode - Button Learned" width="250" /> |

### 2. Emulate a Remote & Pair with Your TV / Device (Mode 2)
1. On the home screen, press **`2`** (or select **2. Emulate Remote**).
2. Choose your saved profile (`[SD]` or `[FL]`, or **Standard HID Fallback**) and press **`Enter`**.
3. On your TV / streaming stick / phone / PC, open Bluetooth settings -> **Add accessory / Pair new device** and select the remote name.
4. Once status shows **`PAIRED`** (`Connected & Paired`), press bound keys in **`[KEYS]`** mode or press **`OPT`** to switch to **`[LIST]`** mode and send any button with **`Enter`**.

> **Tip:** Press **`Tab`** on the Profile List screen to edit a saved profile offline (Remap keys, Rename buttons, Reorder buttons, Move between SD & Flash) before starting Bluetooth.

| Ready to Pair (`PAIRING`) | Connected & Sending Keys (`PAIRED`) |
| :---: | :---: |
| <img src="assets/screenshots/emulate-1-not-paired.png" alt="Emulate Mode - Ready to Pair" width="250" /> | <img src="assets/screenshots/emulate-2-paired.png" alt="Emulate Mode - Connected and Paired" width="250" /> |

### 3. Move Profiles Between microSD and Built-in Flash
- New profiles automatically save to **microSD** when a card is inserted, or to **built-in Flash** when no card is inserted.
- To copy a profile between storage locations (for example, moving your favorite TV remote to built-in Flash so you don't need an SD card inserted, or offloading profiles to SD):
  - Highlight any saved profile in the Profile List and press **`m`**, **or** open the **`Tab`** Actions Menu and choose **Move to Flash** / **Move to microSD**.
  - Before moving to built-in Flash, SYBR verifies the profile fits safely with a 24 KB safety reserve (protecting internal Flash space, especially inside Cardputer-Adv Launcher).

### 4. Manage Buttons, Sort Lists & Switch Devices
- While emulating (or editing offline), press **`Tab`** (or **`Fn + Tab`**) to open the **Actions Menu**:
  - **Remap Key:** Pick any learned button and press its new Cardputer key.
  - **Rename Button:** Edit the button label using Shift/CAPS Lock.
  - **Move Button Up / Down**, **Sort A–Z**, **Sort Last Added**.
  - **Unpair This Profile** or **New MAC & Unpair** (generates a fresh Bluetooth address if a TV box caches old accessory info).
  - **Forget ALL Devices** (clears all saved SYBR pairings).
  - **Move to Flash / Move to microSD**.
- On the Profile List screen, press **`S`** to toggle between **A–Z** and **Last Changed** sorting.

| Actions Menu: Remap, Rename, Sort | Actions Menu: Unpair, New MAC, Move Storage |
| :---: | :---: |
| <img src="assets/screenshots/emulate-3-menu-1.png" alt="Actions Menu - Remap, Rename, Reorder, Sort" width="250" /> | <img src="assets/screenshots/emulate-4-menu-2.png" alt="Actions Menu - Unpair, New MAC, Move to Flash, Help" width="250" /> |

### 5. Sharing Remote Profiles Safely
All saved remotes live in `/sybr/remotes/<name>.json`. These JSON files contain only remote button layouts — **no MAC addresses and no pairing keys**. You can share `.json` files freely with friends; each Cardputer ADV creates its own private Bluetooth address automatically.

---

## Keyboard Shortcuts Reference

| Context | Key Combination | Action |
| :--- | :--- | :--- |
| **Main Menu** | **`1`** / **`2`** | Quick-enter Learn Mode / Emulate Mode |
| **Navigation** | **`;` `.` `,` `/`** | Up / Down / Left / Right (wrap-around in all menus) |
| **Navigation** | **`Enter`** / **`Esc (\`)`** | Confirm / Back |
| **Text Prompts** | Hold **`Aa`** | Shift (temporary uppercase / symbols) |
| **Text Prompts** | **`Tab`** or **`Fn + Aa`** | Toggle **`[CAPS]`** Lock |
| **Learn Mode** | **`Fn + S`** | Save learned profile to JSON |
| **Learn Mode** | **`Fn + Esc`** | Exit Learn Mode cleanly |
| **Profile List** | **`m`** | Move selected profile between microSD and Flash |
| **Profile List** | **`S`** | Toggle sort order (`A–Z` / `Last Changed`) |
| **Profile List** | **`Tab`** | Edit saved profile buttons offline |
| **Emulate Mode** | **`OPT`** | Toggle between **`[KEYS]`** and **`[LIST]`** mode |
| **Emulate Mode** | **`Tab`** or **`Fn + Tab`** | Open Actions Menu (Remap, Rename, Reorder, Move, Unpair, Help) |
| **Emulate Mode** | Hold **`Fn + Bksp`** (3s) | Unpair current profile only & re-enter pairing mode |
| **Emulate Mode** | **`Fn + Esc`** | Disconnect and return to Profile List |

---

## Troubleshooting

- **TV Stick stalls during first pairing (e.g., Android TV / Fire TV):**
  If a TV box pauses on the first pairing attempt, press **`Fn + Esc`** once and re-enter the profile, or open **Actions -> New MAC & Unpair** to give the TV box a fresh address (and remove any old entry from the TV's Bluetooth menu first).
- **Cannot move a profile to built-in Flash:**
  SYBR reserves safe free space on internal Flash (especially when launched via Cardputer-Adv Launcher). If built-in Flash doesn't have enough room, keep large or extra profiles on your microSD card.
- **Upload fails over USB-C:**
  Enter **Download Mode**: Power **OFF** -> Hold **`G0`** -> Power **ON** -> Release **`G0`**, then flash again.
- **Need diagnostic logs:**
  Connect via USB-C at **115200 baud** (`monitor_dtr = 0`, `monitor_rts = 0`) to inspect detailed serial logs.

---

## License

Licensed under the [MIT License](LICENSE). Copyright (c) 2026 Te Meng.

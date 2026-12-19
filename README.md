<div align="center">

<img src="assets/cover.png" alt="SYBR — Save Your Bluetooth Remotes" width="720" />

# SYBR — Save Your Bluetooth Remotes

**Standalone Bluetooth Remote Cloner & Emulator for M5Stack Cardputer-Adv**

[English](README.md) | [简体中文](docs/README.zh-Hans.md) | [繁體中文](docs/README.zh-Hant.md) | [日本語](docs/README.ja.md)

</div>

---

**SYBR** (*Save Your Bluetooth Remotes*) turns your **M5Stack Cardputer-Adv** into a standalone Bluetooth remote cloner, manager, and multi-device remote — no extra hardware, infrared LEDs, or phone app required.

Learn buttons directly from your real Bluetooth TV or streaming remotes (Android TV, Google TV / Chromecast, Fire TV, ONN, Bluetooth presentation clickers, and more), assign them to any key on your Cardputer-Adv keyboard, and switch cleanly between multiple TVs or streaming boxes without them interfering with each other.

<p align="center">
  <img src="assets/screenshots/home.png" alt="SYBR Home Screen" width="320" />
</p>

---

## Key Features

- **Mode 1 — Learn a Remote:**
  - Scans nearby Bluetooth devices with instant discovery (no waiting for the full scan to finish) and puts Bluetooth remotes at the top of the list.
  - Pairs automatically using LE Secure Connections with automatic fallback to Legacy BLE pairing for older remotes, works smoothly with unencrypted remotes, and shows clear feedback if a remote isn't in pairing mode.
  - Simple interactive capture: press a button on your real remote, give it a name, and pick the Cardputer-Adv key to trigger it.
  - **Add More Buttons Anytime:** Return later to learn extra buttons onto an existing saved remote — either from the Actions menu (**Learn More Buttons**) or by saving with the same name and choosing **Merge (Add Buttons)**.
- **Mode 2 — Emulate a Remote:**
  - Presents a clean, standard Bluetooth remote profile to your TV or streaming stick so pairing works reliably.
  - Includes a built-in **Standard HID Fallback** remote with **37 unified Android TV & media buttons** (navigation, media, volume, channel +/-, guide, search, info, captions, color keys, and 0–9), plus editable advertised **BLE Name** (placed in primary advertising packets when ≤18 chars), **BLE Type** (`Keyboard` / `Remote` / `HID`), and **Save as Profile** (to give it its own independent Bluetooth address).
  - Works smoothly with Android TV, Google TV, Fire TV, PCs, phones, and tablets.
  - Two ways to press buttons (switch anytime with **`OPT`**):
    - **`[KEYS]` Mode:** Press the Cardputer-Adv keyboard shortcuts you assigned.
    - **`[LIST]` Mode:** Scroll through every button name with Up/Down and press **`Enter`** (great for buttons without a shortcut key).
- **Multi-Device Isolation (Separate Identity per Remote):**
  - Each saved remote profile uses its own dedicated Bluetooth address stored locally on your Cardputer-Adv.
  - Switching from *Living Room TV* to *Bedroom Stick* switches the active remote identity too — so your other TV box won't hijack the connection.
- **Privacy-Safe Profile Sharing & Community Library:**
  - Saved remote files (`/sybr/remotes/*.json`) store **zero device addresses and zero pairing keys**.
  - When you share a `.json` profile with a friend, their Cardputer-Adv automatically creates its own fresh Bluetooth identity and pairs independently.
  - Download ready-to-use remote profiles and contribute your own in **[SYBR-Profiles](https://github.com/tmeng94/SYBR-Profiles)**!
- **Move Profiles Between microSD & Built-in Flash:**
  - View profiles saved on **both microSD (`[SD]`) and built-in Flash (`[FL]`)** in one unified list.
  - Press **`m`** on the Profile List (or use **Move to Flash / Move to microSD** inside the **`Tab`** Actions menu) to move any profile between SD card and built-in Flash while keeping its pairing intact.
  - Automatically discovers and safely mounts existing **LittleFS**, **SPIFFS**, or **FAT** flash data partitions regardless of label (without wiping other Launcher apps' files), and checks free space before moving.
- **On-Device Editing & Wrap-Around Menus:**
  - **Remap** any button to another Cardputer-Adv key (while emulating or offline from the Profile List).
  - **Rename** buttons anytime with full uppercase support (**`Aa`** for Shift, **`Tab`** or **`Fn + Aa`** for **CAPS Lock**).
  - **Reorder** buttons (`Move Up`, `Move Down`, `Sort A–Z`, `Sort Last Added`) and sort your remote list (**`S`** toggles `A–Z` vs `Last Changed`).
  - **Wrap-Around Navigation:** Pressing **Up** on the first item jumps to the last item, and pressing **Down** on the last item wraps back to the top across every menu.
  - **Unpair This Profile** (`Fn + Backspace` held 3s), **New MAC & Unpair**, or **Forget ALL Devices** anytime.

---

## Hardware Requirements

- **M5Stack Cardputer-Adv** (`ESP32-S3FN8` / `Stamp-S3A`, 8 MB Flash)
- Optional: **FAT32 microSD card** (recommended for storing/sharing extra profiles; built-in Flash works automatically if no SD card is inserted, and profiles can be moved freely between SD and Flash)
- USB-C cable (only needed for USB flashing if not using Cardputer-Adv Launcher)

---

## Quick Start for Normal Users

Choose whichever installation method is easiest for you:

### Option 1: Cardputer-Adv Launcher / M5Launcher (Easiest — No PC Flashing Needed)
If you already run **bmorcelli's Launcher** on your Cardputer-Adv:
1. Download **`SYBR-Cardputer-Adv-Launcher.bin`** from the [GitHub Releases](https://github.com/tmeng94/SYBR/releases) page.
2. Copy the `.bin` file onto your microSD card (for example into `/apps/` or the root folder).
3. Insert the microSD card into your Cardputer-Adv, open Launcher, select `SYBR-Cardputer-Adv-Launcher.bin`, and launch! You should see **SYBR v1.2.0** in the top bar.

### Option 2: M5Burner, Browser Web Flasher, or `esptool` (Standalone Install)
To flash SYBR directly over USB-C:
1. Install via **M5Burner** (search for **SYBR** under Cardputer / Cardputer-Adv), **or** download **`SYBR-Cardputer-Adv-Merged-8MB.bin`** from the [GitHub Releases](https://github.com/tmeng94/SYBR/releases) page.
2. Put your Cardputer-Adv into **Download Mode**:
   - Slide power switch **OFF** -> Hold the **`G0`** button -> Slide power switch **ON** -> Release **`G0`**.
3. If flashing manually with the merged `.bin`, flash at address **`0x0`** using [ESP Web Tool / ESPTool-JS](https://espressif.github.io/esptool-js/) (`921600` or `115200` baud), **or** via CLI:
   ```bash
   esptool --chip esp32s3 --baud 921600 write-flash 0x0 SYBR-Cardputer-Adv-Merged-8MB.bin
   ```
4. Reset or power-cycle the Cardputer-Adv.

### Option 3: Build from Source (PlatformIO)
```bash
git clone https://github.com/tmeng94/SYBR.git
cd SYBR
pio run -t upload
pio device monitor -b 115200
```

---

## Step-by-Step User Guide

### 1. Learn a Real Bluetooth Remote (Mode 1)
1. Put your real TV/streaming remote into **pairing mode** (check your remote's manual — typically holding `Home + Back` or `Left + Menu` for a few seconds until its LED blinks).
2. On SYBR's home screen, press **`1`** (or select **1. Learn Remote**).
3. Wait for the scan to finish (remotes appear at the top). Use **`Up (;) / Down (.)`** to highlight your remote and press **`Enter`**.
4. SYBR connects, pairs if needed, and loads the remote layout.
5. On *"Press a button on the real remote..."*:
   - Press a button on the physical remote.
   - Type a clear button name (e.g., `Power`, `Up`, `OK`, `Back`, `Vol+`). Hold **`Aa`** for Shift or press **`Tab` / `Fn+Aa`** for CAPS Lock, then press **`Enter`**.
   - Press the Cardputer-Adv key you want to bind it to (for example Arrow Up `;`, `Enter`, `Backspace`, etc.), or press **`OPT`** to leave it unbound (available in `[LIST]` mode).
   - Repeat for every button you want to clone.
6. Press **`Fn + S`** to save the remote profile. Give it a name (e.g., `LivingRoomTV`) and press **`Enter`**. If that name already exists, choose **Merge (Add Buttons)** to keep existing buttons or **Overwrite (Replace)** to start fresh.

| 1. Scan & Select Remote | 2. Connected & Waiting | 3. Name Button |
| :---: | :---: | :---: |
| <img src="assets/screenshots/learn-1-scan.png" alt="Learn Mode - Scan Devices" width="250" /> | <img src="assets/screenshots/learn-2-paired.png" alt="Learn Mode - Connected and Waiting" width="250" /> | <img src="assets/screenshots/learn-3-rename.png" alt="Learn Mode - Name Button" width="250" /> |

| 4. Bind Cardputer-Adv Key | 5. Button Learned (`Fn+S` to Save) |
| :---: | :---: |
| <img src="assets/screenshots/learn-4-mapping.png" alt="Learn Mode - Bind Cardputer-Adv Key" width="250" /> | <img src="assets/screenshots/learn-5-learned.png" alt="Learn Mode - Button Learned" width="250" /> |

### 2. Emulate a Remote & Pair with Your TV / Device (Mode 2)
1. On the home screen, press **`2`** (or select **2. Emulate Remote**).
2. Choose your saved profile (`[SD]` or `[FL]`, or **Standard HID Fallback**) and press **`Enter`**.
3. On your TV / streaming stick / phone / PC, open Bluetooth settings -> **Add accessory / Pair new device** and select the remote name.
4. Once status shows **`PAIRED`** (`Connected & Paired`), press bound keys in **`[KEYS]`** mode or press **`OPT`** to switch to **`[LIST]`** mode and send any button with **`Enter`**.

> **Tip:** Press **`Tab`** on the Profile List screen to edit a saved profile **or Standard HID Fallback** offline (Edit BLE Name, BLE Type, Save as Profile, Remap keys, Rename/Reorder buttons, Learn More Buttons, or Move between SD & Flash) before starting Bluetooth.

| Ready to Pair (`PAIRING`) | Connected & Sending Keys (`PAIRED`) |
| :---: | :---: |
| <img src="assets/screenshots/emulate-1-not-paired.png" alt="Emulate Mode - Ready to Pair" width="250" /> | <img src="assets/screenshots/emulate-2-paired.png" alt="Emulate Mode - Connected and Paired" width="250" /> |

### 3. Add More Buttons to an Existing Remote
Forgot a button when first cloning your remote? You can add new buttons anytime without losing existing ones or breaking your TV pairing:
- **From a Saved Profile (Recommended):** Open the profile in Mode 2 (or press **`Tab`** on the Profile List to edit offline), open the **`Tab`** Actions menu, select **`Learn More Buttons`**, pick your real remote, record the new buttons, and press **`Fn + S`** to save the update.
- **From Learn Mode:** Learn the extra buttons in Mode 1, press **`Fn + S`**, enter the exact same profile name, and select **`1. Merge (Add Buttons)`**.

### 4. Move Profiles Between microSD and Built-in Flash
- New profiles automatically save to **microSD** when a card is inserted, or to **built-in Flash** when no card is inserted.
- To copy a profile between storage locations (for example, moving your favorite TV remote to built-in Flash so you don't need an SD card inserted, or offloading profiles to SD):
  - Highlight any saved profile in the Profile List and press **`m`**, **or** open the **`Tab`** Actions menu and choose **Move to Flash** / **Move to microSD**.
  - Before moving to built-in Flash, SYBR checks available space with a safety margin to protect internal storage (especially important when running inside Cardputer-Adv Launcher).

### 5. Manage Buttons, Sort Lists & Switch Devices
- While emulating (or editing offline), press **`Tab`** (or **`Fn + Tab`**) to open the **Actions Menu**:
  - **Remap Key:** Pick any learned button and press its new Cardputer-Adv key.
  - **Rename Button:** Edit the button label using Shift / CAPS Lock.
  - **Move Button Up / Down**, **Sort A–Z**, **Sort Last Added**.
  - **Edit BLE Name:** Change the advertised Bluetooth name (available on both saved profiles and **Standard HID Fallback**; short names ≤18 chars fit directly in primary advertising packets).
  - **BLE Type:** Switch advertised device type between **`Keyboard`**, **`Remote`**, and **`HID`**.
  - **Save as Profile:** Save a customized **Standard HID Fallback** as a standalone `.json` profile with its own independent Bluetooth address.
  - **Learn More Buttons:** Connect to the physical remote again and append new buttons to this profile.
  - **Unpair This Profile** or **New MAC & Unpair** (generates a fresh Bluetooth address if a TV box caches old accessory info).
  - **Forget ALL Devices** (clears all saved SYBR pairings).
  - **Move to Flash / Move to microSD**.
- On the Profile List screen, press **`S`** to toggle between **A–Z** and **Last Changed** sorting.

| Actions Menu: Remap, Rename, Sort | Actions Menu: Unpair, New MAC, Move Storage |
| :---: | :---: |
| <img src="assets/screenshots/emulate-3-menu-1.png" alt="Actions Menu - Remap, Rename, Reorder, Sort" width="250" /> | <img src="assets/screenshots/emulate-4-menu-2.png" alt="Actions Menu - Unpair, New MAC, Move to Flash, Help" width="250" /> |

### 6. Download Ready-Made Profiles, Share & Contribute
- **Download Ready-to-Use Remotes:** Visit **[SYBR-Profiles](https://github.com/tmeng94/SYBR-Profiles)** to browse community-captured remote `.json` files (Amazon Fire TV, onn. Android TV, TiVo Stream 4K, LEONET Life Stick, and more). Simply copy any `.json` file to `/sybr/remotes/` on your microSD card and start using it right away in Mode 2 — no physical remote needed!
- **Contribute Your Own Remotes:** Captured a remote that isn't listed yet, or added extra buttons to an existing one? Share it with the community by following the **[SYBR-Profiles Contributing Guide](https://github.com/tmeng94/SYBR-Profiles/blob/main/CONTRIBUTING.md)** (you can upload directly in your browser — no coding required).
- **Privacy Guarantee:** Every saved `.json` file stores only button layouts — **zero device addresses and zero pairing keys** — so sharing is always safe, and each Cardputer-Adv automatically creates its own private Bluetooth identity.

---

## Keyboard Shortcuts Reference

| Context | Key Combination | Action |
| :--- | :--- | :--- |
| **Main Menu** | **`1`** / **`2`** | Quick-enter Learn Mode / Emulate Mode |
| **Navigation** | **`;` `.` `,` `/`** | Up / Down / Left / Right (wrap-around in all menus) |
| **Navigation** | **`Enter`** / **`Esc (\`)`** | Confirm / Back |
| **Text Prompts** | Hold **`Aa`** | Shift (temporary uppercase / symbols) |
| **Text Prompts** | **`Tab`** or **`Fn + Aa`** | Toggle **`[CAPS]`** Lock |
| **Learn Mode** | **`Fn + S`** | Save (or merge/update) learned profile |
| **Learn Mode** | **`Fn + Esc`** | Exit Learn Mode cleanly |
| **Profile List** | **`m`** | Move selected profile between microSD and Flash |
| **Profile List** | **`S`** | Toggle sort order (`A–Z` / `Last Changed`) |
| **Profile List** | **`Tab`** | Edit saved profile or **Standard HID Fallback** offline |
| **Emulate Mode** | **`OPT`** | Toggle between **`[KEYS]`** and **`[LIST]`** mode |
| **Emulate Mode** | **`Tab`** or **`Fn + Tab`** | Open Actions Menu (Remap, Rename, Add Buttons, Move, Unpair, Help) |
| **Emulate Mode** | Hold **`Fn + Bksp`** (3s) | Unpair current profile only & re-enter pairing mode |
| **Emulate Mode** | **`Fn + Esc`** | Disconnect and return to Profile List |

---

## Troubleshooting

- **TV Stick stalls during first pairing (e.g., Android TV / Fire TV):**
  If a TV box pauses on the first pairing attempt, press **`Fn + Esc`** once and re-enter the profile, or open **Actions -> New MAC & Unpair** to give the TV box a fresh address (and remove any old entry from the TV's Bluetooth menu first).
- **Cannot move a profile to built-in Flash (`NoFS` / `0KB` / `Flash FS unsupported`):**
  SYBR automatically mounts any writable **LittleFS**, **SPIFFS**, or **FAT** data partition (and keeps a safe free-space margin). Under **bmorcelli's Launcher**, if no data partition exists—or if it contains leftover unformatted data—SYBR shows `NoFS` / `Flash: None` or `Flash FS unsupported (kept safe)` instead of wiping other apps' files. Create and format a small `SPIFFS`/`LittleFS`/`FAT` partition (e.g., 256 KB–1 MB) once in Launcher's **PMan** (Partition Manager) to enable built-in Flash storage.
- **Upload fails over USB-C:**
  Enter **Download Mode**: Power **OFF** -> Hold **`G0`** -> Power **ON** -> Release **`G0`**, then flash again.
- **Need diagnostic logs:**
  Connect via USB-C at **115200 baud** (`monitor_dtr = 0`, `monitor_rts = 0`) to inspect detailed serial logs.

---

## License

Licensed under the [MIT License](LICENSE). Copyright (c) 2026 Te Meng.

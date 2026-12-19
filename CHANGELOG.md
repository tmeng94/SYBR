# Changelog

All notable changes to **SYBR** (*Save Your Bluetooth Remotes*) are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [1.2.0] - 2026-12-19

### Added
- **Customizable BLE Identity (`Edit BLE Name` & `BLE Type`):** Edit the advertised Bluetooth device name (up to 24 chars, blank resets to `SYBR HID` on Fallback) and GAP appearance type (`Keyboard` `0x03C1`, `Remote` `0x0180`, or `HID` `0x03C0`) on both **Standard HID Fallback** and saved profiles. Changes persist to NVS (Fallback) or JSON (saved profiles) and restart advertising immediately when edited live.
- **Offline Edit & `Save as Profile` for Standard HID Fallback:** Pressing **`Tab`** on **Standard HID Fallback** in the Profile List opens offline editing, and **Save as Profile** saves a customized fallback as a standalone `/sybr/remotes/*.json` profile with its own independent Bluetooth address.
- **Expanded 37-Button Standard HID Fallback:** Expanded the built-in generic remote with unified Android TV & media controls (`Up/Down/Left/Right`, `OK`, `Back`, `Esc`, `Home`, `Menu`, `Power`, `Play/Pause`, `Vol Up/Down`, `Mute`, `Rewind`, `Fast Forward`, `Stop`, `Channel Up/Down`, `Guide`, `Search`, `Info`, `Captions`, `Red/Green/Yellow/Blue`, and `0`–`9`) with zero duplicate key bindings.
- **Multi-Filesystem Flash Auto-Discovery (Launcher Support):** Scans the live ESP32 partition table at boot, logs every partition to Serial, and non-destructively mounts **LittleFS** (`0x83`), **SPIFFS** (`0x82`), or non-system **FAT** (`0x81`, skipping `sys`/`system`) data partitions regardless of label.
- **Learn Mode Advertisement Diagnostics:** Captures and logs `advType` (`ADV_IND`, `DIR_IND`, `SCAN_IND`, `NONCONN`, `SCAN_RSP`), `addrType`, and `connectable` for discovered HID/named devices, greys out non-connectable entries, and prints targeted messages (`Directed reconnect`, `Not connectable`, `Pairing Refused`, and `connect()` error codes).
- **Project Cover Banner & SYBR-Profiles Links:** Added `assets/cover.png` to all four READMEs (English, 简体中文, 繁體中文, 日本語) and added links to **[SYBR-Profiles](https://github.com/tmeng94/SYBR-Profiles)** for downloading and contributing community remote `.json` files.

### Changed
- **Primary `ADV_IND` Name Placement:** When the advertised BLE name fits inside the 31-byte primary advertising packet (≤18 chars alongside Flags, Appearance, and `0x1812`), SYBR places it directly in `ADV_IND` instead of Scan Response so passive auto-pairers detect it immediately.
- **3-Tier Adaptive Learn Mode Pairing:** Clears stale local bonds before connecting, attempts LE Secure Connections Just Works (`SC=true`) first, falls back to Legacy BLE Just Works (`SC=false`) for older remotes, and finally continues unencrypted if needed.
- **Launcher PMan Safety & Space Scaling:** Only formats a flash data partition when its first 4 KB are completely erased (`0xFF` or `0x00`) to avoid wiping other Launcher apps' data. Scales the flash free-space safety reserve for smaller PMan partitions (`max(8 KB, min(24 KB, total / 4))`).
- **Clearer Flash Status & Version Bump:** Shows `NoFS` / `Flash: None (add in Launcher PMan)` or `Flash FS unsupported (kept safe)` instead of misleading `0KB` errors when no mountable data partition is present. Updated home version badge to `v1.2.0` and updated all four READMEs.

### Fixed
- **8-Second Learn Mode Scan Delay:** Overrode `onDiscovered()` and set `setScanResponseTimeout(300)` so remotes whose name/`0x1812` appear in primary advertisements show up almost immediately instead of waiting for scan completion.
- **Standard HID Fallback `Home` Key Binding:** Fixed `Home` shortcut coordinate from `g` `(6, 2)` to `h` `(7, 2)`.
- **SPIFFS Flat-Path Handling:** Added virtual `/sybr/remotes/` prefix listing, directory no-op handling, legacy migration prefix matching, and 30-character path-length checks when mounted on a SPIFFS partition.

## [1.1.0] - 2026-12-18

### Added
- **Learn More Buttons (Append & Merge):** Add new buttons to an existing saved remote profile without losing existing buttons or breaking TV pairing — via **Actions → Learn More Buttons** on a saved profile, or by entering an existing profile name in Learn Mode and choosing **Merge (Add Buttons)**.

### Changed
- Standardized official device naming to **Cardputer-Adv** across documentation.
- Refined wording in English, Simplified Chinese, Traditional Chinese, and Japanese READMEs for clarity and beginner-friendliness.
- Updated UI screenshots in `assets/screenshots/`.

## [1.0.0.1] - 2026-12-18

### Fixed
- Fixed GitHub Actions firmware release workflow tag checkout (`PR #1`) and checkout compatibility for SHA-256 repositories (`PR #3`).

## [1.0.0] - 2026-12-18

### Added
- **Mode 1 — Learn Remote (BLE Central):** NimBLE 2.x scanner (prioritizing `0x1812` HID devices by RSSI), Just Works pairing with non-fatal unencrypted fallback, capture of Device Name, Appearance, Manufacturer Data, PnP ID (`0x2A50`), full HID Report Map (`0x2A4B`), and Input Reports (`0x2A4D`/`0x2908`), plus interactive button naming and Cardputer-Adv key binding.
- **Mode 2 — Emulate Remote (BLE Peripheral):** Clean HID (`0x1812`), Device Information (`0x180A`), and Battery (`0x180F`) server with built-in **Standard HID Fallback**, `[KEYS]` and `[LIST]` modes (`OPT`), automatic zero-release reports, and per-profile unpair (`Fn + Backspace` 3s hold) / **Forget ALL Devices**.
- **Per-Profile Static Random MAC Addresses:** Isolated local BLE identity per saved profile to prevent multiple TV boxes from hijacking connections; JSON profiles store zero MAC addresses or pairing keys for privacy-safe sharing.
- **Unified microSD & Built-in Flash Storage:** Displays `[SD]` and `[FL]` profiles together, supports moving profiles between microSD and Flash (`m` key or Actions menu) with safety free-space checks, and shows the app version (`v1.0.0`) on the home screen.
- **On-Device Management & Wrap-Around Menus:** Remap keys, rename buttons (Shift / CAPS Lock), reorder/sort buttons (`Move Up/Down`, `A–Z`, `Last Added`), sort profiles (`S` key: `A–Z` / `Last Changed`), offline `Tab` editing, and wrap-around Up/Down navigation across all menus.
- **Documentation & CI:** Multi-language READMEs (English, 简体中文, 繁體中文, 日本語) with screenshots, debug-only screenshot capture build environment, and GitHub Actions release builds for Cardputer-Adv Launcher and merged 8 MB binaries.

[1.2.0]: https://github.com/tmeng94/SYBR/compare/v1.1.0...HEAD
[1.1.0]: https://github.com/tmeng94/SYBR/compare/v1.0.0.1...v1.1.0
[1.0.0.1]: https://github.com/tmeng94/SYBR/compare/v1.0.0...v1.0.0.1
[1.0.0]: https://github.com/tmeng94/SYBR/releases/tag/v1.0.0

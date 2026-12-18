# Cardputer-Adv Launcher (M5Launcher / LauncherHub) Catalog Guide

SYBR is structured so it can be launched directly from **bmorcelli's Cardputer-Adv Launcher (M5Launcher)** via microSD or OTA Firmware Catalog, as well as flashed standalone.

---

## Release Binary Overview

Every tagged release (`v*`) built by [`.github/workflows/release.yml`](../.github/workflows/release.yml) attaches:

| File | Offset / Target | Purpose |
| :--- | :--- | :--- |
| `SYBR-CardputerADV-Launcher.bin` | App partition (`0x10000`) | Launch directly from **Cardputer-Adv Launcher** (SD card or OTA Catalog) |
| `SYBR-CardputerADV-Merged-8MB.bin` | Full flash (`0x0`) | Flash via Web Flasher, M5Burner, or `esptool` onto an empty/standalone device |
| `SHA256SUMS.txt` | — | Checksums for both binaries |

> **Why Launcher compatibility works out of the box:**
> SYBR uses the standard Arduino ESP32-S3 partition layout (`default_8MB.csv`, `0x10000` app offset) and stores user profiles cleanly on microSD (`/sybr/remotes/*.json`, falling back to LittleFS) plus per-profile BLE keys/MACs in NVS.

---

## Storage Layout on microSD

When launched from Cardputer-Adv Launcher alongside other firmwares:

- `/sybr/remotes/*.json` — Saved BLE remote profiles (MAC-free & bond-free, portable across devices)
- `/sybr/screenshots/*.bmp` — `240×135` screenshots captured on-device with `Fn + P`

---

## Pre-Submission Checklist

Before submitting SYBR to the Firmware Catalog:

1. **Capture screenshots on the Cardputer ADV** using `Fn + P`, convert them to crisp PNGs (`python scripts/upscale_screenshots.py <SD>:\sybr\screenshots docs\images 3`), and add them to `README.md`.
2. **Create your first GitHub Release**:
   ```bash
   git tag v1.0.0
   git push origin v1.0.0
   ```
   Wait ~2 minutes for GitHub Actions to publish `SYBR-CardputerADV-Launcher.bin` and `SYBR-CardputerADV-Merged-8MB.bin` on the Releases page.
3. **Submit to bmorcelli/Launcher**:
   Open an issue on https://github.com/bmorcelli/Launcher/issues (or reach out via the Launcher community channels) with the metadata below.

---

## Copy-Paste Catalog Submission Details

- **App Name:** `SYBR`
- **Tagline:** Save Your Bluetooth Remotes — Standalone BLE HID Remote Cloner & Emulator
- **Category:** Bluetooth / Utilities / Remote Control
- **Supported Device:** M5Stack Cardputer ADV (`m5stack-stamps3`, ESP32-S3FN8, 8MB Flash)
- **Repository:** https://github.com/tmeng94/SYBR
- **Releases Page:** https://github.com/tmeng94/SYBR/releases
- **Launcher Binary Asset:** `SYBR-CardputerADV-Launcher.bin` (Standard single app binary, compatible with Launcher SD/OTA)
- **Standalone Merged Binary Asset:** `SYBR-CardputerADV-Merged-8MB.bin`
- **License:** MIT
- **Notes:** Pure NimBLE 2.x BLE HID implementation (no IR hardware used). Supports adaptive BLE encryption ("Just Works" bonding + unencrypted fallback), per-profile Static Random MAC isolation for controlling multiple TV sticks/devices, and on-device key remapping/renaming/reordering.

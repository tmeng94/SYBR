#include "ble_emulate.h"
#include "ble_learn.h"
#include "storage.h"
#include "types.h"
#include "ui.h"

#include <Arduino.h>
#include <M5Cardputer.h>
#include <esp_mac.h>

namespace {
UiManager         g_ui;
StorageManager    g_storage;
LearnController   g_learn;
EmulateController g_emulate;

AppMode  g_mode           = AppMode::MAIN_MENU;
int      g_menuIdx        = 0;
size_t   g_savedCount     = 0;
size_t   g_sdCount        = 0;
size_t   g_flashCount     = 0;
String   g_btMacStr;
uint32_t g_lastMenuUiMs   = 0;
bool     g_prevSerialOpen = false;

void refreshProfileCounts() {
    const auto all = g_storage.listRemoteSummaries(RemoteSortMode::ALPHABETICAL);
    g_savedCount   = all.size();
    g_sdCount      = 0;
    g_flashCount   = 0;
    for (const auto& s : all) {
        if (s.location == StorageLocation::SD) {
            g_sdCount++;
        } else {
            g_flashCount++;
        }
    }
}

void printStartupDiagnostics() {
    Serial.println();
    Serial.printf("=== SYBR %s (Save Your Bluetooth Remotes) ===\n", kAppVersion);
    Serial.printf("[UI] Display: %dx%d (rotation=%d)\n",
                  static_cast<int>(M5Cardputer.Display.width()),
                  static_cast<int>(M5Cardputer.Display.height()),
                  static_cast<int>(M5Cardputer.Display.getRotation()));
    if (g_storage.hasFlash()) {
        Serial.printf("[STORAGE] Default save target: %s | Flash: %s('%s') free=%u KB\n",
                      g_storage.backendName(),
                      g_storage.flashFsName(),
                      g_storage.flashPartitionLabel().c_str(),
                      static_cast<unsigned>(g_storage.flashFreeBytes() / 1024));
    } else {
        Serial.printf("[STORAGE] Default save target: %s | Flash: unavailable (%s)\n",
                      g_storage.backendName(),
                      g_storage.flashUnavailableReason().c_str());
    }
    Serial.printf("[MAIN] BT MAC=%s | Saved profiles=%u (SD=%u, Flash=%u)\n",
                  g_btMacStr.c_str(),
                  static_cast<unsigned>(g_savedCount),
                  static_cast<unsigned>(g_sdCount),
                  static_cast<unsigned>(g_flashCount));
}

String readBtMacString() {
    uint8_t mac[6] = {0};
    if (esp_read_mac(mac, ESP_MAC_BT) == ESP_OK) {
        char buf[20];
        snprintf(buf, sizeof(buf), "%02X:%02X:%02X:%02X:%02X:%02X",
                 mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
        return String(buf);
    }
    return "00:00:00:00:00:00";
}

int getBatteryPct() {
    const int32_t lvl = M5Cardputer.Power.getBatteryLevel();
    if (lvl < 0) return 100;
    if (lvl > 100) return 100;
    return static_cast<int>(lvl);
}

void renderMainMenu() {
    const String badge = String("[") + g_storage.backendTag() + "] " + String(getBatteryPct()) + "%";
    g_ui.beginFrame(String("SYBR ") + kAppVersion, badge, UiManager::kBarBg);

    auto& c = g_ui.canvas();
    c.setTextSize(1);
    c.setTextColor(UiManager::kTextCyan, UiManager::kBg);
    c.drawString("MAC: " + g_btMacStr, 6, 23);

    String storageLine;
    uint16_t storageColor = UiManager::kTextMuted;
    if (g_storage.hasSd()) {
        if (g_storage.hasFlash()) {
            storageLine = "Saved: " + String(g_savedCount) + " (SD:" + String(g_sdCount) +
                          " Flash:" + String(g_flashCount) + ")";
        } else {
            storageLine = "Saved: " + String(g_savedCount) + " (SD:" + String(g_sdCount) + " Flash:NoFS)";
        }
    } else if (g_storage.hasFlash()) {
        storageLine = "Flash: " + String(g_flashCount) + " saved (" +
                      String(g_storage.flashFreeBytes() / 1024) + "KB free)";
    } else {
        storageLine  = "Flash: None (add in Launcher PMan)";
        storageColor = UiManager::kTextOrange;
    }
    c.setTextColor(storageColor, UiManager::kBg);
    c.drawString(UiManager::truncateText(storageLine, 38), 6, 35);

    c.drawFastHLine(0, 47, UiManager::kWidth, 0x39E7);

    std::vector<ListItem> items = {
        {"1. Learn Remote", "BLE Central", UiManager::kTextGreen, UiManager::kTextCyan},
        {"2. Emulate Remote", "BLE HID", UiManager::kTextWhite, UiManager::kTextCyan},
    };
    g_ui.drawList(items, g_menuIdx, 54, 2);

    c.setTextColor(UiManager::kTextMuted, UiManager::kBg);
    c.drawString("Save Your Bluetooth Remotes", 6, 98);

    g_ui.drawHintBar("Up/Dn:Select  Enter:Open  1/2:Quick");
    g_ui.present();
}

void enterLearnMode() {
    g_mode = AppMode::LEARN;
    g_learn.start(g_ui, g_storage);
}

void enterEmulateMode() {
    g_mode = AppMode::EMULATE;
    g_emulate.start(g_ui, g_storage);
}

void returnToMainMenu() {
    g_mode = AppMode::MAIN_MENU;
    refreshProfileCounts();
    g_ui.resetInputEdgeState();
    renderMainMenu();
    g_lastMenuUiMs = millis();
}
}  // namespace

void setup() {
    Serial.begin(115200);
    const uint32_t serialStart = millis();
    while (!Serial && (millis() - serialStart < 1500)) {
        delay(10);
    }

    auto cfg = M5.config();
    M5Cardputer.begin(cfg, true);

    Serial.println();
    Serial.printf("=== SYBR %s (Save Your Bluetooth Remotes) ===\n", kAppVersion);

    g_ui.begin();
    g_storage.begin();
#ifdef SYBR_DEBUG_SCREENSHOT
    g_ui.setScreenshotTarget(g_storage.activeFsPtr(), g_storage.screenshotsDir());
#endif
    g_btMacStr = readBtMacString();
    refreshProfileCounts();

    g_prevSerialOpen = static_cast<bool>(Serial);
    printStartupDiagnostics();

    g_ui.resetInputEdgeState();
    renderMainMenu();
    g_lastMenuUiMs = millis();
}

void loop() {
    const bool serialOpen = static_cast<bool>(Serial);
    if (serialOpen && !g_prevSerialOpen) {
        printStartupDiagnostics();
    }
    g_prevSerialOpen = serialOpen;

    if (Serial.available() > 0) {
        while (Serial.available() > 0) {
            Serial.read();
        }
        printStartupDiagnostics();
    }

    switch (g_mode) {
        case AppMode::MAIN_MENU: {
            const InputSnapshot snap = g_ui.pollInput();
            const uint32_t      now  = millis();

            if (snap.navUp()) {
                g_menuIdx = (g_menuIdx > 0) ? (g_menuIdx - 1) : 1;
                renderMainMenu();
                g_lastMenuUiMs = now;
            } else if (snap.navDown()) {
                g_menuIdx = (g_menuIdx < 1) ? (g_menuIdx + 1) : 0;
                renderMainMenu();
                g_lastMenuUiMs = now;
            } else if (snap.isJustPressed(1, 0)) {  // '1'
                g_menuIdx = 0;
                enterLearnMode();
            } else if (snap.isJustPressed(2, 0)) {  // '2'
                g_menuIdx = 1;
                enterEmulateMode();
            } else if (snap.navEnter()) {
                if (g_menuIdx == 0) {
                    enterLearnMode();
                } else {
                    enterEmulateMode();
                }
            } else if (now - g_lastMenuUiMs >= 15000) {
                renderMainMenu();
                g_lastMenuUiMs = now;
            }
            break;
        }

        case AppMode::LEARN: {
            if (!g_learn.update(g_ui, g_storage)) {
                if (g_learn.wantsReturnToEmulate()) {
                    enterEmulateMode();
                } else {
                    returnToMainMenu();
                }
            }
            break;
        }

        case AppMode::EMULATE: {
            if (!g_emulate.update(g_ui, g_storage)) {
                String          stem;
                StorageLocation loc = StorageLocation::SD;
                RemoteProfile   baseProfile;
                if (g_emulate.consumeAppendLearnRequest(stem, loc, baseProfile)) {
                    g_emulate.stop();
                    g_mode = AppMode::LEARN;
                    g_learn.startAppend(g_ui, g_storage, stem, loc, baseProfile);
                } else {
                    g_emulate.stop();
                    returnToMainMenu();
                }
            }
            break;
        }
    }

    delay(10);
}

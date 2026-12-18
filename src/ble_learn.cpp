#include "ble_learn.h"

#include <algorithm>

namespace {
class LearnScanCallbacks : public NimBLEScanCallbacks {
  public:
    explicit LearnScanCallbacks(LearnController* owner) : m_owner(owner) {}

    void onResult(const NimBLEAdvertisedDevice* advertisedDevice) override {
        if (m_owner && advertisedDevice) {
            m_owner->onScanResult(advertisedDevice);
        }
    }

    void onScanEnd(const NimBLEScanResults& /*scanResults*/, int reason) override {
        Serial.printf("[LEARN] Scan ended (reason=%d)\n", reason);
        if (m_owner) {
            m_owner->onScanEnded();
        }
    }

  private:
    LearnController* m_owner;
};

class LearnClientCallbacks : public NimBLEClientCallbacks {
  public:
    explicit LearnClientCallbacks(LearnController* owner) : m_owner(owner) {}

    void onConnect(NimBLEClient* pClient) override {
        Serial.printf("[LEARN] Client connected to %s\n", pClient->getPeerAddress().toString().c_str());
    }

    void onConnectFail(NimBLEClient* pClient, int reason) override {
        Serial.printf("[LEARN] Client connect failed (%s), reason=%d\n",
                      pClient->getPeerAddress().toString().c_str(),
                      reason);
    }

    void onDisconnect(NimBLEClient* /*pClient*/, int reason) override {
        Serial.printf("[LEARN] Client disconnected (reason=%d)\n", reason);
        if (m_owner) {
            m_owner->onClientDisconnected(reason);
        }
    }

    void onAuthenticationComplete(NimBLEConnInfo& connInfo) override {
        Serial.printf("[LEARN] Auth complete: encrypted=%s, bonded=%s, auth=%s, keySize=%u\n",
                      connInfo.isEncrypted() ? "yes" : "no",
                      connInfo.isBonded() ? "yes" : "no",
                      connInfo.isAuthenticated() ? "yes" : "no",
                      connInfo.getSecKeySize());
    }

    void onMTUChange(NimBLEClient* /*pClient*/, uint16_t MTU) override {
        Serial.printf("[LEARN] MTU changed to %u\n", MTU);
    }

  private:
    LearnController* m_owner;
};
}  // namespace

void LearnController::start(UiManager& ui, StorageManager& /*storage*/) {
    Serial.println("[LEARN] Entering Learn Mode (BLE Central)");
    ui.drawMessage("Learn Remote", "Initializing NimBLE Central...", "", "", "Please wait...", UiManager::kAccentTeal);

    if (NimBLEDevice::isInitialized()) {
        NimBLEDevice::deinit(true);
        delay(100);
    }

    NimBLEDevice::init("SYBR-Learn");
    NimBLEDevice::setOwnAddrType(BLE_OWN_ADDR_PUBLIC);
    NimBLEDevice::setSecurityAuth(true, false, true);  // Bond=true, MITM=false, SC=true ("Just Works")
    NimBLEDevice::setSecurityIOCap(BLE_HS_IO_NO_INPUT_OUTPUT);
    NimBLEDevice::setSecurityInitKey(BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID);
    NimBLEDevice::setSecurityRespKey(BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID);
    NimBLEDevice::setMTU(255);

    m_pScanCb = new LearnScanCallbacks(this);
    m_pScan   = NimBLEDevice::getScan();
    m_pScan->setScanCallbacks(m_pScanCb, true);
    m_pScan->setActiveScan(true);
    m_pScan->setInterval(45);
    m_pScan->setWindow(30);
    m_pScan->setMaxResults(0);

    m_selectedIdx = 0;
    m_state       = State::SCANNING;
    startScan();
    ui.resetInputEdgeState();
    renderScanning(ui);
}

void LearnController::stop() {
    Serial.println("[LEARN] Stopping Learn Mode & tearing down NimBLE");
    m_captureEnabled = false;

    if (m_pScan && m_pScan->isScanning()) {
        m_pScan->stop();
    }
    disconnectClient();

    if (m_pScan) {
        m_pScan->setScanCallbacks(nullptr);
        m_pScan = nullptr;
    }
    delete m_pScanCb;
    m_pScanCb = nullptr;

    m_devices.clear();

    if (NimBLEDevice::isInitialized()) {
        if (!NimBLEDevice::deinit(true)) {
            Serial.println("[LEARN] NimBLE deinit failed; restarting ESP32");
            delay(100);
            ESP.restart();
        }
    }
    delay(80);
}

void LearnController::startScan() {
    portENTER_CRITICAL(&m_mux);
    m_devices.clear();
    m_scanActive = true;
    portEXIT_CRITICAL(&m_mux);
    m_selectedIdx = 0;

    if (m_pScan) {
        m_pScan->clearResults();
        const bool ok = m_pScan->start(8000, false, true);  // 8000 ms
        Serial.printf("[LEARN] Scan start(8000ms): %s\n", ok ? "OK" : "FAIL");
        if (!ok) {
            portENTER_CRITICAL(&m_mux);
            m_scanActive = false;
            portEXIT_CRITICAL(&m_mux);
        }
    }
}

void LearnController::onScanResult(const NimBLEAdvertisedDevice* dev) {
    ScannedDeviceInfo info;
    info.address    = dev->getAddress();
    info.rssi       = dev->getRSSI();
    info.hasHid     = dev->isAdvertisingService(NimBLEUUID(static_cast<uint16_t>(0x1812)));
    info.appearance = dev->haveAppearance() ? dev->getAppearance() : 0x03C0;

    if (dev->haveName()) {
        info.name = String(dev->getName().c_str());
    }
    if (dev->haveManufacturerData()) {
        const std::string mfg = dev->getManufacturerData(0);
        info.manufacturerData.assign(mfg.begin(), mfg.end());
    }

    portENTER_CRITICAL(&m_mux);
    bool updated = false;
    for (auto& existing : m_devices) {
        if (existing.address == info.address) {
            existing.rssi   = info.rssi;
            existing.hasHid = existing.hasHid || info.hasHid;
            if (!info.name.isEmpty()) {
                existing.name = info.name;
            }
            if (dev->haveAppearance()) {
                existing.appearance = info.appearance;
            }
            if (!info.manufacturerData.empty()) {
                existing.manufacturerData = info.manufacturerData;
            }
            updated = true;
            break;
        }
    }
    if (!updated && m_devices.size() < 40) {
        m_devices.push_back(info);
    }

    std::sort(m_devices.begin(), m_devices.end(), [](const ScannedDeviceInfo& a, const ScannedDeviceInfo& b) {
        if (a.hasHid != b.hasHid) {
            return a.hasHid > b.hasHid;
        }
        return a.rssi > b.rssi;
    });
    portEXIT_CRITICAL(&m_mux);
}

void LearnController::onScanEnded() {
    portENTER_CRITICAL(&m_mux);
    m_scanActive = false;
    portEXIT_CRITICAL(&m_mux);
}

void LearnController::onClientDisconnected(int /*reason*/) {
    m_clientConnected = false;
    m_captureEnabled  = false;
}

void LearnController::onNotification(uint8_t reportId, const uint8_t* data, size_t len) {
    if (!data || len == 0) {
        return;
    }

    if (isAllZero(data, len)) {
        portENTER_CRITICAL(&m_mux);
        m_releaseLenByRid[reportId] = static_cast<uint8_t>(std::min<size_t>(len, 64));
        portEXIT_CRITICAL(&m_mux);
        return;
    }

    portENTER_CRITICAL(&m_mux);
    if (m_captureEnabled && !m_hasCaptured) {
        m_capturedReportId = reportId;
        m_capturedBytes.assign(data, data + len);
        m_hasCaptured    = true;
        m_captureEnabled = false;
    }
    portEXIT_CRITICAL(&m_mux);
}

void LearnController::disconnectClient() {
    m_captureEnabled  = false;
    m_clientConnected = false;
    if (m_pClient) {
        if (m_pClient->isConnected()) {
            m_pClient->disconnect();
        }
        NimBLEDevice::deleteClient(m_pClient);
        m_pClient   = nullptr;
        m_pClientCb = nullptr;  // deleteCallbacks=true in setClientCallbacks
    }
}

bool LearnController::connectAndCapture(UiManager& ui, const ScannedDeviceInfo& target) {
    if (m_pScan && m_pScan->isScanning()) {
        m_pScan->stop();
    }
    portENTER_CRITICAL(&m_mux);
    m_scanActive = false;
    portEXIT_CRITICAL(&m_mux);

    disconnectClient();

    m_profile                  = RemoteProfile{};
    m_profile.deviceName       = target.name.isEmpty() ? String(target.address.toString().c_str()) : target.name;
    m_profile.profileName      = StorageManager::sanitizeFilename(m_profile.deviceName);
    m_profile.appearance       = target.appearance;
    m_profile.manufacturerData = target.manufacturerData;
    m_linkEncrypted            = false;
    m_lastLearnedName          = "";
    m_nextBtnOrder             = 1;
    m_releaseLenByRid.clear();

    ui.drawMessage("Connecting...",
                   m_profile.deviceName,
                   String(target.address.toString().c_str()),
                   "Opening BLE link...",
                   "",
                   UiManager::kAccentTeal);

    m_pClient   = NimBLEDevice::createClient();
    m_pClientCb = new LearnClientCallbacks(this);
    m_pClient->setClientCallbacks(m_pClientCb, true);
    m_pClient->setConnectTimeout(10000);  // 10000 ms

    Serial.printf("[LEARN] Connecting to %s (%s)\n",
                  m_profile.deviceName.c_str(),
                  target.address.toString().c_str());

    if (!m_pClient->connect(target.address)) {
        m_errorTitle = "Connect Failed";
        m_errorLine1 = m_profile.deviceName;
        m_errorLine2 = "rc=" + String(m_pClient->getLastError()) + " (put remote in pairing?)";
        disconnectClient();
        return false;
    }
    m_clientConnected = true;

    ui.drawMessage("Securing Link...",
                   m_profile.deviceName,
                   "Trying Just-Works pairing...",
                   "(Non-fatal if unencrypted)",
                   "",
                   UiManager::kAccentTeal);

    bool secured = m_pClient->secureConnection();
    if (!secured) {
        const int err = m_pClient->getLastError();
        Serial.printf("[LEARN] secureConnection() non-fatal miss (rc=%d); continuing unencrypted\n", err);
        if (!m_pClient->isConnected()) {
            Serial.println("[LEARN] Remote dropped after pairing rejection; reconnecting unencrypted...");
            delay(150);
            if (!m_pClient->connect(target.address)) {
                m_errorTitle = "Reconnect Failed";
                m_errorLine1 = m_profile.deviceName;
                m_errorLine2 = "Peer rejected unencrypted fallback";
                disconnectClient();
                return false;
            }
            m_clientConnected = true;
        }
    } else {
        const NimBLEConnInfo ci = m_pClient->getConnInfo();
        m_linkEncrypted         = ci.isEncrypted();
        Serial.printf("[LEARN] Link secured: encrypted=%s bonded=%s\n",
                      m_linkEncrypted ? "yes" : "no",
                      ci.isBonded() ? "yes" : "no");
    }

    ui.drawMessage("Reading GATT...",
                   m_profile.deviceName,
                   m_linkEncrypted ? "Encrypted link" : "Unencrypted link",
                   "Discovering HID & Device Info...",
                   "",
                   UiManager::kAccentTeal);

    // GAP Service (0x1800): Name (0x2A00) & Appearance (0x2A01)
    if (NimBLERemoteService* gapSvc = m_pClient->getService(NimBLEUUID(static_cast<uint16_t>(0x1800)))) {
        if (NimBLERemoteCharacteristic* nameChr = gapSvc->getCharacteristic(NimBLEUUID(static_cast<uint16_t>(0x2A00)))) {
            if (nameChr->canRead()) {
                const NimBLEAttValue val = nameChr->readValue();
                if (val.size() > 0) {
                    String gattName;
                    gattName.reserve(val.size());
                    for (size_t i = 0; i < val.size(); ++i) {
                        const char c = static_cast<char>(val[i]);
                        if (c >= 0x20 && c <= 0x7E) gattName += c;
                    }
                    if (!gattName.isEmpty()) {
                        m_profile.deviceName  = gattName;
                        m_profile.profileName = StorageManager::sanitizeFilename(gattName);
                    }
                }
            }
        }
        if (NimBLERemoteCharacteristic* appChr = gapSvc->getCharacteristic(NimBLEUUID(static_cast<uint16_t>(0x2A01)))) {
            if (appChr->canRead()) {
                const NimBLEAttValue val = appChr->readValue();
                if (val.size() >= 2) {
                    m_profile.appearance = static_cast<uint16_t>(val[0]) | (static_cast<uint16_t>(val[1]) << 8);
                }
            }
        }
    }

    // Device Information (0x180A): PnP ID (0x2A50)
    if (NimBLERemoteService* disSvc = m_pClient->getService(NimBLEUUID(static_cast<uint16_t>(0x180A)))) {
        if (NimBLERemoteCharacteristic* pnpChr = disSvc->getCharacteristic(NimBLEUUID(static_cast<uint16_t>(0x2A50)))) {
            if (pnpChr->canRead()) {
                const NimBLEAttValue val = pnpChr->readValue();
                if (val.size() > 0) {
                    m_profile.pnpId.assign(val.data(), val.data() + val.size());
                }
            }
        }
    }

    Serial.printf("[LEARN] Name='%s' Appearance=0x%04X Mfg=%s PnP=%s\n",
                  m_profile.deviceName.c_str(),
                  m_profile.appearance,
                  bytesToHex(m_profile.manufacturerData).c_str(),
                  bytesToHex(m_profile.pnpId).c_str());

    // HID Service (0x1812)
    NimBLERemoteService* hidSvc = m_pClient->getService(NimBLEUUID(static_cast<uint16_t>(0x1812)));
    if (!hidSvc) {
        m_errorTitle = "No HID Service";
        m_errorLine1 = m_profile.deviceName;
        m_errorLine2 = "Service 0x1812 not found";
        disconnectClient();
        return false;
    }

    if (NimBLERemoteCharacteristic* mapChr = hidSvc->getCharacteristic(NimBLEUUID(static_cast<uint16_t>(0x2A4B)))) {
        if (mapChr->canRead()) {
            const NimBLEAttValue val = mapChr->readValue();
            m_profile.reportMap.assign(val.data(), val.data() + val.size());
            Serial.printf("[LEARN] Report Map (%u bytes): %s\n",
                          static_cast<unsigned>(m_profile.reportMap.size()),
                          bytesToHex(m_profile.reportMap).c_str());
        }
    }

    // Discover all characteristics & subscribe to every HID Input Report (0x2A4D)
    const auto& chars = hidSvc->getCharacteristics(true);
    const NimBLEUUID reportUuid(static_cast<uint16_t>(0x2A4D));
    const NimBLEUUID reportRefUuid(static_cast<uint16_t>(0x2908));
    int subscribedCount = 0;

    for (NimBLERemoteCharacteristic* chr : chars) {
        if (!chr || chr->getUUID() != reportUuid || !chr->canNotify()) {
            continue;
        }
        chr->getDescriptors(true);
        uint8_t reportId   = 0;
        uint8_t reportType = 0x01;  // Default to Input if descriptor absent

        if (NimBLERemoteDescriptor* refDsc = chr->getDescriptor(reportRefUuid)) {
            const NimBLEAttValue refVal = refDsc->readValue();
            if (refVal.size() >= 2) {
                reportId   = refVal[0];
                reportType = refVal[1];
            }
        }

        Serial.printf("[LEARN] 0x2A4D handle=0x%04X reportId=0x%02X type=0x%02X\n",
                      chr->getHandle(),
                      reportId,
                      reportType);

        if (reportType != 0x01) {
            continue;
        }

        bool seenRid = false;
        for (const auto& info : m_profile.inputReports) {
            if (info.reportId == reportId) {
                seenRid = true;
                break;
            }
        }
        if (!seenRid) {
            m_profile.inputReports.push_back({reportId, 0});
        }

        const bool subOk = chr->subscribe(
            true,
            [this, reportId](NimBLERemoteCharacteristic* /*c*/, uint8_t* pData, size_t len, bool /*isNotify*/) {
                this->onNotification(reportId, pData, len);
            },
            true);

        Serial.printf("[LEARN] Subscribe reportId=0x%02X => %s\n", reportId, subOk ? "OK" : "FAIL");
        if (subOk) {
            subscribedCount++;
        }
    }

    if (subscribedCount == 0) {
        m_errorTitle = "No Input Reports";
        m_errorLine1 = m_profile.deviceName;
        m_errorLine2 = "Could not subscribe to 0x2A4D";
        disconnectClient();
        return false;
    }

    portENTER_CRITICAL(&m_mux);
    m_hasCaptured    = false;
    m_captureEnabled = true;
    portEXIT_CRITICAL(&m_mux);
    return true;
}

void LearnController::renderScanning(UiManager& ui) {
    portENTER_CRITICAL(&m_mux);
    std::vector<ScannedDeviceInfo> snapshot = m_devices;
    const bool scanning                     = m_scanActive;
    portEXIT_CRITICAL(&m_mux);

    const String badge = scanning ? "SCAN.." : String(snapshot.size()) + " found";
    ui.beginFrame("Learn: Select Remote", badge, UiManager::kAccentTeal);

    std::vector<ListItem> items;
    items.reserve(snapshot.size());
    for (const auto& d : snapshot) {
        ListItem item;
        const String baseName = d.name.isEmpty() ? String(d.address.toString().c_str()) : d.name;
        item.label            = d.hasHid ? ("[HID] " + baseName) : baseName;
        item.tag              = String(d.rssi) + "dBm";
        item.labelColor       = d.hasHid ? UiManager::kTextGreen : UiManager::kTextWhite;
        item.tagColor         = d.hasHid ? UiManager::kTextCyan : UiManager::kTextMuted;
        items.push_back(item);
    }

    if (!items.empty()) {
        m_selectedIdx = std::max(0, std::min(m_selectedIdx, static_cast<int>(items.size()) - 1));
    } else {
        m_selectedIdx = 0;
    }
    ui.drawList(items, m_selectedIdx, 21, 6);
    ui.drawHintBar("Up/Dn:Sel Ent:Pair r:Scan Esc:Back");
    ui.present();
}

void LearnController::renderWaitPress(UiManager& ui) {
    const String badge = m_clientConnected ? (m_linkEncrypted ? "ENC" : "PLAIN") : "DISC";
    ui.beginFrame("Learn: " + m_profile.deviceName, badge, UiManager::kAccentTeal);

    auto& c = ui.canvas();
    c.setTextSize(1);

    c.setTextColor(UiManager::kTextGreen, UiManager::kBg);
    c.drawString("Press a button on the real remote...", 6, 26);

    c.setTextColor(UiManager::kTextCyan, UiManager::kBg);
    c.drawString("Learned: " + String(m_profile.buttons.size()) + "  ReportMap: " +
                     String(m_profile.reportMap.size()) + "B",
                 6,
                 46);

    c.setTextColor(UiManager::kTextWhite, UiManager::kBg);
    if (!m_lastLearnedName.isEmpty()) {
        c.drawString(UiManager::truncateText("Last: " + m_lastLearnedName, 38), 6, 66);
    } else {
        c.drawString("Waiting for non-zero HID report...", 6, 66);
    }

    if (!m_clientConnected) {
        c.setTextColor(UiManager::kTextRed, UiManager::kBg);
        c.drawString("Remote disconnected (Fn+S still saves)", 6, 86);
    } else {
        c.setTextColor(UiManager::kTextMuted, UiManager::kBg);
        c.drawString("All-zero release reports ignored", 6, 86);
    }

    ui.drawHintBar("Fn+S:Save JSON  Esc:Main Menu");
    ui.present();
}

bool LearnController::update(UiManager& ui, StorageManager& storage) {
    const InputSnapshot snap = ui.pollInput();
    const uint32_t      now  = millis();

    switch (m_state) {
        case State::SCANNING: {
            if (snap.navBack() || snap.navFnEsc()) {
                stop();
                return false;
            }
            if (snap.isJustPressed(4, 1)) {  // 'r'
                startScan();
            }
            if (snap.navUp() && m_selectedIdx > 0) {
                m_selectedIdx--;
                renderScanning(ui);
                m_lastUiMs = now;
            } else if (snap.navDown()) {
                portENTER_CRITICAL(&m_mux);
                const int maxIdx = static_cast<int>(m_devices.size()) - 1;
                portEXIT_CRITICAL(&m_mux);
                if (m_selectedIdx < maxIdx) {
                    m_selectedIdx++;
                    renderScanning(ui);
                    m_lastUiMs = now;
                }
            } else if (snap.navEnter()) {
                ScannedDeviceInfo target;
                bool              valid = false;
                portENTER_CRITICAL(&m_mux);
                if (!m_devices.empty() && m_selectedIdx >= 0 && m_selectedIdx < static_cast<int>(m_devices.size())) {
                    target = m_devices[m_selectedIdx];
                    valid  = true;
                }
                portEXIT_CRITICAL(&m_mux);
                if (valid) {
                    m_state = State::CONNECTING;
                    if (connectAndCapture(ui, target)) {
                        m_state = State::WAIT_PRESS;
                        ui.resetInputEdgeState();
                        renderWaitPress(ui);
                    } else {
                        m_state = State::ERROR_SCREEN;
                        ui.resetInputEdgeState();
                        ui.drawMessage(m_errorTitle,
                                       m_errorLine1,
                                       m_errorLine2,
                                       "",
                                       "Press any key to return to scan",
                                       UiManager::kTextRed);
                    }
                    m_lastUiMs = millis();
                }
                return true;
            }

            if (now - m_lastUiMs >= 250) {
                renderScanning(ui);
                m_lastUiMs = now;
            }
            break;
        }

        case State::ERROR_SCREEN: {
            if (!snap.justPressed.empty()) {
                m_state = State::SCANNING;
                startScan();
                renderScanning(ui);
                m_lastUiMs = now;
            }
            break;
        }

        case State::WAIT_PRESS: {
            if (snap.navBack() || snap.navFnEsc()) {
                stop();
                return false;
            }
            // Fn + S ('s' is at x=3, y=2)
            if (snap.fn && snap.isJustPressed(3, 2)) {
                portENTER_CRITICAL(&m_mux);
                m_captureEnabled = false;
                portEXIT_CRITICAL(&m_mux);
                m_inputText = StorageManager::sanitizeFilename(m_profile.profileName);
                m_state     = State::NAME_REMOTE;
                ui.drawTextPrompt("Save Remote Profile",
                                  String("Target: ") + storage.backendName() + " (/sybr/remotes/)",
                                  m_inputText,
                                  "Tab:CAPS Aa:Shift Ent:OK Fn+Esc:Back",
                                  UiManager::kAccentTeal);
                break;
            }

            bool                 gotPacket = false;
            uint8_t              rid       = 0;
            std::vector<uint8_t> bytes;
            portENTER_CRITICAL(&m_mux);
            if (m_hasCaptured) {
                gotPacket     = true;
                rid           = m_capturedReportId;
                bytes         = m_capturedBytes;
                m_hasCaptured = false;
            }
            portEXIT_CRITICAL(&m_mux);

            if (gotPacket) {
                Serial.printf("[LEARN] Captured HID press: reportId=0x%02X len=%u bytes=%s\n",
                              rid,
                              static_cast<unsigned>(bytes.size()),
                              bytesToHexSpaced(bytes).c_str());

                m_pendingBtn               = LearnedButton{};
                m_pendingBtn.reportId      = rid;
                m_pendingBtn.data          = bytes;
                m_pendingBtn.releaseLength = static_cast<uint8_t>(bytes.size());

                m_inputText = "";
                m_state     = State::NAME_BUTTON;
                const String sub = "RID 0x" + bytesToHex(&rid, 1) + " (" + String(bytes.size()) + "B): " +
                                   bytesToHexSpaced(bytes);
                ui.drawTextPrompt("Name This Button", sub, m_inputText, "Tab:CAPS Aa:Shift Ent:OK Fn+Esc:Back", UiManager::kAccentTeal);
                break;
            }

            if (now - m_lastUiMs >= 300) {
                renderWaitPress(ui);
                m_lastUiMs = now;
            }
            break;
        }

        case State::NAME_BUTTON: {
            if (snap.navFnEsc()) {
                m_state = State::WAIT_PRESS;
                portENTER_CRITICAL(&m_mux);
                m_hasCaptured    = false;
                m_captureEnabled = true;
                portEXIT_CRITICAL(&m_mux);
                renderWaitPress(ui);
                break;
            }

            bool changed = false;
            if (snap.justTab || (snap.fn && snap.justShift)) {
                ui.toggleCapsLock();
                changed = true;
            }
            for (char c : snap.typedChars) {
                if (m_inputText.length() < 20) {
                    m_inputText += c;
                    changed = true;
                }
            }
            if (snap.justDel && !m_inputText.isEmpty()) {
                m_inputText.remove(m_inputText.length() - 1);
                changed = true;
            }

            if (snap.justEnter) {
                m_inputText.trim();
                if (!m_inputText.isEmpty()) {
                    m_pendingBtn.name = m_inputText;
                    m_waitKeyRelease  = true;
                    m_state           = State::BIND_KEY;
                    ui.drawMessage("Bind Cardputer Key",
                                   "Press key for: " + m_pendingBtn.name,
                                   "HEX: " + bytesToHexSpaced(m_pendingBtn.data),
                                   "Press OPT to leave unbound",
                                   "Waiting for key...",
                                   UiManager::kAccentTeal);
                    break;
                }
            }

            if (changed) {
                const uint8_t rid = m_pendingBtn.reportId;
                const String  sub = "RID 0x" + bytesToHex(&rid, 1) + " (" + String(m_pendingBtn.data.size()) +
                                   "B): " + bytesToHexSpaced(m_pendingBtn.data);
                ui.drawTextPrompt("Name This Button", sub, m_inputText, "Tab:CAPS Aa:Shift Ent:OK Fn+Esc:Back", UiManager::kAccentTeal);
            }
            break;
        }

        case State::BIND_KEY: {
            if (m_waitKeyRelease) {
                if (!snap.isAnyHeld()) {
                    m_waitKeyRelease = false;
                }
                break;
            }

            if (snap.navFnEsc()) {
                m_state = State::WAIT_PRESS;
                portENTER_CRITICAL(&m_mux);
                m_hasCaptured    = false;
                m_captureEnabled = true;
                portEXIT_CRITICAL(&m_mux);
                renderWaitPress(ui);
                break;
            }

            bool boundChosen = false;
            if (snap.isJustPressed(1, 3)) {  // OPT -> unbound
                m_pendingBtn.keyX     = -1;
                m_pendingBtn.keyY     = -1;
                m_pendingBtn.keyFn    = false;
                m_pendingBtn.keyLabel = "";
                boundChosen           = true;
            } else {
                for (const auto& kc : snap.justPressed) {
                    if (!UiManager::isModifierCoord(kc.x, kc.y)) {
                        m_pendingBtn.keyX     = kc.x;
                        m_pendingBtn.keyY     = kc.y;
                        m_pendingBtn.keyFn    = snap.fn;
                        m_pendingBtn.keyLabel = UiManager::formatKeyLabel(kc.x, kc.y, snap.fn);
                        boundChosen           = true;
                        break;
                    }
                }
            }

            if (boundChosen) {
                if (m_pendingBtn.keyX >= 0) {
                    for (auto& existing : m_profile.buttons) {
                        if (existing.keyX == m_pendingBtn.keyX && existing.keyY == m_pendingBtn.keyY &&
                            existing.keyFn == m_pendingBtn.keyFn) {
                            existing.keyX     = -1;
                            existing.keyY     = -1;
                            existing.keyFn    = false;
                            existing.keyLabel = "";
                        }
                    }
                }

                // Update release length if we observed an all-zero packet on this Report ID
                portENTER_CRITICAL(&m_mux);
                auto it = m_releaseLenByRid.find(m_pendingBtn.reportId);
                if (it != m_releaseLenByRid.end() && it->second > 0) {
                    m_pendingBtn.releaseLength = it->second;
                }
                for (auto& r : m_profile.inputReports) {
                    if (r.reportId == m_pendingBtn.reportId && r.length == 0) {
                        r.length = static_cast<uint8_t>(m_pendingBtn.data.size());
                    }
                }
                m_hasCaptured    = false;
                m_captureEnabled = true;
                portEXIT_CRITICAL(&m_mux);

                m_pendingBtn.addedOrder = m_nextBtnOrder++;
                m_profile.buttons.push_back(m_pendingBtn);
                m_lastLearnedName = m_pendingBtn.name +
                                    (m_pendingBtn.keyLabel.isEmpty() ? "" : " [" + m_pendingBtn.keyLabel + "]");
                Serial.printf("[LEARN] Added button '%s' key=%s\n",
                              m_pendingBtn.name.c_str(),
                              m_pendingBtn.keyLabel.isEmpty() ? "(unbound)" : m_pendingBtn.keyLabel.c_str());

                m_state = State::WAIT_PRESS;
                ui.resetInputEdgeState();
                renderWaitPress(ui);
                m_lastUiMs = now;
            }
            break;
        }

        case State::NAME_REMOTE: {
            if (snap.navFnEsc()) {
                m_state = State::WAIT_PRESS;
                portENTER_CRITICAL(&m_mux);
                m_hasCaptured    = false;
                m_captureEnabled = true;
                portEXIT_CRITICAL(&m_mux);
                renderWaitPress(ui);
                break;
            }

            bool changed = false;
            if (snap.justTab || (snap.fn && snap.justShift)) {
                ui.toggleCapsLock();
                changed = true;
            }
            for (char c : snap.typedChars) {
                if (m_inputText.length() < 24) {
                    m_inputText += c;
                    changed = true;
                }
            }
            if (snap.justDel && !m_inputText.isEmpty()) {
                m_inputText.remove(m_inputText.length() - 1);
                changed = true;
            }

            if (snap.justEnter) {
                m_profile.profileName = StorageManager::sanitizeFilename(m_inputText);
                String savedPath;
                if (storage.saveProfile(m_profile, savedPath)) {
                    m_savedPath = savedPath;
                    m_state     = State::SAVE_OK;
                    ui.drawMessage("Profile Saved!",
                                   savedPath,
                                   "Backend: " + String(storage.backendName()) + " (" +
                                       String(m_profile.buttons.size()) + " btns)",
                                   "",
                                   "Press any key to continue",
                                   UiManager::kTextGreen);
                } else {
                    m_savedPath = "";
                    m_state     = State::SAVE_OK;
                    ui.drawMessage("Save Failed!",
                                   "Could not write JSON file",
                                   "Backend: " + String(storage.backendName()),
                                   "",
                                   "Press any key to continue",
                                   UiManager::kTextRed);
                }
                break;
            }

            if (changed) {
                ui.drawTextPrompt("Save Remote Profile",
                                  String("Target: ") + storage.backendName() + " (/sybr/remotes/)",
                                  m_inputText,
                                  "Tab:CAPS Aa:Shift Ent:OK Fn+Esc:Back",
                                  UiManager::kAccentTeal);
            }
            break;
        }

        case State::SAVE_OK: {
            if (!snap.justPressed.empty()) {
                m_state = State::WAIT_PRESS;
                portENTER_CRITICAL(&m_mux);
                m_hasCaptured    = false;
                m_captureEnabled = true;
                portEXIT_CRITICAL(&m_mux);
                renderWaitPress(ui);
                m_lastUiMs = now;
            }
            break;
        }

        case State::CONNECTING:
            break;
    }

    return true;
}

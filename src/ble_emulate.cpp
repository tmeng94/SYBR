#include "ble_emulate.h"

#include <algorithm>
#include <cstring>
#include <set>

namespace {
class EmulateServerCallbacks : public NimBLEServerCallbacks {
  public:
    explicit EmulateServerCallbacks(EmulateController* owner) : m_owner(owner) {}

    void onConnect(NimBLEServer* /*pServer*/, NimBLEConnInfo& connInfo) override {
        if (m_owner) {
            m_owner->onServerConnect(connInfo);
        }
        Serial.printf("[EMU +0ms] Connected: peer=%s id=%s handle=%u bonded=%s encrypted=%s\n",
                      connInfo.getAddress().toString().c_str(),
                      connInfo.getIdAddress().toString().c_str(),
                      connInfo.getConnHandle(),
                      connInfo.isBonded() ? "yes" : "no",
                      connInfo.isEncrypted() ? "yes" : "no");
    }

    void onDisconnect(NimBLEServer* /*pServer*/, NimBLEConnInfo& connInfo, int reason) override {
        const unsigned long dt = m_owner ? m_owner->elapsedSinceConnectMs() : 0;
        Serial.printf("[EMU +%lums] Disconnected: peer=%s reason=%d (0x%02X)\n",
                      dt,
                      connInfo.getAddress().toString().c_str(),
                      reason,
                      reason);
        if (m_owner) {
            m_owner->onServerDisconnect(connInfo, reason);
        }
    }

    void onMTUChange(uint16_t MTU, NimBLEConnInfo& connInfo) override {
        const unsigned long dt = m_owner ? m_owner->elapsedSinceConnectMs() : 0;
        Serial.printf("[EMU +%lums] MTU updated to %u (handle=%u)\n", dt, MTU, connInfo.getConnHandle());
    }

    uint32_t onPassKeyDisplay() override {
        const unsigned long dt = m_owner ? m_owner->elapsedSinceConnectMs() : 0;
        Serial.printf("[EMU +%lums] SMP onPassKeyDisplay()\n", dt);
        return 0;
    }

    void onPassKeyEntry(NimBLEConnInfo& connInfo) override {
        const unsigned long dt = m_owner ? m_owner->elapsedSinceConnectMs() : 0;
        Serial.printf("[EMU +%lums] SMP onPassKeyEntry(handle=%u)\n", dt, connInfo.getConnHandle());
        NimBLEDevice::injectPassKey(connInfo, 0);
    }

    void onConfirmPassKey(NimBLEConnInfo& connInfo, uint32_t pin) override {
        const unsigned long dt = m_owner ? m_owner->elapsedSinceConnectMs() : 0;
        Serial.printf("[EMU +%lums] SMP onConfirmPassKey(pin=%06lu) -> auto-accept\n",
                      dt,
                      static_cast<unsigned long>(pin));
        NimBLEDevice::injectConfirmPasskey(connInfo, true);
    }

    void onAuthenticationComplete(NimBLEConnInfo& connInfo) override {
        const unsigned long dt = m_owner ? m_owner->elapsedSinceConnectMs() : 0;
        Serial.printf("[EMU +%lums] Auth complete: encrypted=%s bonded=%s auth=%s keySize=%u\n",
                      dt,
                      connInfo.isEncrypted() ? "yes" : "no",
                      connInfo.isBonded() ? "yes" : "no",
                      connInfo.isAuthenticated() ? "yes" : "no",
                      connInfo.getSecKeySize());
        if (m_owner) {
            m_owner->onServerAuthComplete(connInfo);
        }
    }

    void onIdentity(NimBLEConnInfo& connInfo) override {
        const unsigned long dt = m_owner ? m_owner->elapsedSinceConnectMs() : 0;
        Serial.printf("[EMU +%lums] Peer identity resolved: %s\n",
                      dt,
                      connInfo.getIdAddress().toString().c_str());
        if (m_owner) {
            m_owner->onServerAuthComplete(connInfo);
        }
    }

    void onConnParamsUpdate(NimBLEConnInfo& connInfo) override {
        const unsigned long dt = m_owner ? m_owner->elapsedSinceConnectMs() : 0;
        Serial.printf("[EMU +%lums] Conn params: itvl=%.2fms latency=%u timeout=%ums\n",
                      dt,
                      connInfo.getConnInterval() * 1.25f,
                      connInfo.getConnLatency(),
                      connInfo.getConnTimeout() * 10);
    }

    void onPhyUpdate(NimBLEConnInfo& /*connInfo*/, uint8_t txPhy, uint8_t rxPhy) override {
        const unsigned long dt = m_owner ? m_owner->elapsedSinceConnectMs() : 0;
        Serial.printf("[EMU +%lums] PHY updated: tx=%u rx=%u\n", dt, txPhy, rxPhy);
    }

  private:
    EmulateController* m_owner;
};

class HidCharDebugCallbacks : public NimBLECharacteristicCallbacks {
  public:
    explicit HidCharDebugCallbacks(EmulateController* owner) : m_owner(owner) {}

    void onRead(NimBLECharacteristic* pChr, NimBLEConnInfo& connInfo) override {
        const unsigned long dt = m_owner ? m_owner->elapsedSinceConnectMs() : 0;
        const NimBLEAttValue v = pChr->getValue();
        String refStr          = formatReportRef(pChr);
        Serial.printf("[EMU +%lums] GATT READ uuid=%s%s handle=0x%04X enc=%d bond=%d len=%u\n",
                      dt,
                      pChr->getUUID().toString().c_str(),
                      refStr.c_str(),
                      pChr->getHandle(),
                      connInfo.isEncrypted() ? 1 : 0,
                      connInfo.isBonded() ? 1 : 0,
                      static_cast<unsigned>(v.size()));
    }

    void onWrite(NimBLECharacteristic* pChr, NimBLEConnInfo& connInfo) override {
        const unsigned long dt = m_owner ? m_owner->elapsedSinceConnectMs() : 0;
        const NimBLEAttValue v = pChr->getValue();
        String refStr          = formatReportRef(pChr);
        Serial.printf("[EMU +%lums] GATT WRITE uuid=%s%s handle=0x%04X enc=%d val=%s\n",
                      dt,
                      pChr->getUUID().toString().c_str(),
                      refStr.c_str(),
                      pChr->getHandle(),
                      connInfo.isEncrypted() ? 1 : 0,
                      bytesToHexSpaced(v.data(), v.size()).c_str());
    }

    void onSubscribe(NimBLECharacteristic* pChr, NimBLEConnInfo& connInfo, uint16_t subValue) override {
        const unsigned long dt = m_owner ? m_owner->elapsedSinceConnectMs() : 0;
        String refStr          = formatReportRef(pChr);
        Serial.printf("[EMU +%lums] GATT SUB uuid=%s%s handle=0x%04X sub=%u enc=%d bond=%d\n",
                      dt,
                      pChr->getUUID().toString().c_str(),
                      refStr.c_str(),
                      pChr->getHandle(),
                      subValue,
                      connInfo.isEncrypted() ? 1 : 0,
                      connInfo.isBonded() ? 1 : 0);
    }

  private:
    static String formatReportRef(NimBLECharacteristic* pChr) {
        NimBLEDescriptor* ref = pChr->getDescriptorByUUID(NimBLEUUID(static_cast<uint16_t>(0x2908)));
        if (!ref) {
            return "";
        }
        const NimBLEAttValue rv = ref->getValue();
        if (rv.size() >= 2) {
            char buf[24];
            snprintf(buf, sizeof(buf), "(id=0x%02X,t=%u)", rv[0], rv[1]);
            return String(buf);
        }
        return "";
    }

    EmulateController* m_owner;
};
}  // namespace

String EmulateController::currentProfileKey() const {
    if (m_profile.isBuiltinFallback || m_loadedFileStem.isEmpty()) {
        return "__std_fallback__";
    }
    return m_loadedFileStem;
}

RemoteProfile EmulateController::loadFallbackProfile(StorageManager& storage) const {
    RemoteProfile p = buildStandardHidFallbackProfile();
    p.deviceName    = storage.getFallbackDeviceName();
    p.appearance    = storage.getFallbackAppearance();
    return p;
}

const char* EmulateController::appearanceShortName(uint16_t appearance) {
    switch (appearance) {
        case 0x03C1:
            return "Keyboard";
        case 0x0180:
            return "Remote";
        case 0x03C0:
            return "HID";
        default:
            return "Custom";
    }
}

uint16_t EmulateController::nextAppearance(uint16_t appearance) {
    switch (appearance) {
        case 0x03C1:
            return 0x0180;
        case 0x0180:
            return 0x03C0;
        default:
            return 0x03C1;
    }
}

void EmulateController::onServerConnect(NimBLEConnInfo& connInfo) {
    m_connected         = true;
    m_connHandle        = connInfo.getConnHandle();
    m_bonded            = connInfo.isBonded();
    m_encrypted         = connInfo.isEncrypted();
    m_connectMs         = millis();
    m_secReqCount       = 0;
    m_connParamsUpdated = false;
    m_activePeerIdAddr  = *connInfo.getIdAddress().getBase();
    m_hasPeerAddr       = true;
    if (m_bonded) {
        m_profileBonded = true;
        m_bondJustSaved = true;
    }
}

void EmulateController::onServerDisconnect(NimBLEConnInfo& /*connInfo*/, int /*reason*/) {
    m_connected    = false;
    m_encrypted    = false;
    m_bonded       = NimBLEDevice::getNumBonds() > 0;
    m_connHandle   = BLE_HS_CONN_HANDLE_NONE;
    m_activeBtnIdx = -1;
}

void EmulateController::onServerAuthComplete(NimBLEConnInfo& connInfo) {
    m_encrypted = connInfo.isEncrypted();
    if (connInfo.isBonded()) {
        m_bonded           = true;
        m_profileBonded    = true;
        m_activePeerIdAddr = *connInfo.getIdAddress().getBase();
        m_hasPeerAddr      = true;
        m_bondJustSaved    = true;
    }
}

int EmulateController::getBatteryPercent() const {
    const int32_t lvl = M5Cardputer.Power.getBatteryLevel();
    if (lvl < 0) return 100;
    if (lvl > 100) return 100;
    return static_cast<int>(lvl);
}

void EmulateController::start(UiManager& ui, StorageManager& storage) {
    Serial.println("[EMU] Entering Emulate Mode");
    m_state              = State::SELECT_PROFILE;
    m_sortMode           = storage.getRemoteSortMode();
    m_profileSelIdx      = 0;
    m_listNotice         = "";
    m_pendingAppendLearn = false;
    refreshProfileList(storage);
    ui.resetInputEdgeState();
    renderProfileList(ui, storage);
}

void EmulateController::stop() {
    stopHidServer();
}

bool EmulateController::consumeAppendLearnRequest(String& outStem, StorageLocation& outLoc, RemoteProfile& outProfile) {
    if (!m_pendingAppendLearn) {
        return false;
    }
    m_pendingAppendLearn = false;
    outStem              = m_pendingAppendStem;
    outLoc               = m_pendingAppendLoc;
    outProfile           = m_pendingAppendProfile;
    return true;
}

void EmulateController::refreshProfileList(StorageManager& storage) {
    m_profiles = storage.listRemoteSummaries(m_sortMode);
    if (m_profileSelIdx > static_cast<int>(m_profiles.size())) {
        m_profileSelIdx = 0;
    }
}

void EmulateController::renderProfileList(UiManager& ui, StorageManager& storage) {
    const String sortTag = (m_sortMode == RemoteSortMode::ALPHABETICAL) ? "A-Z" : "New";
    const String badge   = sortTag + " [" + storage.backendTag() + "] " + String(getBatteryPercent()) + "%";
    ui.beginFrame("Emulate: Select Profile", badge, UiManager::kAccentBlue);

    std::vector<ListItem> items;
    const String          fbName = storage.getFallbackDeviceName();
    ListItem              fallback;
    fallback.label      = "Standard HID Fallback";
    fallback.tag        = (fbName == "SYBR HID") ? String("Built-in") : fbName;
    fallback.labelColor = UiManager::kTextCyan;
    fallback.tagColor   = UiManager::kTextGreen;
    items.push_back(fallback);

    for (const auto& sum : m_profiles) {
        ListItem item;
        item.label      = sum.profileName;
        item.tag        = String(sum.buttonCount) + "b [" + StorageManager::locationTag(sum.location) + "]";
        item.labelColor = UiManager::kTextWhite;
        item.tagColor   = (sum.location == StorageLocation::SD) ? UiManager::kTextCyan : UiManager::kTextYellow;
        items.push_back(item);
    }

    const int maxRows = m_listNotice.isEmpty() ? 6 : 5;
    ui.drawList(items, m_profileSelIdx, 21, maxRows);
    if (!m_listNotice.isEmpty()) {
        auto& c = ui.canvas();
        c.fillRect(0, 105, UiManager::kWidth, 13, 0x1322);
        c.setTextSize(1);
        c.setTextColor(UiManager::kTextGreen, 0x1322);
        c.drawString(UiManager::truncateText(m_listNotice, 38), 5, 108);
    }
    ui.drawHintBar("Ent:Run m:Move Tab:Edit s:Sort");
    ui.present();
}

bool EmulateController::startHidServer(UiManager& ui, StorageManager& storage) {
    stopHidServer();

    const String profKey = currentProfileKey();
    m_activeMac          = storage.getOrCreateProfileMac(profKey);

    ui.drawMessage("Starting HID...",
                   m_profile.profileName,
                   "MAC: " + StorageManager::formatMac(m_activeMac),
                   "Initializing NimBLE Server...",
                   "",
                   UiManager::kAccentBlue);

    const std::string bleName =
        m_profile.deviceName.isEmpty() ? std::string("SYBR HID") : std::string(m_profile.deviceName.c_str());

    NimBLEDevice::init(bleName);

    // Apply this profile's local Static Random BLE MAC address
    NimBLEAddress rndAddr(m_activeMac.data(), BLE_ADDR_RANDOM);
    const bool    addrOk = NimBLEDevice::setOwnAddr(rndAddr);
    const bool    typeOk = NimBLEDevice::setOwnAddrType(BLE_OWN_ADDR_RANDOM);

    NimBLEDevice::setSecurityAuth(true, false, true);  // Bond=true, MITM=false, SC=true
    NimBLEDevice::setSecurityIOCap(BLE_HS_IO_NO_INPUT_OUTPUT);
    NimBLEDevice::setSecurityInitKey(BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID);
    NimBLEDevice::setSecurityRespKey(BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID);
    NimBLEDevice::setMTU(255);

    uint8_t pVal[6] = {0};
    uint8_t pType   = 0;
    m_hasPeerAddr   = false;
    m_profileBonded = false;
    if (storage.getProfileBondedPeer(profKey, pVal, pType)) {
        ble_addr_t raw{};
        memcpy(raw.val, pVal, 6);
        raw.type           = pType;
        m_activePeerIdAddr = raw;
        m_hasPeerAddr      = true;
        m_profileBonded    = NimBLEDevice::isBonded(NimBLEAddress(raw));
    }

    Serial.printf("[EMU] NimBLE init: name='%s' setAddr=%d setType=%d activeMac=%s profileBonded=%d totalBonds=%d\n",
                  bleName.c_str(),
                  addrOk ? 1 : 0,
                  typeOk ? 1 : 0,
                  NimBLEDevice::getAddress().toString().c_str(),
                  m_profileBonded ? 1 : 0,
                  NimBLEDevice::getNumBonds());

    m_pServer   = NimBLEDevice::createServer();
    m_pServerCb = new EmulateServerCallbacks(this);
    m_pServer->setCallbacks(m_pServerCb, true);
    m_pServer->advertiseOnDisconnect(true);

    // Exposes ONLY 0x180A (Device Info), 0x1812 (HID), and 0x180F (Battery)
    m_pHid    = new NimBLEHIDDevice(m_pServer);
    m_pCharCb = new HidCharDebugCallbacks(this);
    m_pHid->setManufacturer("SYBR");

    if (m_profile.pnpId.size() >= 7 && m_pHid->getPnp()) {
        m_pHid->getPnp()->setValue(m_profile.pnpId.data(), m_profile.pnpId.size());
    } else {
        m_pHid->setPnp(0x02, 0x16C0, 0x05DF, 0x0100);
    }

    m_pHid->setHidInfo(0x00, 0x03);  // Country=0, RemoteWake | NormallyConnectable

    if (!m_profile.reportMap.empty()) {
        m_pHid->setReportMap(const_cast<uint8_t*>(m_profile.reportMap.data()),
                             static_cast<uint16_t>(m_profile.reportMap.size()));
    } else {
        Serial.println("[EMU] WARNING: Empty Report Map; fallback to standard map");
        RemoteProfile fb    = buildStandardHidFallbackProfile();
        m_profile.reportMap = fb.reportMap;
        m_pHid->setReportMap(m_profile.reportMap.data(), static_cast<uint16_t>(m_profile.reportMap.size()));
    }

    if (m_pHid->getPnp()) m_pHid->getPnp()->setCallbacks(m_pCharCb);
    if (m_pHid->getHidInfo()) m_pHid->getHidInfo()->setCallbacks(m_pCharCb);
    if (m_pHid->getReportMap()) m_pHid->getReportMap()->setCallbacks(m_pCharCb);
    if (m_pHid->getHidControl()) m_pHid->getHidControl()->setCallbacks(m_pCharCb);
    if (m_pHid->getProtocolMode()) m_pHid->getProtocolMode()->setCallbacks(m_pCharCb);
    if (m_pHid->getBatteryLevel()) m_pHid->getBatteryLevel()->setCallbacks(m_pCharCb);

    const std::vector<HidMapReportSpec> mapSpecs = extractReportSpecsFromMap(m_profile.reportMap);

    std::set<uint8_t> inputIds;
    std::set<uint8_t> outputIds;
    std::set<uint8_t> featureIds;

    for (const auto& info : m_profile.inputReports) {
        inputIds.insert(info.reportId);
    }
    for (const auto& btn : m_profile.buttons) {
        inputIds.insert(btn.reportId);
    }
    for (const auto& spec : mapSpecs) {
        if (spec.hasInput) inputIds.insert(spec.reportId);
        if (spec.hasOutput) outputIds.insert(spec.reportId);
        if (spec.hasFeature) featureIds.insert(spec.reportId);
    }
    if (inputIds.empty()) {
        inputIds.insert(0);
    }

    m_inputChrs.clear();
    for (uint8_t rid : inputIds) {
        size_t expectedLen = 0;
        for (const auto& info : m_profile.inputReports) {
            if (info.reportId == rid && info.length > 0) {
                expectedLen = info.length;
                break;
            }
        }
        if (expectedLen == 0) {
            for (const auto& btn : m_profile.buttons) {
                if (btn.reportId == rid && !btn.data.empty()) {
                    expectedLen = btn.releaseLength ? btn.releaseLength : btn.data.size();
                    break;
                }
            }
        }
        if (expectedLen == 0) {
            expectedLen = 8;
        }

        NimBLECharacteristic* chr = m_pHid->getInputReport(rid);
        std::vector<uint8_t>  zeros(expectedLen, 0x00);
        chr->setValue(zeros.data(), zeros.size());
        chr->setCallbacks(m_pCharCb);
        m_inputChrs[rid] = chr;
        Serial.printf("[EMU] Created Input Report 0x2A4D (rid=0x%02X, initLen=%u)\n",
                      rid,
                      static_cast<unsigned>(expectedLen));
    }

    for (uint8_t rid : outputIds) {
        NimBLECharacteristic* ochr = m_pHid->getOutputReport(rid);
        ochr->setCallbacks(m_pCharCb);
        Serial.printf("[EMU] Created Output Report 0x2A4D (rid=0x%02X)\n", rid);
    }

    for (uint8_t rid : featureIds) {
        NimBLECharacteristic* fchr = m_pHid->getFeatureReport(rid);
        const uint8_t         z    = 0x00;
        fchr->setValue(&z, 1);
        fchr->setCallbacks(m_pCharCb);
        Serial.printf("[EMU] Created Feature Report 0x2A4D (rid=0x%02X)\n", rid);
    }

    m_cachedBattPct = getBatteryPercent();
    m_pHid->setBatteryLevel(static_cast<uint8_t>(m_cachedBattPct), false);

    m_pServer->start();

    NimBLEAdvertising*      adv = NimBLEDevice::getAdvertising();
    NimBLEAdvertisementData advData;
    advData.setFlags(BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP);
    const uint16_t appearance = m_profile.appearance ? m_profile.appearance : GENERIC_HID;
    advData.setAppearance(appearance);
    advData.addServiceUUID(NimBLEUUID(static_cast<uint16_t>(0x1812)));

    NimBLEAdvertisementData scanData;
    bool                    nameInAdv = false;
    bool                    mfgPlaced = false;

    if (!bleName.empty() && (advData.getPayload().size() + 2 + bleName.size() <= 31)) {
        advData.setName(bleName);
        nameInAdv = true;
    } else {
        scanData.setName(bleName);
    }

    if (!m_profile.manufacturerData.empty() &&
        (advData.getPayload().size() + 2 + m_profile.manufacturerData.size() <= 31)) {
        advData.setManufacturerData(m_profile.manufacturerData);
        mfgPlaced = true;
    }
    if (!mfgPlaced && !m_profile.manufacturerData.empty() &&
        (scanData.getPayload().size() + 2 + m_profile.manufacturerData.size() <= 31)) {
        scanData.setManufacturerData(m_profile.manufacturerData);
        mfgPlaced = true;
    }
    if (!m_profile.manufacturerData.empty() && !mfgPlaced) {
        Serial.println("[EMU] Note: Manufacturer data omitted from ADV/ScanResp (31B limit)");
    }

    adv->setAdvertisementData(advData);
    adv->setScanResponseData(scanData);
    adv->enableScanResponse(true);
    adv->start();

    m_connected         = false;
    m_encrypted         = false;
    m_bonded            = m_profileBonded;
    m_bondJustSaved     = false;
    m_connHandle        = BLE_HS_CONN_HANDLE_NONE;
    m_connectMs         = 0;
    m_secReqCount       = 0;
    m_connParamsUpdated = false;
    m_listMode          = false;
    m_btnSelIdx         = 0;
    m_activeBtnIdx      = -1;
    m_lastSentName      = "(none)";
    m_statusNote        = "";
    m_holdingUnpair     = false;
    m_lastBattMs        = millis();

    Serial.printf("[EMU] Advertising '%s' (%s) at %s (appearance=0x%04X, map=%uB, btns=%u)\n",
                  bleName.c_str(),
                  nameInAdv ? "ADV" : "ScanResp",
                  StorageManager::formatMac(m_activeMac).c_str(),
                  appearance,
                  static_cast<unsigned>(m_profile.reportMap.size()),
                  static_cast<unsigned>(m_profile.buttons.size()));
    return true;
}

void EmulateController::stopHidServer() {
    if (m_activeBtnIdx >= 0) {
        sendActiveRelease();
    }

    if (NimBLEDevice::isInitialized()) {
        NimBLEAdvertising* adv = NimBLEDevice::getAdvertising();
        if (adv && adv->isAdvertising()) {
            adv->stop();
        }
        if (m_pServer && m_pServer->getConnectedCount() > 0) {
            for (uint16_t handle : m_pServer->getPeerDevices()) {
                m_pServer->disconnect(handle);
            }
            delay(80);
        }
    }

    m_inputChrs.clear();
    delete m_pHid;
    m_pHid = nullptr;
    delete m_pCharCb;
    m_pCharCb   = nullptr;
    m_pServer   = nullptr;
    m_pServerCb = nullptr;

    if (NimBLEDevice::isInitialized()) {
        Serial.println("[EMU] Deinitializing NimBLE");
        if (!NimBLEDevice::deinit(true)) {
            Serial.println("[EMU] NimBLE deinit failed; restarting ESP32");
            delay(100);
            ESP.restart();
        }
    }

    m_connected     = false;
    m_encrypted     = false;
    m_bonded        = false;
    m_profileBonded = false;
    m_bondJustSaved = false;
    m_connHandle    = BLE_HS_CONN_HANDLE_NONE;
    delay(80);
}

void EmulateController::tickBleMaintenance(uint32_t now, StorageManager& storage) {
    if (!isLiveBle()) {
        return;
    }

    if (m_bondJustSaved) {
        m_bondJustSaved = false;
        if (m_hasPeerAddr) {
            storage.setProfileBondedPeer(currentProfileKey(), m_activePeerIdAddr.val, m_activePeerIdAddr.type);
            Serial.printf("[EMU] Persisted peer bond %s for profile '%s'\n",
                          NimBLEAddress(m_activePeerIdAddr).toString().c_str(),
                          currentProfileKey().c_str());
        }
    }

    if (m_connected && !m_encrypted && m_connHandle != BLE_HS_CONN_HANDLE_NONE) {
        const uint32_t dt = now - m_connectMs;
        if (m_secReqCount == 0 && dt >= 200) {
            m_secReqCount = 1;
            int        rc = 0;
            const bool ok = NimBLEDevice::startSecurity(m_connHandle, &rc);
            Serial.printf("[EMU +%lums] startSecurity(1st, handle=%u) => ok=%d rc=%d\n",
                          static_cast<unsigned long>(dt),
                          m_connHandle,
                          ok ? 1 : 0,
                          rc);
        } else if (m_secReqCount == 1 && dt >= 2500) {
            m_secReqCount = 2;
            int        rc = 0;
            const bool ok = NimBLEDevice::startSecurity(m_connHandle, &rc);
            Serial.printf("[EMU +%lums] startSecurity(retry, handle=%u) => ok=%d rc=%d\n",
                          static_cast<unsigned long>(dt),
                          m_connHandle,
                          ok ? 1 : 0,
                          rc);
        }
    }

    if (m_connected && !m_connParamsUpdated && m_connHandle != BLE_HS_CONN_HANDLE_NONE && m_pServer) {
        const uint32_t dt = now - m_connectMs;
        if (m_encrypted || dt >= 1000) {
            m_connParamsUpdated = true;
            m_pServer->updateConnParams(m_connHandle, 6, 12, 0, 400);
            Serial.printf("[EMU +%lums] Requested HID connParams (7.5-15ms, lat=0, to=4s)\n",
                          static_cast<unsigned long>(dt));
        }
    }

    if (now - m_lastBattMs >= 30000) {
        m_lastBattMs    = now;
        m_cachedBattPct = getBatteryPercent();
        if (m_pHid) {
            m_pHid->setBatteryLevel(static_cast<uint8_t>(m_cachedBattPct), m_connected);
        }
    }
}

int EmulateController::findBoundButton(int8_t x, int8_t y, bool fn) const {
    for (int i = 0; i < static_cast<int>(m_profile.buttons.size()); ++i) {
        const auto& b = m_profile.buttons[i];
        if (b.keyX == x && b.keyY == y && b.keyFn == fn) {
            return i;
        }
    }
    return -1;
}

void EmulateController::sendButtonPress(int btnIdx, KeyCoord triggerCoord) {
    if (btnIdx < 0 || btnIdx >= static_cast<int>(m_profile.buttons.size())) {
        return;
    }
    const auto& btn = m_profile.buttons[btnIdx];
    m_lastSentName  = btn.name;

    auto it = m_inputChrs.find(btn.reportId);
    if (it == m_inputChrs.end() || it->second == nullptr) {
        Serial.printf("[EMU] ERROR: No Input Report characteristic for reportId=0x%02X\n", btn.reportId);
        return;
    }
    if (!m_connected) {
        Serial.printf("[EMU] Button '%s' pressed while not connected\n", btn.name.c_str());
        return;
    }

    const bool ok = it->second->notify(btn.data.data(), btn.data.size());
    Serial.printf("[EMU +%lums] TX Press '%s' (RID=0x%02X, %uB): %s -> %s\n",
                  static_cast<unsigned long>(elapsedSinceConnectMs()),
                  btn.name.c_str(),
                  btn.reportId,
                  static_cast<unsigned>(btn.data.size()),
                  bytesToHexSpaced(btn.data).c_str(),
                  ok ? "OK" : "FAIL");

    m_activeBtnIdx     = btnIdx;
    m_activeTriggerKey = triggerCoord;
}

void EmulateController::sendActiveRelease() {
    if (m_activeBtnIdx < 0 || m_activeBtnIdx >= static_cast<int>(m_profile.buttons.size())) {
        m_activeBtnIdx = -1;
        return;
    }
    const auto& btn = m_profile.buttons[m_activeBtnIdx];
    auto        it  = m_inputChrs.find(btn.reportId);
    if (it != m_inputChrs.end() && it->second != nullptr && m_connected) {
        const size_t         relLen = btn.releaseLength ? btn.releaseLength : btn.data.size();
        std::vector<uint8_t> zeros(relLen, 0x00);
        const bool           ok = it->second->notify(zeros.data(), zeros.size());
        Serial.printf("[EMU +%lums] TX Release '%s' (RID=0x%02X, %uB zeros) -> %s\n",
                      static_cast<unsigned long>(elapsedSinceConnectMs()),
                      btn.name.c_str(),
                      btn.reportId,
                      static_cast<unsigned>(relLen),
                      ok ? "OK" : "FAIL");
    }
    m_activeBtnIdx     = -1;
    m_activeTriggerKey = {-1, -1};
}

bool EmulateController::saveActiveProfile(StorageManager& storage) {
    if (m_profile.isBuiltinFallback || m_loadedFileStem.isEmpty()) {
        m_statusNote = "Applied (built-in session)";
        return true;
    }
    String outPath;
    if (storage.saveProfileToStem(m_loadedFileStem, m_loadedLocation, m_profile, outPath)) {
        m_statusNote = "Saved to " + String(StorageManager::locationName(m_loadedLocation));
        return true;
    }
    m_statusNote = "Save failed (low space?)";
    return false;
}

void EmulateController::unpairThisProfile(UiManager& ui, StorageManager& storage) {
    if (!isLiveBle()) {
        return;
    }
    if (m_activeBtnIdx >= 0) {
        sendActiveRelease();
    }

    if (NimBLEAdvertising* adv = NimBLEDevice::getAdvertising()) {
        adv->stop();
    }
    if (m_pServer && m_pServer->getConnectedCount() > 0) {
        for (uint16_t handle : m_pServer->getPeerDevices()) {
            m_pServer->disconnect(handle);
        }
        delay(100);
    }

    const String profKey = currentProfileKey();
    bool         hadPeer = false;
    if (m_hasPeerAddr) {
        const NimBLEAddress peerAddr(m_activePeerIdAddr);
        hadPeer = NimBLEDevice::deleteBond(peerAddr);
        Serial.printf("[EMU] Unpair profile '%s': deleteBond(%s) => %d\n",
                      profKey.c_str(),
                      peerAddr.toString().c_str(),
                      hadPeer ? 1 : 0);
    } else {
        uint8_t pVal[6] = {0};
        uint8_t pType   = 0;
        if (storage.getProfileBondedPeer(profKey, pVal, pType)) {
            ble_addr_t raw{};
            memcpy(raw.val, pVal, 6);
            raw.type = pType;
            hadPeer  = NimBLEDevice::deleteBond(NimBLEAddress(raw));
            Serial.printf("[EMU] Unpair stored peer for '%s' => %d\n", profKey.c_str(), hadPeer ? 1 : 0);
        }
    }

    storage.clearProfileBondedPeer(profKey);
    m_hasPeerAddr   = false;
    m_profileBonded = false;
    m_bonded        = false;
    m_encrypted     = false;
    m_connected     = false;
    m_bondJustSaved = false;
    m_statusNote    = hadPeer ? "Profile unpaired (others kept)" : "Unpaired (try New MAC if sticky)";

    if (NimBLEAdvertising* adv = NimBLEDevice::getAdvertising()) {
        adv->start();
    }
    renderEmulatingOrEdit(ui);
}

void EmulateController::clearAllBleBonds(UiManager& ui, StorageManager& storage) {
    if (!isLiveBle()) {
        return;
    }
    if (m_activeBtnIdx >= 0) {
        sendActiveRelease();
    }
    Serial.println("[EMU] Clearing ALL BLE bonds across all profiles");
    if (NimBLEAdvertising* adv = NimBLEDevice::getAdvertising()) {
        adv->stop();
    }
    if (m_pServer && m_pServer->getConnectedCount() > 0) {
        for (uint16_t handle : m_pServer->getPeerDevices()) {
            m_pServer->disconnect(handle);
        }
        delay(100);
    }
    NimBLEDevice::deleteAllBonds();
    storage.clearAllProfileBondedPeers();
    m_hasPeerAddr   = false;
    m_profileBonded = false;
    m_bonded        = false;
    m_encrypted     = false;
    m_connected     = false;
    m_bondJustSaved = false;
    m_statusNote    = "Forgot ALL paired devices!";
    if (NimBLEAdvertising* adv = NimBLEDevice::getAdvertising()) {
        adv->start();
    }
    renderEmulatingOrEdit(ui);
}

void EmulateController::renderEmulatingOrEdit(UiManager& ui, float bondHoldProgress) {
    const bool live = isLiveBle();
    String     badge;
    if (!live) {
        badge = "EDIT " + String(m_profile.buttons.size()) + "btn";
    } else {
        String bleTag;
        if (!m_connected) {
            bleTag = m_profileBonded ? "READY" : "PAIRING";
        } else if (m_profileBonded) {
            bleTag = "PAIRED";
        } else {
            bleTag = "CONN";
        }
        badge = bleTag + " " + String(m_cachedBattPct) + "%";
    }

    ui.beginFrame(m_profile.profileName, badge, live ? UiManager::kAccentBlue : UiManager::kAccentTeal);

    auto& c = ui.canvas();
    c.setTextSize(1);

    if (!live) {
        const String srcTag = m_profile.isBuiltinFallback ? String("Built-in")
                                                          : String(StorageManager::locationName(m_loadedLocation));
        c.setTextColor(UiManager::kTextCyan, UiManager::kBg);
        c.drawString(UiManager::truncateText("BLE: " + m_profile.deviceName + " [" + srcTag + "]", 38), 5, 21);
        c.setTextColor(UiManager::kTextMuted, UiManager::kBg);
        c.drawString(UiManager::truncateText(
                         String(appearanceShortName(m_profile.appearance)) + " | " + StorageManager::formatMac(m_activeMac),
                         38),
                     5,
                     32);
    } else {
        String statusText;
        if (m_connected) {
            statusText = m_profileBonded ? "Connected & Paired" : "Connected (Pairing...)";
        } else {
            statusText = (m_profileBonded ? "Paired | " : "Not Paired | ") + StorageManager::formatMac(m_activeMac);
        }
        c.setTextColor(m_connected ? UiManager::kTextGreen : UiManager::kTextYellow, UiManager::kBg);
        c.drawString(UiManager::truncateText(statusText, 38), 5, 21);

        c.setTextColor(UiManager::kTextCyan, UiManager::kBg);
        c.drawString(UiManager::truncateText("Last: " + m_lastSentName, 27), 5, 32);
        c.setTextDatum(TR_DATUM);
        c.setTextColor(m_listMode ? UiManager::kTextOrange : UiManager::kTextGreen, UiManager::kBg);
        c.drawString(m_listMode ? "[LIST]" : "[KEYS]", UiManager::kWidth - 5, 32);
        c.setTextDatum(TL_DATUM);
    }

    c.drawFastHLine(0, 42, UiManager::kWidth, 0x39E7);

    if (!m_profile.buttons.empty()) {
        m_btnSelIdx = std::max(0, std::min(m_btnSelIdx, static_cast<int>(m_profile.buttons.size()) - 1));
    } else {
        m_btnSelIdx = 0;
    }

    std::vector<ListItem> items;
    items.reserve(m_profile.buttons.size());
    for (const auto& b : m_profile.buttons) {
        ListItem item;
        item.label      = b.name;
        item.tag        = b.keyLabel.isEmpty() ? "(list)" : ("[" + b.keyLabel + "]");
        item.labelColor = UiManager::kTextWhite;
        item.tagColor   = b.keyLabel.isEmpty() ? UiManager::kTextMuted : UiManager::kTextCyan;
        items.push_back(item);
    }
    ui.drawList(items, m_btnSelIdx, 45, 4);

    if (!m_statusNote.isEmpty()) {
        c.fillRect(0, 108, UiManager::kWidth, 12, 0x1322);
        c.setTextColor(UiManager::kTextGreen, 0x1322);
        c.drawString(UiManager::truncateText(m_statusNote, 38), 5, 110);
    }

    if (bondHoldProgress >= 0.0f) {
        ui.drawHoldBar("Hold Fn+Bksp to unpair profile...", bondHoldProgress);
    }

    if (!live) {
        ui.drawHintBar("Up/Dn:Sel Ent/Tab:Actions Esc:Back");
    } else if (m_listMode) {
        ui.drawHintBar("Ent:Send Tab:Menu OPT:Keys Fn+Esc:Back");
    } else {
        ui.drawHintBar("OPT:List Tab:Menu Fn+Esc:Back");
    }
    ui.present();
}

void EmulateController::showNotice(UiManager&    ui,
                                   State         returnTo,
                                   const String& title,
                                   const String& line1,
                                   const String& line2,
                                   uint16_t      barColor) {
    m_noticeReturnState = returnTo;
    m_state             = State::NOTICE_SCREEN;
    ui.resetInputEdgeState();
    ui.drawMessage(title, line1, line2, "", "Press any key to go back", barColor);
}

void EmulateController::openActionMenu(UiManager& ui, StorageManager& storage, State returnTo) {
    if (m_activeBtnIdx >= 0) {
        sendActiveRelease();
    }
    m_returnState  = returnTo;
    m_actionSelIdx = 0;
    m_state        = State::ACTION_MENU;
    ui.resetInputEdgeState();
    renderActionMenu(ui, storage);
}

void EmulateController::renderActionMenu(UiManager& ui, StorageManager& storage) {
    const String btnName = m_profile.buttons.empty() ? String("(none)") : m_profile.buttons[m_btnSelIdx].name;
    ui.beginFrame("Actions: " + btnName, StorageManager::formatMac(m_activeMac).substring(9), UiManager::kAccentTeal);

    std::vector<ListItem> items;
    const bool            hasButtons = !m_profile.buttons.empty();
    const bool            isFallback = m_profile.isBuiltinFallback;
    const bool            isSaved    = (!isFallback && !m_loadedFileStem.isEmpty());
    if (hasButtons) {
        items.push_back({"1. Remap Key", m_profile.buttons[m_btnSelIdx].keyLabel, UiManager::kTextWhite, UiManager::kTextCyan});
        items.push_back({"2. Rename Button", "", UiManager::kTextWhite, UiManager::kTextCyan});
        items.push_back({"3. Move Button Up/Down", "", UiManager::kTextWhite, UiManager::kTextCyan});
        items.push_back({"4. Sort Buttons: A-Z", "", UiManager::kTextWhite, UiManager::kTextCyan});
        items.push_back({"5. Sort Buttons: Last Added", "", UiManager::kTextWhite, UiManager::kTextCyan});
    }
    items.push_back({"Edit BLE Name", m_profile.deviceName, UiManager::kTextCyan, UiManager::kTextYellow});
    items.push_back({"BLE Type", appearanceShortName(m_profile.appearance), UiManager::kTextCyan, UiManager::kTextGreen});
    if (isFallback) {
        const String saveTag = storage.hasSd() ? String("SD") : (storage.hasFlash() ? String("FL") : String("NoFS"));
        items.push_back({"Save as Profile", saveTag, UiManager::kTextGreen, UiManager::kTextCyan});
    }
    if (isSaved) {
        items.push_back({"Learn More Buttons", "Add", UiManager::kTextGreen, UiManager::kTextCyan});
    }
    if (isLiveBle()) {
        items.push_back({"Unpair This Profile", "", UiManager::kTextOrange, UiManager::kTextOrange});
        items.push_back({"New MAC & Unpair", "", UiManager::kTextYellow, UiManager::kTextYellow});
        items.push_back({"Forget ALL Devices", "", UiManager::kTextRed, UiManager::kTextRed});
    } else {
        items.push_back({"New Profile MAC", "", UiManager::kTextYellow, UiManager::kTextYellow});
    }
    if (isSaved) {
        if (m_loadedLocation == StorageLocation::SD) {
            const String flashTag = storage.hasFlash() ? (String(storage.flashFreeBytes() / 1024) + "KB") : String("NoFS");
            items.push_back({"Move to Flash", flashTag, UiManager::kTextGreen, storage.hasFlash() ? UiManager::kTextCyan : UiManager::kTextOrange});
        } else {
            items.push_back({"Move to microSD", storage.hasSd() ? "SD" : "No SD", UiManager::kTextGreen, UiManager::kTextCyan});
        }
    }
    items.push_back({"Controls & Help", "", UiManager::kTextCyan, UiManager::kTextCyan});

    m_actionSelIdx = std::max(0, std::min(m_actionSelIdx, static_cast<int>(items.size()) - 1));
    ui.drawList(items, m_actionSelIdx, 21, 6);
    ui.drawHintBar("Up/Dn:Sel  Enter:Run  Esc:Back");
    ui.present();
}

void EmulateController::renderMoveButton(UiManager& ui) {
    const String btnName = m_profile.buttons.empty() ? String("") : m_profile.buttons[m_btnSelIdx].name;
    ui.beginFrame("Move Button", String(m_btnSelIdx + 1) + "/" + String(m_profile.buttons.size()), UiManager::kAccentTeal);

    auto& c = ui.canvas();
    c.setTextSize(1);
    c.setTextColor(UiManager::kTextCyan, UiManager::kBg);
    c.drawString(UiManager::truncateText("Moving: " + btnName, 38), 5, 22);
    c.drawFastHLine(0, 33, UiManager::kWidth, 0x39E7);

    std::vector<ListItem> items;
    items.reserve(m_profile.buttons.size());
    for (const auto& b : m_profile.buttons) {
        ListItem item;
        item.label      = b.name;
        item.tag        = b.keyLabel.isEmpty() ? "(list)" : ("[" + b.keyLabel + "]");
        item.labelColor = UiManager::kTextWhite;
        item.tagColor   = UiManager::kTextCyan;
        items.push_back(item);
    }
    ui.drawList(items, m_btnSelIdx, 37, 5);
    ui.drawHintBar("Up/Dn:Move  Enter/Esc:Done");
    ui.present();
}

void EmulateController::renderHelpScreen(UiManager& ui) {
    std::vector<String> lines = {
        "OPT       : Toggle [KEYS]/[LIST] mode",
        "Tab/Fn+Tab: Actions (Remap/Move/MAC)",
        "Up/Dn(; .): Wrap-scroll / Move button",
        "Fn+Bksp 3s: Unpair this profile only",
        "Fn+Esc (`): Exit to profile list",
        "Aa / Tab  : Shift / CAPS in text box",
    };
    ui.drawHelpScreen("SYBR Controls", lines, "Press any key to return", UiManager::kAccentTeal);
}

bool EmulateController::update(UiManager& ui, StorageManager& storage) {
    const InputSnapshot snap = ui.pollInput();
    const uint32_t      now  = millis();

    if (m_state != State::SELECT_PROFILE && m_state != State::EDIT_BUTTONS) {
        tickBleMaintenance(now, storage);
    }

    switch (m_state) {
        case State::SELECT_PROFILE: {
            if (snap.navBack() || snap.navFnEsc()) {
                return false;
            }
            if (snap.isJustPressed(3, 2)) {  // 's' toggles A-Z / Last Changed
                m_listNotice = "";
                m_sortMode   = (m_sortMode == RemoteSortMode::ALPHABETICAL) ? RemoteSortMode::LAST_CHANGED
                                                                            : RemoteSortMode::ALPHABETICAL;
                storage.setRemoteSortMode(m_sortMode);
                refreshProfileList(storage);
                renderProfileList(ui, storage);
                break;
            }
            const int totalItems = 1 + static_cast<int>(m_profiles.size());
            if (snap.navUp() && totalItems > 0) {
                m_listNotice    = "";
                m_profileSelIdx = (m_profileSelIdx > 0) ? (m_profileSelIdx - 1) : (totalItems - 1);
                renderProfileList(ui, storage);
            } else if (snap.navDown() && totalItems > 0) {
                m_listNotice    = "";
                m_profileSelIdx = (m_profileSelIdx + 1 < totalItems) ? (m_profileSelIdx + 1) : 0;
                renderProfileList(ui, storage);
            } else if (snap.isJustPressed(9, 3)) {  // 'm' moves profile between SD and Flash
                if (m_profileSelIdx >= 1) {
                    const RemoteSummary&  sum       = m_profiles[m_profileSelIdx - 1];
                    const StorageLocation targetLoc =
                        (sum.location == StorageLocation::SD) ? StorageLocation::FLASH : StorageLocation::SD;
                    const String movedStem = sum.fileStem;
                    const String movedName = sum.profileName;
                    String       msg;
                    if (storage.moveProfile(movedStem, sum.location, targetLoc, msg)) {
                        refreshProfileList(storage);
                        for (int i = 0; i < static_cast<int>(m_profiles.size()); ++i) {
                            if (m_profiles[i].fileStem == movedStem && m_profiles[i].location == targetLoc) {
                                m_profileSelIdx = i + 1;
                                break;
                            }
                        }
                        m_listNotice = msg;
                        renderProfileList(ui, storage);
                    } else {
                        showNotice(ui, State::SELECT_PROFILE, "Move Failed", movedName, msg, UiManager::kTextRed);
                    }
                } else {
                    m_listNotice = "Built-in profile cannot be moved";
                    renderProfileList(ui, storage);
                }
            } else if (snap.justTab) {
                if (m_profileSelIdx == 0) {
                    m_profile        = loadFallbackProfile(storage);
                    m_loadedFileStem = "";
                    m_loadedLocation = StorageLocation::FLASH;
                    m_activeMac      = storage.getOrCreateProfileMac(currentProfileKey());
                    m_state          = State::EDIT_BUTTONS;
                    m_btnSelIdx      = 0;
                    m_statusNote     = "";
                    ui.resetInputEdgeState();
                    renderEmulatingOrEdit(ui);
                } else {
                    m_loadedFileStem = m_profiles[m_profileSelIdx - 1].fileStem;
                    m_loadedLocation = m_profiles[m_profileSelIdx - 1].location;
                    if (storage.loadProfile(m_loadedFileStem, m_loadedLocation, m_profile)) {
                        m_activeMac  = storage.getOrCreateProfileMac(currentProfileKey());
                        m_state      = State::EDIT_BUTTONS;
                        m_btnSelIdx  = 0;
                        m_statusNote = "";
                        ui.resetInputEdgeState();
                        renderEmulatingOrEdit(ui);
                    }
                }
            } else if (snap.navEnter()) {
                if (m_profileSelIdx == 0) {
                    m_profile        = loadFallbackProfile(storage);
                    m_loadedFileStem = "";
                    m_loadedLocation = StorageLocation::FLASH;
                } else {
                    m_loadedFileStem = m_profiles[m_profileSelIdx - 1].fileStem;
                    m_loadedLocation = m_profiles[m_profileSelIdx - 1].location;
                    if (!storage.loadProfile(m_loadedFileStem, m_loadedLocation, m_profile)) {
                        showNotice(ui,
                                   State::SELECT_PROFILE,
                                   "Load Error",
                                   "Failed reading " + m_loadedFileStem + ".json",
                                   "",
                                   UiManager::kTextRed);
                        return true;
                    }
                }
                if (startHidServer(ui, storage)) {
                    m_state = State::EMULATING;
                    ui.resetInputEdgeState();
                    renderEmulatingOrEdit(ui);
                    m_lastUiMs = millis();
                }
            }
            break;
        }

        case State::EDIT_BUTTONS: {
            if (snap.navBack() || snap.navFnEsc()) {
                m_state = State::SELECT_PROFILE;
                refreshProfileList(storage);
                ui.resetInputEdgeState();
                renderProfileList(ui, storage);
                return true;
            }
            const int btnCount = static_cast<int>(m_profile.buttons.size());
            if (snap.navUp() && btnCount > 0) {
                m_btnSelIdx = (m_btnSelIdx > 0) ? (m_btnSelIdx - 1) : (btnCount - 1);
                renderEmulatingOrEdit(ui);
            } else if (snap.navDown() && btnCount > 0) {
                m_btnSelIdx = (m_btnSelIdx + 1 < btnCount) ? (m_btnSelIdx + 1) : 0;
                renderEmulatingOrEdit(ui);
            } else if (snap.justTab || snap.navEnter()) {
                openActionMenu(ui, storage, State::EDIT_BUTTONS);
            }
            break;
        }

        case State::EMULATING: {
            if (m_activeBtnIdx >= 0 && !snap.isHeld(m_activeTriggerKey.x, m_activeTriggerKey.y)) {
                sendActiveRelease();
                renderEmulatingOrEdit(ui);
                m_lastUiMs = now;
            }

            if (snap.navFnEsc()) {
                stopHidServer();
                m_state = State::SELECT_PROFILE;
                refreshProfileList(storage);
                ui.resetInputEdgeState();
                renderProfileList(ui, storage);
                return true;
            }

            float holdProgress = -1.0f;
            if (snap.fn && snap.isHeld(13, 0)) {
                if (!m_holdingUnpair) {
                    m_holdingUnpair   = true;
                    m_unpairHoldStart = now;
                }
                const uint32_t elapsed = now - m_unpairHoldStart;
                holdProgress           = static_cast<float>(elapsed) / 3000.0f;
                if (elapsed >= 3000) {
                    m_holdingUnpair = false;
                    unpairThisProfile(ui, storage);
                    m_lastUiMs = now;
                    return true;
                }
                renderEmulatingOrEdit(ui, holdProgress);
                return true;
            } else if (m_holdingUnpair) {
                m_holdingUnpair = false;
                renderEmulatingOrEdit(ui);
            }

            const bool tabBound = (findBoundButton(0, 1, false) >= 0);
            if ((snap.fn && snap.justTab) || (snap.justTab && (m_listMode || !tabBound))) {
                openActionMenu(ui, storage, State::EMULATING);
                return true;
            }

            if (snap.isJustPressed(1, 3)) {  // OPT
                m_listMode   = !m_listMode;
                m_statusNote = m_listMode ? "List Mode: Up/Dn + Enter" : "Keys Mode: Hotkeys active";
                renderEmulatingOrEdit(ui);
                m_lastUiMs = now;
            }

            bool      needRedraw = false;
            const int btnCount   = static_cast<int>(m_profile.buttons.size());
            for (const auto& kc : snap.justPressed) {
                if (UiManager::isModifierCoord(kc.x, kc.y)) {
                    continue;
                }

                if (m_listMode && btnCount > 0) {
                    if (kc.x == 11 && kc.y == 2) {
                        m_btnSelIdx = (m_btnSelIdx > 0) ? (m_btnSelIdx - 1) : (btnCount - 1);
                        needRedraw  = true;
                        continue;
                    }
                    if (kc.x == 11 && kc.y == 3) {
                        m_btnSelIdx = (m_btnSelIdx + 1 < btnCount) ? (m_btnSelIdx + 1) : 0;
                        needRedraw  = true;
                        continue;
                    }
                    if (kc.x == 13 && kc.y == 2) {
                        sendButtonPress(m_btnSelIdx, kc);
                        needRedraw = true;
                        continue;
                    }
                }

                const int boundIdx = findBoundButton(kc.x, kc.y, snap.fn);
                if (boundIdx >= 0) {
                    m_btnSelIdx  = boundIdx;
                    m_statusNote = "";
                    sendButtonPress(boundIdx, kc);
                    needRedraw = true;
                } else if (!m_listMode && btnCount > 0) {
                    if (kc.x == 11 && kc.y == 2) {
                        m_btnSelIdx = (m_btnSelIdx > 0) ? (m_btnSelIdx - 1) : (btnCount - 1);
                        needRedraw  = true;
                    } else if (kc.x == 11 && kc.y == 3) {
                        m_btnSelIdx = (m_btnSelIdx + 1 < btnCount) ? (m_btnSelIdx + 1) : 0;
                        needRedraw  = true;
                    } else if (kc.x == 13 && kc.y == 2) {
                        m_statusNote = "";
                        sendButtonPress(m_btnSelIdx, kc);
                        needRedraw = true;
                    }
                }
            }

            if (needRedraw || (now - m_lastUiMs >= 400)) {
                renderEmulatingOrEdit(ui);
                m_lastUiMs = now;
            }
            break;
        }

        case State::ACTION_MENU: {
            if (snap.navBack() || snap.navFnEsc() || snap.justTab) {
                m_state = m_returnState;
                ui.resetInputEdgeState();
                renderEmulatingOrEdit(ui);
                m_lastUiMs = now;
                break;
            }

            const bool hasButtons     = !m_profile.buttons.empty();
            const bool isFallback     = m_profile.isBuiltinFallback;
            const bool isSaved        = (!isFallback && !m_loadedFileStem.isEmpty());
            const bool live           = isLiveBle();
            int        cursor         = hasButtons ? 5 : 0;
            const int  editBleNameIdx = cursor++;
            const int  bleTypeIdx     = cursor++;
            const int  saveFbIdx      = isFallback ? cursor++ : -1;
            const int  learnMoreIdx   = isSaved ? cursor++ : -1;
            const int  unpairIdx      = live ? cursor++ : -1;
            const int  newMacIdx      = cursor++;
            const int  clearAllIdx    = live ? cursor++ : -1;
            const int  moveIdx        = isSaved ? cursor++ : -1;
            const int  helpIdx        = cursor++;
            const int  totalAction    = cursor;

            if (snap.navUp() && totalAction > 0) {
                m_actionSelIdx = (m_actionSelIdx > 0) ? (m_actionSelIdx - 1) : (totalAction - 1);
                renderActionMenu(ui, storage);
            } else if (snap.navDown() && totalAction > 0) {
                m_actionSelIdx = (m_actionSelIdx + 1 < totalAction) ? (m_actionSelIdx + 1) : 0;
                renderActionMenu(ui, storage);
            } else if (snap.navEnter()) {
                if (hasButtons && m_actionSelIdx == 0) {
                    m_waitKeyRelease = true;
                    m_state          = State::REMAP_KEY;
                    ui.drawMessage("Remap Button Key",
                                   "Press new key for: " + m_profile.buttons[m_btnSelIdx].name,
                                   "Current: " + (m_profile.buttons[m_btnSelIdx].keyLabel.isEmpty()
                                                      ? String("(unbound)")
                                                      : m_profile.buttons[m_btnSelIdx].keyLabel),
                                   "OPT=Unbind | Fn+Esc=Cancel",
                                   "Waiting for key...",
                                   UiManager::kAccentTeal);
                } else if (hasButtons && m_actionSelIdx == 1) {
                    m_inputText = m_profile.buttons[m_btnSelIdx].name;
                    m_state     = State::RENAME_BUTTON;
                    ui.drawTextPrompt("Rename Button",
                                      "Old: " + m_inputText,
                                      m_inputText,
                                      "Tab:CAPS Aa:Shift Ent:OK Fn+Esc:Back",
                                      UiManager::kAccentTeal);
                } else if (hasButtons && m_actionSelIdx == 2) {
                    m_state = State::MOVE_BUTTON;
                    renderMoveButton(ui);
                } else if (hasButtons && m_actionSelIdx == 3) {
                    const String curName = m_profile.buttons[m_btnSelIdx].name;
                    std::sort(m_profile.buttons.begin(),
                              m_profile.buttons.end(),
                              [](const LearnedButton& a, const LearnedButton& b) {
                                  String al = a.name;
                                  String bl = b.name;
                                  al.toLowerCase();
                                  bl.toLowerCase();
                                  const int c = al.compareTo(bl);
                                  if (c != 0) return c < 0;
                                  return a.addedOrder < b.addedOrder;
                              });
                    for (int i = 0; i < static_cast<int>(m_profile.buttons.size()); ++i) {
                        if (m_profile.buttons[i].name == curName) {
                            m_btnSelIdx = i;
                            break;
                        }
                    }
                    saveActiveProfile(storage);
                    m_state = m_returnState;
                    ui.resetInputEdgeState();
                    renderEmulatingOrEdit(ui);
                } else if (hasButtons && m_actionSelIdx == 4) {
                    const String curName = m_profile.buttons[m_btnSelIdx].name;
                    std::sort(m_profile.buttons.begin(),
                              m_profile.buttons.end(),
                              [](const LearnedButton& a, const LearnedButton& b) {
                                  return a.addedOrder > b.addedOrder;
                              });
                    for (int i = 0; i < static_cast<int>(m_profile.buttons.size()); ++i) {
                        if (m_profile.buttons[i].name == curName) {
                            m_btnSelIdx = i;
                            break;
                        }
                    }
                    saveActiveProfile(storage);
                    m_state = m_returnState;
                    ui.resetInputEdgeState();
                    renderEmulatingOrEdit(ui);
                } else if (m_actionSelIdx == editBleNameIdx) {
                    m_inputText = m_profile.deviceName;
                    m_state     = State::EDIT_BLE_NAME;
                    ui.drawTextPrompt("Edit BLE Name",
                                      isFallback ? String("Empty resets to SYBR HID")
                                                 : ("Current: " + m_profile.deviceName),
                                      m_inputText,
                                      "Tab:CAPS Aa:Shift Ent:OK Fn+Esc:Back",
                                      UiManager::kAccentTeal);
                } else if (m_actionSelIdx == bleTypeIdx) {
                    m_profile.appearance = nextAppearance(m_profile.appearance);
                    if (isFallback) {
                        storage.setFallbackAppearance(m_profile.appearance);
                    } else {
                        saveActiveProfile(storage);
                    }
                    const String note = String("BLE Type: ") + appearanceShortName(m_profile.appearance);
                    if (live) {
                        startHidServer(ui, storage);
                    }
                    m_statusNote = note;
                    Serial.printf("[EMU] %s (0x%04X)\n", note.c_str(), m_profile.appearance);
                    m_state = m_returnState;
                    ui.resetInputEdgeState();
                    renderEmulatingOrEdit(ui);
                    m_lastUiMs = now;
                } else if (isFallback && m_actionSelIdx == saveFbIdx) {
                    m_inputText = m_profile.deviceName;
                    if (m_inputText.length() > 20) {
                        m_inputText = m_inputText.substring(0, 20);
                    }
                    m_state = State::SAVE_FALLBACK_PROFILE;
                    ui.drawTextPrompt("Save as Profile",
                                      "Creates own MAC & JSON",
                                      m_inputText,
                                      "Tab:CAPS Aa:Shift Ent:OK Fn+Esc:Back",
                                      UiManager::kAccentTeal);
                } else if (isSaved && m_actionSelIdx == learnMoreIdx) {
                    stopHidServer();
                    m_pendingAppendLearn   = true;
                    m_pendingAppendStem    = m_loadedFileStem;
                    m_pendingAppendLoc     = m_loadedLocation;
                    m_pendingAppendProfile = m_profile;
                    return false;
                } else if (live && m_actionSelIdx == unpairIdx) {
                    unpairThisProfile(ui, storage);
                    m_state = State::EMULATING;
                    ui.resetInputEdgeState();
                    renderEmulatingOrEdit(ui);
                } else if (m_actionSelIdx == newMacIdx) {
                    if (live) {
                        unpairThisProfile(ui, storage);
                        m_activeMac = storage.regenerateProfileMac(currentProfileKey());
                        if (startHidServer(ui, storage)) {
                            m_statusNote = "New MAC: " + StorageManager::formatMac(m_activeMac);
                        }
                        m_state = State::EMULATING;
                    } else {
                        m_activeMac  = storage.regenerateProfileMac(currentProfileKey());
                        m_statusNote = "New MAC: " + StorageManager::formatMac(m_activeMac);
                        m_state      = State::EDIT_BUTTONS;
                    }
                    ui.resetInputEdgeState();
                    renderEmulatingOrEdit(ui);
                } else if (live && m_actionSelIdx == clearAllIdx) {
                    clearAllBleBonds(ui, storage);
                    m_state = State::EMULATING;
                    ui.resetInputEdgeState();
                    renderEmulatingOrEdit(ui);
                } else if (isSaved && m_actionSelIdx == moveIdx) {
                    const StorageLocation targetLoc =
                        (m_loadedLocation == StorageLocation::SD) ? StorageLocation::FLASH : StorageLocation::SD;
                    String msg;
                    if (storage.moveProfile(m_loadedFileStem, m_loadedLocation, targetLoc, msg)) {
                        m_loadedLocation = targetLoc;
                        m_statusNote     = msg;
                        m_state          = m_returnState;
                        ui.resetInputEdgeState();
                        renderEmulatingOrEdit(ui);
                    } else {
                        showNotice(ui,
                                   State::ACTION_MENU,
                                   "Move Failed",
                                   m_profile.profileName,
                                   msg,
                                   UiManager::kTextRed);
                    }
                } else if (m_actionSelIdx == helpIdx) {
                    m_state = State::HELP_SCREEN;
                    renderHelpScreen(ui);
                }
            }
            break;
        }

        case State::REMAP_KEY: {
            if (m_waitKeyRelease) {
                if (!snap.isAnyHeld()) {
                    m_waitKeyRelease = false;
                }
                break;
            }
            if (snap.navFnEsc()) {
                m_state = m_returnState;
                ui.resetInputEdgeState();
                renderEmulatingOrEdit(ui);
                break;
            }

            LearnedButton& target      = m_profile.buttons[m_btnSelIdx];
            bool           boundChosen = false;
            if (snap.isJustPressed(1, 3)) {  // OPT -> unbind
                target.keyX     = -1;
                target.keyY     = -1;
                target.keyFn    = false;
                target.keyLabel = "";
                boundChosen     = true;
            } else {
                for (const auto& kc : snap.justPressed) {
                    if (!UiManager::isModifierCoord(kc.x, kc.y)) {
                        target.keyX     = kc.x;
                        target.keyY     = kc.y;
                        target.keyFn    = snap.fn;
                        target.keyLabel = UiManager::formatKeyLabel(kc.x, kc.y, snap.fn);
                        boundChosen     = true;
                        break;
                    }
                }
            }

            if (boundChosen) {
                if (target.keyX >= 0) {
                    for (int i = 0; i < static_cast<int>(m_profile.buttons.size()); ++i) {
                        if (i == m_btnSelIdx) continue;
                        auto& other = m_profile.buttons[i];
                        if (other.keyX == target.keyX && other.keyY == target.keyY && other.keyFn == target.keyFn) {
                            other.keyX     = -1;
                            other.keyY     = -1;
                            other.keyFn    = false;
                            other.keyLabel = "";
                        }
                    }
                }
                saveActiveProfile(storage);
                Serial.printf("[EMU] Remapped '%s' => %s\n",
                              target.name.c_str(),
                              target.keyLabel.isEmpty() ? "(unbound)" : target.keyLabel.c_str());
                m_state = m_returnState;
                ui.resetInputEdgeState();
                renderEmulatingOrEdit(ui);
            }
            break;
        }

        case State::RENAME_BUTTON: {
            if (snap.navFnEsc()) {
                m_state = m_returnState;
                ui.resetInputEdgeState();
                renderEmulatingOrEdit(ui);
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
                    m_profile.buttons[m_btnSelIdx].name = m_inputText;
                    saveActiveProfile(storage);
                    Serial.printf("[EMU] Renamed button[%d] => '%s'\n", m_btnSelIdx, m_inputText.c_str());
                }
                m_state = m_returnState;
                ui.resetInputEdgeState();
                renderEmulatingOrEdit(ui);
                break;
            }

            if (changed) {
                ui.drawTextPrompt("Rename Button",
                                  "Old: " + m_profile.buttons[m_btnSelIdx].name,
                                  m_inputText,
                                  "Tab:CAPS Aa:Shift Ent:OK Fn+Esc:Back",
                                  UiManager::kAccentTeal);
            }
            break;
        }

        case State::EDIT_BLE_NAME: {
            if (snap.navFnEsc()) {
                m_state = m_returnState;
                ui.resetInputEdgeState();
                renderEmulatingOrEdit(ui);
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
                m_inputText.trim();
                bool applied = false;
                if (m_profile.isBuiltinFallback) {
                    storage.setFallbackDeviceName(m_inputText);
                    m_profile.deviceName = storage.getFallbackDeviceName();
                    applied              = true;
                } else if (!m_inputText.isEmpty()) {
                    m_profile.deviceName = m_inputText;
                    saveActiveProfile(storage);
                    applied = true;
                }
                if (applied) {
                    const String note = "BLE: " + m_profile.deviceName;
                    if (isLiveBle()) {
                        startHidServer(ui, storage);
                    }
                    m_statusNote = note;
                    Serial.printf("[EMU] Updated advertised BLE name => '%s'\n", m_profile.deviceName.c_str());
                }
                m_state = m_returnState;
                ui.resetInputEdgeState();
                renderEmulatingOrEdit(ui);
                m_lastUiMs = now;
                break;
            }

            if (changed) {
                ui.drawTextPrompt("Edit BLE Name",
                                  m_profile.isBuiltinFallback ? String("Empty resets to SYBR HID")
                                                              : ("Current: " + m_profile.deviceName),
                                  m_inputText,
                                  "Tab:CAPS Aa:Shift Ent:OK Fn+Esc:Back",
                                  UiManager::kAccentTeal);
            }
            break;
        }

        case State::SAVE_FALLBACK_PROFILE: {
            if (snap.navFnEsc()) {
                m_state = m_returnState;
                ui.resetInputEdgeState();
                renderEmulatingOrEdit(ui);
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
                if (m_inputText.isEmpty()) {
                    m_state = m_returnState;
                    ui.resetInputEdgeState();
                    renderEmulatingOrEdit(ui);
                    break;
                }
                RemoteProfile copy     = m_profile;
                copy.isBuiltinFallback = false;
                copy.profileName       = m_inputText;
                String outPath;
                if (storage.saveProfile(copy, outPath)) {
                    m_profile        = copy;
                    m_loadedFileStem = StorageManager::sanitizeFilename(copy.profileName);
                    m_loadedLocation = storage.defaultSaveLocation();
                    m_activeMac      = storage.getOrCreateProfileMac(currentProfileKey());
                    const String note = "Saved: " + copy.profileName;
                    if (isLiveBle()) {
                        startHidServer(ui, storage);
                    }
                    m_statusNote = note;
                    Serial.printf("[EMU] Saved fallback profile as '%s' (%s)\n",
                                  copy.profileName.c_str(),
                                  outPath.c_str());
                    m_state = m_returnState;
                    ui.resetInputEdgeState();
                    renderEmulatingOrEdit(ui);
                    m_lastUiMs = now;
                } else {
                    const String reason = storage.hasSd() ? String("SD write failed")
                                                          : (storage.flashUnavailableReason().isEmpty()
                                                                 ? String("Flash storage unavailable")
                                                                 : storage.flashUnavailableReason());
                    showNotice(ui, m_returnState, "Save Failed", copy.profileName, reason, UiManager::kTextRed);
                }
                break;
            }

            if (changed) {
                ui.drawTextPrompt("Save as Profile",
                                  "Creates own MAC & JSON",
                                  m_inputText,
                                  "Tab:CAPS Aa:Shift Ent:OK Fn+Esc:Back",
                                  UiManager::kAccentTeal);
            }
            break;
        }

        case State::MOVE_BUTTON: {
            const int btnCount = static_cast<int>(m_profile.buttons.size());
            if (snap.navUp() && btnCount > 1) {
                if (m_btnSelIdx > 0) {
                    std::swap(m_profile.buttons[m_btnSelIdx], m_profile.buttons[m_btnSelIdx - 1]);
                    m_btnSelIdx--;
                } else {
                    std::rotate(m_profile.buttons.begin(), m_profile.buttons.begin() + 1, m_profile.buttons.end());
                    m_btnSelIdx = btnCount - 1;
                }
                renderMoveButton(ui);
            } else if (snap.navDown() && btnCount > 1) {
                if (m_btnSelIdx < btnCount - 1) {
                    std::swap(m_profile.buttons[m_btnSelIdx], m_profile.buttons[m_btnSelIdx + 1]);
                    m_btnSelIdx++;
                } else {
                    std::rotate(m_profile.buttons.begin(), m_profile.buttons.end() - 1, m_profile.buttons.end());
                    m_btnSelIdx = 0;
                }
                renderMoveButton(ui);
            } else if (snap.navEnter() || snap.navBack() || snap.navFnEsc()) {
                saveActiveProfile(storage);
                m_state = m_returnState;
                ui.resetInputEdgeState();
                renderEmulatingOrEdit(ui);
            }
            break;
        }

        case State::HELP_SCREEN: {
            if (!snap.justPressed.empty()) {
                m_state = m_returnState;
                ui.resetInputEdgeState();
                renderEmulatingOrEdit(ui);
            }
            break;
        }

        case State::NOTICE_SCREEN: {
            if (!snap.justPressed.empty()) {
                m_state = m_noticeReturnState;
                ui.resetInputEdgeState();
                if (m_state == State::SELECT_PROFILE) {
                    refreshProfileList(storage);
                    renderProfileList(ui, storage);
                } else if (m_state == State::ACTION_MENU) {
                    renderActionMenu(ui, storage);
                } else {
                    renderEmulatingOrEdit(ui);
                }
            }
            break;
        }
    }

    return true;
}

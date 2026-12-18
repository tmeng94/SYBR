#include "storage.h"

#include <ArduinoJson.h>
#include <LittleFS.h>
#include <Preferences.h>
#include <SD.h>
#include <SPI.h>
#include <algorithm>
#include <cstring>
#include <esp_random.h>

namespace {
constexpr int kSdSckPin  = 40;
constexpr int kSdMisoPin = 39;
constexpr int kSdMosiPin = 14;
constexpr int kSdCsPin   = 12;

constexpr const char* kBaseDir          = "/sybr";
constexpr const char* kRemotesDir       = "/sybr/remotes";
#ifdef SYBR_DEBUG_SCREENSHOT
constexpr const char* kScreenshotsDir   = "/sybr/screenshots";
#endif
constexpr const char* kLegacyRemotesDir = "/remotebox/remotes";
constexpr const char* kPrefsNs          = "sybr";
constexpr const char* kLegacyPrefsNs    = "remotebox";
constexpr const char* kMacsNs           = "sybr_macs";
constexpr const char* kLegacyMacsNs     = "rb_macs";
constexpr const char* kPeersNs          = "sybr_peers";
constexpr const char* kLegacyPeersNs    = "rb_peers";
constexpr const char* kKeySortMode      = "remote_sort";
constexpr const char* kKeySaveSeq       = "save_seq";

std::array<uint8_t, 6> generateStaticRandomMac() {
    std::array<uint8_t, 6> mac{};
    esp_fill_random(mac.data(), mac.size());
    // Bluetooth Core Spec: Static Random Address has top 2 bits of MSB = 11
    mac[0] |= 0xC0;
    // Lower 46 bits must not be all 0s or all 1s
    bool allZero = ((mac[0] & 0x3F) == 0);
    bool allOne  = ((mac[0] & 0x3F) == 0x3F);
    for (size_t i = 1; i < mac.size(); ++i) {
        if (mac[i] != 0x00) allZero = false;
        if (mac[i] != 0xFF) allOne = false;
    }
    if (allZero || allOne) {
        mac[5] ^= 0x5A;
    }
    return mac;
}
size_t aligned4k(size_t bytes) {
    return ((bytes + 4095u) / 4096u) * 4096u;
}
}  // namespace

bool StorageManager::begin() {
    m_littleFsOk = LittleFS.begin(true);
    if (!m_littleFsOk) {
        Serial.println("[STORAGE] ERROR: LittleFS.begin(true) failed");
    } else {
        Serial.printf("[STORAGE] Flash (LittleFS) ready: total=%u, used=%u, free=%u\n",
                      static_cast<unsigned>(flashTotalBytes()),
                      static_cast<unsigned>(flashUsedBytes()),
                      static_cast<unsigned>(flashFreeBytes()));
    }

    SPI.begin(kSdSckPin, kSdMisoPin, kSdMosiPin, kSdCsPin);
    if (SD.begin(kSdCsPin, SPI, 20000000) && SD.cardType() != CARD_NONE) {
        m_useSd = true;
        Serial.printf("[STORAGE] microSD ready (%llu MB)\n",
                      static_cast<unsigned long long>(SD.cardSize() / (1024ULL * 1024ULL)));
    } else {
        SD.end();
        m_useSd = false;
        Serial.println("[STORAGE] No microSD detected; default save target: Flash");
    }

    if (m_useSd && !ensureDirsOn(StorageLocation::SD)) {
        Serial.println("[STORAGE] SD directory init failed; disabling SD");
        SD.end();
        m_useSd = false;
    }

    if (m_littleFsOk) {
        if (LittleFS.exists(kRemotesDir) || flashFreeBytes() >= kFlashSafetyReserveBytes) {
            ensureDirsOn(StorageLocation::FLASH);
        } else {
            Serial.printf("[STORAGE] Skipping Flash mkdir (low free space: %u B)\n",
                          static_cast<unsigned>(flashFreeBytes()));
        }
    }

    if (m_useSd) {
        migrateLegacyRemotesOn(StorageLocation::SD);
    }
    if (m_littleFsOk) {
        migrateLegacyRemotesOn(StorageLocation::FLASH);
    }

    return m_useSd || m_littleFsOk;
}

size_t StorageManager::flashTotalBytes() const {
    return m_littleFsOk ? LittleFS.totalBytes() : 0;
}

size_t StorageManager::flashUsedBytes() const {
    return m_littleFsOk ? LittleFS.usedBytes() : 0;
}

size_t StorageManager::flashFreeBytes() const {
    if (!m_littleFsOk) {
        return 0;
    }
    const size_t total = LittleFS.totalBytes();
    const size_t used  = LittleFS.usedBytes();
    return (total > used) ? (total - used) : 0;
}

const char* StorageManager::locationTag(StorageLocation loc) {
    return (loc == StorageLocation::SD) ? "SD" : "FL";
}

const char* StorageManager::locationName(StorageLocation loc) {
    return (loc == StorageLocation::SD) ? "microSD" : "Flash";
}

fs::FS* StorageManager::activeFsPtr() {
    if (!m_useSd && !m_littleFsOk) {
        return nullptr;
    }
    return &activeFs();
}

fs::FS* StorageManager::fsFor(StorageLocation loc) {
    if (loc == StorageLocation::SD) {
        return m_useSd ? static_cast<fs::FS*>(&SD) : nullptr;
    }
    return m_littleFsOk ? static_cast<fs::FS*>(&LittleFS) : nullptr;
}

fs::FS& StorageManager::activeFs() {
    if (m_useSd) {
        return SD;
    }
    return LittleFS;
}

bool StorageManager::checkFlashSpace(size_t payloadBytes, String& outErr) const {
    if (!m_littleFsOk || flashTotalBytes() == 0) {
        outErr = "Flash storage unavailable";
        return false;
    }
    if (payloadBytes > kMaxFlashProfileBytes) {
        outErr = "Profile too large for Flash";
        return false;
    }
    const size_t freeB     = flashFreeBytes();
    const size_t minNeeded = aligned4k(payloadBytes) + kFlashBlockOverheadBytes + kFlashSafetyReserveBytes;
    if (freeB < minNeeded) {
        outErr = "Flash low: " + String(freeB / 1024) + "KB free (need " + String((minNeeded + 1023) / 1024) + "KB)";
        return false;
    }
    return true;
}

bool StorageManager::ensureDirsOn(StorageLocation loc) {
    fs::FS* fs = fsFor(loc);
    if (!fs) {
        return false;
    }
    if (!fs->exists(kBaseDir) && !fs->mkdir(kBaseDir)) {
        Serial.printf("[STORAGE] Failed mkdir %s on %s\n", kBaseDir, locationName(loc));
        return false;
    }
    if (!fs->exists(kRemotesDir) && !fs->mkdir(kRemotesDir)) {
        Serial.printf("[STORAGE] Failed mkdir %s on %s\n", kRemotesDir, locationName(loc));
        return false;
    }
#ifdef SYBR_DEBUG_SCREENSHOT
    if (!fs->exists(kScreenshotsDir) && !fs->mkdir(kScreenshotsDir)) {
        Serial.printf("[STORAGE] Failed mkdir %s on %s\n", kScreenshotsDir, locationName(loc));
    }
#endif
    return true;
}

void StorageManager::migrateLegacyRemotesOn(StorageLocation loc) {
    fs::FS* fs = fsFor(loc);
    if (!fs || !fs->exists(kLegacyRemotesDir)) {
        return;
    }
    File dir = fs->open(kLegacyRemotesDir);
    if (!dir || !dir.isDirectory()) {
        return;
    }

    File entry = dir.openNextFile();
    while (entry) {
        if (!entry.isDirectory()) {
            String fname    = entry.name();
            const int slash = fname.lastIndexOf('/');
            if (slash >= 0) {
                fname = fname.substring(slash + 1);
            }
            if ((fname.endsWith(".json") || fname.endsWith(".JSON")) && !fname.startsWith(".")) {
                const String dstPath = String(kRemotesDir) + "/" + fname;
                if (!fs->exists(dstPath)) {
                    bool okToCopy = true;
                    if (loc == StorageLocation::FLASH) {
                        String spaceErr;
                        okToCopy = checkFlashSpace(entry.size(), spaceErr);
                        if (!okToCopy) {
                            Serial.printf("[STORAGE] Skip Flash migrate %s: %s\n", fname.c_str(), spaceErr.c_str());
                        }
                    }
                    if (okToCopy && ensureDirsOn(loc)) {
                        File dst = fs->open(dstPath, FILE_WRITE);
                        if (dst) {
                            uint8_t buf[512];
                            while (entry.available()) {
                                const size_t n = entry.read(buf, sizeof(buf));
                                if (n == 0) break;
                                dst.write(buf, n);
                            }
                            dst.close();
                            Serial.printf("[STORAGE] Migrated (%s) %s/%s -> %s\n",
                                          locationTag(loc),
                                          kLegacyRemotesDir,
                                          fname.c_str(),
                                          dstPath.c_str());
                        }
                    }
                }
            }
        }
        entry.close();
        entry = dir.openNextFile();
    }
    dir.close();
}

String StorageManager::sanitizeFilename(const String& raw) {
    String s;
    s.reserve(32);
    for (size_t i = 0; i < raw.length() && s.length() < 32; ++i) {
        const char c = raw[i];
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '-') {
            s += c;
        } else if (c == ' ') {
            if (s.length() > 0 && s[s.length() - 1] != '_') {
                s += '_';
            }
        }
    }
    while (s.endsWith("_")) {
        s.remove(s.length() - 1);
    }
    if (s.isEmpty()) {
        s = "remote";
    }
    return s;
}

String StorageManager::formatMac(const std::array<uint8_t, 6>& mac) {
    char buf[20];
    snprintf(buf,
             sizeof(buf),
             "%02X:%02X:%02X:%02X:%02X:%02X",
             mac[0],
             mac[1],
             mac[2],
             mac[3],
             mac[4],
             mac[5]);
    return String(buf);
}

String StorageManager::profileNvsKey(const String& profileKey) {
    String lower = profileKey;
    lower.toLowerCase();
    uint32_t hash = 2166136261u;
    for (size_t i = 0; i < lower.length(); ++i) {
        hash ^= static_cast<uint8_t>(lower[i]);
        hash *= 16777619u;
    }
    char buf[16];
    snprintf(buf, sizeof(buf), "p_%08lx", static_cast<unsigned long>(hash));
    return String(buf);
}

std::array<uint8_t, 6> StorageManager::getOrCreateProfileMac(const String& profileKey) {
    const String           nvsKey = profileNvsKey(profileKey);
    std::array<uint8_t, 6> mac{};
    Preferences            prefs;
    if (prefs.begin(kMacsNs, false)) {
        if (prefs.getBytesLength(nvsKey.c_str()) == 6) {
            prefs.getBytes(nvsKey.c_str(), mac.data(), 6);
            if ((mac[0] & 0xC0) == 0xC0) {
                prefs.end();
                return mac;
            }
        }
        Preferences legacyPrefs;
        if (legacyPrefs.begin(kLegacyMacsNs, true)) {
            if (legacyPrefs.getBytesLength(nvsKey.c_str()) == 6) {
                legacyPrefs.getBytes(nvsKey.c_str(), mac.data(), 6);
                if ((mac[0] & 0xC0) == 0xC0) {
                    legacyPrefs.end();
                    prefs.putBytes(nvsKey.c_str(), mac.data(), 6);
                    prefs.end();
                    Serial.printf("[STORAGE] Migrated MAC for '%s': %s\n",
                                  profileKey.c_str(),
                                  formatMac(mac).c_str());
                    return mac;
                }
            }
            legacyPrefs.end();
        }
        mac = generateStaticRandomMac();
        prefs.putBytes(nvsKey.c_str(), mac.data(), 6);
        prefs.end();
        Serial.printf("[STORAGE] Generated Static Random MAC for '%s': %s\n",
                      profileKey.c_str(),
                      formatMac(mac).c_str());
        return mac;
    }
    return generateStaticRandomMac();
}

std::array<uint8_t, 6> StorageManager::regenerateProfileMac(const String& profileKey) {
    const String           nvsKey = profileNvsKey(profileKey);
    std::array<uint8_t, 6> oldMac{};
    bool                   hasOld = false;
    Preferences            prefs;
    if (prefs.begin(kMacsNs, false)) {
        if (prefs.getBytesLength(nvsKey.c_str()) == 6) {
            prefs.getBytes(nvsKey.c_str(), oldMac.data(), 6);
            hasOld = true;
        }
        std::array<uint8_t, 6> newMac = generateStaticRandomMac();
        if (hasOld && newMac == oldMac) {
            newMac[5] ^= 0x01;
        }
        prefs.putBytes(nvsKey.c_str(), newMac.data(), 6);
        prefs.end();
        clearProfileBondedPeer(profileKey);
        Serial.printf("[STORAGE] Regenerated MAC for '%s': %s\n",
                      profileKey.c_str(),
                      formatMac(newMac).c_str());
        return newMac;
    }
    return generateStaticRandomMac();
}

bool StorageManager::getProfileBondedPeer(const String& profileKey, uint8_t outVal[6], uint8_t& outType) {
    const String nvsKey = profileNvsKey(profileKey);
    Preferences  prefs;
    if (prefs.begin(kPeersNs, true)) {
        if (prefs.getBytesLength(nvsKey.c_str()) == 7) {
            uint8_t blob[7] = {0};
            prefs.getBytes(nvsKey.c_str(), blob, 7);
            prefs.end();
            memcpy(outVal, blob, 6);
            outType = blob[6];
            return true;
        }
        prefs.end();
    }

    Preferences legacyPrefs;
    if (legacyPrefs.begin(kLegacyPeersNs, true)) {
        if (legacyPrefs.getBytesLength(nvsKey.c_str()) == 7) {
            uint8_t blob[7] = {0};
            legacyPrefs.getBytes(nvsKey.c_str(), blob, 7);
            legacyPrefs.end();
            memcpy(outVal, blob, 6);
            outType = blob[6];
            setProfileBondedPeer(profileKey, outVal, outType);
            return true;
        }
        legacyPrefs.end();
    }
    return false;
}

void StorageManager::setProfileBondedPeer(const String& profileKey, const uint8_t val[6], uint8_t type) {
    const String nvsKey  = profileNvsKey(profileKey);
    uint8_t      blob[7] = {0};
    memcpy(blob, val, 6);
    blob[6] = type;

    Preferences prefs;
    if (prefs.begin(kPeersNs, false)) {
        prefs.putBytes(nvsKey.c_str(), blob, 7);
        prefs.end();
    }
}

void StorageManager::clearProfileBondedPeer(const String& profileKey) {
    const String nvsKey = profileNvsKey(profileKey);
    Preferences  prefs;
    if (prefs.begin(kPeersNs, false)) {
        prefs.remove(nvsKey.c_str());
        prefs.end();
    }
    Preferences legacyPrefs;
    if (legacyPrefs.begin(kLegacyPeersNs, false)) {
        legacyPrefs.remove(nvsKey.c_str());
        legacyPrefs.end();
    }
}

void StorageManager::clearAllProfileBondedPeers() {
    Preferences prefs;
    if (prefs.begin(kPeersNs, false)) {
        prefs.clear();
        prefs.end();
    }
    Preferences legacyPrefs;
    if (legacyPrefs.begin(kLegacyPeersNs, false)) {
        legacyPrefs.clear();
        legacyPrefs.end();
    }
}

RemoteSortMode StorageManager::getRemoteSortMode() {
    Preferences prefs;
    if (prefs.begin(kPrefsNs, true)) {
        if (prefs.isKey(kKeySortMode)) {
            const uint8_t v = prefs.getUChar(kKeySortMode, static_cast<uint8_t>(RemoteSortMode::ALPHABETICAL));
            prefs.end();
            return (v == static_cast<uint8_t>(RemoteSortMode::LAST_CHANGED)) ? RemoteSortMode::LAST_CHANGED
                                                                             : RemoteSortMode::ALPHABETICAL;
        }
        prefs.end();
    }
    Preferences legacyPrefs;
    if (legacyPrefs.begin(kLegacyPrefsNs, true)) {
        const uint8_t v = legacyPrefs.getUChar(kKeySortMode, static_cast<uint8_t>(RemoteSortMode::ALPHABETICAL));
        legacyPrefs.end();
        return (v == static_cast<uint8_t>(RemoteSortMode::LAST_CHANGED)) ? RemoteSortMode::LAST_CHANGED
                                                                         : RemoteSortMode::ALPHABETICAL;
    }
    return RemoteSortMode::ALPHABETICAL;
}

void StorageManager::setRemoteSortMode(RemoteSortMode mode) {
    Preferences prefs;
    if (prefs.begin(kPrefsNs, false)) {
        prefs.putUChar(kKeySortMode, static_cast<uint8_t>(mode));
        prefs.end();
    }
}

uint32_t StorageManager::nextSaveSeq() {
    Preferences prefs;
    uint32_t    seq = 1;
    if (prefs.begin(kPrefsNs, false)) {
        uint32_t cur = prefs.getUInt(kKeySaveSeq, 0);
        if (cur == 0) {
            Preferences legacyPrefs;
            if (legacyPrefs.begin(kLegacyPrefsNs, true)) {
                cur = legacyPrefs.getUInt(kKeySaveSeq, 0);
                legacyPrefs.end();
            }
        }
        seq = cur + 1;
        if (seq == 0) {
            seq = 1;
        }
        prefs.putUInt(kKeySaveSeq, seq);
        prefs.end();
    }
    return seq;
}

std::vector<String> StorageManager::listRemotes() {
    std::vector<String> names;
    for (const auto& s : listRemoteSummaries(RemoteSortMode::ALPHABETICAL)) {
        names.push_back(s.fileStem);
    }
    return names;
}

bool StorageManager::findProfileLocation(const String& fileStem, StorageLocation& outLoc) {
    const String safeStem = sanitizeFilename(fileStem);
    const String path     = String(kRemotesDir) + "/" + safeStem + ".json";
    if (m_useSd && SD.exists(path)) {
        outLoc = StorageLocation::SD;
        return true;
    }
    if (m_littleFsOk && LittleFS.exists(path)) {
        outLoc = StorageLocation::FLASH;
        return true;
    }
    return false;
}

void StorageManager::collectRemotesFrom(StorageLocation loc, std::vector<RemoteSummary>& out) {
    fs::FS* fs = fsFor(loc);
    if (!fs || !fs->exists(kRemotesDir)) {
        return;
    }
    File dir = fs->open(kRemotesDir);
    if (!dir || !dir.isDirectory()) {
        return;
    }

    File entry = dir.openNextFile();
    while (entry) {
        if (!entry.isDirectory()) {
            String fname    = entry.name();
            const int slash = fname.lastIndexOf('/');
            if (slash >= 0) {
                fname = fname.substring(slash + 1);
            }
            if (!fname.startsWith(".") && (fname.endsWith(".json") || fname.endsWith(".JSON"))) {
                RemoteSummary sum;
                sum.fileStem = fname.substring(0, fname.length() - 5);
                sum.mtime    = entry.getLastWrite();
                sum.location = loc;
                sum.fileSize = entry.size();
                if (!sum.fileStem.isEmpty()) {
                    JsonDocument doc;
                    if (!deserializeJson(doc, entry)) {
                        sum.profileName = doc["profileName"] | sum.fileStem;
                        sum.modifiedSeq = doc["modifiedSeq"] | static_cast<uint32_t>(0);
                        sum.buttonCount = static_cast<uint16_t>(doc["buttons"].as<JsonArray>().size());
                    } else {
                        sum.profileName = sum.fileStem;
                    }
                    out.push_back(sum);
                }
            }
        }
        entry.close();
        entry = dir.openNextFile();
    }
    dir.close();
}

std::vector<RemoteSummary> StorageManager::listRemoteSummaries(RemoteSortMode sortMode) {
    std::vector<RemoteSummary> list;
    if (m_useSd) {
        ensureDirsOn(StorageLocation::SD);
        collectRemotesFrom(StorageLocation::SD, list);
    }
    if (m_littleFsOk) {
        collectRemotesFrom(StorageLocation::FLASH, list);
    }

    auto cmpAlpha = [](const RemoteSummary& a, const RemoteSummary& b) {
        String al = a.profileName;
        String bl = b.profileName;
        al.toLowerCase();
        bl.toLowerCase();
        const int c = al.compareTo(bl);
        if (c != 0) return c < 0;
        const int sc = a.fileStem.compareTo(b.fileStem);
        if (sc != 0) return sc < 0;
        return static_cast<uint8_t>(a.location) > static_cast<uint8_t>(b.location);
    };

    if (sortMode == RemoteSortMode::LAST_CHANGED) {
        std::sort(list.begin(), list.end(), [&](const RemoteSummary& a, const RemoteSummary& b) {
            if (a.modifiedSeq != b.modifiedSeq) {
                return a.modifiedSeq > b.modifiedSeq;
            }
            if (a.mtime != b.mtime) {
                return a.mtime > b.mtime;
            }
            return cmpAlpha(a, b);
        });
    } else {
        std::sort(list.begin(), list.end(), cmpAlpha);
    }

    return list;
}

bool StorageManager::loadProfile(const String& fileStem, RemoteProfile& out) {
    if (m_useSd && loadProfile(fileStem, StorageLocation::SD, out)) {
        return true;
    }
    if (m_littleFsOk && loadProfile(fileStem, StorageLocation::FLASH, out)) {
        return true;
    }
    return false;
}

bool StorageManager::loadProfile(const String& fileStem, StorageLocation loc, RemoteProfile& out) {
    fs::FS* fs = fsFor(loc);
    if (!fs) {
        return false;
    }

    String path = String(kRemotesDir) + "/" + fileStem + ".json";
    File   f    = fs->open(path, FILE_READ);
    if (!f) {
        Serial.printf("[STORAGE] Open failed (%s): %s\n", locationTag(loc), path.c_str());
        return false;
    }

    JsonDocument         doc;
    DeserializationError err = deserializeJson(doc, f);
    f.close();
    if (err) {
        Serial.printf("[STORAGE] JSON parse error in %s: %s\n", path.c_str(), err.c_str());
        return false;
    }

    out = RemoteProfile{};
    out.profileName       = doc["profileName"] | fileStem;
    out.deviceName        = doc["deviceName"] | out.profileName;
    out.appearance        = doc["appearance"] | static_cast<uint16_t>(0x03C0);
    out.manufacturerData  = hexToBytes(doc["manufacturerData"] | "");
    out.pnpId             = hexToBytes(doc["pnpId"] | "");
    out.reportMap         = hexToBytes(doc["reportMap"] | "");
    out.modifiedSeq       = doc["modifiedSeq"] | static_cast<uint32_t>(0);
    out.isBuiltinFallback = false;

    JsonArray reports = doc["inputReports"].as<JsonArray>();
    for (JsonObject r : reports) {
        InputReportInfo info;
        info.reportId = r["reportId"] | 0;
        info.length   = r["length"] | 0;
        out.inputReports.push_back(info);
    }

    JsonArray btns       = doc["buttons"].as<JsonArray>();
    uint32_t  fallbackId = 1;
    for (JsonObject b : btns) {
        LearnedButton btn;
        btn.name          = b["name"] | "Btn";
        btn.reportId      = b["reportId"] | 0;
        btn.data          = hexToBytes(b["data"] | "");
        btn.releaseLength = b["releaseLength"] | static_cast<uint8_t>(btn.data.size());
        btn.keyX          = b["keyX"] | static_cast<int8_t>(-1);
        btn.keyY          = b["keyY"] | static_cast<int8_t>(-1);
        btn.keyFn         = b["keyFn"] | false;
        btn.keyLabel      = b["keyLabel"] | "";
        btn.addedOrder    = b["addedOrder"] | static_cast<uint32_t>(0);
        if (btn.addedOrder == 0) {
            btn.addedOrder = fallbackId;
        }
        fallbackId++;
        if (!btn.data.empty()) {
            out.buttons.push_back(btn);
        }
    }

    Serial.printf("[STORAGE] Loaded '%s' (%s): %u buttons, map=%u B, seq=%lu\n",
                  out.profileName.c_str(),
                  locationTag(loc),
                  static_cast<unsigned>(out.buttons.size()),
                  static_cast<unsigned>(out.reportMap.size()),
                  static_cast<unsigned long>(out.modifiedSeq));
    return true;
}

bool StorageManager::saveProfile(RemoteProfile& profile, String& outPath) {
    const String safeName = sanitizeFilename(profile.profileName);
    return saveProfileToStem(safeName, defaultSaveLocation(), profile, outPath);
}

bool StorageManager::saveProfileToStem(const String& fileStem, RemoteProfile& profile, String& outPath) {
    return saveProfileToStem(fileStem, defaultSaveLocation(), profile, outPath);
}

bool StorageManager::saveProfileToStem(const String&   fileStem,
                                       StorageLocation loc,
                                       RemoteProfile&  profile,
                                       String&         outPath) {
    fs::FS* fs = fsFor(loc);
    if (!fs) {
        return false;
    }

    const String safeStem = sanitizeFilename(fileStem);
    outPath               = String(kRemotesDir) + "/" + safeStem + ".json";
    profile.modifiedSeq   = nextSaveSeq();

    JsonDocument doc;
    doc["version"]          = 2;
    doc["profileName"]      = profile.profileName.isEmpty() ? safeStem : profile.profileName;
    doc["deviceName"]       = profile.deviceName.isEmpty() ? safeStem : profile.deviceName;
    doc["appearance"]       = profile.appearance;
    doc["modifiedSeq"]      = profile.modifiedSeq;
    doc["manufacturerData"] = bytesToHex(profile.manufacturerData);
    doc["pnpId"]            = bytesToHex(profile.pnpId);
    doc["reportMap"]        = bytesToHex(profile.reportMap);

    JsonArray reports = doc["inputReports"].to<JsonArray>();
    for (const auto& r : profile.inputReports) {
        JsonObject ro  = reports.add<JsonObject>();
        ro["reportId"] = r.reportId;
        ro["length"]   = r.length;
    }

    JsonArray btns = doc["buttons"].to<JsonArray>();
    uint32_t  seq  = 1;
    for (auto& b : profile.buttons) {
        if (b.addedOrder == 0) {
            b.addedOrder = seq;
        }
        seq++;
        JsonObject bo       = btns.add<JsonObject>();
        bo["name"]          = b.name;
        bo["reportId"]      = b.reportId;
        bo["data"]          = bytesToHex(b.data);
        bo["releaseLength"] = b.releaseLength ? b.releaseLength : static_cast<uint8_t>(b.data.size());
        bo["keyX"]          = b.keyX;
        bo["keyY"]          = b.keyY;
        bo["keyFn"]         = b.keyFn;
        bo["keyLabel"]      = b.keyLabel;
        bo["addedOrder"]    = b.addedOrder;
    }

    String serialized;
    serializeJsonPretty(doc, serialized);
    if (serialized.isEmpty()) {
        Serial.printf("[STORAGE] Failed serializing JSON for %s\n", outPath.c_str());
        return false;
    }

    if (loc == StorageLocation::FLASH) {
        String spaceErr;
        if (!checkFlashSpace(serialized.length(), spaceErr)) {
            Serial.printf("[STORAGE] Refused Flash save for %s: %s\n", outPath.c_str(), spaceErr.c_str());
            return false;
        }
    }

    if (!ensureDirsOn(loc)) {
        return false;
    }

    File f = fs->open(outPath, FILE_WRITE);
    if (!f) {
        Serial.printf("[STORAGE] Failed open for write (%s): %s\n", locationTag(loc), outPath.c_str());
        return false;
    }

    const size_t written = f.print(serialized);
    f.close();
    if (written != serialized.length()) {
        Serial.printf("[STORAGE] Short write to %s (%u/%u)\n",
                      outPath.c_str(),
                      static_cast<unsigned>(written),
                      static_cast<unsigned>(serialized.length()));
        return false;
    }

    Serial.printf("[STORAGE] Saved profile to %s (%s, %u bytes, seq=%lu)\n",
                  outPath.c_str(),
                  locationName(loc),
                  static_cast<unsigned>(written),
                  static_cast<unsigned long>(profile.modifiedSeq));
    return true;
}

bool StorageManager::moveProfile(const String&   fileStem,
                                 StorageLocation fromLoc,
                                 StorageLocation toLoc,
                                 String&         outMsg) {
    if (fromLoc == toLoc) {
        outMsg = "Already in target storage";
        return false;
    }
    fs::FS* srcFs = fsFor(fromLoc);
    fs::FS* dstFs = fsFor(toLoc);
    if (!srcFs) {
        outMsg = String(locationName(fromLoc)) + " unavailable";
        return false;
    }
    if (!dstFs) {
        outMsg = (toLoc == StorageLocation::SD) ? "No microSD inserted" : "Flash storage unavailable";
        return false;
    }

    const String srcPath = String(kRemotesDir) + "/" + fileStem + ".json";
    const String dstPath = String(kRemotesDir) + "/" + fileStem + ".json";
    const String tmpPath = String(kRemotesDir) + "/.move.tmp";

    if (!srcFs->exists(srcPath)) {
        outMsg = "Source profile missing";
        return false;
    }
    if (dstFs->exists(dstPath)) {
        outMsg = String("Same name exists on ") + locationName(toLoc);
        return false;
    }

    File srcFile = srcFs->open(srcPath, FILE_READ);
    if (!srcFile) {
        outMsg = "Cannot read source profile";
        return false;
    }
    const size_t srcSize = srcFile.size();
    if (srcSize == 0) {
        srcFile.close();
        outMsg = "Source profile is empty";
        return false;
    }

    if (toLoc == StorageLocation::FLASH) {
        if (!checkFlashSpace(srcSize, outMsg)) {
            srcFile.close();
            return false;
        }
    } else if (toLoc == StorageLocation::SD) {
        const uint64_t sdTotal = SD.totalBytes();
        const uint64_t sdUsed  = SD.usedBytes();
        if (sdTotal > 0 && sdTotal >= sdUsed && (sdTotal - sdUsed) < (srcSize + 16384ULL)) {
            srcFile.close();
            outMsg = "microSD nearly full";
            return false;
        }
    }

    if (!ensureDirsOn(toLoc)) {
        srcFile.close();
        outMsg = String("Failed init ") + locationName(toLoc);
        return false;
    }

    if (dstFs->exists(tmpPath)) {
        dstFs->remove(tmpPath);
    }

    File tmpFile = dstFs->open(tmpPath, FILE_WRITE);
    if (!tmpFile) {
        srcFile.close();
        outMsg = String("Cannot write ") + locationName(toLoc);
        return false;
    }

    uint8_t buf[512];
    size_t  totalWritten = 0;
    while (srcFile.available()) {
        const size_t n = srcFile.read(buf, sizeof(buf));
        if (n == 0) break;
        const size_t w = tmpFile.write(buf, n);
        totalWritten += w;
        if (w != n) {
            break;
        }
    }
    srcFile.close();
    tmpFile.close();

    if (totalWritten != srcSize) {
        dstFs->remove(tmpPath);
        outMsg = String("Copy incomplete on ") + locationName(toLoc);
        return false;
    }

    File verifyFile = dstFs->open(tmpPath, FILE_READ);
    if (!verifyFile) {
        dstFs->remove(tmpPath);
        outMsg = "Verify open failed";
        return false;
    }
    JsonDocument         doc;
    DeserializationError err = deserializeJson(doc, verifyFile);
    verifyFile.close();
    if (err) {
        dstFs->remove(tmpPath);
        outMsg = "Copied JSON verify failed";
        return false;
    }

    if (!dstFs->rename(tmpPath, dstPath)) {
        dstFs->remove(tmpPath);
        outMsg = String("Rename failed on ") + locationName(toLoc);
        return false;
    }

    if (!srcFs->remove(srcPath)) {
        Serial.printf("[STORAGE] Warning: failed deleting old %s on %s\n", srcPath.c_str(), locationTag(fromLoc));
    }

    if (toLoc == StorageLocation::FLASH) {
        outMsg = "Moved to Flash (" + String(flashFreeBytes() / 1024) + "KB free)";
    } else {
        outMsg = "Moved to microSD";
    }
    Serial.printf("[STORAGE] %s: %s (%s -> %s)\n",
                  outMsg.c_str(),
                  fileStem.c_str(),
                  locationTag(fromLoc),
                  locationTag(toLoc));
    return true;
}

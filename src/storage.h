#pragma once

#include "types.h"
#include <FS.h>
#include <array>
#include <ctime>
#include <vector>

enum class RemoteSortMode : uint8_t {
    ALPHABETICAL = 0,
    LAST_CHANGED = 1,
};

struct RemoteSummary {
    String   fileStem;
    String   profileName;
    uint32_t modifiedSeq = 0;
    time_t   mtime       = 0;
    uint16_t buttonCount = 0;
};

class StorageManager {
  public:
    bool begin();

    bool        isUsingSd() const { return m_useSd; }
    const char* backendTag() const { return m_useSd ? "SD" : "FS"; }
    const char* backendName() const { return m_useSd ? "microSD" : "LittleFS"; }
    fs::FS*     activeFsPtr();
    const char* screenshotsDir() const { return "/sybr/screenshots"; }

    static String sanitizeFilename(const String& raw);
    static String formatMac(const std::array<uint8_t, 6>& mac);

    RemoteSortMode getRemoteSortMode();
    void           setRemoteSortMode(RemoteSortMode mode);

    std::array<uint8_t, 6> getOrCreateProfileMac(const String& profileKey);
    std::array<uint8_t, 6> regenerateProfileMac(const String& profileKey);
    bool                   getProfileBondedPeer(const String& profileKey, uint8_t outVal[6], uint8_t& outType);
    void                   setProfileBondedPeer(const String& profileKey, const uint8_t val[6], uint8_t type);
    void                   clearProfileBondedPeer(const String& profileKey);
    void                   clearAllProfileBondedPeers();

    std::vector<String>        listRemotes();
    std::vector<RemoteSummary> listRemoteSummaries(RemoteSortMode sortMode);
    bool                       loadProfile(const String& fileStem, RemoteProfile& out);
    bool                       saveProfile(RemoteProfile& profile, String& outPath);
    bool                       saveProfileToStem(const String& fileStem, RemoteProfile& profile, String& outPath);

  private:
    fs::FS&       activeFs();
    bool          ensureDirs();
    void          migrateLegacyRemotes();
    uint32_t      nextSaveSeq();
    static String profileNvsKey(const String& profileKey);

    bool m_littleFsOk = false;
    bool m_useSd      = false;
};

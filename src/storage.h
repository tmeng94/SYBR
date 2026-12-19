#pragma once

#include "types.h"
#include <FS.h>
#include <array>
#include <ctime>
#include <esp_partition.h>
#include <vector>

enum class RemoteSortMode : uint8_t {
    ALPHABETICAL = 0,
    LAST_CHANGED = 1,
};

enum class StorageLocation : uint8_t {
    FLASH = 0,
    SD    = 1,
};

enum class FlashFsKind : uint8_t {
    NONE     = 0,
    LITTLEFS = 1,
    SPIFFS   = 2,
    FFAT     = 3,
};

struct RemoteSummary {
    String          fileStem;
    String          profileName;
    uint32_t        modifiedSeq = 0;
    time_t          mtime       = 0;
    uint16_t        buttonCount = 0;
    StorageLocation location    = StorageLocation::FLASH;
    size_t          fileSize    = 0;
};

class StorageManager {
  public:
    static constexpr size_t kFlashSafetyReserveBytes = 24576;
    static constexpr size_t kFlashBlockOverheadBytes = 8192;
    static constexpr size_t kMaxFlashProfileBytes    = 32768;

    bool begin();

    bool        isUsingSd() const { return m_useSd; }
    bool        hasSd() const { return m_useSd; }
    bool        hasFlash() const { return m_flashKind != FlashFsKind::NONE; }
    FlashFsKind flashFsKind() const { return m_flashKind; }
    const char* flashFsName() const;
    const String& flashPartitionLabel() const { return m_flashPartLabel; }
    const String& flashUnavailableReason() const { return m_flashReason; }
    const char* backendTag() const { return m_useSd ? "SD" : "FL"; }
    const char* backendName() const { return m_useSd ? "microSD" : "Flash"; }
    StorageLocation defaultSaveLocation() const { return m_useSd ? StorageLocation::SD : StorageLocation::FLASH; }

    size_t flashTotalBytes() const;
    size_t flashUsedBytes() const;
    size_t flashFreeBytes() const;

    static const char* locationTag(StorageLocation loc);
    static const char* locationName(StorageLocation loc);

    fs::FS*     activeFsPtr();
#ifdef SYBR_DEBUG_SCREENSHOT
    const char* screenshotsDir() const { return "/sybr/screenshots"; }
#endif

    static String sanitizeFilename(const String& raw);
    static String formatMac(const std::array<uint8_t, 6>& mac);

    RemoteSortMode getRemoteSortMode();
    void           setRemoteSortMode(RemoteSortMode mode);

    String   getFallbackDeviceName();
    void     setFallbackDeviceName(const String& name);
    uint16_t getFallbackAppearance();
    void     setFallbackAppearance(uint16_t appearance);

    std::array<uint8_t, 6> getOrCreateProfileMac(const String& profileKey);
    std::array<uint8_t, 6> regenerateProfileMac(const String& profileKey);
    bool                   getProfileBondedPeer(const String& profileKey, uint8_t outVal[6], uint8_t& outType);
    void                   setProfileBondedPeer(const String& profileKey, const uint8_t val[6], uint8_t type);
    void                   clearProfileBondedPeer(const String& profileKey);
    void                   clearAllProfileBondedPeers();

    std::vector<String>        listRemotes();
    std::vector<RemoteSummary> listRemoteSummaries(RemoteSortMode sortMode);
    bool                       findProfileLocation(const String& fileStem, StorageLocation& outLoc);
    bool                       loadProfile(const String& fileStem, RemoteProfile& out);
    bool                       loadProfile(const String& fileStem, StorageLocation loc, RemoteProfile& out);
    bool                       saveProfile(RemoteProfile& profile, String& outPath);
    bool                       saveProfileToStem(const String& fileStem, RemoteProfile& profile, String& outPath);
    bool                       saveProfileToStem(const String&   fileStem,
                                                   StorageLocation loc,
                                                   RemoteProfile&  profile,
                                                   String&         outPath);
    bool                       moveProfile(const String&   fileStem,
                                           StorageLocation fromLoc,
                                           StorageLocation toLoc,
                                           String&         outMsg);

  private:
    bool          initFlashStorage();
    static bool   isPartitionBlank(const esp_partition_t* part);
    fs::FS&       activeFs();
    fs::FS*       fsFor(StorageLocation loc);
    bool          ensureDirsOn(StorageLocation loc);
    void          migrateLegacyRemotesOn(StorageLocation loc);
    void          collectRemotesFrom(StorageLocation loc, std::vector<RemoteSummary>& out);
    bool          checkFlashSpace(size_t payloadBytes, String& outErr) const;
    uint32_t      nextSaveSeq();
    static String profileNvsKey(const String& profileKey);

    FlashFsKind m_flashKind = FlashFsKind::NONE;
    String      m_flashPartLabel;
    String      m_flashReason;
    bool        m_useSd = false;
};

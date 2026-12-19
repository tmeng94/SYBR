#pragma once

#include "storage.h"
#include "types.h"
#include "ui.h"
#include <NimBLEDevice.h>
#include <NimBLEHIDDevice.h>
#include <array>
#include <map>
#include <vector>

class EmulateController {
  public:
    void start(UiManager& ui, StorageManager& storage);
    bool update(UiManager& ui, StorageManager& storage);
    void stop();
    bool consumeAppendLearnRequest(String& outStem, StorageLocation& outLoc, RemoteProfile& outProfile);

    void onServerConnect(NimBLEConnInfo& connInfo);
    void onServerDisconnect(NimBLEConnInfo& connInfo, int reason);
    void onServerAuthComplete(NimBLEConnInfo& connInfo);

    uint32_t elapsedSinceConnectMs() const {
        return m_connected ? (millis() - m_connectMs) : 0;
    }

  private:
    enum class State {
        SELECT_PROFILE,
        EMULATING,
        EDIT_BUTTONS,
        ACTION_MENU,
        REMAP_KEY,
        RENAME_BUTTON,
        EDIT_BLE_NAME,
        SAVE_FALLBACK_PROFILE,
        MOVE_BUTTON,
        HELP_SCREEN,
        NOTICE_SCREEN,
    };

    String             currentProfileKey() const;
    RemoteProfile      loadFallbackProfile(StorageManager& storage) const;
    static const char* appearanceShortName(uint16_t appearance);
    static uint16_t    nextAppearance(uint16_t appearance);
    void   refreshProfileList(StorageManager& storage);
    void   renderProfileList(UiManager& ui, StorageManager& storage);
    bool   startHidServer(UiManager& ui, StorageManager& storage);
    void   stopHidServer();
    void   tickBleMaintenance(uint32_t now, StorageManager& storage);
    void   renderEmulatingOrEdit(UiManager& ui, float bondHoldProgress = -1.0f);
    void   renderMoveButton(UiManager& ui);
    void   renderHelpScreen(UiManager& ui);
    void   showNotice(UiManager&    ui,
                      State         returnTo,
                      const String& title,
                      const String& line1,
                      const String& line2    = "",
                      uint16_t      barColor = UiManager::kTextRed);

    void openActionMenu(UiManager& ui, StorageManager& storage, State returnTo);
    void renderActionMenu(UiManager& ui, StorageManager& storage);
    bool saveActiveProfile(StorageManager& storage);
    void unpairThisProfile(UiManager& ui, StorageManager& storage);
    void clearAllBleBonds(UiManager& ui, StorageManager& storage);

    void sendButtonPress(int btnIdx, KeyCoord triggerCoord);
    void sendActiveRelease();
    int  findBoundButton(int8_t x, int8_t y, bool fn) const;
    int  getBatteryPercent() const;
    bool isLiveBle() const { return m_pServer != nullptr && NimBLEDevice::isInitialized(); }

    State                      m_state             = State::SELECT_PROFILE;
    State                      m_returnState       = State::EMULATING;
    State                      m_noticeReturnState = State::SELECT_PROFILE;
    RemoteSortMode             m_sortMode          = RemoteSortMode::ALPHABETICAL;
    std::vector<RemoteSummary> m_profiles;
    int                        m_profileSelIdx = 0;

    RemoteProfile                            m_profile;
    String                                   m_loadedFileStem;
    StorageLocation                          m_loadedLocation = StorageLocation::FLASH;
    String                                   m_listNotice;
    std::array<uint8_t, 6>                   m_activeMac{};
    NimBLEServer*                            m_pServer   = nullptr;
    NimBLEServerCallbacks*                   m_pServerCb = nullptr;
    NimBLEHIDDevice*                         m_pHid      = nullptr;
    NimBLECharacteristicCallbacks*           m_pCharCb   = nullptr;
    std::map<uint8_t, NimBLECharacteristic*> m_inputChrs;

    volatile bool     m_connected         = false;
    volatile bool     m_bonded            = false;
    volatile bool     m_profileBonded     = false;
    volatile bool     m_encrypted         = false;
    volatile uint16_t m_connHandle        = BLE_HS_CONN_HANDLE_NONE;
    volatile uint32_t m_connectMs         = 0;
    volatile bool     m_hasPeerAddr       = false;
    volatile bool     m_bondJustSaved     = false;
    ble_addr_t        m_activePeerIdAddr{};
    uint8_t           m_secReqCount       = 0;
    bool              m_connParamsUpdated = false;

    bool     m_listMode          = false;
    int      m_btnSelIdx         = 0;
    int      m_actionSelIdx      = 0;
    int      m_activeBtnIdx      = -1;
    KeyCoord m_activeTriggerKey  = {-1, -1};
    String   m_lastSentName;
    String   m_statusNote;

    bool   m_waitKeyRelease = false;
    String m_inputText;

    bool     m_holdingUnpair   = false;
    uint32_t m_unpairHoldStart = 0;
    uint32_t m_lastBattMs      = 0;
    uint32_t m_lastUiMs        = 0;
    int      m_cachedBattPct   = 100;

    bool            m_pendingAppendLearn = false;
    String          m_pendingAppendStem;
    StorageLocation m_pendingAppendLoc = StorageLocation::SD;
    RemoteProfile   m_pendingAppendProfile;
};

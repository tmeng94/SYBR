#pragma once

#include "storage.h"
#include "types.h"
#include "ui.h"
#include <NimBLEDevice.h>
#include <map>
#include <vector>

struct ScannedDeviceInfo {
    NimBLEAddress        address;
    String               name;
    int8_t               rssi        = -127;
    bool                 hasHid      = false;
    uint16_t             appearance  = 0x03C0;
    uint8_t              advType     = 0;
    uint8_t              addrType    = 0;
    bool                 connectable = true;
    std::vector<uint8_t> manufacturerData;
};

class LearnController {
  public:
    void start(UiManager& ui, StorageManager& storage);
    void startAppend(UiManager&           ui,
                     StorageManager&      storage,
                     const String&        fileStem,
                     StorageLocation      loc,
                     const RemoteProfile& existingProfile);
    bool update(UiManager& ui, StorageManager& storage);
    void stop();

    bool wantsReturnToEmulate() const { return m_returnToEmulate; }

    void onScanResult(const NimBLEAdvertisedDevice* dev);
    void onScanEnded();
    void onNotification(uint8_t reportId, const uint8_t* data, size_t len);
    void onClientDisconnected(int reason);

  private:
    enum class State {
        SCANNING,
        CONNECTING,
        ERROR_SCREEN,
        WAIT_PRESS,
        NAME_BUTTON,
        BIND_KEY,
        NAME_REMOTE,
        CONFIRM_MERGE,
        SAVE_OK,
    };

    void initCentralAndScan(UiManager& ui, const String& initTitle, const String& initSub);
    void startScan();
    bool connectAndCapture(UiManager& ui, const ScannedDeviceInfo& target);
    void disconnectClient();
    void renderScanning(UiManager& ui);
    void renderWaitPress(UiManager& ui);
    void renderConfirmMerge(UiManager& ui);

    State m_state = State::SCANNING;

    NimBLEScan*          m_pScan       = nullptr;
    NimBLEScanCallbacks* m_pScanCb     = nullptr;
    NimBLEClient*        m_pClient     = nullptr;
    NimBLEClientCallbacks* m_pClientCb = nullptr;

    portMUX_TYPE                    m_mux = portMUX_INITIALIZER_UNLOCKED;
    std::vector<ScannedDeviceInfo>  m_devices;
    bool                            m_scanActive = false;
    int                             m_selectedIdx = 0;

    RemoteProfile            m_profile;
    bool                     m_linkEncrypted    = false;
    bool                     m_clientConnected  = false;
    volatile bool            m_captureEnabled   = false;
    volatile bool            m_hasCaptured      = false;
    uint8_t                  m_capturedReportId = 0;
    std::vector<uint8_t>     m_capturedBytes;
    std::map<uint8_t, uint8_t> m_releaseLenByRid;

    String        m_inputText;
    LearnedButton m_pendingBtn;
    bool          m_waitKeyRelease = false;
    String        m_lastLearnedName;
    String        m_errorTitle;
    String        m_errorLine1;
    String        m_errorLine2;
    String        m_savedPath;
    uint32_t      m_nextBtnOrder = 1;
    uint32_t      m_lastUiMs     = 0;

    bool            m_appendMode       = false;
    bool            m_returnToEmulate  = false;
    String          m_appendFileStem;
    StorageLocation m_appendLocation   = StorageLocation::SD;
    RemoteProfile   m_appendBaseProfile;
    size_t          m_appendNewCount   = 0;
    String          m_conflictStem;
    StorageLocation m_conflictLoc      = StorageLocation::SD;
    int             m_conflictSelIdx   = 0;
};

#pragma once

#ifdef SYBR_DEBUG_SCREENSHOT
#include <FS.h>
#endif
#include <M5Cardputer.h>
#include <cstdint>
#include <vector>

struct KeyCoord {
    int8_t x = -1;
    int8_t y = -1;
    bool   operator==(const KeyCoord& o) const { return x == o.x && y == o.y; }
};

struct ListItem {
    String   label;
    String   tag;
    uint16_t labelColor = 0xFFFF;
    uint16_t tagColor   = 0xBDF7;
};

struct InputSnapshot {
    bool fn    = false;
    bool shift = false;
    bool ctrl  = false;
    bool opt   = false;
    bool alt   = false;

    std::vector<KeyCoord> held;
    std::vector<KeyCoord> justPressed;
    std::vector<char>     typedChars;

    bool justEnter = false;
    bool justDel   = false;
    bool justTab   = false;
    bool justShift = false;

    bool isHeld(int8_t x, int8_t y) const;
    bool isJustPressed(int8_t x, int8_t y) const;
    bool isAnyHeld() const { return !held.empty(); }

    bool navUp() const;
    bool navDown() const;
    bool navLeft() const;
    bool navRight() const;
    bool navEnter() const;
    bool navBack() const;
    bool navFnEsc() const;
};

class UiManager {
  public:
    static constexpr int kWidth  = 240;
    static constexpr int kHeight = 135;

    static constexpr uint16_t kBg         = 0x0841;  // Deep slate
    static constexpr uint16_t kBarBg      = 0x10A4;  // Dark navy
    static constexpr uint16_t kAccentBlue = 0x249F;  // Highlight blue
    static constexpr uint16_t kAccentTeal = 0x0515;  // Teal
    static constexpr uint16_t kHintBg     = 0x18E3;  // Dark grey
    static constexpr uint16_t kTextWhite  = 0xFFFF;
    static constexpr uint16_t kTextMuted  = 0x9CD3;
    static constexpr uint16_t kTextGreen  = 0x47E8;
    static constexpr uint16_t kTextCyan   = 0x5F7F;
    static constexpr uint16_t kTextYellow = 0xFFE0;
    static constexpr uint16_t kTextOrange = 0xFD20;
    static constexpr uint16_t kTextRed    = 0xF9A6;

    bool begin();

    InputSnapshot pollInput();
    void          resetInputEdgeState();

    bool capsLock() const { return m_capsLock; }
    void toggleCapsLock() { m_capsLock = !m_capsLock; }
    void setCapsLock(bool v) { m_capsLock = v; }

    static bool   isModifierCoord(int8_t x, int8_t y);
    static String formatKeyLabel(int8_t x, int8_t y, bool fn);

    void beginFrame(const String& title, const String& rightBadge = "", uint16_t barColor = kBarBg);
    void drawHintBar(const String& hints);
    void drawList(const std::vector<ListItem>& items, int selectedIdx, int topY = 20, int maxRows = 6);
    void drawMessage(const String& title,
                     const String& line1,
                     const String& line2    = "",
                     const String& line3    = "",
                     const String& hint     = "",
                     uint16_t      barColor = kBarBg);
    void drawTextPrompt(const String& title,
                        const String& subtitle,
                        const String& inputText,
                        const String& hint,
                        uint16_t      barColor = kBarBg);
    void drawHelpScreen(const String&              title,
                        const std::vector<String>& lines,
                        const String&              hint,
                        uint16_t                   barColor = kBarBg);
    void drawHoldBar(const String& label, float progress);
    void present();

#ifdef SYBR_DEBUG_SCREENSHOT
    void setScreenshotTarget(fs::FS* fs, const char* dir);
    bool captureScreenshot(String& outPath);
#endif

    M5Canvas& canvas() { return m_canvas; }

    static String truncateText(const String& s, size_t maxChars);

  private:
    M5Canvas              m_canvas;
    std::vector<KeyCoord> m_prevCoords;
    bool                  m_capsLock = false;
#ifdef SYBR_DEBUG_SCREENSHOT
    fs::FS*               m_shotFs   = nullptr;
    String                m_shotDir  = "/sybr/screenshots";
#endif
};

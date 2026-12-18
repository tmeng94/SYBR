#include "ui.h"

#include <algorithm>

bool InputSnapshot::isHeld(int8_t x, int8_t y) const {
    for (const auto& k : held) {
        if (k.x == x && k.y == y) return true;
    }
    return false;
}

bool InputSnapshot::isJustPressed(int8_t x, int8_t y) const {
    for (const auto& k : justPressed) {
        if (k.x == x && k.y == y) return true;
    }
    return false;
}

bool InputSnapshot::navUp() const {
    return isJustPressed(11, 2);  // ';' / Up arrow
}

bool InputSnapshot::navDown() const {
    return isJustPressed(11, 3);  // '.' / Down arrow
}

bool InputSnapshot::navLeft() const {
    return isJustPressed(10, 3);  // ',' / Left arrow
}

bool InputSnapshot::navRight() const {
    return isJustPressed(12, 3);  // '/' / Right arrow
}

bool InputSnapshot::navEnter() const {
    return isJustPressed(13, 2);  // Enter
}

bool InputSnapshot::navBack() const {
    return isJustPressed(0, 0);  // '`' / Esc
}

bool InputSnapshot::navFnEsc() const {
    return fn && isJustPressed(0, 0);
}

bool UiManager::begin() {
    auto& disp = M5Cardputer.Display;
    disp.setRotation(0);
    if (disp.width() < disp.height()) {
        disp.setRotation(1);
    }
    disp.fillScreen(BLACK);

    Serial.printf("[UI] Display resolution: %dx%d (rotation=%d)\n",
                  static_cast<int>(disp.width()),
                  static_cast<int>(disp.height()),
                  static_cast<int>(disp.getRotation()));

    m_canvas.setColorDepth(16);
    if (!m_canvas.createSprite(disp.width(), disp.height())) {
        Serial.println("[UI] ERROR: Failed to create M5Canvas sprite");
        return false;
    }
    m_canvas.setTextWrap(false);
    return true;
}

void UiManager::resetInputEdgeState() {
    M5Cardputer.update();
    m_prevCoords.clear();
    for (const auto& p : M5Cardputer.Keyboard.keyList()) {
        m_prevCoords.push_back({static_cast<int8_t>(p.x), static_cast<int8_t>(p.y)});
    }
}

InputSnapshot UiManager::pollInput() {
    M5Cardputer.update();
    InputSnapshot snap;
    const auto&   ks   = M5Cardputer.Keyboard.keysState();
    const auto&   list = M5Cardputer.Keyboard.keyList();

    snap.fn    = ks.fn;
    snap.shift = ks.shift;
    snap.ctrl  = ks.ctrl;
    snap.opt   = ks.opt;
    snap.alt   = ks.alt;

#ifdef SYBR_DEBUG_SCREENSHOT
    bool takeShot = false;
#endif
    for (const auto& pt : list) {
        const KeyCoord kc{static_cast<int8_t>(pt.x), static_cast<int8_t>(pt.y)};
        snap.held.push_back(kc);

        bool wasHeld = false;
        for (const auto& prev : m_prevCoords) {
            if (prev == kc) {
                wasHeld = true;
                break;
            }
        }
        if (!wasHeld) {
#ifdef SYBR_DEBUG_SCREENSHOT
            if (snap.fn && kc.x == 10 && kc.y == 1) {  // Fn + P: debug-only screenshot
                takeShot = true;
                continue;
            }
#endif
            snap.justPressed.push_back(kc);
            if (kc.x == 13 && kc.y == 2) {
                snap.justEnter = true;
            } else if (kc.x == 13 && kc.y == 0) {
                snap.justDel = true;
            } else if (kc.x == 0 && kc.y == 1) {
                snap.justTab = true;
            } else if (kc.x == 1 && kc.y == 2) {
                snap.justShift = true;
            } else if (!isModifierCoord(kc.x, kc.y)) {
                uint8_t ch = M5Cardputer.Keyboard.getKey(pt);
                if (m_capsLock && !snap.shift && ch >= 'a' && ch <= 'z') {
                    ch = static_cast<uint8_t>(ch - 'a' + 'A');
                }
                if (ch >= 0x20 && ch <= 0x7E) {
                    snap.typedChars.push_back(static_cast<char>(ch));
                }
            }
        }
    }

    m_prevCoords = snap.held;
#ifdef SYBR_DEBUG_SCREENSHOT
    if (takeShot) {
        String shotPath;
        if (!captureScreenshot(shotPath)) {
            Serial.println("[SCREENSHOT] Capture failed");
        }
    }
#endif
    return snap;
}

bool UiManager::isModifierCoord(int8_t x, int8_t y) {
    return (x == 0 && y == 2) ||  // Fn
           (x == 1 && y == 2) ||  // Shift
           (x == 0 && y == 3) ||  // Ctrl
           (x == 1 && y == 3) ||  // Opt
           (x == 2 && y == 3);    // Alt
}

String UiManager::formatKeyLabel(int8_t x, int8_t y, bool fn) {
    if (x < 0 || y < 0 || x >= 14 || y >= 4) {
        return "None";
    }
    String base;
    if (x == 13 && y == 0) base = "Bksp";
    else if (x == 0 && y == 1) base = "Tab";
    else if (x == 13 && y == 2) base = "Enter";
    else if (x == 13 && y == 3) base = "Space";
    else if (x == 0 && y == 0) base = "Esc(`)";
    else if (x == 11 && y == 2) base = "Up(;)";
    else if (x == 11 && y == 3) base = "Dn(.)";
    else if (x == 10 && y == 3) base = "Lt(,)";
    else if (x == 12 && y == 3) base = "Rt(/)";
    else {
        const char ch = _key_value_map[y][x].value_first;
        if (ch >= 0x20 && ch <= 0x7E) {
            base = String(ch);
        } else {
            base = "K(" + String(x) + "," + String(y) + ")";
        }
    }
    return fn ? ("Fn+" + base) : base;
}

String UiManager::truncateText(const String& s, size_t maxChars) {
    if (s.length() <= maxChars) {
        return s;
    }
    if (maxChars <= 2) {
        return s.substring(0, maxChars);
    }
    return s.substring(0, maxChars - 2) + "..";
}

void UiManager::beginFrame(const String& title, const String& rightBadge, uint16_t barColor) {
    m_canvas.fillScreen(kBg);
    m_canvas.fillRect(0, 0, m_canvas.width(), 18, barColor);
    m_canvas.drawFastHLine(0, 18, m_canvas.width(), 0x39E7);

    m_canvas.setTextSize(1);
    m_canvas.setTextDatum(TL_DATUM);
    m_canvas.setTextColor(kTextWhite, barColor);
    m_canvas.drawString(truncateText(title, 26), 5, 5);

    if (!rightBadge.isEmpty()) {
        m_canvas.setTextDatum(TR_DATUM);
        m_canvas.setTextColor(kTextCyan, barColor);
        m_canvas.drawString(truncateText(rightBadge, 14), m_canvas.width() - 5, 5);
    }
    m_canvas.setTextDatum(TL_DATUM);
}

void UiManager::drawHintBar(const String& hints) {
    const int y = m_canvas.height() - 15;
    m_canvas.fillRect(0, y, m_canvas.width(), 15, kHintBg);
    m_canvas.drawFastHLine(0, y, m_canvas.width(), 0x4A69);
    m_canvas.setTextSize(1);
    m_canvas.setTextDatum(TL_DATUM);
    m_canvas.setTextColor(kTextYellow, kHintBg);
    m_canvas.drawString(truncateText(hints, 39), 4, y + 4);
}

void UiManager::drawList(const std::vector<ListItem>& items, int selectedIdx, int topY, int maxRows) {
    const int rowH = 16;
    if (items.empty()) {
        m_canvas.setTextSize(1);
        m_canvas.setTextColor(kTextMuted, kBg);
        m_canvas.drawString("(empty)", 8, topY + 6);
        return;
    }

    const int count = static_cast<int>(items.size());
    selectedIdx     = std::max(0, std::min(selectedIdx, count - 1));

    int startIdx = 0;
    if (selectedIdx >= maxRows) {
        startIdx = selectedIdx - maxRows + 1;
    }
    const int endIdx = std::min(count, startIdx + maxRows);

    m_canvas.setTextSize(1);
    for (int i = startIdx; i < endIdx; ++i) {
        const int      rowY  = topY + (i - startIdx) * rowH;
        const bool     sel   = (i == selectedIdx);
        const uint16_t rowBg = sel ? kAccentBlue : kBg;
        if (sel) {
            m_canvas.fillRoundRect(3, rowY, m_canvas.width() - 6, rowH - 1, 3, kAccentBlue);
        }

        const auto& item = items[i];
        m_canvas.setTextDatum(TL_DATUM);
        m_canvas.setTextColor(sel ? kTextWhite : item.labelColor, rowBg);
        const size_t maxLabel = item.tag.isEmpty() ? 37 : 25;
        m_canvas.drawString(truncateText(item.label, maxLabel), 7, rowY + 4);

        if (!item.tag.isEmpty()) {
            m_canvas.setTextDatum(TR_DATUM);
            m_canvas.setTextColor(sel ? kTextYellow : item.tagColor, rowBg);
            m_canvas.drawString(truncateText(item.tag, 12), m_canvas.width() - 7, rowY + 4);
        }
    }
    m_canvas.setTextDatum(TL_DATUM);
}

void UiManager::drawMessage(const String& title,
                            const String& line1,
                            const String& line2,
                            const String& line3,
                            const String& hint,
                            uint16_t      barColor) {
    beginFrame(title, "", barColor);
    m_canvas.setTextSize(1);
    m_canvas.setTextColor(kTextWhite, kBg);
    m_canvas.drawString(truncateText(line1, 38), 6, 30);
    if (!line2.isEmpty()) {
        m_canvas.setTextColor(kTextCyan, kBg);
        m_canvas.drawString(truncateText(line2, 38), 6, 52);
    }
    if (!line3.isEmpty()) {
        m_canvas.setTextColor(kTextMuted, kBg);
        m_canvas.drawString(truncateText(line3, 38), 6, 74);
    }
    if (!hint.isEmpty()) {
        drawHintBar(hint);
    }
    present();
}

void UiManager::drawTextPrompt(const String& title,
                               const String& subtitle,
                               const String& inputText,
                               const String& hint,
                               uint16_t      barColor) {
    beginFrame(title, m_capsLock ? "[CAPS]" : "[abc]", barColor);
    m_canvas.setTextSize(1);
    m_canvas.setTextColor(kTextCyan, kBg);
    m_canvas.drawString(truncateText(subtitle, 38), 6, 26);

    // Input box
    m_canvas.drawRoundRect(6, 46, m_canvas.width() - 12, 26, 4, kTextCyan);
    m_canvas.fillRoundRect(7, 47, m_canvas.width() - 14, 24, 3, 0x0000);

    String displayText = inputText;
    if (displayText.length() > 17) {
        displayText = displayText.substring(displayText.length() - 17);
    }
    displayText += "_";
    m_canvas.setTextSize(2);
    m_canvas.setTextColor(kTextWhite, 0x0000);
    m_canvas.drawString(displayText, 11, 51);

    m_canvas.setTextSize(1);
    m_canvas.setTextColor(kTextMuted, kBg);
    m_canvas.drawString("Hold Aa=Shift | Tab or Fn+Aa=CAPS", 6, 82);

    drawHintBar(hint);
    present();
}

void UiManager::drawHelpScreen(const String&              title,
                               const std::vector<String>& lines,
                               const String&              hint,
                               uint16_t                   barColor) {
    beginFrame(title, "HELP", barColor);
    m_canvas.setTextSize(1);
    int y = 23;
    for (size_t i = 0; i < lines.size() && i < 6; ++i) {
        m_canvas.setTextColor((i % 2 == 0) ? kTextWhite : kTextCyan, kBg);
        m_canvas.drawString(truncateText(lines[i], 38), 5, y);
        y += 15;
    }
    drawHintBar(hint);
    present();
}

void UiManager::drawHoldBar(const String& label, float progress) {
    progress       = std::max(0.0f, std::min(1.0f, progress));
    const int boxX = 14;
    const int boxY = 86;
    const int boxW = m_canvas.width() - 28;
    const int boxH = 28;

    m_canvas.fillRoundRect(boxX, boxY, boxW, boxH, 4, 0x3000);
    m_canvas.drawRoundRect(boxX, boxY, boxW, boxH, 4, kTextRed);
    m_canvas.setTextSize(1);
    m_canvas.setTextColor(kTextWhite, 0x3000);
    m_canvas.drawString(label, boxX + 6, boxY + 4);

    const int barW = boxW - 12;
    m_canvas.drawRect(boxX + 6, boxY + 15, barW, 8, kTextWhite);
    m_canvas.fillRect(boxX + 7, boxY + 16, static_cast<int>((barW - 2) * progress), 6, kTextRed);
}

void UiManager::present() {
    m_canvas.pushSprite(&M5Cardputer.Display, 0, 0);
}

#ifdef SYBR_DEBUG_SCREENSHOT
void UiManager::setScreenshotTarget(fs::FS* fs, const char* dir) {
    m_shotFs = fs;
    if (dir && dir[0] != '\0') {
        m_shotDir = String(dir);
    }
}

bool UiManager::captureScreenshot(String& outPath) {
    if (!m_shotFs) {
        return false;
    }
    const int w = m_canvas.width();
    const int h = m_canvas.height();
    if (w <= 0 || h <= 0) {
        return false;
    }

    if (!m_shotFs->exists("/sybr")) {
        m_shotFs->mkdir("/sybr");
    }
    if (!m_shotFs->exists(m_shotDir)) {
        if (!m_shotFs->mkdir(m_shotDir)) {
            Serial.printf("[SCREENSHOT] Failed mkdir %s\n", m_shotDir.c_str());
            return false;
        }
    }

    outPath = "";
    char nameBuf[32];
    for (int idx = 1; idx <= 999; ++idx) {
        snprintf(nameBuf, sizeof(nameBuf), "/sybr_%03d.bmp", idx);
        const String candidate = m_shotDir + nameBuf;
        if (!m_shotFs->exists(candidate)) {
            outPath = candidate;
            break;
        }
    }
    if (outPath.isEmpty()) {
        Serial.println("[SCREENSHOT] Directory full (999 files)");
        return false;
    }

    File f = m_shotFs->open(outPath, FILE_WRITE);
    if (!f) {
        Serial.printf("[SCREENSHOT] Failed open %s\n", outPath.c_str());
        return false;
    }

    const uint32_t rowBytes  = static_cast<uint32_t>((w * 3 + 3) & ~3);
    const uint32_t imageSize = rowBytes * static_cast<uint32_t>(h);
    const uint32_t fileSize  = 54u + imageSize;

    auto writeLe32 = [](uint8_t* p, uint32_t v) {
        p[0] = static_cast<uint8_t>(v & 0xFF);
        p[1] = static_cast<uint8_t>((v >> 8) & 0xFF);
        p[2] = static_cast<uint8_t>((v >> 16) & 0xFF);
        p[3] = static_cast<uint8_t>((v >> 24) & 0xFF);
    };
    auto writeLe16 = [](uint8_t* p, uint16_t v) {
        p[0] = static_cast<uint8_t>(v & 0xFF);
        p[1] = static_cast<uint8_t>((v >> 8) & 0xFF);
    };

    uint8_t hdr[54] = {0};
    hdr[0]          = 'B';
    hdr[1]          = 'M';
    writeLe32(hdr + 2, fileSize);
    writeLe32(hdr + 10, 54u);
    writeLe32(hdr + 14, 40u);
    writeLe32(hdr + 18, static_cast<uint32_t>(w));
    writeLe32(hdr + 22, static_cast<uint32_t>(h));
    writeLe16(hdr + 26, 1u);
    writeLe16(hdr + 28, 24u);
    writeLe32(hdr + 34, imageSize);

    if (f.write(hdr, sizeof(hdr)) != sizeof(hdr)) {
        f.close();
        return false;
    }

    std::vector<uint8_t> row(rowBytes, 0);
    for (int y = h - 1; y >= 0; --y) {
        for (int x = 0; x < w; ++x) {
            const auto px  = m_canvas.readPixelRGB(x, y);
            row[x * 3 + 0] = px.b;
            row[x * 3 + 1] = px.g;
            row[x * 3 + 2] = px.r;
        }
        if (f.write(row.data(), rowBytes) != rowBytes) {
            f.close();
            return false;
        }
    }
    f.close();

    Serial.printf("[SCREENSHOT] Saved %s (%lu bytes)\n", outPath.c_str(), static_cast<unsigned long>(fileSize));

    // Flash a clean green frame on the physical LCD without altering the saved BMP
    auto& disp = M5Cardputer.Display;
    disp.drawRect(0, 0, w, h, kTextGreen);
    disp.drawRect(1, 1, w - 2, h - 2, kTextGreen);
    delay(160);
    present();
    return true;
}
#endif

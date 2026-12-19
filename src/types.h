#pragma once

#include <Arduino.h>
#include <cstdint>
#include <vector>

static constexpr const char* kAppVersion = "v1.2.0";

struct InputReportInfo {
    uint8_t reportId = 0;
    uint8_t length   = 0;
};

struct HidMapReportSpec {
    uint8_t reportId   = 0;
    bool    hasInput   = false;
    bool    hasOutput  = false;
    bool    hasFeature = false;
};

struct LearnedButton {
    String               name;
    uint8_t              reportId = 0;
    std::vector<uint8_t> data;
    uint8_t              releaseLength = 0;
    int8_t               keyX          = -1;
    int8_t               keyY          = -1;
    bool                 keyFn         = false;
    String               keyLabel;
    uint32_t             addedOrder = 0;
};

struct RemoteProfile {
    String                       profileName;
    String                       deviceName;
    uint16_t                     appearance = 0x03C0;  // GENERIC_HID
    std::vector<uint8_t>         manufacturerData;
    std::vector<uint8_t>         pnpId;
    std::vector<uint8_t>         reportMap;
    std::vector<InputReportInfo> inputReports;
    std::vector<LearnedButton>   buttons;
    uint32_t                     modifiedSeq       = 0;
    bool                         isBuiltinFallback = false;
};

enum class AppMode {
    MAIN_MENU,
    LEARN,
    EMULATE,
};

inline String bytesToHex(const uint8_t* data, size_t len) {
    static const char kHex[] = "0123456789ABCDEF";
    String out;
    out.reserve(len * 2);
    for (size_t i = 0; i < len; ++i) {
        out += kHex[(data[i] >> 4) & 0x0F];
        out += kHex[data[i] & 0x0F];
    }
    return out;
}

inline String bytesToHex(const std::vector<uint8_t>& v) {
    if (v.empty()) {
        return "";
    }
    return bytesToHex(v.data(), v.size());
}

inline String bytesToHexSpaced(const uint8_t* data, size_t len) {
    static const char kHex[] = "0123456789ABCDEF";
    String out;
    if (len == 0) {
        return out;
    }
    out.reserve(len * 3);
    for (size_t i = 0; i < len; ++i) {
        if (i > 0) {
            out += ' ';
        }
        out += kHex[(data[i] >> 4) & 0x0F];
        out += kHex[data[i] & 0x0F];
    }
    return out;
}

inline String bytesToHexSpaced(const std::vector<uint8_t>& v) {
    if (v.empty()) {
        return "";
    }
    return bytesToHexSpaced(v.data(), v.size());
}

inline int hexNibble(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return 10 + (c - 'A');
    if (c >= 'a' && c <= 'f') return 10 + (c - 'a');
    return -1;
}

inline std::vector<uint8_t> hexToBytes(const String& hex) {
    std::vector<uint8_t> out;
    int high = -1;
    for (size_t i = 0; i < hex.length(); ++i) {
        const int nib = hexNibble(hex[i]);
        if (nib < 0) {
            continue;
        }
        if (high < 0) {
            high = nib;
        } else {
            out.push_back(static_cast<uint8_t>((high << 4) | nib));
            high = -1;
        }
    }
    return out;
}

inline bool isAllZero(const uint8_t* data, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        if (data[i] != 0) {
            return false;
        }
    }
    return true;
}

inline std::vector<HidMapReportSpec> extractReportSpecsFromMap(const std::vector<uint8_t>& map) {
    std::vector<HidMapReportSpec> specs;
    auto getOrAdd = [&](uint8_t rid) -> HidMapReportSpec& {
        for (auto& s : specs) {
            if (s.reportId == rid) {
                return s;
            }
        }
        specs.push_back(HidMapReportSpec{rid, false, false, false});
        return specs.back();
    };

    uint8_t currentReportId = 0;
    size_t  i               = 0;
    while (i < map.size()) {
        const uint8_t prefix = map[i];
        if (prefix == 0xFE) {
            if (i + 1 >= map.size()) {
                break;
            }
            const uint8_t dataSize = map[i + 1];
            i += 3 + dataSize;
            continue;
        }
        const uint8_t sizeCode = prefix & 0x03;
        const uint8_t dataLen  = (sizeCode == 3) ? 4 : sizeCode;
        const uint8_t tagType  = prefix & 0xFC;

        if (tagType == 0x84 && dataLen >= 1 && (i + 1) < map.size()) {
            // Global item: Report ID (0x85)
            currentReportId = map[i + 1];
        } else if (tagType == 0x80) {
            // Main item: Input
            getOrAdd(currentReportId).hasInput = true;
        } else if (tagType == 0x90) {
            // Main item: Output
            getOrAdd(currentReportId).hasOutput = true;
        } else if (tagType == 0xB0) {
            // Main item: Feature
            getOrAdd(currentReportId).hasFeature = true;
        }
        i += 1 + dataLen;
    }
    return specs;
}

inline std::vector<uint8_t> extractReportIdsFromMap(const std::vector<uint8_t>& map) {
    std::vector<uint8_t> ids;
    for (const auto& s : extractReportSpecsFromMap(map)) {
        if (s.hasInput) {
            ids.push_back(s.reportId);
        }
    }
    return ids;
}

inline RemoteProfile buildStandardHidFallbackProfile() {
    RemoteProfile p;
    p.profileName       = "Standard HID Fallback";
    p.deviceName        = "SYBR HID";
    p.appearance        = 0x03C1;  // HID Keyboard
    p.isBuiltinFallback = true;
    // PnP ID: USB IF (0x02), VID 0x16C0, PID 0x05DF, Ver 0x0100
    p.pnpId = {0x02, 0xC0, 0x16, 0xDF, 0x05, 0x00, 0x01};

    static const uint8_t kStandardReportMap[] = {
        // Keyboard (Report ID 1)
        0x05, 0x01,        // Usage Page (Generic Desktop)
        0x09, 0x06,        // Usage (Keyboard)
        0xA1, 0x01,        // Collection (Application)
        0x85, 0x01,        //   Report ID (1)
        0x05, 0x07,        //   Usage Page (Keyboard/Keypad)
        0x19, 0xE0,        //   Usage Minimum (Left Control)
        0x29, 0xE7,        //   Usage Maximum (Right GUI)
        0x15, 0x00,        //   Logical Minimum (0)
        0x25, 0x01,        //   Logical Maximum (1)
        0x75, 0x01,        //   Report Size (1)
        0x95, 0x08,        //   Report Count (8)
        0x81, 0x02,        //   Input (Data,Var,Abs)
        0x95, 0x01,        //   Report Count (1)
        0x75, 0x08,        //   Report Size (8)
        0x81, 0x01,        //   Input (Const,Array,Abs)
        0x95, 0x06,        //   Report Count (6)
        0x75, 0x08,        //   Report Size (8)
        0x15, 0x00,        //   Logical Minimum (0)
        0x26, 0xFF, 0x00,  //   Logical Maximum (255)
        0x05, 0x07,        //   Usage Page (Keyboard/Keypad)
        0x19, 0x00,        //   Usage Minimum (0)
        0x29, 0xFF,        //   Usage Maximum (255)
        0x81, 0x00,        //   Input (Data,Array,Abs)
        0xC0,              // End Collection

        // Consumer Control (Report ID 2)
        0x05, 0x0C,        // Usage Page (Consumer)
        0x09, 0x01,        // Usage (Consumer Control)
        0xA1, 0x01,        // Collection (Application)
        0x85, 0x02,        //   Report ID (2)
        0x15, 0x00,        //   Logical Minimum (0)
        0x26, 0xFF, 0x03,  //   Logical Maximum (0x03FF)
        0x19, 0x00,        //   Usage Minimum (0)
        0x2A, 0xFF, 0x03,  //   Usage Maximum (0x03FF)
        0x75, 0x10,        //   Report Size (16)
        0x95, 0x01,        //   Report Count (1)
        0x81, 0x00,        //   Input (Data,Array,Abs)
        0xC0               // End Collection
    };
    p.reportMap.assign(kStandardReportMap, kStandardReportMap + sizeof(kStandardReportMap));
    p.inputReports = {{1, 8}, {2, 2}};

    uint32_t order = 1;
    auto addKbd = [&](const char* name, uint8_t hidKey, int8_t x, int8_t y, const char* keyLabel) {
        LearnedButton b;
        b.name          = name;
        b.reportId      = 1;
        b.data          = {0x00, 0x00, hidKey, 0x00, 0x00, 0x00, 0x00, 0x00};
        b.releaseLength = 8;
        b.keyX          = x;
        b.keyY          = y;
        b.keyFn         = false;
        b.keyLabel      = keyLabel;
        b.addedOrder    = order++;
        p.buttons.push_back(b);
    };

    auto addConsumer = [&](const char* name, uint16_t usage, int8_t x, int8_t y, const char* keyLabel) {
        LearnedButton b;
        b.name          = name;
        b.reportId      = 2;
        b.data          = {static_cast<uint8_t>(usage & 0xFF), static_cast<uint8_t>((usage >> 8) & 0xFF)};
        b.releaseLength = 2;
        b.keyX          = x;
        b.keyY          = y;
        b.keyFn         = false;
        b.keyLabel      = keyLabel;
        b.addedOrder    = order++;
        p.buttons.push_back(b);
    };

    // Core Navigation & Power
    addKbd("Up", 0x52, 11, 2, "Up(;)");
    addKbd("Down", 0x51, 11, 3, "Dn(.)");
    addKbd("Left", 0x50, 10, 3, "Lt(,)");
    addKbd("Right", 0x4F, 12, 3, "Rt(/)");
    addKbd("OK", 0x28, 13, 2, "Enter");
    addConsumer("Back", 0x0224, 13, 0, "Bksp");
    addKbd("Esc", 0x29, 7, 3, "b");
    addConsumer("Home", 0x0223, 7, 2, "h");
    addConsumer("Menu", 0x0040, 9, 1, "o");
    addConsumer("Power", 0x0030, 10, 1, "p");

    // Media & Volume
    addConsumer("Play/Pause", 0x00CD, 13, 3, "Space");
    addConsumer("Vol Up", 0x00E9, 12, 0, "=");
    addConsumer("Vol Down", 0x00EA, 11, 0, "-");
    addConsumer("Mute", 0x00E2, 9, 3, "m");
    addConsumer("Rewind", 0x00B4, 1, 1, "q");
    addConsumer("Fast Forward", 0x00B3, 3, 1, "e");
    addConsumer("Stop", 0x00B7, 4, 3, "x");

    // TV, Guide, Search, Info & Color Keys
    addConsumer("Channel Up", 0x009C, 12, 1, "]");
    addConsumer("Channel Down", 0x009D, 11, 1, "[");
    addConsumer("Guide", 0x008D, 6, 2, "g");
    addConsumer("Search", 0x0221, 3, 2, "s");
    addConsumer("Info", 0x0060, 8, 1, "i");
    addConsumer("Captions", 0x0061, 5, 3, "c");
    addConsumer("Red", 0x0069, 4, 1, "r");
    addConsumer("Green", 0x006A, 5, 2, "f");
    addConsumer("Yellow", 0x006C, 6, 1, "y");
    addConsumer("Blue", 0x006B, 7, 1, "u");

    // Number Keys (0-9)
    addKbd("1", 0x1E, 1, 0, "1");
    addKbd("2", 0x1F, 2, 0, "2");
    addKbd("3", 0x20, 3, 0, "3");
    addKbd("4", 0x21, 4, 0, "4");
    addKbd("5", 0x22, 5, 0, "5");
    addKbd("6", 0x23, 6, 0, "6");
    addKbd("7", 0x24, 7, 0, "7");
    addKbd("8", 0x25, 8, 0, "8");
    addKbd("9", 0x26, 9, 0, "9");
    addKbd("0", 0x27, 10, 0, "0");

    return p;
}

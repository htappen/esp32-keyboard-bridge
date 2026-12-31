#include "serial_cli.h"

#include <cctype>
#include <utility>

namespace hidcore {

namespace {

constexpr uint8_t kModLCtrl = 0x01;
constexpr uint8_t kModLShift = 0x02;
constexpr uint8_t kModLAlt = 0x04;
constexpr uint8_t kModLGui = 0x08;
constexpr uint8_t kModRCtrl = 0x10;
constexpr uint8_t kModRShift = 0x20;
constexpr uint8_t kModRAlt = 0x40;
constexpr uint8_t kModRGui = 0x80;

HidEvent makeKeyEvent(HidEventType type, uint8_t keycode, uint8_t modifiers) {
    return HidEvent{type, keycode, modifiers, 0, 0, 0, 0, 0};
}

bool isWhitespace(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

std::string toUpperAscii(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (char c : s) {
        out.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(c))));
    }
    return out;
}

std::string toLowerAscii(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (char c : s) {
        out.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
    }
    return out;
}

}  // namespace

bool asciiToHid(char c, uint8_t& usage, uint8_t& shiftMask) {
    const unsigned char uc = static_cast<unsigned char>(c);

    if (uc >= 'a' && uc <= 'z') {
        usage = static_cast<uint8_t>(0x04 + (uc - 'a'));
        shiftMask = 0x00;
        return true;
    }
    if (uc >= 'A' && uc <= 'Z') {
        usage = static_cast<uint8_t>(0x04 + (uc - 'A'));
        shiftMask = kModLShift;
        return true;
    }
    if (uc >= '1' && uc <= '9') {
        usage = static_cast<uint8_t>(0x1E + (uc - '1'));
        shiftMask = 0x00;
        return true;
    }

    switch (uc) {
        case '0':
            usage = 0x27;
            shiftMask = 0x00;
            return true;
        case '\n':
            usage = 0x28;
            shiftMask = 0x00;
            return true;
        case '\t':
            usage = 0x2B;
            shiftMask = 0x00;
            return true;
        case ' ':
            usage = 0x2C;
            shiftMask = 0x00;
            return true;

        case '!':
            usage = 0x1E;
            shiftMask = kModLShift;
            return true;
        case '@':
            usage = 0x1F;
            shiftMask = kModLShift;
            return true;
        case '#':
            usage = 0x20;
            shiftMask = kModLShift;
            return true;
        case '$':
            usage = 0x21;
            shiftMask = kModLShift;
            return true;
        case '%':
            usage = 0x22;
            shiftMask = kModLShift;
            return true;
        case '^':
            usage = 0x23;
            shiftMask = kModLShift;
            return true;
        case '&':
            usage = 0x24;
            shiftMask = kModLShift;
            return true;
        case '*':
            usage = 0x25;
            shiftMask = kModLShift;
            return true;
        case '(':
            usage = 0x26;
            shiftMask = kModLShift;
            return true;
        case ')':
            usage = 0x27;
            shiftMask = kModLShift;
            return true;

        case '-':
            usage = 0x2D;
            shiftMask = 0x00;
            return true;
        case '_':
            usage = 0x2D;
            shiftMask = kModLShift;
            return true;
        case '=':
            usage = 0x2E;
            shiftMask = 0x00;
            return true;
        case '+':
            usage = 0x2E;
            shiftMask = kModLShift;
            return true;
        case '[':
            usage = 0x2F;
            shiftMask = 0x00;
            return true;
        case '{':
            usage = 0x2F;
            shiftMask = kModLShift;
            return true;
        case ']':
            usage = 0x30;
            shiftMask = 0x00;
            return true;
        case '}':
            usage = 0x30;
            shiftMask = kModLShift;
            return true;
        case '\\':
            usage = 0x31;
            shiftMask = 0x00;
            return true;
        case '|':
            usage = 0x31;
            shiftMask = kModLShift;
            return true;
        case ';':
            usage = 0x33;
            shiftMask = 0x00;
            return true;
        case ':':
            usage = 0x33;
            shiftMask = kModLShift;
            return true;
        case '\'':
            usage = 0x34;
            shiftMask = 0x00;
            return true;
        case '"':
            usage = 0x34;
            shiftMask = kModLShift;
            return true;
        case '`':
            usage = 0x35;
            shiftMask = 0x00;
            return true;
        case '~':
            usage = 0x35;
            shiftMask = kModLShift;
            return true;
        case ',':
            usage = 0x36;
            shiftMask = 0x00;
            return true;
        case '<':
            usage = 0x36;
            shiftMask = kModLShift;
            return true;
        case '.':
            usage = 0x37;
            shiftMask = 0x00;
            return true;
        case '>':
            usage = 0x37;
            shiftMask = kModLShift;
            return true;
        case '/':
            usage = 0x38;
            shiftMask = 0x00;
            return true;
        case '?':
            usage = 0x38;
            shiftMask = kModLShift;
            return true;

        default:
            return false;
    }
}

bool namedKeyToHid(const std::string& name, uint8_t& usage, uint8_t& modBit) {
    if (name.empty()) {
        return false;
    }

    if (name.size() == 1) {
        const unsigned char uc = static_cast<unsigned char>(name[0]);
        if (uc >= 0x20 && uc <= 0x7E) {
            return asciiToHid(name[0], usage, modBit);
        }
        return false;
    }

    const std::string upper = toUpperAscii(name);

    struct NamedEntry {
        const char* key;
        uint8_t usage;
        uint8_t modBit;
    };

    static constexpr NamedEntry kTable[] = {
        {"ESC", 0x29, 0x00},
        {"ESCAPE", 0x29, 0x00},
        {"ENTER", 0x28, 0x00},
        {"RETURN", 0x28, 0x00},
        {"TAB", 0x2B, 0x00},
        {"BACKSPACE", 0x2A, 0x00},
        {"SPACE", 0x2C, 0x00},
        {"SHIFT", 0x00, kModLShift},
        {"LSHIFT", 0x00, kModLShift},
        {"RSHIFT", 0x00, kModRShift},
        {"CTRL", 0x00, kModLCtrl},
        {"CONTROL", 0x00, kModLCtrl},
        {"LCTRL", 0x00, kModLCtrl},
        {"RCTRL", 0x00, kModRCtrl},
        {"ALT", 0x00, kModLAlt},
        {"LALT", 0x00, kModLAlt},
        {"RALT", 0x00, kModRAlt},
        {"GUI", 0x00, kModLGui},
        {"META", 0x00, kModLGui},
        {"LGUI", 0x00, kModLGui},
        {"RGUI", 0x00, kModRGui},
        {"UP", 0x52, 0x00},
        {"DOWN", 0x51, 0x00},
        {"LEFT", 0x50, 0x00},
        {"RIGHT", 0x4F, 0x00},
        {"HOME", 0x4A, 0x00},
        {"END", 0x4D, 0x00},
        {"PAGEUP", 0x4B, 0x00},
        {"PAGEDOWN", 0x4E, 0x00},
        {"INSERT", 0x49, 0x00},
        {"DELETE", 0x4C, 0x00},
        {"CAPSLOCK", 0x39, 0x00},
    };

    for (const auto& entry : kTable) {
        if (upper == entry.key) {
            usage = entry.usage;
            modBit = entry.modBit;
            return true;
        }
    }

    if (upper[0] == 'F') {
        if (upper.size() == 2 && upper[1] >= '1' && upper[1] <= '9') {
            const uint8_t fn = static_cast<uint8_t>(upper[1] - '0');
            usage = static_cast<uint8_t>(0x3A + (fn - 1));
            modBit = 0x00;
            return true;
        }
        if (upper.size() == 3 && upper[1] == '1' && upper[2] >= '0' && upper[2] <= '2') {
            const uint8_t fn = static_cast<uint8_t>(10 + (upper[2] - '0'));
            usage = static_cast<uint8_t>(0x3A + (fn - 1));
            modBit = 0x00;
            return true;
        }
    }

    return false;
}

void SerialCliParser::reset() {
    heldModifiers_ = 0;
}

SerialParseResult SerialCliParser::parse(const std::string& line) {
    size_t end = line.size();
    while (end > 0 && (line[end - 1] == '\r' || line[end - 1] == '\n')) {
        --end;
    }

    size_t start = 0;
    while (start < end && isWhitespace(line[start])) {
        ++start;
    }

    if (start >= end) {
        return SerialParseResult{SerialCommandKind::Empty, {}, ""};
    }

    size_t cmdEnd = start;
    while (cmdEnd < end && !isWhitespace(line[cmdEnd])) {
        ++cmdEnd;
    }

    const std::string cmd = toLowerAscii(line.substr(start, cmdEnd - start));

    if (cmd == "type") {
        if (cmdEnd >= end) {
            return SerialParseResult{SerialCommandKind::Error, {}, "ERR missing text"};
        }
        const size_t textStart = cmdEnd + 1;
        if (textStart >= end) {
            return SerialParseResult{SerialCommandKind::Error, {}, "ERR missing text"};
        }
        const std::string text = line.substr(textStart, end - textStart);
        std::vector<HidEvent> events;
        events.reserve(text.size() * 2);
        for (char c : text) {
            uint8_t usage = 0;
            uint8_t shiftMask = 0;
            if (!asciiToHid(c, usage, shiftMask)) {
                return SerialParseResult{SerialCommandKind::Error, {}, "ERR unsupported character"};
            }
            events.push_back(makeKeyEvent(
                HidEventType::KeyDown, usage, static_cast<uint8_t>(heldModifiers_ | shiftMask)));
            events.push_back(makeKeyEvent(HidEventType::KeyUp, usage, heldModifiers_));
        }
        return SerialParseResult{SerialCommandKind::HidEvents, std::move(events), "OK"};
    }

    size_t argStart = cmdEnd;
    while (argStart < end && isWhitespace(line[argStart])) {
        ++argStart;
    }
    size_t argEnd = end;
    while (argEnd > argStart && isWhitespace(line[argEnd - 1])) {
        --argEnd;
    }
    const std::string arg = line.substr(argStart, argEnd - argStart);

    if (cmd == "tap" || cmd == "press" || cmd == "release") {
        if (arg.empty()) {
            return SerialParseResult{SerialCommandKind::Error, {}, "ERR missing key"};
        }
        uint8_t usage = 0;
        uint8_t modBit = 0;
        if (!namedKeyToHid(arg, usage, modBit)) {
            return SerialParseResult{SerialCommandKind::Error, {}, "ERR unknown key: " + arg};
        }

        std::vector<HidEvent> events;
        if (cmd == "tap") {
            events.reserve(2);
            events.push_back(makeKeyEvent(
                HidEventType::KeyDown, usage, static_cast<uint8_t>(heldModifiers_ | modBit)));
            events.push_back(makeKeyEvent(HidEventType::KeyUp, usage, heldModifiers_));
        } else if (cmd == "press") {
            if (usage == 0 && modBit != 0) {
                heldModifiers_ = static_cast<uint8_t>(heldModifiers_ | modBit);
                events.push_back(makeKeyEvent(HidEventType::KeyDown, 0, heldModifiers_));
            } else {
                events.push_back(makeKeyEvent(
                    HidEventType::KeyDown, usage, static_cast<uint8_t>(heldModifiers_ | modBit)));
            }
        } else {
            if (usage == 0 && modBit != 0) {
                heldModifiers_ = static_cast<uint8_t>(heldModifiers_ & static_cast<uint8_t>(~modBit));
                events.push_back(makeKeyEvent(HidEventType::KeyUp, 0, heldModifiers_));
            } else {
                events.push_back(makeKeyEvent(HidEventType::KeyUp, usage, heldModifiers_));
            }
        }
        return SerialParseResult{SerialCommandKind::HidEvents, std::move(events), "OK"};
    }

    if ((cmd == "release-all" || cmd == "release_all") && arg.empty()) {
        heldModifiers_ = 0;
        std::vector<HidEvent> events;
        events.push_back(HidEvent{HidEventType::ReleaseAll, 0, 0, 0, 0, 0, 0, 0});
        return SerialParseResult{SerialCommandKind::HidEvents, std::move(events), "OK"};
    }

    if (cmd == "status" && arg.empty()) {
        return SerialParseResult{SerialCommandKind::Status, {}, ""};
    }
    if (cmd == "mouse" && arg.empty()) {
        return SerialParseResult{SerialCommandKind::MouseTest, {}, ""};
    }
    if (cmd == "forget" && arg.empty()) {
        return SerialParseResult{SerialCommandKind::ForgetBond, {}, ""};
    }
    if (cmd == "reset" && arg.empty()) {
        return SerialParseResult{SerialCommandKind::FactoryReset, {}, ""};
    }
    if (cmd == "help" && arg.empty()) {
        return SerialParseResult{
            SerialCommandKind::Help,
            {},
            "type TEXT | tap KEY | press KEY | release KEY | release-all | status | mouse | forget | reset"};
    }

    return SerialParseResult{SerialCommandKind::Error, {}, "ERR use 'help' for commands"};
}

}  // namespace hidcore

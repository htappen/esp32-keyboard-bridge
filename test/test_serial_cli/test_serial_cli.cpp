#include <unity.h>

#include <cstdint>
#include <string>
#include <vector>

#include "hid_state.h"
#include "serial_cli.h"

void setUp(void) {}
void tearDown(void) {}

void test_ascii_to_hid_letters_digits_and_shifted_symbols(void) {
    uint8_t usage = 0;
    uint8_t shift = 0;

    // Lowercase a..z -> 0x04..0x1D, shift=0
    for (char c = 'a'; c <= 'z'; ++c) {
        TEST_ASSERT_TRUE(hidcore::asciiToHid(c, usage, shift));
        TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(0x04 + (c - 'a')), usage);
        TEST_ASSERT_EQUAL_UINT8(0x00, shift);
    }

    // Uppercase A..Z -> 0x04..0x1D, shift=0x02
    for (char c = 'A'; c <= 'Z'; ++c) {
        TEST_ASSERT_TRUE(hidcore::asciiToHid(c, usage, shift));
        TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(0x04 + (c - 'A')), usage);
        TEST_ASSERT_EQUAL_UINT8(0x02, shift);
    }

    // Digits 1..9 -> 0x1E..0x26, 0 -> 0x27, shift=0
    for (char c = '1'; c <= '9'; ++c) {
        TEST_ASSERT_TRUE(hidcore::asciiToHid(c, usage, shift));
        TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(0x1E + (c - '1')), usage);
        TEST_ASSERT_EQUAL_UINT8(0x00, shift);
    }
    TEST_ASSERT_TRUE(hidcore::asciiToHid('0', usage, shift));
    TEST_ASSERT_EQUAL_UINT8(0x27, usage);
    TEST_ASSERT_EQUAL_UINT8(0x00, shift);

    // Shifted digit symbols !@#$%^&*() -> 0x1E..0x27, shift=0x02
    const char* shiftedDigits = "!@#$%^&*()";
    for (uint8_t i = 0; i < 10; ++i) {
        TEST_ASSERT_TRUE(hidcore::asciiToHid(shiftedDigits[i], usage, shift));
        TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(0x1E + i), usage);
        TEST_ASSERT_EQUAL_UINT8(0x02, shift);
    }
}

void test_ascii_to_hid_punctuation_whitespace_and_non_printable(void) {
    uint8_t usage = 0;
    uint8_t shift = 0;

    struct PunctCase {
        char unshifted;
        char shifted;
        uint8_t usage;
    };

    const PunctCase cases[] = {
        {'-', '_', 0x2D},
        {'=', '+', 0x2E},
        {'[', '{', 0x2F},
        {']', '}', 0x30},
        {'\\', '|', 0x31},
        {';', ':', 0x33},
        {'\'', '"', 0x34},
        {'`', '~', 0x35},
        {',', '<', 0x36},
        {'.', '>', 0x37},
        {'/', '?', 0x38},
    };

    for (const auto& tc : cases) {
        TEST_ASSERT_TRUE(hidcore::asciiToHid(tc.unshifted, usage, shift));
        TEST_ASSERT_EQUAL_UINT8(tc.usage, usage);
        TEST_ASSERT_EQUAL_UINT8(0x00, shift);

        TEST_ASSERT_TRUE(hidcore::asciiToHid(tc.shifted, usage, shift));
        TEST_ASSERT_EQUAL_UINT8(tc.usage, usage);
        TEST_ASSERT_EQUAL_UINT8(0x02, shift);
    }

    // Space, tab, newline
    TEST_ASSERT_TRUE(hidcore::asciiToHid(' ', usage, shift));
    TEST_ASSERT_EQUAL_UINT8(0x2C, usage);
    TEST_ASSERT_EQUAL_UINT8(0x00, shift);

    TEST_ASSERT_TRUE(hidcore::asciiToHid('\t', usage, shift));
    TEST_ASSERT_EQUAL_UINT8(0x2B, usage);
    TEST_ASSERT_EQUAL_UINT8(0x00, shift);

    TEST_ASSERT_TRUE(hidcore::asciiToHid('\n', usage, shift));
    TEST_ASSERT_EQUAL_UINT8(0x28, usage);
    TEST_ASSERT_EQUAL_UINT8(0x00, shift);

    // Non-printable characters must return false
    const char invalidChars[] = {'\0', '\x01', '\x08', '\x0B', '\x0C', '\r', '\x1F', '\x7F',
                                 static_cast<char>(0x80), static_cast<char>(0xFF)};
    for (char bad : invalidChars) {
        TEST_ASSERT_FALSE(hidcore::asciiToHid(bad, usage, shift));
    }
}

void test_named_key_to_hid_case_insensitive_and_rejects_invalid(void) {
    uint8_t usage = 0;
    uint8_t modBit = 0;

    struct NamedCase {
        const char* name;
        uint8_t expectedUsage;
        uint8_t expectedMod;
    };

    const NamedCase validCases[] = {
        {"ESC", 0x29, 0x00},
        {"escape", 0x29, 0x00},
        {"ENTER", 0x28, 0x00},
        {"Return", 0x28, 0x00},
        {"tab", 0x2B, 0x00},
        {"BACKSPACE", 0x2A, 0x00},
        {"space", 0x2C, 0x00},
        {"SHIFT", 0x00, 0x02},
        {"lshift", 0x00, 0x02},
        {"RSHIFT", 0x00, 0x20},
        {"CTRL", 0x00, 0x01},
        {"control", 0x00, 0x01},
        {"lctrl", 0x00, 0x01},
        {"RCTRL", 0x00, 0x10},
        {"ALT", 0x00, 0x04},
        {"lalt", 0x00, 0x04},
        {"ralt", 0x00, 0x40},
        {"GUI", 0x00, 0x08},
        {"meta", 0x00, 0x08},
        {"lgui", 0x00, 0x08},
        {"RGUI", 0x00, 0x80},
        {"up", 0x52, 0x00},
        {"DOWN", 0x51, 0x00},
        {"Left", 0x50, 0x00},
        {"right", 0x4F, 0x00},
        {"HOME", 0x4A, 0x00},
        {"end", 0x4D, 0x00},
        {"PageUp", 0x4B, 0x00},
        {"pagedown", 0x4E, 0x00},
        {"INSERT", 0x49, 0x00},
        {"delete", 0x4C, 0x00},
        {"capslock", 0x39, 0x00},
        {"a", 0x04, 0x00},
        {"A", 0x04, 0x02},
        {"1", 0x1E, 0x00},
        {"!", 0x1E, 0x02},
    };

    for (const auto& tc : validCases) {
        TEST_ASSERT_TRUE(hidcore::namedKeyToHid(tc.name, usage, modBit));
        TEST_ASSERT_EQUAL_UINT8(tc.expectedUsage, usage);
        TEST_ASSERT_EQUAL_UINT8(tc.expectedMod, modBit);
    }

    // F1..F12
    for (int f = 1; f <= 12; ++f) {
        const std::string upper = "F" + std::to_string(f);
        const std::string lower = "f" + std::to_string(f);
        TEST_ASSERT_TRUE(hidcore::namedKeyToHid(upper, usage, modBit));
        TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(0x3A + (f - 1)), usage);
        TEST_ASSERT_EQUAL_UINT8(0x00, modBit);

        TEST_ASSERT_TRUE(hidcore::namedKeyToHid(lower, usage, modBit));
        TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(0x3A + (f - 1)), usage);
        TEST_ASSERT_EQUAL_UINT8(0x00, modBit);
    }

    // Reject invalid keys including F0, F13, F20, F21, F22
    const char* invalidNames[] = {
        "", "F0", "F13", "f13", "F20", "F21", "F22", "F99", "F1a",
        "UNKNOWN", "DEL", "PGUP", "\t", "\n", "\x7F"
    };
    for (const char* bad : invalidNames) {
        TEST_ASSERT_FALSE(hidcore::namedKeyToHid(bad, usage, modBit));
    }
}

void test_parser_type_preserves_held_modifiers_and_applies_shift(void) {
    hidcore::SerialCliParser parser;

    auto res = parser.parse("type Hi!");
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(hidcore::SerialCommandKind::HidEvents),
                            static_cast<uint8_t>(res.kind));
    TEST_ASSERT_EQUAL_STRING("OK", res.reply.c_str());
    TEST_ASSERT_EQUAL_UINT32(6, static_cast<uint32_t>(res.events.size()));

    // 'H' -> 0x0B + Shift(0x02), then KeyUp restores 0x00
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(hidcore::HidEventType::KeyDown),
                            static_cast<uint8_t>(res.events[0].type));
    TEST_ASSERT_EQUAL_UINT8(0x0B, res.events[0].keycode);
    TEST_ASSERT_EQUAL_UINT8(0x02, res.events[0].modifiers);
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(hidcore::HidEventType::KeyUp),
                            static_cast<uint8_t>(res.events[1].type));
    TEST_ASSERT_EQUAL_UINT8(0x0B, res.events[1].keycode);
    TEST_ASSERT_EQUAL_UINT8(0x00, res.events[1].modifiers);

    // 'i' -> 0x0C + 0x00
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(hidcore::HidEventType::KeyDown),
                            static_cast<uint8_t>(res.events[2].type));
    TEST_ASSERT_EQUAL_UINT8(0x0C, res.events[2].keycode);
    TEST_ASSERT_EQUAL_UINT8(0x00, res.events[2].modifiers);
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(hidcore::HidEventType::KeyUp),
                            static_cast<uint8_t>(res.events[3].type));
    TEST_ASSERT_EQUAL_UINT8(0x0C, res.events[3].keycode);
    TEST_ASSERT_EQUAL_UINT8(0x00, res.events[3].modifiers);

    // '!' -> 0x1E + Shift(0x02), then KeyUp restores 0x00
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(hidcore::HidEventType::KeyDown),
                            static_cast<uint8_t>(res.events[4].type));
    TEST_ASSERT_EQUAL_UINT8(0x1E, res.events[4].keycode);
    TEST_ASSERT_EQUAL_UINT8(0x02, res.events[4].modifiers);
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(hidcore::HidEventType::KeyUp),
                            static_cast<uint8_t>(res.events[5].type));
    TEST_ASSERT_EQUAL_UINT8(0x1E, res.events[5].keycode);
    TEST_ASSERT_EQUAL_UINT8(0x00, res.events[5].modifiers);

    // Now hold CTRL and type "Hi!" again -> CTRL (0x01) preserved across every event
    auto pressRes = parser.parse("press CTRL");
    TEST_ASSERT_EQUAL_STRING("OK", pressRes.reply.c_str());
    TEST_ASSERT_EQUAL_UINT8(0x01, parser.heldModifiers());

    auto resCtrl = parser.parse("type Hi!");
    TEST_ASSERT_EQUAL_STRING("OK", resCtrl.reply.c_str());
    TEST_ASSERT_EQUAL_UINT32(6, static_cast<uint32_t>(resCtrl.events.size()));
    TEST_ASSERT_EQUAL_UINT8(0x03, resCtrl.events[0].modifiers);
    TEST_ASSERT_EQUAL_UINT8(0x01, resCtrl.events[1].modifiers);
    TEST_ASSERT_EQUAL_UINT8(0x01, resCtrl.events[2].modifiers);
    TEST_ASSERT_EQUAL_UINT8(0x01, resCtrl.events[3].modifiers);
    TEST_ASSERT_EQUAL_UINT8(0x03, resCtrl.events[4].modifiers);
    TEST_ASSERT_EQUAL_UINT8(0x01, resCtrl.events[5].modifiers);
    TEST_ASSERT_EQUAL_UINT8(0x01, parser.heldModifiers());

    // Spaces in type text are preserved
    parser.reset();
    auto resSpace = parser.parse("type a b");
    TEST_ASSERT_EQUAL_STRING("OK", resSpace.reply.c_str());
    TEST_ASSERT_EQUAL_UINT32(6, static_cast<uint32_t>(resSpace.events.size()));
    TEST_ASSERT_EQUAL_UINT8(0x04, resSpace.events[0].keycode);
    TEST_ASSERT_EQUAL_UINT8(0x2C, resSpace.events[2].keycode);
    TEST_ASSERT_EQUAL_UINT8(0x05, resSpace.events[4].keycode);

    // Missing or invalid type text -> Error, no events
    auto missing = parser.parse("type");
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(hidcore::SerialCommandKind::Error),
                            static_cast<uint8_t>(missing.kind));
    TEST_ASSERT_TRUE(missing.events.empty());

    auto missingSpace = parser.parse("type ");
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(hidcore::SerialCommandKind::Error),
                            static_cast<uint8_t>(missingSpace.kind));
    TEST_ASSERT_TRUE(missingSpace.events.empty());

    auto singleSpace = parser.parse("type  ");
    TEST_ASSERT_EQUAL_STRING("OK", singleSpace.reply.c_str());
    TEST_ASSERT_EQUAL_UINT32(2, static_cast<uint32_t>(singleSpace.events.size()));
    TEST_ASSERT_EQUAL_UINT8(0x2C, singleSpace.events[0].keycode);

    auto badChar = parser.parse(std::string("type a\x7F" "b"));
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(hidcore::SerialCommandKind::Error),
                            static_cast<uint8_t>(badChar.kind));
    TEST_ASSERT_TRUE(badChar.events.empty());

    // 180-char type produces 360 events cleanly
    parser.reset();
    std::string longText(180, 'x');
    auto longRes = parser.parse("TYPE " + longText);
    TEST_ASSERT_EQUAL_STRING("OK", longRes.reply.c_str());
    TEST_ASSERT_EQUAL_UINT32(360, static_cast<uint32_t>(longRes.events.size()));
}

void test_parser_press_tap_release_modifier_sequence_and_hid_state(void) {
    hidcore::SerialCliParser parser;
    hidcore::HidState state;

    // press CTRL -> tap c -> release CTRL
    auto r1 = parser.parse("press CTRL");
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(hidcore::SerialCommandKind::HidEvents),
                            static_cast<uint8_t>(r1.kind));
    TEST_ASSERT_EQUAL_STRING("OK", r1.reply.c_str());
    TEST_ASSERT_EQUAL_UINT32(1, static_cast<uint32_t>(r1.events.size()));
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(hidcore::HidEventType::KeyDown),
                            static_cast<uint8_t>(r1.events[0].type));
    TEST_ASSERT_EQUAL_UINT8(0x00, r1.events[0].keycode);
    TEST_ASSERT_EQUAL_UINT8(0x01, r1.events[0].modifiers);

    auto r2 = parser.parse("tap c");
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(hidcore::SerialCommandKind::HidEvents),
                            static_cast<uint8_t>(r2.kind));
    TEST_ASSERT_EQUAL_STRING("OK", r2.reply.c_str());
    TEST_ASSERT_EQUAL_UINT32(2, static_cast<uint32_t>(r2.events.size()));
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(hidcore::HidEventType::KeyDown),
                            static_cast<uint8_t>(r2.events[0].type));
    TEST_ASSERT_EQUAL_UINT8(0x06, r2.events[0].keycode);
    TEST_ASSERT_EQUAL_UINT8(0x01, r2.events[0].modifiers);
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(hidcore::HidEventType::KeyUp),
                            static_cast<uint8_t>(r2.events[1].type));
    TEST_ASSERT_EQUAL_UINT8(0x06, r2.events[1].keycode);
    TEST_ASSERT_EQUAL_UINT8(0x01, r2.events[1].modifiers);

    auto r3 = parser.parse("release CTRL");
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(hidcore::SerialCommandKind::HidEvents),
                            static_cast<uint8_t>(r3.kind));
    TEST_ASSERT_EQUAL_STRING("OK", r3.reply.c_str());
    TEST_ASSERT_EQUAL_UINT32(1, static_cast<uint32_t>(r3.events.size()));
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(hidcore::HidEventType::KeyUp),
                            static_cast<uint8_t>(r3.events[0].type));
    TEST_ASSERT_EQUAL_UINT8(0x00, r3.events[0].keycode);
    TEST_ASSERT_EQUAL_UINT8(0x00, r3.events[0].modifiers);

    // Verify HidState processes the emitted events cleanly
    TEST_ASSERT_TRUE(state.applyKeyDown(r1.events[0].keycode, r1.events[0].modifiers));
    TEST_ASSERT_EQUAL_UINT8(0x01, state.keyboardReport().modifiers);
    TEST_ASSERT_TRUE(state.applyKeyDown(r2.events[0].keycode, r2.events[0].modifiers));
    TEST_ASSERT_EQUAL_UINT8(0x06, state.keyboardReport().keys[0]);
    TEST_ASSERT_EQUAL_UINT8(0x01, state.keyboardReport().modifiers);
    TEST_ASSERT_TRUE(state.applyKeyUp(r2.events[1].keycode, r2.events[1].modifiers));
    TEST_ASSERT_EQUAL_UINT8(0x00, state.keyboardReport().keys[0]);
    TEST_ASSERT_EQUAL_UINT8(0x01, state.keyboardReport().modifiers);
    TEST_ASSERT_TRUE(state.applyKeyUp(r3.events[0].keycode, r3.events[0].modifiers));
    TEST_ASSERT_EQUAL_UINT8(0x00, state.keyboardReport().modifiers);

    // tap modifier key cleanly presses and releases without sticking in heldModifiers_
    auto tapShift = parser.parse("tap SHIFT");
    TEST_ASSERT_EQUAL_STRING("OK", tapShift.reply.c_str());
    TEST_ASSERT_EQUAL_UINT32(2, static_cast<uint32_t>(tapShift.events.size()));
    TEST_ASSERT_EQUAL_UINT8(0x00, tapShift.events[0].keycode);
    TEST_ASSERT_EQUAL_UINT8(0x02, tapShift.events[0].modifiers);
    TEST_ASSERT_EQUAL_UINT8(0x00, tapShift.events[1].keycode);
    TEST_ASSERT_EQUAL_UINT8(0x00, tapShift.events[1].modifiers);
    TEST_ASSERT_EQUAL_UINT8(0x00, parser.heldModifiers());

    // tap regular shifted key 'A'
    auto tapCapA = parser.parse("tap A");
    TEST_ASSERT_EQUAL_STRING("OK", tapCapA.reply.c_str());
    TEST_ASSERT_EQUAL_UINT32(2, static_cast<uint32_t>(tapCapA.events.size()));
    TEST_ASSERT_EQUAL_UINT8(0x04, tapCapA.events[0].keycode);
    TEST_ASSERT_EQUAL_UINT8(0x02, tapCapA.events[0].modifiers);
    TEST_ASSERT_EQUAL_UINT8(0x04, tapCapA.events[1].keycode);
    TEST_ASSERT_EQUAL_UINT8(0x00, tapCapA.events[1].modifiers);

    // press/release regular key
    auto pressA = parser.parse("press a");
    TEST_ASSERT_EQUAL_STRING("OK", pressA.reply.c_str());
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(hidcore::HidEventType::KeyDown),
                            static_cast<uint8_t>(pressA.events[0].type));
    TEST_ASSERT_EQUAL_UINT8(0x04, pressA.events[0].keycode);
    auto relA = parser.parse("release a");
    TEST_ASSERT_EQUAL_STRING("OK", relA.reply.c_str());
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(hidcore::HidEventType::KeyUp),
                            static_cast<uint8_t>(relA.events[0].type));
    TEST_ASSERT_EQUAL_UINT8(0x04, relA.events[0].keycode);

    // Unknown key replies with "ERR unknown key: <key>"
    auto unkTap = parser.parse("tap F20");
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(hidcore::SerialCommandKind::Error),
                            static_cast<uint8_t>(unkTap.kind));
    TEST_ASSERT_EQUAL_STRING("ERR unknown key: F20", unkTap.reply.c_str());
    TEST_ASSERT_TRUE(unkTap.events.empty());

    auto unkPress = parser.parse("press NOPE");
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(hidcore::SerialCommandKind::Error),
                            static_cast<uint8_t>(unkPress.kind));
    TEST_ASSERT_EQUAL_STRING("ERR unknown key: NOPE", unkPress.reply.c_str());

    auto unkRel = parser.parse("release BADKEY");
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(hidcore::SerialCommandKind::Error),
                            static_cast<uint8_t>(unkRel.kind));
    TEST_ASSERT_EQUAL_STRING("ERR unknown key: BADKEY", unkRel.reply.c_str());
}

void test_parser_release_all_system_help_empty_and_unknown(void) {
    hidcore::SerialCliParser parser;

    // release-all and release_all clear heldModifiers_ and emit ReleaseAll
    parser.parse("press ALT");
    TEST_ASSERT_EQUAL_UINT8(0x04, parser.heldModifiers());
    auto ra1 = parser.parse("release-all");
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(hidcore::SerialCommandKind::HidEvents),
                            static_cast<uint8_t>(ra1.kind));
    TEST_ASSERT_EQUAL_STRING("OK", ra1.reply.c_str());
    TEST_ASSERT_EQUAL_UINT32(1, static_cast<uint32_t>(ra1.events.size()));
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(hidcore::HidEventType::ReleaseAll),
                            static_cast<uint8_t>(ra1.events[0].type));
    TEST_ASSERT_EQUAL_UINT8(0x00, parser.heldModifiers());

    parser.parse("press GUI");
    TEST_ASSERT_EQUAL_UINT8(0x08, parser.heldModifiers());
    auto ra2 = parser.parse("release_all");
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(hidcore::SerialCommandKind::HidEvents),
                            static_cast<uint8_t>(ra2.kind));
    TEST_ASSERT_EQUAL_STRING("OK", ra2.reply.c_str());
    TEST_ASSERT_EQUAL_UINT32(1, static_cast<uint32_t>(ra2.events.size()));
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(hidcore::HidEventType::ReleaseAll),
                            static_cast<uint8_t>(ra2.events[0].type));
    TEST_ASSERT_EQUAL_UINT8(0x00, parser.heldModifiers());

    // System commands
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(hidcore::SerialCommandKind::Status),
                            static_cast<uint8_t>(parser.parse("status").kind));
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(hidcore::SerialCommandKind::MouseTest),
                            static_cast<uint8_t>(parser.parse("mouse").kind));
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(hidcore::SerialCommandKind::ForgetBond),
                            static_cast<uint8_t>(parser.parse("forget").kind));
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(hidcore::SerialCommandKind::FactoryReset),
                            static_cast<uint8_t>(parser.parse("reset").kind));

    // help
    auto help = parser.parse("help");
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(hidcore::SerialCommandKind::Help),
                            static_cast<uint8_t>(help.kind));
    TEST_ASSERT_EQUAL_STRING(
        "type TEXT | tap KEY | press KEY | release KEY | release-all | status | mouse | forget | reset",
        help.reply.c_str());

    // unknown command
    auto unk = parser.parse("foobar");
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(hidcore::SerialCommandKind::Error),
                            static_cast<uint8_t>(unk.kind));
    TEST_ASSERT_EQUAL_STRING("ERR use 'help' for commands", unk.reply.c_str());
    TEST_ASSERT_TRUE(unk.events.empty());

    // empty / whitespace-only
    for (const char* emptyLine : {"", "   ", "\t \r\n"}) {
        auto emp = parser.parse(emptyLine);
        TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(hidcore::SerialCommandKind::Empty),
                                static_cast<uint8_t>(emp.kind));
        TEST_ASSERT_EQUAL_STRING("", emp.reply.c_str());
        TEST_ASSERT_TRUE(emp.events.empty());
    }
}

int main(int argc, char** argv) {
    (void)argc;
    (void)argv;
    UNITY_BEGIN();
    RUN_TEST(test_ascii_to_hid_letters_digits_and_shifted_symbols);
    RUN_TEST(test_ascii_to_hid_punctuation_whitespace_and_non_printable);
    RUN_TEST(test_named_key_to_hid_case_insensitive_and_rejects_invalid);
    RUN_TEST(test_parser_type_preserves_held_modifiers_and_applies_shift);
    RUN_TEST(test_parser_press_tap_release_modifier_sequence_and_hid_state);
    RUN_TEST(test_parser_release_all_system_help_empty_and_unknown);
    return UNITY_END();
}

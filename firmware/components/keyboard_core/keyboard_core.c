#include "keyboard_core.h"

#include <string.h>

static bool is_modifier(uint8_t usage) { return usage >= 0xE0 && usage <= 0xE7; }

void keyboard_init(keyboard_state_t *state) { memset(state, 0, sizeof(*state)); }

bool keyboard_is_pressed(const keyboard_state_t *state, uint8_t usage, bool modifier)
{
    if (modifier || is_modifier(usage)) return (state->modifiers & (1u << (usage - 0xE0))) != 0;
    for (size_t i = 0; i < KEYBOARD_MAX_KEYS; ++i)
        if (state->keys[i] == usage) return true;
    return false;
}

bool keyboard_press(keyboard_state_t *state, uint8_t usage, bool modifier)
{
    if (modifier || is_modifier(usage)) {
        state->modifiers |= (uint8_t)(1u << (usage - 0xE0));
        return true;
    }
    if (keyboard_is_pressed(state, usage, false)) return true;
    for (size_t i = 0; i < KEYBOARD_MAX_KEYS; ++i) {
        if (state->keys[i] == 0) { state->keys[i] = usage; return true; }
    }
    state->overflow = true;
    return false;
}

bool keyboard_release(keyboard_state_t *state, uint8_t usage, bool modifier)
{
    if (modifier || is_modifier(usage)) {
        state->modifiers &= (uint8_t)~(1u << (usage - 0xE0));
        return true;
    }
    for (size_t i = 0; i < KEYBOARD_MAX_KEYS; ++i) {
        if (state->keys[i] == usage) { state->keys[i] = 0; return true; }
    }
    return false;
}

void keyboard_release_all(keyboard_state_t *state) { memset(state, 0, sizeof(*state)); }

void keyboard_report(const keyboard_state_t *state, uint8_t report[KEYBOARD_REPORT_LEN])
{
    report[0] = state->modifiers; report[1] = 0;
    memcpy(&report[2], state->keys, KEYBOARD_MAX_KEYS);
    /* HID rollover convention: six ErrorRollOver usages. */
    if (state->overflow) for (size_t i = 2; i < KEYBOARD_REPORT_LEN; ++i) report[i] = 0x01;
}

static bool letter(char c, uint8_t *u, uint8_t *m)
{
    if (c >= 'a' && c <= 'z') { *u = (uint8_t)(0x04 + c - 'a'); *m = 0; return true; }
    if (c >= 'A' && c <= 'Z') { *u = (uint8_t)(0x04 + c - 'A'); *m = 0x02; return true; }
    return false;
}

bool keyboard_ascii_usage(char c, uint8_t *usage, uint8_t *modifier)
{
    if (letter(c, usage, modifier)) return true;
    static const char unshift[] = "1234567890-=[]\\;',./`";
    static const uint8_t usages[] = {0x1e,0x1f,0x20,0x21,0x22,0x23,0x24,0x25,0x26,0x27,0x2d,0x2e,0x31,0x33,0x34,0x36,0x37,0x38,0x35};
    for (size_t i = 0; i < sizeof(usages); ++i) if (c == unshift[i]) { *usage = usages[i]; *modifier = 0; return true; }
    static const char shifted[] = "!@#$%^&*()_+{}|:\"<>?~";
    static const uint8_t shifted_usage[] = {0x1e,0x1f,0x20,0x21,0x22,0x23,0x24,0x25,0x26,0x27,0x2d,0x2e,0x2f,0x30,0x31,0x33,0x34,0x36,0x37,0x38,0x35};
    for (size_t i = 0; i < sizeof(shifted); ++i) if (c == shifted[i]) { *usage = shifted_usage[i]; *modifier = 0x02; return true; }
    if (c == ' ') { *usage = 0x2c; *modifier = 0; return true; }
    if (c == '\n' || c == '\r') { *usage = 0x28; *modifier = 0; return true; }
    if (c == '\t') { *usage = 0x2b; *modifier = 0; return true; }
    return false;
}


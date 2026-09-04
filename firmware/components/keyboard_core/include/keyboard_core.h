#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define KEYBOARD_MAX_KEYS 6
#define KEYBOARD_REPORT_LEN 8

typedef struct {
    uint8_t modifiers;
    uint8_t keys[KEYBOARD_MAX_KEYS];
    bool overflow;
} keyboard_state_t;

void keyboard_init(keyboard_state_t *state);
bool keyboard_press(keyboard_state_t *state, uint8_t usage, bool modifier);
bool keyboard_release(keyboard_state_t *state, uint8_t usage, bool modifier);
void keyboard_release_all(keyboard_state_t *state);
void keyboard_report(const keyboard_state_t *state, uint8_t report[KEYBOARD_REPORT_LEN]);
bool keyboard_is_pressed(const keyboard_state_t *state, uint8_t usage, bool modifier);

/* Convert a US-QWERTY Unicode code point to a usage and modifier. */
bool keyboard_ascii_usage(char c, uint8_t *usage, uint8_t *modifier);


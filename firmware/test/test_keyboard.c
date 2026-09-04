#include "keyboard_core.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    keyboard_state_t s; uint8_t r[KEYBOARD_REPORT_LEN], u, m;
    keyboard_init(&s);
    assert(keyboard_press(&s, 0x04, false));
    keyboard_press(&s, 0xE1, true);
    keyboard_report(&s, r); assert(r[0] == 0x02 && r[2] == 0x04);
    keyboard_release(&s, 0x04, false); keyboard_release(&s, 0xE1, true);
    keyboard_report(&s, r); for (int i = 0; i < 8; ++i) assert(r[i] == 0);
    assert(keyboard_ascii_usage('A', &u, &m) && u == 0x04 && m == 0x02);
    assert(keyboard_ascii_usage('!', &u, &m) && u == 0x1e && m == 0x02);
    for (int i = 0; i < 6; ++i) assert(keyboard_press(&s, (uint8_t)(0x04 + i), false));
    assert(!keyboard_press(&s, 0x0a, false)); keyboard_report(&s, r); assert(r[2] == 1 && r[7] == 1);
    keyboard_release_all(&s); puts("keyboard tests: ok"); return 0;
}


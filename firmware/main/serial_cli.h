#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef void (*serial_key_cb_t)(uint8_t usage, uint8_t modifier, bool down, void *ctx);
typedef void (*serial_release_cb_t)(void *ctx);

void serial_cli_start(serial_key_cb_t key, serial_release_cb_t release_all, void *ctx);


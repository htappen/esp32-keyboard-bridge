#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"

typedef void (*ble_keyboard_connection_cb_t)(bool connected, void *ctx);
typedef struct { ble_keyboard_connection_cb_t on_connection; void *ctx; } ble_keyboard_config_t;

esp_err_t ble_keyboard_init(const ble_keyboard_config_t *config);
void ble_keyboard_send_report(const uint8_t report[8]);
bool ble_keyboard_connected(void);
void ble_keyboard_forget_host(void);


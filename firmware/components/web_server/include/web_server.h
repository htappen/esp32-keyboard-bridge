#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"
typedef void (*web_key_cb_t)(uint8_t usage, uint8_t modifier, bool down, void *ctx);
typedef void (*web_simple_cb_t)(void *ctx);
typedef esp_err_t (*web_wifi_cb_t)(const char *ssid, const char *password, void *ctx);
typedef struct { web_key_cb_t key; web_simple_cb_t release_all; web_simple_cb_t forget_host; web_wifi_cb_t wifi; void *ctx; } web_server_config_t;
esp_err_t web_server_start(const web_server_config_t *config);

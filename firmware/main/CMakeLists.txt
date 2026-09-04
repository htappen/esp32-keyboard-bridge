idf_component_register(SRCS "app_main.c" "serial_cli.c" INCLUDE_DIRS "." REQUIRES keyboard_core ble_keyboard web_server nvs_flash esp_wifi btstack driver)

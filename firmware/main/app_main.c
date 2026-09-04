#include <stdio.h>
#include <string.h>
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "btstack.h"
#include "btstack_port_esp32.h"
#include "keyboard_core.h"
#include "ble_keyboard.h"
#include "web_server.h"
#include "serial_cli.h"

static const char *TAG="app"; static keyboard_state_t state; static portMUX_TYPE lock=portMUX_INITIALIZER_UNLOCKED;
static void release_all(void *ctx){(void)ctx;portENTER_CRITICAL(&lock);keyboard_release_all(&state);portEXIT_CRITICAL(&lock);uint8_t r[8]={0};ble_keyboard_send_report(r);}
static void on_key(uint8_t usage,uint8_t modifier,bool down,void *ctx){(void)ctx;portENTER_CRITICAL(&lock);if(modifier)usage=(uint8_t)(0xe0+(__builtin_ctz(modifier)));if(down)keyboard_press(&state,usage,modifier!=0);else keyboard_release(&state,usage,modifier!=0);uint8_t r[8];keyboard_report(&state,r);portEXIT_CRITICAL(&lock);ble_keyboard_send_report(r);}
static void wifi_creds(char *ssid,size_t sn,char *pass,size_t pn){nvs_handle_t n;ssid[0]=pass[0]=0;if(nvs_open("config",NVS_READONLY,&n)==ESP_OK){nvs_get_str(n,"ssid",ssid,&sn);nvs_get_str(n,"pass",pass,&pn);nvs_close(n);}}
static esp_err_t save_wifi(const char *ssid,const char *pass,void *ctx){(void)ctx;nvs_handle_t n;esp_err_t e=nvs_open("config",NVS_READWRITE,&n);if(e!=ESP_OK)return e;e=nvs_set_str(n,"ssid",ssid);if(e==ESP_OK)e=nvs_set_str(n,"pass",pass);if(e==ESP_OK)e=nvs_commit(n);nvs_close(n);return e;}
static bool station_start(const char *ssid,const char *pass){if(!ssid[0])return false;wifi_config_t c={0};strncpy((char*)c.sta.ssid,ssid,sizeof(c.sta.ssid));strncpy((char*)c.sta.password,pass,sizeof(c.sta.password));ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA,&c));ESP_ERROR_CHECK(esp_wifi_start());esp_wifi_connect();for(int i=0;i<40;i++){wifi_ap_record_t a;if(esp_wifi_sta_get_ap_info(&a)==ESP_OK){ESP_LOGI(TAG,"Wi-Fi station connected; mDNS http://esp32-keyboard.local/");return true;}vTaskDelay(pdMS_TO_TICKS(250));}esp_wifi_stop();return false;}
static void wifi_start(void){char ssid[33],pass[65];wifi_creds(ssid,sizeof(ssid),pass,sizeof(pass));ESP_ERROR_CHECK(esp_netif_init());ESP_ERROR_CHECK(esp_event_loop_create_default());wifi_init_config_t cfg=WIFI_INIT_CONFIG_DEFAULT();ESP_ERROR_CHECK(esp_wifi_init(&cfg));if(station_start(ssid,pass))return;wifi_config_t ap={0};strcpy((char*)ap.ap.ssid,"ESP32-Keyboard");strcpy((char*)ap.ap.password,"keyboard");ap.ap.ssid_len=strlen((char*)ap.ap.ssid);ap.ap.max_connection=4;ap.ap.authmode=WIFI_AUTH_WPA2_PSK;ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP,&ap));ESP_ERROR_CHECK(esp_wifi_start());ESP_LOGI(TAG,"Wi-Fi SoftAP ESP32-Keyboard / keyboard; page http://192.168.4.1/");}
static void bt_task(void *arg){(void)arg;btstack_init();ble_keyboard_config_t c={0};ble_keyboard_init(&c);ESP_LOGI(TAG,"powering on Bluetooth controller");hci_power_control(HCI_POWER_ON);btstack_run_loop_execute();vTaskDelete(NULL);}
void app_main(void){esp_err_t e=nvs_flash_init();if(e==ESP_ERR_NVS_NO_FREE_PAGES||e==ESP_ERR_NVS_NEW_VERSION_FOUND){nvs_flash_erase();nvs_flash_init();}keyboard_init(&state);wifi_start();web_server_config_t w={.key=on_key,.release_all=release_all,.forget_host=(web_simple_cb_t)ble_keyboard_forget_host,.wifi=save_wifi};web_server_start(&w);serial_cli_start(on_key,release_all,NULL);xTaskCreatePinnedToCore(bt_task,"btstack",6144,NULL,5,NULL,0);ESP_LOGI(TAG,"ESP32 Keyboard ready");}

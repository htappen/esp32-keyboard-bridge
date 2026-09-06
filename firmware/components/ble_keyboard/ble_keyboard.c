#include "ble_keyboard.h"
#include <string.h>
#include "btstack.h"
#include "ble/gatt-service/hids_device.h"
#include "esp_log.h"

#define REPORT_LEN 8
static const char *TAG = "ble_keyboard";
static const uint8_t report_map[] = {
  0x05,0x01,0x09,0x06,0xA1,0x01,0x05,0x07,0x19,0xE0,0x29,0xE7,
  0x15,0x00,0x25,0x01,0x75,0x01,0x95,0x08,0x81,0x02,0x95,0x01,
  0x75,0x08,0x81,0x03,0x95,0x06,0x75,0x08,0x15,0x00,0x25,0x65,
  0x05,0x07,0x19,0x00,0x29,0x65,0x81,0x00,0xC0
};

#define profile_data keyboard_profile_data
#include "keyboard_gatt.h"
#undef profile_data

static struct { ble_keyboard_config_t cfg; hci_con_handle_t handle; bool connected; bool can_send; uint8_t report[REPORT_LEN]; } S = { .handle = HCI_CON_HANDLE_INVALID };

static uint8_t adv[] = {
  2, BLUETOOTH_DATA_TYPE_FLAGS, 6,
  15, BLUETOOTH_DATA_TYPE_COMPLETE_LOCAL_NAME,
  'E','S','P','3','2',' ','K','e','y','b','o','a','r','d',
  3, BLUETOOTH_DATA_TYPE_COMPLETE_LIST_OF_16_BIT_SERVICE_CLASS_UUIDS, 0x12, 0x18,
  3, BLUETOOTH_DATA_TYPE_APPEARANCE, 0xC1, 0x03
};
static void advertise(void) { gap_advertisements_set_params(0x30,0x30,0,0,(bd_addr_t){0},0x07,0); gap_advertisements_set_data(sizeof(adv), adv); gap_advertisements_enable(1); }
static void packet_handler(uint8_t type, uint16_t channel, uint8_t *packet, uint16_t size)
{
  (void)channel; (void)size; if (type != HCI_EVENT_PACKET) return;
  uint8_t event = hci_event_packet_get_type(packet);
  if (event == BTSTACK_EVENT_STATE && btstack_event_state_get_state(packet) == HCI_STATE_WORKING) advertise();
  if (event == HCI_EVENT_LE_META && hci_event_le_meta_get_subevent_code(packet) == HCI_SUBEVENT_LE_CONNECTION_COMPLETE) {
    S.handle = hci_subevent_le_connection_complete_get_connection_handle(packet); S.connected = true; S.can_send = false;
    if (S.cfg.on_connection) S.cfg.on_connection(true, S.cfg.ctx);
  }
  if (event == HCI_EVENT_DISCONNECTION_COMPLETE) { S.connected = false; S.handle = HCI_CON_HANDLE_INVALID; advertise(); if (S.cfg.on_connection) S.cfg.on_connection(false, S.cfg.ctx); }
}
static void hids_handler(uint8_t type, uint16_t channel, uint8_t *packet, uint16_t size)
{
  (void)channel; (void)size; if (type != HCI_EVENT_PACKET || hci_event_packet_get_type(packet) != HCI_EVENT_HIDS_META) return;
  if (hci_event_hids_meta_get_subevent_code(packet) == HIDS_SUBEVENT_CAN_SEND_NOW) { S.can_send = true; hids_device_send_input_report(S.handle, S.report, REPORT_LEN); }
  if (hci_event_hids_meta_get_subevent_code(packet) == HIDS_SUBEVENT_INPUT_REPORT_ENABLE) S.can_send = true;
}
static void sm_handler(uint8_t type, uint16_t channel, uint8_t *packet, uint16_t size) { (void)channel;(void)size; if(type==HCI_EVENT_PACKET && hci_event_packet_get_type(packet)==SM_EVENT_JUST_WORKS_REQUEST) sm_just_works_confirm(sm_event_just_works_request_get_handle(packet)); }

esp_err_t ble_keyboard_init(const ble_keyboard_config_t *config)
{
  if (!config) return ESP_ERR_INVALID_ARG;
  S.cfg = *config;
  l2cap_init();
  sm_init();
  att_server_init(keyboard_profile_data, NULL, NULL);
  hids_device_init(0, report_map, sizeof(report_map));
  static btstack_packet_callback_registration_t hci_cb, sm_cb;
  hci_cb.callback = packet_handler; sm_cb.callback = sm_handler; hci_add_event_handler(&hci_cb); sm_add_event_handler(&sm_cb);
  hids_device_register_packet_handler(hids_handler); att_server_register_packet_handler(hids_handler);
  sm_set_io_capabilities(IO_CAPABILITY_NO_INPUT_NO_OUTPUT);
  sm_set_authentication_requirements(SM_AUTHREQ_SECURE_CONNECTION | SM_AUTHREQ_BONDING);
  if (hci_get_state() == HCI_STATE_WORKING) advertise();
  ESP_LOGI(TAG, "BLE HID keyboard ready"); return ESP_OK;
}
void ble_keyboard_send_report(const uint8_t report[REPORT_LEN]) { if (!report || !S.connected) return; memcpy(S.report, report, REPORT_LEN); if (S.can_send) { S.can_send=false; hids_device_send_input_report(S.handle,S.report,REPORT_LEN); } else hids_device_request_can_send_now_event(S.handle); }
bool ble_keyboard_connected(void) { return S.connected; }
void ble_keyboard_forget_host(void) { if (S.connected) gap_disconnect(S.handle); for (int i=0;i<le_device_db_max_count();i++) { bd_addr_t a; int t; le_device_db_info(i,&t,a,NULL); if(t!=BD_ADDR_TYPE_UNKNOWN) le_device_db_remove(i); } advertise(); }

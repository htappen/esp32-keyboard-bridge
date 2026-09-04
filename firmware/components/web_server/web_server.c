#include "web_server.h"
#include <string.h>
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_wifi.h"
#include "mdns.h"
#include "nvs.h"

extern const uint8_t index_html_start[] asm("_binary_index_html_start"); extern const uint8_t index_html_end[] asm("_binary_index_html_end");
extern const uint8_t app_js_start[] asm("_binary_app_js_start"); extern const uint8_t app_js_end[] asm("_binary_app_js_end");
extern const uint8_t style_css_start[] asm("_binary_style_css_start"); extern const uint8_t style_css_end[] asm("_binary_style_css_end");
static const char *TAG="web"; static web_server_config_t C; static httpd_handle_t H;
static esp_err_t asset(httpd_req_t *r,const char *type,const uint8_t *a,const uint8_t *b){httpd_resp_set_type(r,type);return httpd_resp_send(r,(const char*)a,b-a);}
static esp_err_t index_h(httpd_req_t*r){return asset(r,"text/html",index_html_start,index_html_end);} static esp_err_t js_h(httpd_req_t*r){return asset(r,"text/javascript",app_js_start,app_js_end);} static esp_err_t css_h(httpd_req_t*r){return asset(r,"text/css",style_css_start,style_css_end);}
static esp_err_t state_h(httpd_req_t*r){bool sta=false; wifi_mode_t mode; esp_wifi_get_mode(&mode); sta=mode==WIFI_MODE_STA; char buf[180]; snprintf(buf,sizeof(buf),"{\"wifi\":\"%s\",\"ble\":%s}",sta?"station":"access-point", "true"); httpd_resp_set_type(r,"application/json"); return httpd_resp_sendstr(r,buf);}
static esp_err_t wifi_h(httpd_req_t *r){char body[160];int n=httpd_req_recv(r,body,sizeof(body)-1);if(n<=0)return ESP_FAIL;body[n]=0;char ssid[33]={0},pass[65]={0};char *s=strstr(body,"\"ssid\"");char *p=strstr(body,"\"password\"");if(!s||!p)return httpd_resp_send_err(r,HTTPD_400_BAD_REQUEST,"missing Wi-Fi settings");sscanf(s,"\"ssid\":\"%32[^\"]",ssid);sscanf(p,"\"password\":\"%64[^\"]",pass);if(C.wifi&&C.wifi(ssid,pass,C.ctx)!=ESP_OK)return httpd_resp_send_err(r,HTTPD_500_INTERNAL_SERVER_ERROR,"save failed");return httpd_resp_sendstr(r,"{\"ok\":true,\"reboot\":true}");}
static esp_err_t ws_h(httpd_req_t*r){ if(r->method==HTTP_GET)return ESP_OK; httpd_ws_frame_t f={0}; f.type=HTTPD_WS_TYPE_TEXT; esp_err_t e=httpd_ws_recv_frame(r,&f,0); if(e!=ESP_OK)return e; if(f.len>255){httpd_resp_send_404(r);return ESP_FAIL;} char msg[256]; f.payload=(uint8_t*)msg; e=httpd_ws_recv_frame(r,&f,sizeof(msg)-1); if(e!=ESP_OK)return e; msg[f.len]=0;
  if(strstr(msg,"release_all")){if(C.release_all)C.release_all(C.ctx);return ESP_OK;} if(strstr(msg,"forget_host")){if(C.forget_host)C.forget_host(C.ctx);return ESP_OK;}
  char *p=strstr(msg,"\"usage\""); char *d=strstr(msg,"\"down\""); if(p&&d){int u=0,m=0; sscanf(p,"\"usage\":%d",&u); sscanf(strstr(msg,"\"modifier\""),"\"modifier\":%d",&m); if(C.key)C.key((uint8_t)u,(uint8_t)m,strstr(d,"true")!=NULL,C.ctx);} return ESP_OK; }
esp_err_t web_server_start(const web_server_config_t *config){if(!config)return ESP_ERR_INVALID_ARG;C=*config; mdns_init();mdns_hostname_set("esp32-keyboard");mdns_instance_name_set("ESP32 Keyboard");mdns_service_add(NULL,"_http","_tcp",80,NULL,0); httpd_config_t hc=HTTPD_DEFAULT_CONFIG();hc.max_uri_handlers=12;hc.uri_match_fn=httpd_uri_match_wildcard; if(httpd_start(&H,&hc)!=ESP_OK)return ESP_FAIL; httpd_uri_t routes[]={{.uri="/",.method=HTTP_GET,.handler=index_h},{.uri="/app.js",.method=HTTP_GET,.handler=js_h},{.uri="/style.css",.method=HTTP_GET,.handler=css_h},{.uri="/api/state",.method=HTTP_GET,.handler=state_h},{.uri="/api/wifi",.method=HTTP_POST,.handler=wifi_h},{.uri="/ws",.method=HTTP_GET,.handler=ws_h,.is_websocket=true}}; for(size_t i=0;i<sizeof(routes)/sizeof(routes[0]);i++)httpd_register_uri_handler(H,&routes[i]);ESP_LOGI(TAG,"web server ready");return ESP_OK;}

#include "serial_cli.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "driver/uart.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "keyboard_core.h"

static const char *TAG = "serial_cli";
static serial_key_cb_t key_cb;
static serial_release_cb_t release_cb;
static void *callback_ctx;

static bool named_key(const char *name, uint8_t *usage, uint8_t *modifier)
{
    struct named { const char *name; uint8_t usage; uint8_t modifier; };
    static const struct named keys[] = {
        {"ESC",0x29,0},{"ESCAPE",0x29,0},{"ENTER",0x28,0},{"RETURN",0x28,0},
        {"TAB",0x2b,0},{"BACKSPACE",0x2a,0},{"SPACE",0x2c,0},
        {"SHIFT",0xe1,2},{"CTRL",0xe0,1},{"CONTROL",0xe0,1},
        {"ALT",0xe2,4},{"GUI",0xe3,8},{"META",0xe3,8},
        {"UP",0x52,0},{"DOWN",0x51,0},{"LEFT",0x50,0},{"RIGHT",0x4f,0},
        {"HOME",0x4a,0},{"END",0x4d,0},{"PAGEUP",0x4b,0},{"PAGEDOWN",0x4e,0},
        {"INSERT",0x49,0},{"DELETE",0x4c,0},{"CAPSLOCK",0x39,0}
    };
    char upper[20]; size_t n = strlen(name); if (n >= sizeof(upper)) return false;
    for (size_t i=0; i<n; ++i) upper[i]=(char)toupper((unsigned char)name[i]);
    upper[n]=0;
    if (n >= 2 && upper[0]=='F' && upper[1]>='1' && upper[1]<='9' && upper[2]==0) { *usage=(uint8_t)(0x3a+upper[1]-'1'); *modifier=0; return true; }
    if (n == 3 && upper[0]=='F' && upper[1]>='1' && upper[1]<='2' && upper[2]>='0' && upper[2]<='2') { *usage=(uint8_t)(0x3a+10*(upper[1]-'1')+upper[2]-'0'-1); *modifier=0; return true; }
    for (size_t i=0; i<sizeof(keys)/sizeof(keys[0]); ++i) if (!strcmp(upper,keys[i].name)) { *usage=keys[i].usage;*modifier=keys[i].modifier;return true; }
    return keyboard_ascii_usage(name[0], usage, modifier) && n == 1;
}

static void emit_char(char c)
{
    uint8_t usage, modifier; if (!keyboard_ascii_usage(c,&usage,&modifier)) return;
    if (modifier) key_cb(0xe0 + (uint8_t)__builtin_ctz(modifier), modifier, true, callback_ctx);
    key_cb(usage,0,true,callback_ctx); key_cb(usage,0,false,callback_ctx);
    if (modifier) key_cb(0xe0 + (uint8_t)__builtin_ctz(modifier), modifier, false, callback_ctx);
}

static void emit_named(const char *name, bool down)
{
    uint8_t usage, modifier; if (!named_key(name,&usage,&modifier)) { printf("ERR unknown key: %s\n",name);return; }
    key_cb(usage,modifier,down,callback_ctx);
}

static void process(char *line)
{
    while (*line==' ' || *line=='\t') ++line;
    size_t n=strlen(line); while(n && (line[n-1]=='\r'||line[n-1]=='\n'))line[--n]=0;
    if (!strncmp(line,"type ",5)) { for(char *p=line+5;*p;++p) emit_char(*p); printf("OK\n"); return; }
    if (!strcmp(line,"release-all") || !strcmp(line,"release_all")) { release_cb(callback_ctx); printf("OK\n"); return; }
    char command[16], key[32]; if (sscanf(line,"%15s %31s",command,key)==2) {
        for(char *p=command;*p;++p)*p=(char)tolower((unsigned char)*p);
        if (!strcmp(command,"tap")) { emit_named(key,true); emit_named(key,false); printf("OK\n"); return; }
        if (!strcmp(command,"press")) { emit_named(key,true); printf("OK\n"); return; }
        if (!strcmp(command,"release")) { emit_named(key,false); printf("OK\n"); return; }
    }
    if (!strcmp(line,"help")) { printf("type TEXT | tap KEY | press KEY | release KEY | release-all\n"); return; }
    if (*line) printf("ERR use 'help' for commands\n");
}

static void task(void *arg)
{
    (void)arg; static char line[192]; size_t length=0; uint8_t byte;
    printf("ESP32 Keyboard serial CLI ready; type 'help'\n");
    for (;;) {
        if (uart_read_bytes(UART_NUM_0,&byte,1,pdMS_TO_TICKS(100)) != 1) continue;
        if (byte=='\n' || byte=='\r') { if(length){line[length]=0;process(line);length=0;} }
        else if (length < sizeof(line)-1) line[length++]=(char)byte;
        else { length=0; printf("ERR line too long\n"); }
    }
}

void serial_cli_start(serial_key_cb_t key, serial_release_cb_t release_all, void *ctx)
{
    key_cb=key; release_cb=release_all; callback_ctx=ctx;
    uart_driver_install(UART_NUM_0,2048,0,0,NULL,0);
    xTaskCreate(task,"serial_cli",3072,NULL,4,NULL);
    ESP_LOGI(TAG,"serial input enabled at 115200 baud");
}

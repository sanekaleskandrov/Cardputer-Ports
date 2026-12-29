#pragma once
#include "esp_heap_caps.h"
#include "esp_rom_crc.h"
#include "hal/usb_serial_jtag_ll.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stdio.h>
#include <string.h>

#if !CONFIG_APP_BUILD_TYPE_PURE_RAM_APP || !CONFIG_IDF_TARGET_ESP32S3 || CONFIG_SPIRAM
#error ESP32-S3 pure internal RAM only
#endif
// IDF excludes esp_mm from pure RAM apps. Both DMA buses use uncached SRAM.
extern "C" esp_err_t esp_cache_get_alignment(uint32_t,size_t* a){*a=4;return ESP_OK;}
extern "C" esp_err_t esp_cache_msync(void*,size_t,int){return ESP_OK;}
// All format strings in the RAM application use integer and string conversions.
// Avoid pulling Newlib's decimal float parser and formatter into internal RAM.
extern "C" int __wrap__printf_float(struct _reent*,void*,FILE*,
    int (*)(struct _reent*,FILE*,const char*,size_t),va_list*){return -1;}
extern "C" int __wrap__scanf_float(struct _reent*,void*,FILE*,va_list*){return -1;}
static int readCommand(){
    uint8_t v=0;
    return usb_serial_jtag_ll_read_rxfifo(&v,1)?v:0;
}
static bool packet(const void* buf,int size,int limit=16){
    for(int i=0;i<limit;++i){
        if(usb_serial_jtag_ll_txfifo_writable()){
            usb_serial_jtag_ll_write_txfifo((const uint8_t*)buf,size);
            usb_serial_jtag_ll_txfifo_flush();
            return true;
        }
        vTaskDelay(1);
    }
    return false;
}
static void report(const char* type,int a,int b,unsigned n){
    char msg[64];
    snprintf(msg,sizeof msg,"GD %s %d %d %u %u %u %u\n",type,a,b,n,
        unsigned(esp_get_free_heap_size()),unsigned(heap_caps_get_largest_free_block(MALLOC_CAP_8BIT)),
        unsigned(uxTaskGetStackHighWaterMark(nullptr)));
    packet(msg,strlen(msg));
}
static void screenshot(const uint16_t* p,int bytes){
    if(!packet("GD RGB565\n",10))return;
    for(int i=0;i<bytes;i+=60)
        if(!packet((const uint8_t*)p+i,bytes-i<60?bytes-i:60,80))break;
}

#pragma once
// ESP-IDF clients: initialize NVS and the station once, then call
// bindeck::connectSaved(). Wait for IP_EVENT_STA_GOT_IP before using sockets.
#include "esp_wifi.h"
#include "nvs.h"
#include <cstring>

namespace bindeck {
struct Profile {char ssid[33],pass[65];uint8_t open;};
static_assert(sizeof(Profile)==99);
inline bool readProfile(Profile& p){
    p={};
    nvs_handle_t h;
    if(nvs_open("bindeck",NVS_READONLY,&h)!=ESP_OK)return false;
    size_t n=sizeof p;
    bool ok=nvs_get_blob(h,"station",&p,&n)==ESP_OK&&n==sizeof p&&
        p.ssid[0]&&!p.ssid[32]&&!p.pass[64]&&p.open<=1&&
        (p.open?!p.pass[0]:strlen(p.pass)>=8);
    nvs_close(h);
    if(!ok)p={};
    return ok;
}
inline esp_err_t connect(const Profile& p){
    if(!p.ssid[0]||p.ssid[32]||p.pass[64])return ESP_ERR_INVALID_ARG;
    wifi_config_t cfg{};
    memcpy(cfg.sta.ssid,p.ssid,strlen(p.ssid));
    if(!p.open)memcpy(cfg.sta.password,p.pass,strlen(p.pass));
    cfg.sta.threshold.authmode=p.open?WIFI_AUTH_OPEN:WIFI_AUTH_WPA_PSK;
    cfg.sta.pmf_cfg.capable=true;
    cfg.sta.sae_pwe_h2e=WPA3_SAE_PWE_BOTH;
    esp_err_t err=esp_wifi_set_storage(WIFI_STORAGE_RAM);
    if(err==ESP_OK)err=esp_wifi_set_config(WIFI_IF_STA,&cfg);
    return err==ESP_OK?esp_wifi_connect():err;
}
inline esp_err_t connectSaved(){
    Profile p{};
    return readProfile(p)?connect(p):ESP_ERR_NVS_NOT_FOUND;
}
}

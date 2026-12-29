// Optional ESP-IDF app. The BinDeck RAM image never links in this module.
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "esp_system.h"
#include "lwip/sockets.h"
#include "nvs_flash.h"
#include "bindeck_wifi.h"
#include <atomic>
#include <cstdio>

namespace {
std::atomic<uint32_t> address{0};
std::atomic<bool> retry{false};
int fd=-1;
char code[7];
sockaddr_in peer{};
int64_t seen=0,nextTry=0;
const char *failure=nullptr;
void event(void*,esp_event_base_t base,int32_t id,void *data){
    if(base==IP_EVENT&&id==IP_EVENT_STA_GOT_IP)
        address=static_cast<ip_event_got_ip_t*>(data)->ip_info.ip.addr;
    if(base==WIFI_EVENT&&id==WIFI_EVENT_STA_DISCONNECTED){
        address=0;retry=true;
    }
}
bool local(uint32_t ip){
    ip=ntohl(ip);
    return (ip>>24)==10||(ip>>20)==0xac1||(ip>>16)==0xc0a8;
}
bool valid(const char *p,int track){
    if(memcmp(p,code,6)||p[6]!='~')return false;
    int check=0;
    for(int i=7;i<23;i+=2){
        int a=p[i]-'a',b=p[i+1]-'a';
        if((unsigned)(a|b)>15)return false;
        int value=a*16+b;
        if(i==19&&value!=track)return false;
        check^=value;
    }
    return check==0;
}
bool start(){
    // Never erase NVS or write credentials. Use the user's existing profile.
    if(nvs_flash_init()!=ESP_OK)return false;
    bindeck::Profile profile{};
    if(!bindeck::readProfile(profile)){failure="SET WIFI IN DECKDUO";return false;}
    if(esp_netif_init()!=ESP_OK||esp_event_loop_create_default()!=ESP_OK)return false;
    if(!esp_netif_create_default_wifi_sta())return false;
    wifi_init_config_t cfg=WIFI_INIT_CONFIG_DEFAULT();
    if(esp_wifi_init(&cfg)!=ESP_OK||
       esp_event_handler_register(WIFI_EVENT,WIFI_EVENT_STA_DISCONNECTED,event,nullptr)!=ESP_OK||
       esp_event_handler_register(IP_EVENT,IP_EVENT_STA_GOT_IP,event,nullptr)!=ESP_OK||
       esp_wifi_set_storage(WIFI_STORAGE_RAM)!=ESP_OK||esp_wifi_set_mode(WIFI_MODE_STA)!=ESP_OK||
       esp_wifi_start()!=ESP_OK||bindeck::connect(profile)!=ESP_OK)return false;
    esp_wifi_set_ps(WIFI_PS_NONE);
    fd=socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP);
    sockaddr_in bindAddr{};
    bindAddr.sin_family=AF_INET;bindAddr.sin_port=htons(42170);
    return fd>=0&&bind(fd,reinterpret_cast<sockaddr*>(&bindAddr),sizeof bindAddr)==0;
}
}
extern "C" const char *lan(bool active,int track,const char *out,char *in){
    static bool started=false,playing=false;
    static char line[36];
    vTaskDelay(1);
    if(!active){playing=false;return nullptr;}
    if(!started){
        started=true;
        if(!start()&&!failure)failure="WIFI INIT FAILED";
    }
    if(failure)return failure;
    if(!playing){
        snprintf(code,sizeof code,"%06u",(unsigned)(100000+esp_random()%900000));
        seen=0;playing=true;
    }
    int64_t now=esp_timer_get_time();
    if(retry&&now>=nextTry){
        retry=false;nextTry=now+4000000;
        if(esp_wifi_connect()!=ESP_OK)retry=true;
    }
    uint32_t ip=address.load();
    if(!ip){seen=0;return "CONNECTING WIFI";}
    if(!local(ip))return "USE PRIVATE WIFI";
    if(now-seen>3000000)seen=0;
    char msg[24];
    for(int i=0;i<8;i++){
        sockaddr_in from{};socklen_t n=sizeof from;
        int got=recvfrom(fd,msg,sizeof msg,MSG_DONTWAIT,reinterpret_cast<sockaddr*>(&from),&n);
        if(got<0)break;
        if(got!=23||!local(from.sin_addr.s_addr)||!valid(msg,track))continue;
        if(seen&&(peer.sin_addr.s_addr!=from.sin_addr.s_addr||peer.sin_port!=from.sin_port))continue;
        peer=from;seen=now;
        memcpy(in,msg+6,17);
    }
    if(seen){
        memcpy(msg,code,6);memcpy(msg+6,out,17);
        sendto(fd,msg,23,MSG_DONTWAIT,reinterpret_cast<sockaddr*>(&peer),sizeof peer);
    }
    ip=ntohl(ip);
    snprintf(line,sizeof line,"%u.%u.%u.%u  %s",(unsigned)(ip>>24),(unsigned)(ip>>16)&255,
             (unsigned)(ip>>8)&255,(unsigned)ip&255,code);
    return line;
}
extern "C" void rebootLauncher(){esp_restart();}

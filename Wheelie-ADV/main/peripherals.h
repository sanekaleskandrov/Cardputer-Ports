// Cardputer-Adv K132-Adv: ST7789V2, TCA8418, ES8311, independent LCD and SD buses.
#include "ram_board.h"
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "driver/i2s_std.h"
#include "driver/sdspi_host.h"
#include "driver/spi_master.h"
#include "esp_attr.h"
#include "esp_timer.h"
#include "esp_system.h"
#include "esp_vfs_fat.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include <initializer_list>
#include <sys/stat.h>

namespace {
constexpr int Width=240,Height=135;
spi_device_handle_t lcd;
i2c_master_bus_handle_t bus;
i2c_master_dev_handle_t keyboard;
i2s_chan_handle_t audioOut;
QueueHandle_t audioQueue;
constexpr int Rows=15, Strips=Height/Rows;
constexpr int Length=Width*Rows;
// Internal BSS on this no-PSRAM board is DMA-capable. Keep 64800 zero bytes out of flash.

spi_transaction_t dma[Strips];
int pending=0;
void wait(int ms) { vTaskDelay(pdMS_TO_TICKS(ms)); }

void transfer(int dc,const uint8_t* src,int n) {
    gpio_set_level(GPIO_NUM_34,dc);
    spi_transaction_t t{};
    t.length=n*8;
    t.tx_buffer=src;
    ESP_ERROR_CHECK(spi_device_polling_transmit(lcd,&t));
}
void command(uint8_t cmd,std::initializer_list<uint8_t> args={}) {
    transfer(0,&cmd,1);
    if (args.size()) transfer(1,args.begin(),args.size());
}
void displayInit() {
    for (auto pin:{GPIO_NUM_33,GPIO_NUM_34,GPIO_NUM_38}) {
        gpio_reset_pin(pin);
        gpio_set_direction(pin,GPIO_MODE_OUTPUT);
        gpio_set_level(pin,0);
    }
    wait(30);
    gpio_set_level(GPIO_NUM_33,1);
    wait(130);
    spi_bus_config_t b{};
    b.mosi_io_num=35; b.miso_io_num=-1; b.sclk_io_num=36;
    b.quadwp_io_num=b.quadhd_io_num=-1;
    b.max_transfer_sz=Length*2;
    ESP_ERROR_CHECK(spi_bus_initialize(SPI3_HOST,&b,SPI_DMA_CH_AUTO));
    spi_device_interface_config_t dev{};
    dev.clock_speed_hz=40000000;
    dev.spics_io_num=37;
    dev.queue_size=Strips;
    ESP_ERROR_CHECK(spi_bus_add_device(SPI3_HOST,&dev,&lcd));
    command(0x11); wait(130);
    command(0x3a,{0x55}); command(0x36,{0x60}); command(0x21);
    command(0x2a,{0,40,1,23}); command(0x2b,{0,53,0,187});
    command(0x13); command(0x29); wait(20);
}
void flush() {
    while (pending) {
        spi_transaction_t* t;
        ESP_ERROR_CHECK(spi_device_get_trans_result(lcd,&t,portMAX_DELAY));
        --pending;
    }
}
void present(uint16_t* p) {
    for (int i=0;i<Width*Height;++i) p[i]=__builtin_bswap16(p[i]);
    flush();
    command(0x2c);
    gpio_set_level(GPIO_NUM_34,1);
    for (int i=0;i<Strips;++i) {
        dma[i].length=Length*16;
        dma[i].tx_buffer=p+i*Length;
        ESP_ERROR_CHECK(spi_device_queue_trans(lcd,dma+i,portMAX_DELAY));
        ++pending;
    }
    gpio_set_level(GPIO_NUM_38,1);
}

bool i2cInit() {
    i2c_master_bus_config_t config{};
    config.i2c_port=I2C_NUM_0;
    config.sda_io_num=GPIO_NUM_8; config.scl_io_num=GPIO_NUM_9;
    config.clk_source=I2C_CLK_SRC_DEFAULT;
    config.glitch_ignore_cnt=7;
    config.flags.enable_internal_pullup=true;
    return i2c_new_master_bus(&config,&bus)==ESP_OK;
}
bool addDevice(int addr,i2c_master_dev_handle_t& device) {
    i2c_device_config_t dev{};
    dev.dev_addr_length=I2C_ADDR_BIT_LEN_7;
    dev.device_address=addr;
    dev.scl_speed_hz=400000;
    return i2c_master_bus_add_device(bus,&dev,&device)==ESP_OK;
}
bool writeReg(i2c_master_dev_handle_t dev,uint8_t reg,uint8_t value) {
    const uint8_t data[]={reg,value};
    return i2c_master_transmit(dev,data,2,30)==ESP_OK;
}
bool keysInit() {
    return addDevice(0x34,keyboard) &&
        writeReg(keyboard,0x1d,127) && writeReg(keyboard,0x1e,255) &&
        writeReg(keyboard,0x1f,0) && writeReg(keyboard,1,1) && writeReg(keyboard,2,31);
}
unsigned input(bool ready) {
    static uint64_t down=0;
    uint64_t tapped=0;
    if (ready) {
        for (int i=0;i<12;++i) {
            uint8_t addr=4, event=0;
            if (i2c_master_transmit_receive(keyboard,&addr,1,&event,1,12)!=ESP_OK) {
                down=0;
                break;
            }
            int n=(event&127)-1;
            if (n<0) break;
            if (n/10>=7 || n%10>=8) continue;
            int col=(n/10)*2+(n%10>=4), row=(n%10)%4;
            uint64_t bit=1ULL<<(14*row+col);
            if (event&128) { down|=bit; tapped|=bit; }
            else down&=~bit;
        }
        writeReg(keyboard,2,1);
    }
    if(!gpio_get_level(GPIO_NUM_0)) tapped|=1ULL<<55;
    return decode(down|tapped);
}
bool sdInit() {
    spi_bus_config_t b{};
    b.mosi_io_num=14; b.miso_io_num=39; b.sclk_io_num=40;
    b.quadwp_io_num=b.quadhd_io_num=-1;
    if (spi_bus_initialize(SPI2_HOST,&b,SPI_DMA_CH_AUTO)!=ESP_OK) return false;
    sdmmc_host_t host=SDSPI_HOST_DEFAULT();
    host.slot=SPI2_HOST; host.max_freq_khz=20000;
    sdspi_device_config_t dev=SDSPI_DEVICE_CONFIG_DEFAULT();
    dev.host_id=SPI2_HOST; dev.gpio_cs=GPIO_NUM_12;
    esp_vfs_fat_sdmmc_mount_config_t opts{};
    opts.max_files=4;
    opts.format_if_mount_failed=false;
    sdmmc_card_t* card=nullptr;
    if (esp_vfs_fat_sdspi_mount("/sd",&host,&dev,&opts,&card)!=ESP_OK) return false;
    mkdir("/sd/WHEELIE",0777);
    return true;
}
bool audioInit() {
    i2c_master_dev_handle_t codec=nullptr;
    if (!addDevice(0x18,codec)) return false;
    i2s_chan_config_t chan=I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_1,I2S_ROLE_MASTER);
    chan.dma_desc_num=4; chan.dma_frame_num=256; chan.auto_clear=true;
    if (i2s_new_channel(&chan,&audioOut,nullptr)!=ESP_OK) return false;
    i2s_std_config_t c{};
    c.clk_cfg=I2S_STD_CLK_DEFAULT_CONFIG(11025);
    c.slot_cfg=I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT,I2S_SLOT_MODE_STEREO);
    c.gpio_cfg.mclk=I2S_GPIO_UNUSED;
    c.gpio_cfg.din=I2S_GPIO_UNUSED;
    c.gpio_cfg.bclk=GPIO_NUM_41;
    c.gpio_cfg.ws=GPIO_NUM_43;
    c.gpio_cfg.dout=GPIO_NUM_42;
    if (i2s_channel_init_std_mode(audioOut,&c)!=ESP_OK || i2s_channel_enable(audioOut)!=ESP_OK) return false;
    // ES8311 uses BCLK in the absence of a separate MCLK on this board.
    const uint8_t setup[][2]={{0,0x80},{1,0xb5},{2,0x18},{0x0d,1},{0x12,0},{0x13,0x10},{0x32,0xa5},{0x37,8}};
    for (auto& pair:setup) if (!writeReg(codec,pair[0],pair[1])) return false;
    return true;
}
}

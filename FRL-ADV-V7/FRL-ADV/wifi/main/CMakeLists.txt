idf_component_register(SRCS game.c network.cpp PRIV_REQUIRES esp_wifi esp_event esp_netif nvs_flash esp_rom esp_timer esp_system lwip)
target_compile_options(${COMPONENT_LIB} PRIVATE -DFRL_WIFI -fno-strict-aliasing -Wno-unused-function)

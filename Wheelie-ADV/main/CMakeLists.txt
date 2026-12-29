idf_component_register(SRCS "wheelie.cpp" INCLUDE_DIRS . PRIV_REQUIRES
    esp_driver_gpio esp_driver_i2c esp_driver_spi esp_driver_sdspi
    esp_driver_i2s esp_timer fatfs sdmmc hal esp_rom)
target_compile_features(${COMPONENT_LIB} PRIVATE cxx_std_17)
target_compile_options(${COMPONENT_LIB} PRIVATE -ffp-contract=off)
target_link_options(${COMPONENT_LIB} INTERFACE "-Wl,--wrap=_printf_float,--wrap=_scanf_float")
if(WC_TEST)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE WC_TEST=1)
endif()

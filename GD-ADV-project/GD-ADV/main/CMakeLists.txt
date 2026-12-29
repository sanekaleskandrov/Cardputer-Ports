idf_component_register(SRCS "board.cpp" "data.cpp" "draw.cpp" "game.cpp" "menus.cpp" "media.cpp" "physics.cpp"
    INCLUDE_DIRS . PRIV_REQUIRES
    esp_driver_gpio esp_driver_i2c esp_driver_spi esp_driver_sdspi
    esp_driver_i2s esp_timer fatfs sdmmc)
target_compile_features(${COMPONENT_LIB} PRIVATE cxx_std_17)
target_compile_options(${COMPONENT_LIB} PRIVATE -ffp-contract=off)

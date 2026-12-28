idf_component_register(SRCS "main.cpp" "fft.cpp" "microphone.cpp" "display.cpp"
                       PRIV_REQUIRES esp_adc esp_driver_i2c esp_lcd
                       INCLUDE_DIRS ".")

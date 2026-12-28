idf_component_register(SRCS "main.c"
                            "dsp/pdm.c" "dsp/fft.c"
                            "drivers/microphone.c" "drivers/display.c"
                            "ui/bars.c"
                       INCLUDE_DIRS "."
                       PRIV_REQUIRES esp_driver_i2s esp_driver_spi esp_driver_gpio esp_lcd)

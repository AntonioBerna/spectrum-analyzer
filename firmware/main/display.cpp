#include "display.h"

#include "driver/i2c_master.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_ssd1306.h"

static esp_lcd_panel_handle_t panel;

void displayInit(void) {
  i2c_master_bus_config_t busConfig = {};
  busConfig.i2c_port = I2C_NUM_0;
  busConfig.sda_io_num = static_cast<gpio_num_t>(I2C_SDA_PIN);
  busConfig.scl_io_num = static_cast<gpio_num_t>(I2C_SCL_PIN);
  busConfig.clk_source = I2C_CLK_SRC_DEFAULT;
  busConfig.glitch_ignore_cnt = 7;
  busConfig.flags.enable_internal_pullup = true;
  i2c_master_bus_handle_t bus;
  ESP_ERROR_CHECK(i2c_new_master_bus(&busConfig, &bus));

  esp_lcd_panel_io_i2c_config_t ioConfig = {};
  ioConfig.dev_addr = SCREEN_ADDRESS;
  ioConfig.scl_speed_hz = I2C_FREQUENCY;
  ioConfig.control_phase_bytes = 1;
  ioConfig.dc_bit_offset = 6;
  ioConfig.lcd_cmd_bits = 8;
  ioConfig.lcd_param_bits = 8;
  esp_lcd_panel_io_handle_t io;
  ESP_ERROR_CHECK(esp_lcd_new_panel_io_i2c(bus, &ioConfig, &io));

  esp_lcd_panel_dev_config_t panelConfig = {};
  panelConfig.reset_gpio_num = GPIO_NUM_NC;
  panelConfig.bits_per_pixel = 1;
  ESP_ERROR_CHECK(esp_lcd_new_panel_ssd1306(io, &panelConfig, &panel));
  ESP_ERROR_CHECK(esp_lcd_panel_init(panel));
  ESP_ERROR_CHECK(esp_lcd_panel_mirror(panel, true, true)); // same orientation as the Adafruit library

  static const uint8_t blank[FRAMEBUFFER_SIZE] = {};
  displayShow(blank);
  ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel, true));
}

void displayShow(const uint8_t framebuffer[FRAMEBUFFER_SIZE]) {
  ESP_ERROR_CHECK(esp_lcd_panel_draw_bitmap(panel, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, framebuffer));
}

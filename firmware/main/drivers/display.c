#include "drivers/display.h"

#include <assert.h>

#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_st7789.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

// The panel shows the middle 170 of the 240 rows of the ST7789
#define ROW_OFFSET 35

// Rows sent with each SPI transfer
#define STRIP_ROWS 10
#define STRIP_PIXELS (STRIP_ROWS * SCREEN_WIDTH)
_Static_assert(SCREEN_HEIGHT % STRIP_ROWS == 0, "the strips must split the display evenly");

static esp_lcd_panel_handle_t panel;
static SemaphoreHandle_t transfer_done;

static bool on_transfer_done(esp_lcd_panel_io_handle_t io, esp_lcd_panel_io_event_data_t *event, void *context) {
  BaseType_t woken = pdFALSE;
  xSemaphoreGiveFromISR(transfer_done, &woken);
  return woken == pdTRUE;
}

void display_init(void) {
  transfer_done = xSemaphoreCreateBinary();
  assert(transfer_done);

  const gpio_config_t backlight = {
    .pin_bit_mask = 1ULL << LCD_BACKLIGHT_PIN,
    .mode = GPIO_MODE_OUTPUT,
  };
  ESP_ERROR_CHECK(gpio_config(&backlight));
  ESP_ERROR_CHECK(gpio_set_level(LCD_BACKLIGHT_PIN, 0));

  const spi_bus_config_t bus_config = {
    .sclk_io_num = LCD_CLOCK_PIN,
    .mosi_io_num = LCD_DATA_PIN,
    .miso_io_num = -1,
    .quadwp_io_num = -1,
    .quadhd_io_num = -1,
    .max_transfer_sz = STRIP_PIXELS * sizeof(uint16_t),
  };
  ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &bus_config, SPI_DMA_CH_AUTO));

  const esp_lcd_panel_io_spi_config_t io_config = {
    .cs_gpio_num = LCD_CS_PIN,
    .dc_gpio_num = LCD_DC_PIN,
    .pclk_hz = LCD_FREQUENCY,
    .trans_queue_depth = 10,
    .on_color_trans_done = on_transfer_done,
    .lcd_cmd_bits = 8,
    .lcd_param_bits = 8,
  };
  esp_lcd_panel_io_handle_t io;
  ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi(SPI2_HOST, &io_config, &io));

  const esp_lcd_panel_dev_config_t panel_config = {
    .reset_gpio_num = LCD_RESET_PIN,
    .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB,
    .bits_per_pixel = 16,
  };
  ESP_ERROR_CHECK(esp_lcd_new_panel_st7789(io, &panel_config, &panel));
  ESP_ERROR_CHECK(esp_lcd_panel_reset(panel));
  ESP_ERROR_CHECK(esp_lcd_panel_init(panel));
  ESP_ERROR_CHECK(esp_lcd_panel_invert_color(panel, true)); // IPS panel
  ESP_ERROR_CHECK(esp_lcd_panel_swap_xy(panel, true));      // landscape
  ESP_ERROR_CHECK(esp_lcd_panel_mirror(panel, LCD_FLIP, !LCD_FLIP));
  ESP_ERROR_CHECK(esp_lcd_panel_set_gap(panel, 0, ROW_OFFSET));
  ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel, true));
}

void display_show(const uint16_t framebuffer[SCREEN_PIXELS]) {
  static uint16_t strip[STRIP_PIXELS];

  for (int row = 0; row < SCREEN_HEIGHT; row += STRIP_ROWS) {
    for (int i = 0; i < STRIP_PIXELS; ++i) {
      strip[i] = __builtin_bswap16(framebuffer[row * SCREEN_WIDTH + i]); // the ST7789 wants the high byte first
    }
    ESP_ERROR_CHECK(esp_lcd_panel_draw_bitmap(panel, 0, row, SCREEN_WIDTH, row + STRIP_ROWS, strip));
    xSemaphoreTake(transfer_done, portMAX_DELAY); // the strip is about to be reused
  }

  // Switched on after the first frame, to hide the random content of the memory at power-up
  ESP_ERROR_CHECK(gpio_set_level(LCD_BACKLIGHT_PIN, 1));
}

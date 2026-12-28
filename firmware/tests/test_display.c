// Display driver on a fake ESP-IDF: configuration, order of the operations, pixels sent to the panel
#include "drivers/display.h"
#include "esp_fakes.h"
#include "test.h"

#include <string.h>

static uint16_t panel[SCREEN_HEIGHT][SCREEN_WIDTH];
static uint8_t writes[SCREEN_HEIGHT][SCREEN_WIDTH];
static int backlight = -1;
static bool inverted, landscape, mirror_x, mirror_y, on, reset, ready;
static int gap_x, gap_y;
static size_t max_transfer;
static esp_lcd_panel_io_color_trans_done_cb_t transfer_done;

// A transfer runs while the driver waits for the semaphore: the data must still be there
static struct {
  const uint16_t *data;
  int x0, y0, x1, y1;
} pending;
static bool given;

SemaphoreHandle_t xSemaphoreCreateBinary(void) { return (SemaphoreHandle_t)&given; }

BaseType_t xSemaphoreGiveFromISR(SemaphoreHandle_t semaphore, BaseType_t *woken) {
  (void)semaphore;
  given = true;
  *woken = pdTRUE;
  return pdTRUE;
}

BaseType_t xSemaphoreTake(SemaphoreHandle_t semaphore, TickType_t ticks) {
  (void)semaphore;
  CHECK(ticks == portMAX_DELAY);
  CHECK(pending.data); // otherwise the driver would wait forever
  const uint8_t *bytes = (const uint8_t *)pending.data;
  for (int y = pending.y0; y < pending.y1; ++y) {
    for (int x = pending.x0; x < pending.x1; ++x, bytes += 2) {
      panel[y][x] = bytes[0] << 8 | bytes[1]; // the ST7789 receives the high byte first
      ++writes[y][x];
    }
  }
  pending.data = NULL;
  CHECK(transfer_done(NULL, NULL, NULL)); // asks for a context switch, since it woke a task
  CHECK(given);
  given = false;
  return pdTRUE;
}

esp_err_t gpio_config(const gpio_config_t *config) {
  CHECK(config->pin_bit_mask == 1ULL << LCD_BACKLIGHT_PIN);
  CHECK(config->mode == GPIO_MODE_OUTPUT);
  return ESP_OK;
}

esp_err_t gpio_set_level(gpio_num_t pin, uint32_t level) {
  CHECK(pin == LCD_BACKLIGHT_PIN);
  backlight = level;
  return ESP_OK;
}

esp_err_t spi_bus_initialize(spi_host_device_t host, const spi_bus_config_t *config, int dma) {
  CHECK(host == SPI2_HOST && dma == SPI_DMA_CH_AUTO);
  CHECK(config->sclk_io_num == LCD_CLOCK_PIN && config->mosi_io_num == LCD_DATA_PIN);
  CHECK(config->miso_io_num == -1 && config->quadwp_io_num == -1 && config->quadhd_io_num == -1); // 0 is a pin
  max_transfer = config->max_transfer_sz;
  return ESP_OK;
}

esp_err_t esp_lcd_new_panel_io_spi(esp_lcd_spi_bus_handle_t bus, const esp_lcd_panel_io_spi_config_t *config, esp_lcd_panel_io_handle_t *io) {
  CHECK(bus == SPI2_HOST);
  CHECK(config->cs_gpio_num == LCD_CS_PIN && config->dc_gpio_num == LCD_DC_PIN);
  CHECK(config->pclk_hz == LCD_FREQUENCY && config->spi_mode == 0);
  CHECK(config->lcd_cmd_bits == 8 && config->lcd_param_bits == 8);
  CHECK(config->trans_queue_depth > 0);
  transfer_done = config->on_color_trans_done;
  CHECK(transfer_done);
  *io = NULL;
  return ESP_OK;
}

esp_err_t esp_lcd_new_panel_st7789(esp_lcd_panel_io_handle_t io, const esp_lcd_panel_dev_config_t *config, esp_lcd_panel_handle_t *handle) {
  (void)io;
  CHECK(config->reset_gpio_num == LCD_RESET_PIN && config->bits_per_pixel == 16);
  CHECK(config->rgb_ele_order == LCD_RGB_ELEMENT_ORDER_RGB);
  *handle = NULL;
  return ESP_OK;
}

esp_err_t esp_lcd_panel_reset(esp_lcd_panel_handle_t p) { (void)p; CHECK(!ready); reset = true; return ESP_OK; }
esp_err_t esp_lcd_panel_init(esp_lcd_panel_handle_t p) { (void)p; CHECK(reset); ready = true; return ESP_OK; }
esp_err_t esp_lcd_panel_invert_color(esp_lcd_panel_handle_t p, bool v) { (void)p; CHECK(ready); inverted = v; return ESP_OK; }
esp_err_t esp_lcd_panel_swap_xy(esp_lcd_panel_handle_t p, bool v) { (void)p; CHECK(ready); landscape = v; return ESP_OK; }
esp_err_t esp_lcd_panel_mirror(esp_lcd_panel_handle_t p, bool x, bool y) { (void)p; CHECK(ready); mirror_x = x; mirror_y = y; return ESP_OK; }
esp_err_t esp_lcd_panel_set_gap(esp_lcd_panel_handle_t p, int x, int y) { (void)p; gap_x = x; gap_y = y; return ESP_OK; }
esp_err_t esp_lcd_panel_disp_on_off(esp_lcd_panel_handle_t p, bool v) { (void)p; CHECK(ready); on = v; return ESP_OK; }

esp_err_t esp_lcd_panel_draw_bitmap(esp_lcd_panel_handle_t p, int x0, int y0, int x1, int y1, const void *data) {
  (void)p;
  CHECK(on);
  CHECK(!pending.data); // one transfer at a time
  CHECK(0 <= x0 && x0 < x1 && x1 <= SCREEN_WIDTH && 0 <= y0 && y0 < y1 && y1 <= SCREEN_HEIGHT);
  CHECK((x1 - x0) * (y1 - y0) * sizeof(uint16_t) <= max_transfer);
  pending.data = data;
  pending.x0 = x0;
  pending.y0 = y0;
  pending.x1 = x1;
  pending.y1 = y1;
  return ESP_OK;
}

static void test_init(void) {
  display_init();
  CHECK(on && inverted && landscape);
  CHECK(mirror_x != mirror_y); // both or none would mirror the picture
  CHECK(gap_x == 0 && gap_y == (240 - SCREEN_HEIGHT) / 2);
  CHECK(backlight == 0); // the memory of the display still has random content
}

static void test_frame_reaches_the_panel(void) {
  static uint16_t framebuffer[SCREEN_PIXELS];
  for (int frame = 0; frame < 3; ++frame) {
    memset(writes, 0, sizeof(writes));
    for (int i = 0; i < SCREEN_PIXELS; ++i) framebuffer[i] = i * 31 + frame;
    display_show(framebuffer);
    CHECK(!pending.data);
    for (int y = 0; y < SCREEN_HEIGHT; ++y) {
      for (int x = 0; x < SCREEN_WIDTH; ++x) {
        CHECK(panel[y][x] == framebuffer[y * SCREEN_WIDTH + x]);
        CHECK(writes[y][x] == 1);
      }
    }
    CHECK(backlight == 1);
  }
}

int main(void) {
  RUN(test_init);
  RUN(test_frame_reaches_the_panel);
}

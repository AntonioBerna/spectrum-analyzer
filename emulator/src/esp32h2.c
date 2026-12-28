// The peripherals of the ESP32-H2 behind the ESP-IDF functions called by the drivers of the firmware.
// Time is that of the board: it goes on when the firmware computes or waits, whatever the speed of the computer
#include "esp_fakes.h"
#include "host.h"
#include "im69d128s.h"
#include "st7789.h"

#include <string.h>

static double now = 0.0; // seconds

static void require(bool condition) {
  if (!condition) abort(); // the real function would return an error, or wait forever
}

// Computations of app_main() for each image: 3.8 million instructions, counted with QEMU, at 96MHz.
// shortcut: one instruction per cycle, without the waits for the flash: measure the images per second on the board
#define COMPUTE_TIME (3.8e6 / 96e6)

// ==== I2S: the DMA fills its buffers one after the other, also while nobody reads them

#define MAX_BUFFERS 8
static struct {
  double clock;
  int size;                 // words of each buffer
  int buffers;              // that can wait to be read: one less than the total, which is being filled
  uint16_t *data[MAX_BUFFERS];
  long filled, read;        // since the start
  double start;
} i2s;

esp_err_t i2s_new_channel(const i2s_chan_config_t *config, i2s_chan_handle_t *tx, i2s_chan_handle_t *rx) {
  require(!tx && config->dma_desc_num >= 2 && config->dma_desc_num <= MAX_BUFFERS + 1);
  require(config->dma_frame_num * sizeof(uint16_t) <= 4092);
  i2s.size = config->dma_frame_num;
  i2s.buffers = config->dma_desc_num - 1;
  for (int i = 0; i < i2s.buffers; ++i) require((i2s.data[i] = calloc(i2s.size, sizeof(uint16_t))) != NULL);
  *rx = NULL;
  return ESP_OK;
}

esp_err_t i2s_channel_init_pdm_rx_mode(i2s_chan_handle_t channel, const i2s_pdm_rx_config_t *config) {
  (void)channel;
  require(i2s.size && config->slot_cfg.data_fmt == I2S_PDM_DATA_FMT_RAW && config->slot_cfg.slot_mode == I2S_SLOT_MODE_MONO);
  require(config->gpio_cfg.clk == PDM_CLOCK_PIN && config->gpio_cfg.din == PDM_DATA_PIN);
  i2s.clock = config->clk_cfg.sample_rate_hz;
  return ESP_OK;
}

esp_err_t i2s_channel_enable(i2s_chan_handle_t channel) {
  (void)channel;
  require(i2s.clock);
  i2s.start = now;
  return ESP_OK;
}

static double filled_at(long buffer) {
  return i2s.start + (double)buffer * i2s.size * 16 / i2s.clock;
}

esp_err_t i2s_channel_read(i2s_chan_handle_t channel, void *data, size_t size, size_t *bytes_read, uint32_t timeout_ms) {
  (void)channel;
  require(size == i2s.size * sizeof(uint16_t)); // the only case needed: a whole buffer
  require(timeout_ms == 0 || timeout_ms == portMAX_DELAY);

  if (timeout_ms && filled_at(i2s.read + 1) > now) now = filled_at(i2s.read + 1);
  for (; filled_at(i2s.filled + 1) <= now; ++i2s.filled) {
    im69d128s_read(i2s.data[i2s.filled % i2s.buffers], i2s.size, i2s.clock);
  }
  if (i2s.filled - i2s.read > i2s.buffers) i2s.read = i2s.filled - i2s.buffers; // the oldest ones are lost

  *bytes_read = 0;
  if (i2s.read == i2s.filled) return ESP_ERR_TIMEOUT;
  memcpy(data, i2s.data[i2s.read++ % i2s.buffers], size);
  *bytes_read = size;
  return ESP_OK;
}

// ==== SPI and display

static struct {
  double clock;
  esp_lcd_panel_io_color_trans_done_cb_t done;
  double end; // of the transfer in progress
  bool busy, last;
  int gap_x, gap_y;
} lcd;

esp_err_t spi_bus_initialize(spi_host_device_t host, const spi_bus_config_t *config, int dma) {
  (void)host, (void)dma;
  require(config->sclk_io_num == LCD_CLOCK_PIN && config->mosi_io_num == LCD_DATA_PIN);
  return ESP_OK;
}

esp_err_t esp_lcd_new_panel_io_spi(esp_lcd_spi_bus_handle_t bus, const esp_lcd_panel_io_spi_config_t *config, esp_lcd_panel_io_handle_t *io) {
  (void)bus;
  require(config->pclk_hz > 0 && 48000000 % config->pclk_hz == 0); // otherwise the real clock is another one
  lcd.clock = config->pclk_hz;
  lcd.done = config->on_color_trans_done;
  *io = NULL;
  return ESP_OK;
}

esp_err_t esp_lcd_new_panel_st7789(esp_lcd_panel_io_handle_t io, const esp_lcd_panel_dev_config_t *config, esp_lcd_panel_handle_t *panel) {
  (void)io;
  require(config->bits_per_pixel == 16 && config->rgb_ele_order == LCD_RGB_ELEMENT_ORDER_RGB);
  *panel = NULL;
  return ESP_OK;
}

esp_err_t esp_lcd_panel_reset(esp_lcd_panel_handle_t p) { (void)p; st7789 = (st7789_t){.backlight = st7789.backlight}; return ESP_OK; }
esp_err_t esp_lcd_panel_init(esp_lcd_panel_handle_t p) { (void)p; now += 0.12; return ESP_OK; } // exit from sleep
esp_err_t esp_lcd_panel_invert_color(esp_lcd_panel_handle_t p, bool v) { (void)p; st7789.inverted = v; return ESP_OK; }
esp_err_t esp_lcd_panel_swap_xy(esp_lcd_panel_handle_t p, bool v) { (void)p; st7789.swap_xy = v; return ESP_OK; }
esp_err_t esp_lcd_panel_mirror(esp_lcd_panel_handle_t p, bool x, bool y) { (void)p; st7789.mirror_x = x; st7789.mirror_y = y; return ESP_OK; }
esp_err_t esp_lcd_panel_set_gap(esp_lcd_panel_handle_t p, int x, int y) { (void)p; lcd.gap_x = x; lcd.gap_y = y; return ESP_OK; }
esp_err_t esp_lcd_panel_disp_on_off(esp_lcd_panel_handle_t p, bool v) { (void)p; st7789.on = v; return ESP_OK; }

esp_err_t esp_lcd_panel_draw_bitmap(esp_lcd_panel_handle_t p, int x0, int y0, int x1, int y1, const void *data) {
  (void)p;
  require(!lcd.busy);
  if (y0 == 0) now += COMPUTE_TIME;
  st7789_write(x0 + lcd.gap_x, y0 + lcd.gap_y, x1 + lcd.gap_x, y1 + lcd.gap_y, data);
  lcd.end = now + (x1 - x0) * (y1 - y0) * 16 / lcd.clock;
  lcd.last = y1 == SCREEN_HEIGHT;
  lcd.busy = true;
  return ESP_OK;
}

// ==== FreeRTOS and GPIO

static bool given = false;
SemaphoreHandle_t xSemaphoreCreateBinary(void) { return (SemaphoreHandle_t)&given; }

BaseType_t xSemaphoreGiveFromISR(SemaphoreHandle_t semaphore, BaseType_t *woken) {
  (void)semaphore;
  given = true;
  *woken = pdTRUE;
  return pdTRUE;
}

BaseType_t xSemaphoreTake(SemaphoreHandle_t semaphore, TickType_t ticks) {
  (void)semaphore, (void)ticks;
  if (lcd.busy) { // the end of the transfer is the only interrupt
    now = lcd.end;
    lcd.busy = false;
    lcd.done(NULL, NULL, NULL);
    if (lcd.last) {
      static uint16_t image[SCREEN_PIXELS];
      st7789_look(image);
      host_show(image);
    }
  }
  require(given);
  given = false;
  return pdTRUE;
}

esp_err_t gpio_config(const gpio_config_t *config) {
  require(config->pin_bit_mask == 1ULL << LCD_BACKLIGHT_PIN && config->mode == GPIO_MODE_OUTPUT);
  return ESP_OK;
}

esp_err_t gpio_set_level(gpio_num_t pin, uint32_t level) {
  require(pin == LCD_BACKLIGHT_PIN);
  st7789.backlight = level;
  return ESP_OK;
}

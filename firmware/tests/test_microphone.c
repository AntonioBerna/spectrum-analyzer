// Microphone driver on a fake ESP-IDF: configuration, and only fresh data returned
#include "drivers/microphone.h"
#include "esp_fakes.h"
#include "test.h"

static bool initialized, enabled;
static int stale;  // blocks already in the queue
static int blocks; // blocks read so far

esp_err_t i2s_new_channel(const i2s_chan_config_t *config, i2s_chan_handle_t *tx, i2s_chan_handle_t *rx) {
  CHECK(config->role == I2S_ROLE_MASTER); // the SoC gives the clock
  CHECK(!tx && rx);
  CHECK(config->dma_desc_num >= 2);
  CHECK(config->dma_frame_num * sizeof(uint16_t) <= 4092); // limit of a DMA descriptor
  *rx = NULL;
  return ESP_OK;
}

esp_err_t i2s_channel_init_pdm_rx_mode(i2s_chan_handle_t channel, const i2s_pdm_rx_config_t *config) {
  (void)channel;
  CHECK(config->clk_cfg.sample_rate_hz == SAMPLE_RATE * PDM_OVERSAMPLING);
  CHECK(96000000 % (config->clk_cfg.sample_rate_hz * 16) == 0); // a fractional divider would add jitter to the clock
  CHECK(config->clk_cfg.sample_rate_hz >= 1200000 && config->clk_cfg.sample_rate_hz <= 3300000); // IM69D128S
  CHECK(config->slot_cfg.data_fmt == I2S_PDM_DATA_FMT_RAW); // no hardware converter in the ESP32-H2
  CHECK(config->slot_cfg.data_bit_width == I2S_DATA_BIT_WIDTH_16BIT);
  CHECK(config->slot_cfg.slot_mode == I2S_SLOT_MODE_MONO);
  CHECK(config->gpio_cfg.clk == PDM_CLOCK_PIN && config->gpio_cfg.din == PDM_DATA_PIN);
  initialized = true;
  return ESP_OK;
}

esp_err_t i2s_channel_enable(i2s_chan_handle_t channel) {
  (void)channel;
  CHECK(initialized);
  enabled = true;
  return ESP_OK;
}

esp_err_t i2s_channel_read(i2s_chan_handle_t channel, void *data, size_t size, size_t *bytes_read, uint32_t timeout_ms) {
  (void)channel;
  CHECK(enabled);
  CHECK(size == PDM_WORDS * sizeof(uint16_t));
  if (stale == 0 && timeout_ms == 0) {
    *bytes_read = 0;
    return ESP_ERR_TIMEOUT;
  }
  if (stale > 0) --stale;
  ++blocks;
  for (int i = 0; i < PDM_WORDS; ++i) ((uint16_t *)data)[i] = blocks;
  *bytes_read = size;
  return ESP_OK;
}

static void test_init(void) {
  microphone_init();
  CHECK(enabled);
}

static void test_read_drops_old_data(void) {
  static uint16_t pdm[PDM_WORDS];
  for (int queued = 0; queued < 5; ++queued) {
    stale = queued;
    blocks = 0;
    microphone_read(pdm);
    CHECK(blocks == queued + 1);
    for (int i = 0; i < PDM_WORDS; ++i) CHECK(pdm[i] == queued + 1);
  }
}

int main(void) {
  RUN(test_init);
  RUN(test_read_drops_old_data);
}

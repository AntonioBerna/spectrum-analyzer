#include "drivers/microphone.h"

#include "driver/i2s_pdm.h"
#include "freertos/FreeRTOS.h"

static i2s_chan_handle_t channel;

void microphone_init(void) {
  i2s_chan_config_t channel_config = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
  channel_config.dma_desc_num = 4;
  channel_config.dma_frame_num = PDM_WORDS;
  ESP_ERROR_CHECK(i2s_new_channel(&channel_config, NULL, &channel));

  // The ESP32-H2 has no PDM to PCM converter: the raw bits are filtered in pdm.c
  i2s_pdm_rx_config_t config = {
    .clk_cfg = I2S_PDM_RX_CLK_DEFAULT_CONFIG(PDM_CLOCK),
    .slot_cfg = I2S_PDM_RX_SLOT_RAW_FMT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO),
    .gpio_cfg = {
      .clk = PDM_CLOCK_PIN,
      .din = PDM_DATA_PIN,
    },
  };
  ESP_ERROR_CHECK(i2s_channel_init_pdm_rx_mode(channel, &config));
  ESP_ERROR_CHECK(i2s_channel_enable(channel));
}

void microphone_read(uint16_t pdm[PDM_WORDS]) {
  const size_t bytes = PDM_WORDS * sizeof(pdm[0]);
  size_t bytes_read;

  // Drop what was captured while drawing, which may have gaps: what follows is consecutive
  while (i2s_channel_read(channel, pdm, bytes, &bytes_read, 0) == ESP_OK) {
  }
  ESP_ERROR_CHECK(i2s_channel_read(channel, pdm, bytes, &bytes_read, portMAX_DELAY));
}

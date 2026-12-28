#include "microphone.h"

#include "esp_adc/adc_continuous.h"

constexpr uint32_t FRAME_SIZE = SAMPLES * SOC_ADC_DIGI_RESULT_BYTES;

static adc_continuous_handle_t adc;

void microphoneInit(void) {
  adc_continuous_handle_cfg_t handleConfig = {};
  handleConfig.max_store_buf_size = 4 * FRAME_SIZE;
  handleConfig.conv_frame_size = FRAME_SIZE;
  ESP_ERROR_CHECK(adc_continuous_new_handle(&handleConfig, &adc));

  adc_unit_t unit;
  adc_channel_t channel;
  ESP_ERROR_CHECK(adc_continuous_io_to_channel(AUDIO_IN_PIN, &unit, &channel));

  adc_digi_pattern_config_t pattern = {};
  pattern.atten = ADC_ATTEN_DB_12;
  pattern.channel = channel;
  pattern.unit = unit;
  pattern.bit_width = ADC_RESOLUTION;

  adc_continuous_config_t config = {};
  config.pattern_num = 1;
  config.adc_pattern = &pattern;
  config.sample_freq_hz = SAMPLE_RATE;
  config.conv_mode = ADC_CONV_SINGLE_UNIT_1;
  ESP_ERROR_CHECK(adc_continuous_config(adc, &config));
  ESP_ERROR_CHECK(adc_continuous_start(adc));
}

void microphoneRead(uint16_t samples[SAMPLES]) {
  static adc_digi_output_data_t frame[SAMPLES];
  uint32_t size = 0;

  // Drop what was captured while drawing: the driver queues whole frames, so the next one has no gaps
  ESP_ERROR_CHECK(adc_continuous_flush_pool(adc));
  ESP_ERROR_CHECK(adc_continuous_read(adc, reinterpret_cast<uint8_t *>(frame), FRAME_SIZE, &size, ADC_MAX_DELAY));
  assert(size == FRAME_SIZE);

  for (uint16_t i = 0; i < SAMPLES; ++i) {
    // The ESP32 ADC goes through I2S DMA, which stores 16-bit mono samples swapped in pairs
    samples[i] = frame[i ^ 1].type1.data;
  }
}

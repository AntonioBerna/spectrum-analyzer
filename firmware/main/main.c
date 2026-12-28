#include "dsp/fft.h"
#include "dsp/pdm.h"
#include "drivers/display.h"
#include "drivers/microphone.h"
#include "ui/bars.h"

void app_main(void) {
  static uint16_t pdm[PDM_WORDS];
  static fft_t fft;
  static uint16_t framebuffer[SCREEN_PIXELS];

  display_init();
  pdm_init();
  fft_init();
  microphone_init();

  for (;;) {
    // Acquisition of audio samples
    microphone_read(pdm);
    pdm_to_samples(pdm, fft.re);
    for (int i = 0; i < SAMPLES; ++i) {
      fft.im[i] = 0.0;
    }

    // Real-Time FFT
    fft_remove_dc(&fft);
    fft_apply_window(&fft);
    fft_compute(&fft);
    fft_to_magnitudes(&fft);

    bars_draw(fft.re, framebuffer);
    display_show(framebuffer);
  }
}

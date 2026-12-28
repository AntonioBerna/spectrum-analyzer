#include "display.h"
#include "fft.h"
#include "microphone.h"

static EngineFFT engine;

extern "C" void app_main(void) {
  static uint16_t samples[SAMPLES];
  static uint8_t framebuffer[FRAMEBUFFER_SIZE];

  displayInit();
  microphoneInit();

  for (;;) {
    // Acquisition of audio samples
    microphoneRead(samples);
    for (uint16_t i = 0; i < SAMPLES; ++i) {
      engine.re[i] = samples[i] / ((1 << ADC_RESOLUTION) - 1.0); // from 0 to 1
      engine.im[i] = 0.0;
    }

    // Real-Time FFT
    engine.removeDC();
    engine.windowing();
    engine.fft();
    engine.drawBigBars(framebuffer);
    displayShow(framebuffer);
  }
}

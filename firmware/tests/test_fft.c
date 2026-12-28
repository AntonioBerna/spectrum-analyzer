// FFT steps, against their definitions and a direct DFT
#include "dsp/fft.h"
#include "test.h"

#include <string.h>

static fft_t fft;

static double noise(void) {
  static uint32_t state = 1;
  state = state * 1664525 + 1013904223;
  return state / 2147483648.0 - 1.0;
}

static void test_matches_direct_dft(void) {
  static fft_t input;
  for (int i = 0; i < SAMPLES; ++i) {
    input.re[i] = noise();
    input.im[i] = noise();
  }
  fft = input;
  fft_compute(&fft);
  for (int k = 0; k < SAMPLES; ++k) {
    double re = 0.0, im = 0.0;
    for (int i = 0; i < SAMPLES; ++i) {
      double c = cos(2.0 * M_PI * k * i / SAMPLES), s = -sin(2.0 * M_PI * k * i / SAMPLES);
      re += input.re[i] * c - input.im[i] * s;
      im += input.re[i] * s + input.im[i] * c;
    }
    CHECK_NEAR(fft.re[k], re, 1e-9);
    CHECK_NEAR(fft.im[k], im, 1e-9);
  }
}

static void test_impulse_is_flat(void) {
  memset(&fft, 0, sizeof(fft));
  fft.re[0] = 1.0;
  fft_compute(&fft);
  fft_to_magnitudes(&fft);
  for (int k = 0; k < SAMPLES; ++k) CHECK_NEAR(fft.re[k], 1.0, 1e-12);
}

static void test_every_tone_falls_in_its_bin(void) {
  for (int bin = 1; bin < SAMPLES / 2; ++bin) {
    for (int i = 0; i < SAMPLES; ++i) {
      fft.re[i] = sin(2.0 * M_PI * bin * i / SAMPLES + 0.7);
      fft.im[i] = 0.0;
    }
    fft_compute(&fft);
    fft_to_magnitudes(&fft);
    for (int k = 0; k < SAMPLES; ++k) {
      CHECK_NEAR(fft.re[k], k == bin || k == SAMPLES - bin ? SAMPLES / 2 : 0.0, 1e-9);
    }
  }
}

static void test_windowed_full_scale_tone(void) {
  // The bars take SAMPLES / 4 as 0 dB: this is where it comes from
  for (int i = 0; i < SAMPLES; ++i) {
    fft.re[i] = sin(2.0 * M_PI * 20 * i / SAMPLES);
    fft.im[i] = 0.0;
  }
  fft_apply_window(&fft);
  fft_compute(&fft);
  fft_to_magnitudes(&fft);
  CHECK_NEAR(fft.re[20] / (SAMPLES / 4), 1.0, 0.01);
  CHECK(fft.re[23] < fft.re[20] / 100); // leakage: over 40 dB less three bins away
}

static void test_remove_dc(void) {
  // An offset under tones between two bins, with a different phase in each block: the first bar must stay low
  for (int block = 0; block < 1000; ++block) {
    for (int i = 0; i < SAMPLES; ++i) {
      fft.re[i] = 0.1 + sin(2.0 * M_PI * 30.5 * i / SAMPLES + block);
      fft.im[i] = 0.0;
    }
    fft_remove_dc(&fft);
    fft_apply_window(&fft);
    fft_compute(&fft);
    fft_to_magnitudes(&fft);
    if (block >= 500) CHECK(fft.re[1] < SAMPLES / 4 * 0.001); // 60 dB below the tone
  }
}

static void test_remove_dc_keeps_the_lowest_tone(void) {
  for (int block = 0; block < 1000; ++block) {
    for (int i = 0; i < SAMPLES; ++i) {
      fft.re[i] = sin(2.0 * M_PI * i / SAMPLES + block);
      fft.im[i] = 0.0;
    }
    fft_remove_dc(&fft);
    fft_apply_window(&fft);
    fft_compute(&fft);
    fft_to_magnitudes(&fft);
    if (block >= 500) CHECK_NEAR(fft.re[1] / (SAMPLES / 4), 1.0, 0.03);
  }
}

static void test_window_is_hann(void) {
  for (int i = 0; i < SAMPLES; ++i) fft.re[i] = 1.0;
  fft_apply_window(&fft);
  for (int i = 0; i < SAMPLES; ++i) {
    double s = sin(M_PI * i / (SAMPLES - 1));
    CHECK_NEAR(fft.re[i], s * s, 1e-12);
  }
}

static void test_magnitudes(void) {
  memset(&fft, 0, sizeof(fft));
  fft.re[0] = 3.0;
  fft.im[0] = -4.0;
  fft.re[SAMPLES - 1] = -2.0;
  fft_to_magnitudes(&fft);
  CHECK_NEAR(fft.re[0], 5.0, 1e-12);
  CHECK_NEAR(fft.re[1], 0.0, 1e-12);
  CHECK_NEAR(fft.re[SAMPLES - 1], 2.0, 1e-12);
}

int main(void) {
  fft_init();
  RUN(test_matches_direct_dft);
  RUN(test_impulse_is_flat);
  RUN(test_every_tone_falls_in_its_bin);
  RUN(test_windowed_full_scale_tone);
  RUN(test_remove_dc);
  RUN(test_remove_dc_keeps_the_lowest_tone);
  RUN(test_window_is_hann);
  RUN(test_magnitudes);
}

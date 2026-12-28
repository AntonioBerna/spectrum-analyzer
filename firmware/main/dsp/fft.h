#pragma once

#include "settings.h"

typedef struct {
  double re[SAMPLES];
  double im[SAMPLES];
} fft_t;

void fft_init(void);
void fft_remove_dc(fft_t *fft);
void fft_apply_window(fft_t *fft); // only Hann Window type
void fft_compute(fft_t *fft);      // only forward direction

// Replaces the real part with the magnitude of each bin
void fft_to_magnitudes(fft_t *fft);

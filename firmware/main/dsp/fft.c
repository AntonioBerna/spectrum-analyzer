#include "dsp/fft.h"

#include <math.h>

static double window[SAMPLES];

void fft_init(void) {
  // Hann Window, see conventions: https://en.wikipedia.org/wiki/Window_function#Examples_of_window_functions
  for (uint16_t i = 0; i < SAMPLES; ++i) {
    window[i] = 0.5 * (1.0 - cos(2.0 * M_PI * i / (SAMPLES - 1.0)));
  }
}

void fft_remove_dc(fft_t *fft) {
  // The offset of the microphone is constant, so it is averaged over many blocks: the mean of a single
  // block also depends on the sound, and subtracting it would light the first bar
  static double offset = 0.0;
  static uint16_t blocks = 0;
  double mean = 0.0;
  for (uint16_t i = 0; i < SAMPLES; ++i) {
    mean += fft->re[i];
  }
  mean /= SAMPLES;
  if (blocks < 64) ++blocks;
  offset += (mean - offset) / blocks;
  for (uint16_t i = 0; i < SAMPLES; ++i) {
    fft->re[i] -= offset;
  }
}

void fft_apply_window(fft_t *fft) {
  for (uint16_t i = 0; i < SAMPLES; ++i) {
    fft->re[i] *= window[i];
  }
}

static void swap(double *x, double *y) {
  double temp = *x;
  *x = *y;
  *y = temp;
}

void fft_compute(fft_t *fft) {
  // Bit Reversal Algorithm
  uint16_t j = 0;
  for (uint16_t i = 0; i < (SAMPLES - 1); ++i) {
    if (i < j) {
      swap(&fft->re[i], &fft->re[j]);
      swap(&fft->im[i], &fft->im[j]);
    }
    uint16_t k = SAMPLES >> 1;
    while (k <= j) {
      j -= k;
      k >>= 1;
    }
    j += k;
  }

  // Compute the FFT with Cooley–Tukey Algorithm

  // W_l = (re_W_l + j * im_W_l)
  double re_W_l = -1.0;
  double im_W_l = 0.0;

  // Size of the next sub-DFT doubles at each iteration.
  // After log2(samples) iterations, `next_size` will be equal to `SAMPLES`.
  uint16_t next_size = 1;

  while (next_size < SAMPLES) {
    // Size of the current sub-DFT (curr_size) for this FFT level.
    uint16_t curr_size = next_size;
    next_size <<= 1;

    // Twiddle Factor: W_{N}^{k} = exp(-j * (2 * pi * k) / N)
    // This is initialized for each sub-DFT computation and updated iteratively.
    double re_W = 1.0;
    double im_W = 0.0;

    for (j = 0; j < curr_size; ++j) { // foreach sub-DFT
      for (uint16_t k = j; k < SAMPLES; k += next_size) { // Butterfly Operations
        uint16_t i = k + curr_size; // i = k + N / 2

        // Butterfly Operations: Combine results from smaller sub-DFTs
        // to form larger sub-DFTs, using the twiddle factor W_{N}^{k}.
        //
        // W_{N}^{k} * O_k = (a + j * b) * (c + j * d)
        //                 = (a * c - b * d) + j * (a * d + b * c)
        //                 = re_temp + j * im_temp
        double re_temp = re_W * fft->re[i] - im_W * fft->im[i];
        double im_temp = re_W * fft->im[i] + im_W * fft->re[i];

        // X_{k + N / 2} = E_k - W_{N}^{k} * O_k
        // => X_i = E_k - (re_temp + j * im_temp)
        // => Re[X_i] = Re[E_k] - re_temp
        // => Im[X_i] = Im[E_k] - im_temp
        fft->re[i] = fft->re[k] - re_temp;
        fft->im[i] = fft->im[k] - im_temp;

        // X_k = E_k + W_{N}^{k} * O_k
        fft->re[k] += re_temp;
        fft->im[k] += im_temp;
      }

      // Update the twiddle factor W_{N}^{k} to
      // W_{N}^{k + 1} for the next iteration.
      //
      // This is done by multiplying the current
      // twiddle factor W_{N}^{k} with W_{N}^{1}.
      double temp = re_W * re_W_l - im_W * im_W_l;
      im_W = re_W * im_W_l + im_W * re_W_l;
      re_W = temp;
    }

    // Update the base twiddle factor W_l for the next FFT level.
    // This involves calculating the square root of the current twiddle factor.
    im_W_l = -sqrt((1.0 - re_W_l) / 2.0);
    re_W_l = sqrt((1.0 + re_W_l) / 2.0);
  }
}

void fft_to_magnitudes(fft_t *fft) {
  for (uint16_t i = 0; i < SAMPLES; ++i) {
    fft->re[i] = sqrt(fft->re[i] * fft->re[i] + fft->im[i] * fft->im[i]);
  }
}

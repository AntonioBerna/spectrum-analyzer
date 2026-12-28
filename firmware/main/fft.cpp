#include "fft.h"

#include <math.h>
#include <string.h>

EngineFFT::EngineFFT(void) {
  this->levels = log2(SAMPLES);
}

void EngineFFT::removeDC(void) {
  double mean = 0.0;
  for (uint16_t i = 0; i < SAMPLES; ++i) {
    mean += this->re[i];
  }
  mean /= SAMPLES;
  for (uint16_t i = 0; i < SAMPLES; ++i) {
    this->re[i] -= mean;
  }
}

void EngineFFT::windowing(void) {
  // See conventions: https://en.wikipedia.org/wiki/Window_function#Examples_of_window_functions
  double samplesMinusOne = SAMPLES - 1.0;
  for (uint16_t i = 0; i < (SAMPLES >> 1); ++i) {
    double ratio = i / samplesMinusOne;

    // Hann Window factor
    double weighingFactor = 0.5 * (1.0 - cos(2.0 * M_PI * ratio));

    // Applying Hann Window to samples
    this->re[i] *= weighingFactor;
    this->re[SAMPLES - (i + 1)] *= weighingFactor;
  }
}

void EngineFFT::swap(double *x, double *y) {
  double temp = *x;
  *x = *y;
  *y = temp;
}

void EngineFFT::fft(void) {
  // Bit Reversal Algorithm
  uint16_t j = 0;
  for (uint16_t i = 0; i < (SAMPLES - 1); ++i) {
    if (i < j) this->swap(&this->re[i], &this->re[j]);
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
  
  for (uint8_t l = 0; l < this->levels; ++l) { // levels = log2(samples)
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
        double re_temp = re_W * this->re[i] - im_W * this->im[i];
        double im_temp = re_W * this->im[i] + im_W * this->re[i];
        
        // X_{k + N / 2} = E_k - W_{N}^{k} * O_k
        // => X_i = E_k - (re_temp + j * im_temp)
        // => Re[X_i] = Re[E_k] - re_temp
        // => Im[X_i] = Im[E_k] - im_temp
        this->re[i] = this->re[k] - re_temp;
        this->im[i] = this->im[k] - im_temp;
        
        // X_k = E_k + W_{N}^{k} * O_k
        this->re[k] += re_temp;
        this->im[k] += im_temp;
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

void EngineFFT::createMagnitudes(void) {
  for (uint16_t i = 0; i < SAMPLES; ++i) {
    this->re[i] = sqrt(this->re[i] * this->re[i] + this->im[i] * this->im[i]);
  }
}

void EngineFFT::drawBigBars(uint8_t framebuffer[FRAMEBUFFER_SIZE]) {
  // The bars cover all the bins from 0 to the Nyquist frequency
  constexpr int BARS = SCREEN_WIDTH / (BAR_WIDTH + BAR_SPACING);
  constexpr int BINS_PER_BAR = SAMPLES / 2 / BARS;
  static_assert(BINS_PER_BAR * BARS == SAMPLES / 2, "the bars must split the spectrum evenly");

  this->createMagnitudes();

  // Level of the loudest bin of each bar, in dB relative to a full-scale sine wave,
  // whose magnitude is SAMPLES / 8: amplitude 1 / 2, Hann Window gain 1 / 2, half of the spectrum
  double level[BARS];
  double top = MIN_TOP_LEVEL;
  for (int bar = 0; bar < BARS; ++bar) {
    double magnitude = 1e-9; // avoids log10(0)
    for (int bin = bar * BINS_PER_BAR; bin < (bar + 1) * BINS_PER_BAR; ++bin) {
      magnitude = fmax(magnitude, this->re[bin]);
    }
    level[bar] = 20.0 * log10(magnitude / (SAMPLES / 8));
    top = fmax(top, level[bar]);
  }

  memset(framebuffer, 0, FRAMEBUFFER_SIZE);

  for (int bar = 0; bar < BARS; ++bar) {
    int barHeight = fmax(0.0, 1.0 + (level[bar] - top) / LEVEL_RANGE) * SCREEN_HEIGHT;

    int x = bar * (BAR_WIDTH + BAR_SPACING);
    for (int y = SCREEN_HEIGHT - barHeight; y < SCREEN_HEIGHT; ++y) {
      for (int column = x; column < x + BAR_WIDTH; ++column) {
        framebuffer[y / 8 * SCREEN_WIDTH + column] |= 1 << (y % 8);
      }
    }
  }
}

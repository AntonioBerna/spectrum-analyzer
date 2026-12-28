// The emulated microphone, read through the PDM filter of the firmware, against the numbers of its datasheet
#include "dsp/pdm.h"
#include "host.h"
#include "im69d128s.h"
#include "test.h"

#include <string.h>

#define LENGTH 8192 // audio samples of each measurement
#define BIN ((double)SAMPLE_RATE / LENGTH)

static double level, frequency; // of the sound: dB SPL and Hz
static double output[LENGTH], power[LENGTH / 2]; // power of each bin, 1 for a full-scale sine wave

void host_read_sound(double *pressure, int count) {
  static double phase = 0.0;
  for (int i = 0; i < count; ++i) {
    pressure[i] = sqrt(2.0) * pow(10.0, (level - 94.0) / 20.0) * sin(phase);
    phase += 2.0 * M_PI * frequency / SOUND_RATE;
  }
}

static void measure(double sound_level, double sound_frequency) {
  static uint16_t pdm[PDM_WORDS];
  const int step = SAMPLES * PDM_OVERSAMPLING / 16; // the blocks overlap by the length of the filter
  level = sound_level;
  frequency = sound_frequency;
  for (int block = -40; block < LENGTH / SAMPLES; ++block) { // the first ones let the filters settle
    memmove(pdm, pdm + step, (PDM_WORDS - step) * sizeof(pdm[0]));
    im69d128s_read(pdm + PDM_WORDS - step, step, PDM_CLOCK);
    double samples[SAMPLES];
    pdm_to_samples(pdm, samples);
    if (block >= 0) memcpy(output + block * SAMPLES, samples, sizeof(samples));
  }
  for (int k = 0; k < LENGTH / 2; ++k) {
    double re = 0.0, im = 0.0, c = 1.0, s = 0.0;
    const double step_c = cos(2.0 * M_PI * k / LENGTH), step_s = sin(2.0 * M_PI * k / LENGTH);
    for (int i = 0; i < LENGTH; ++i) {
      double windowed = output[i] * (0.5 - 0.5 * cos(2.0 * M_PI * i / LENGTH));
      re += windowed * c;
      im += windowed * s;
      double next = c * step_c - s * step_s;
      s = s * step_c + c * step_s;
      c = next;
    }
    power[k] = (re * re + im * im) / ((LENGTH / 4.0) * (LENGTH / 4.0)) / 1.5; // 1.5: noise bandwidth of the window
  }
}

static double sum(double from, double to) {
  double total = 0.0;
  for (int k = from / BIN; k <= to / BIN; ++k) total += power[k];
  return 10.0 * log10(total);
}

static double a_weighting(double f) {
  double f2 = f * f;
  return 1.2589 * 12194.0 * 12194.0 * f2 * f2 /
         ((f2 + 20.6 * 20.6) * sqrt((f2 + 107.7 * 107.7) * (f2 + 737.9 * 737.9)) * (f2 + 12194.0 * 12194.0));
}

static void test_sensitivity(void) {
  measure(94.0, 1000.0);
  CHECK_NEAR(sum(900, 1100), -37.0, 0.3);
}

static void test_low_frequency_roll_off(void) {
  measure(94.0, 30.0);
  CHECK_NEAR(sum(15, 60), -40.0, 0.5);
}

static void test_signal_to_noise_ratio(void) {
  measure(-100.0, 1000.0);
  double noise = 0.0;
  for (int k = 20 / BIN; k <= 20000 / BIN; ++k) noise += power[k] * pow(a_weighting(k * BIN), 2.0);
  CHECK_NEAR(-37.0 - 10.0 * log10(noise), 69.0, 0.5);
}

static void test_acoustic_overload_point(void) {
  double distortion[2];
  for (int i = 0; i < 2; ++i) {
    measure(i ? 128.0 : 120.0, 1000.0);
    distortion[i] = pow(10.0, (sum(1900, 10100) - sum(900, 1100)) / 20.0);
  }
  CHECK(distortion[0] < 0.01);
  CHECK_NEAR(distortion[1], 0.10, 0.03);
}

static void test_recovers_from_an_overload(void) {
  measure(150.0, 100.0);
  test_sensitivity();
}

int main(void) {
  pdm_init();
  RUN(test_sensitivity);
  RUN(test_low_frequency_roll_off);
  RUN(test_signal_to_noise_ratio);
  RUN(test_acoustic_overload_point);
  RUN(test_recovers_from_an_overload);
}

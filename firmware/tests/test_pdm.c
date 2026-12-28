// PDM decimation filter: levels, bit order, time window, frequency response
#include "dsp/pdm.h"
#include "test.h"

#include <string.h>

static uint16_t pdm[PDM_WORDS];
static double samples[SAMPLES];

static void fill(uint16_t word) {
  for (int i = 0; i < PDM_WORDS; ++i) pdm[i] = word;
  pdm_to_samples(pdm, samples);
}

// Weight of a bit in a sample, from how much the sample changes when the bit goes from 0 to 1
static double weight(int sample, int bit) {
  fill(0);
  double before = samples[sample];
  pdm[bit / 16] |= 0x8000 >> bit % 16; // most significant bit first
  pdm_to_samples(pdm, samples);
  return (samples[sample] - before) / 2.0;
}

static void test_constant_levels(void) {
  fill(0xFFFF);
  for (int i = 0; i < SAMPLES; ++i) CHECK_NEAR(samples[i], 1.0, 1e-4);
  fill(0x0000);
  for (int i = 0; i < SAMPLES; ++i) CHECK_NEAR(samples[i], -1.0, 1e-4);
  fill(0xAAAA);
  for (int i = 0; i < SAMPLES; ++i) CHECK_NEAR(samples[i], 0.0, 1e-4);
  fill(0xEEEE); // three 1 out of four bits
  for (int i = 0; i < SAMPLES; ++i) CHECK_NEAR(samples[i], 0.5, 1e-4);
}

static void test_filter_is_symmetric_and_peaks_in_the_middle(void) {
  for (int i = 0; i < PDM_TAPS / 2; ++i) CHECK_NEAR(weight(0, i), weight(0, PDM_TAPS - 1 - i), 1e-7);
  // Rises within a 16-bit word: fails if the bits are taken in the wrong order
  for (int i = PDM_TAPS / 2 - 15; i < PDM_TAPS / 2; ++i) CHECK(weight(0, i) > weight(0, i - 1));
}

static void test_each_sample_sees_its_own_window(void) {
  const int middle = PDM_TAPS / 2;
  const double peak = weight(0, middle);
  const int checked[] = {1, 2, 100, SAMPLES - 1};
  for (int i = 0; i < 4; ++i) {
    int n = checked[i];
    CHECK_NEAR(weight(n, n * PDM_OVERSAMPLING + middle), peak, 1e-9);
    CHECK_NEAR(weight(n, n * PDM_OVERSAMPLING - 1), 0.0, 1e-12); // just before the window
  }
  CHECK_NEAR(weight(0, PDM_TAPS), 0.0, 1e-12); // just after the window
}

static void test_block_has_the_exact_length(void) {
  CHECK(PDM_WORDS * 16 == (SAMPLES - 1) * PDM_OVERSAMPLING + PDM_TAPS);
}

static void test_no_overflow_in_the_worst_case(void) {
  // Each bit has the sign of its weight: the largest sum the filter can reach
  double taps[PDM_TAPS], expected = 0.0;
  for (int i = 0; i < PDM_TAPS; ++i) {
    taps[i] = weight(0, i);
    expected += fabs(taps[i]);
  }
  memset(pdm, 0, sizeof(pdm));
  for (int i = 0; i < PDM_TAPS; ++i) {
    if (taps[i] > 0) pdm[i / 16] |= 0x8000 >> i % 16;
  }
  pdm_to_samples(pdm, samples);
  CHECK_NEAR(samples[0], expected, 1e-4);
}

static void test_frequency_response(void) {
  double taps[PDM_TAPS];
  for (int i = 0; i < PDM_TAPS; ++i) taps[i] = weight(0, i);

  const double pdm_rate = (double)SAMPLE_RATE * PDM_OVERSAMPLING;
  for (double frequency = 0.0; frequency < pdm_rate / 2; frequency += 250.0) {
    double re = 0.0, im = 0.0;
    for (int i = 0; i < PDM_TAPS; ++i) {
      re += taps[i] * cos(2.0 * M_PI * frequency / pdm_rate * i);
      im += taps[i] * sin(2.0 * M_PI * frequency / pdm_rate * i);
    }
    double gain = 20.0 * log10(hypot(re, im) + 1e-12);
    if (frequency <= SAMPLE_RATE / 4.0) CHECK(gain > -1.0 && gain < 0.1); // drawn by the bars
    if (frequency >= SAMPLE_RATE * 3 / 4.0) CHECK(gain < -65.0);         // would fold back onto them
  }
}

int main(void) {
  pdm_init();
  RUN(test_constant_levels);
  RUN(test_filter_is_symmetric_and_peaks_in_the_middle);
  RUN(test_each_sample_sees_its_own_window);
  RUN(test_block_has_the_exact_length);
  RUN(test_no_overflow_in_the_worst_case);
  RUN(test_frequency_response);
}

#include "dsp/pdm.h"

#include <math.h>

// The microphone shapes its noise above the audio band: the filter must cut it before the decimation,
// otherwise it would fold back onto the spectrum. Only the frequencies up to SAMPLE_RATE / 4 are drawn, and
// only those above SAMPLE_RATE * 3 / 4 fold back there: the filter goes from flat to closed between the two
#define CUTOFF (SAMPLE_RATE / 2.0)
#define FULL_SCALE 16777216.0 // 2^24

// Contribution of each group of 4 bits, for its 16 values: filtering bit by bit would take 22ms per frame
#define GROUPS (PDM_TAPS / 4)
static int32_t table[GROUPS][16];

void pdm_init(void) {
  // Windowed-sinc Low-Pass Filter with Blackman Window
  static double ideal[PDM_TAPS];
  double sum = 0.0;
  for (int i = 0; i < PDM_TAPS; ++i) {
    double t = i - (PDM_TAPS - 1) / 2.0; // never 0, because PDM_TAPS is even
    double phase = 2.0 * M_PI * i / (PDM_TAPS - 1);
    double window = 0.42 - 0.5 * cos(phase) + 0.08 * cos(2.0 * phase);
    ideal[i] = window * sin(2.0 * M_PI * CUTOFF / PDM_CLOCK * t) / t;
    sum += ideal[i];
  }
  for (int group = 0; group < GROUPS; ++group) {
    for (int value = 0; value < 16; ++value) {
      double contribution = 0.0;
      for (int bit = 0; bit < 4; ++bit) { // 1 is +1, 0 is -1
        double tap = ideal[group * 4 + bit];
        contribution += value >> (3 - bit) & 1 ? tap : -tap;
      }
      table[group][value] = lround(contribution / sum * FULL_SCALE);
    }
  }
}

void pdm_to_samples(const uint16_t pdm[PDM_WORDS], double samples[SAMPLES]) {
  for (int n = 0; n < SAMPLES; ++n) {
    const uint16_t *words = &pdm[n * PDM_OVERSAMPLING / 16];
    int32_t sum = 0;
    for (int group = 0; group < GROUPS; group += 4) {
      uint32_t word = words[group / 4];
      sum += table[group][word >> 12] + table[group + 1][word >> 8 & 15] +
             table[group + 2][word >> 4 & 15] + table[group + 3][word & 15];
    }
    samples[n] = sum / FULL_SCALE;
  }
}

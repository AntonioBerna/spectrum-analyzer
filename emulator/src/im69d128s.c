#include "im69d128s.h"

#include <math.h>
#include <stdbool.h>
#include <stdlib.h>

#include "host.h"

// From the datasheet v1.01, at 3.072MHz and with LR to ground. 94 dB SPL are 1 pascal RMS
#define SENSITIVITY (-37.0) // dBFS of a sine wave at 94 dB SPL
#define ROLL_OFF 30.0       // Hz, -3dB
#define DC_OFFSET (-80.0)   // dBFS
// White noise that gives a SNR of 69 dB(A), checked by the tests
#define NOISE (-102.9)      // dBFS, from 0 to SOUND_RATE / 2

// Above this the output is distorted: 10% at 128 dB SPL, the acoustic overload point
#define CLIP 0.55

static double from_db(double level) {
  return pow(10.0, level / 20.0);
}

static double gaussian(void) {
  double u = (rand() + 1.0) / (RAND_MAX + 2.0), v = rand() / (RAND_MAX + 1.0);
  return sqrt(-2.0 * log(u)) * cos(2.0 * M_PI * v);
}

// Membrane and amplifier: from pressure to a signal from -1 to 1
static double next_signal(void) {
  static double pressure[480], low = 0.0;
  static int next = 480;
  if (next == 480) {
    host_read_sound(pressure, 480);
    next = 0;
  }
  double sample = pressure[next++];
  low += (sample - low) * 2.0 * M_PI * ROLL_OFF / SOUND_RATE;
  double signal = (sample - low) * from_db(SENSITIVITY) / sqrt(2.0);
  signal += gaussian() * from_db(NOISE) / sqrt(2.0) + from_db(DC_OFFSET);
  return fmax(-CLIP, fmin(signal, CLIP));
}

// shortcut: Infineon does not publish its modulator; this common fourth-order one has a lower noise
// than the membrane at 3MHz. Below 2MHz compare it with a real microphone before trusting it
static bool modulate(double signal) {
  static double a, b, c, d;
  if (fabs(d) > 100.0) a = b = c = d = 0.0; // unstable after an overload: starts again
  bool bit = d >= 0.0;
  double feedback = bit ? 1.0 : -1.0;
  d += c - 0.6709 * feedback;
  c += b - 0.2494 * feedback;
  b += a - 0.0555 * feedback;
  a += 0.00626 * (signal - feedback);
  return bit;
}

void im69d128s_read(uint16_t *pdm, int words, double clock) {
  static double from = 0.0, to = 0.0, position = 1.0;
  for (int i = 0; i < words * 16; ++i) {
    for (; position >= 1.0; position -= 1.0) {
      from = to;
      to = next_signal();
    }
    pdm[i / 16] = pdm[i / 16] << 1 | modulate(from + (to - from) * position);
    position += SOUND_RATE / clock;
  }
}

#include "ui/bars.h"

#include <math.h>
#include <string.h>

// From 183Hz to 11.7kHz: bin 0 is the DC offset, above 11.7kHz the filter in pdm.c cuts
_Static_assert(BARS == SAMPLES / 4, "the bars must cover the lower half of the spectrum");

// From green at the bottom to red at the top, in RGB565
static uint16_t bar_color(int y) {
  int height = 510 * (SCREEN_HEIGHT - 1 - y) / (SCREEN_HEIGHT - 1);
  int red = height < 255 ? height : 255;
  int green = height < 255 ? 255 : 510 - height;
  return (red >> 3) << 11 | (green >> 2) << 5;
}

void bars_draw(const double magnitudes[SAMPLES], uint16_t framebuffer[SCREEN_PIXELS]) {
  // Level of each bar, in dB relative to a full-scale sine wave,
  // whose magnitude is SAMPLES / 4: Hann Window gain 1 / 2, half of the spectrum
  double level[BARS];
  double top = MIN_TOP_LEVEL;
  for (int bar = 0; bar < BARS; ++bar) {
    double magnitude = fmax(magnitudes[bar + 1], 1e-9); // avoids log10(0)
    level[bar] = 20.0 * log10(magnitude / (SAMPLES / 4));
    top = fmax(top, level[bar]);
  }

  memset(framebuffer, 0, SCREEN_PIXELS * sizeof(framebuffer[0]));

  for (int bar = 0; bar < BARS; ++bar) {
    int bar_height = fmax(0.0, 1.0 + (level[bar] - top) / LEVEL_RANGE) * SCREEN_HEIGHT;

    int x = bar * (BAR_WIDTH + BAR_SPACING);
    for (int y = SCREEN_HEIGHT - bar_height; y < SCREEN_HEIGHT; ++y) {
      for (int column = x; column < x + BAR_WIDTH; ++column) {
        framebuffer[y * SCREEN_WIDTH + column] = bar_color(y);
      }
    }
  }
}

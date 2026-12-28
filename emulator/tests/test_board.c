// The whole firmware, drivers included, on the emulated board: from the sound to what is seen on the display
#include "host.h"
#include "test.h"
#include "ui/bars.h"

#define FRAMES 6 // per signal; the first two may still have the previous sound
#define WARM_UP 100 // images of silence, about 7 seconds, while the firmware learns the offset of the microphone

// Two tones with the same level and different distance, a tone on each bar, a quiet tone,
// a tone halfway between two bars, silence
#define SIGNALS (3 + BARS + 3)
typedef struct {
  int bar[2]; // -1 if absent
  double level; // dB SPL
  double offset; // from the center of the bar, in bars
} signal_t;

static int frame = -WARM_UP;
static long sound_samples = 0;

static signal_t current(void) {
  if (frame < 0) return (signal_t){{-1, -1}, 0, 0};
  int i = frame / FRAMES;
  if (i == 0) return (signal_t){{9, 44}, 94, 0};
  if (i == 1) return (signal_t){{0, BARS - 1}, 94, 0};
  if (i == 2) return (signal_t){{30, 33}, 94, 0};
  if (i < 3 + BARS) return (signal_t){{i - 3, -1}, 100, 0};
  if (i == 3 + BARS) return (signal_t){{20, -1}, 67, 0}; // just above MIN_TOP_LEVEL
  if (i == 4 + BARS) return (signal_t){{30, -1}, 100, 0.5};
  return (signal_t){{-1, -1}, 0, 0};
}

void host_read_sound(double *pressure, int count) {
  signal_t signal = current();
  for (int i = 0; i < count; ++i, ++sound_samples) {
    pressure[i] = 0.0;
    for (int tone = 0; tone < 2; ++tone) {
      if (signal.bar[tone] < 0) continue;
      double frequency = (signal.bar[tone] + 1 + signal.offset) * SAMPLE_RATE / SAMPLES; // bar 0 is bin 1
      pressure[i] += sqrt(2.0) * pow(10.0, (signal.level - 94.0) / 20.0) * sin(2.0 * M_PI * frequency / SOUND_RATE * sound_samples);
    }
  }
}

static void check(const uint16_t image[SCREEN_PIXELS], signal_t signal) {
  for (int bar = 0; bar < BARS; ++bar) {
    int height = 0;
    const uint16_t *bottom = &image[(SCREEN_HEIGHT - 1) * SCREEN_WIDTH + bar * (BAR_WIDTH + BAR_SPACING)];
    while (height < SCREEN_HEIGHT && bottom[-height * SCREEN_WIDTH]) ++height;
    if (height) CHECK(*bottom == 0x07E0); // green: right colors, and image not upside down

    int distance = BARS;
    for (int tone = 0; tone < 2; ++tone) {
      if (signal.bar[tone] >= 0 && abs(bar - signal.bar[tone]) < distance) distance = abs(bar - signal.bar[tone]);
    }
    if (distance == 1) continue; // Hann window leaks into adjacent bins
    if (signal.offset && distance > 0 && distance < 6) continue; // further away only without the window
    // The other bars must be off: also the noise of the microphone, alone or under a quiet tone
    if (distance == 0 ? height < SCREEN_HEIGHT * 9 / 10 : height > 0) {
      printf("FAIL: tones on bars %d and %d, bar %d is %d px high\n", signal.bar[0], signal.bar[1], bar, height);
      exit(EXIT_FAILURE);
    }
  }
}

void host_show(const uint16_t image[SCREEN_PIXELS]) {
  signal_t signal = current();
  if (frame == -WARM_UP) { // the backlight is switched on after the first image
    for (int i = 0; i < SCREEN_PIXELS; ++i) CHECK(image[i] == 0);
  } else if (frame >= 0 && frame % FRAMES >= 2) {
    check(image, signal);
  }
  if (++frame < SIGNALS * FRAMES + 200) return; // app_main() never returns; the last 200 are in silence

  double rate = (frame + WARM_UP) / ((double)sound_samples / SOUND_RATE);
  printf("  ok %d signals, 200 images of silence, %.1f images per second\n", SIGNALS, rate);
  CHECK(rate > 12.0 && rate < 20.0);
  exit(EXIT_SUCCESS);
}

void app_main(void);

int main(void) {
  app_main();
}

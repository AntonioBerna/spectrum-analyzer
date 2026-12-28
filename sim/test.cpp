// Runs app_main() on synthetic signals and checks the bars it draws
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "display.h"
#include "microphone.h"

constexpr int BARS = SCREEN_WIDTH / (BAR_WIDTH + BAR_SPACING);
constexpr int BINS_PER_BAR = SAMPLES / 2 / BARS;
constexpr int LOW_BIN = 10;
constexpr int HIGH_BIN = 50;
constexpr int FRAMES = 200; // per signal, enough for any filter to settle

static int frame = 0;

void displayInit(void) {}
void microphoneInit(void) {}

// First two tones with the same amplitude, then silence
void microphoneRead(uint16_t samples[SAMPLES]) {
  double amplitude = frame < FRAMES ? 500 : 0;
  for (int i = 0; i < SAMPLES; ++i) {
    double t = 2 * M_PI * i / SAMPLES;
    samples[i] = 2048 + amplitude * (sin(LOW_BIN * t) + sin(HIGH_BIN * t));
  }
}

static int barHeight(const uint8_t *framebuffer, int bar) {
  int height = 0;
  for (int page = 0; page < SCREEN_HEIGHT / 8; ++page) {
    height += __builtin_popcount(framebuffer[page * SCREEN_WIDTH + bar * (BAR_WIDTH + BAR_SPACING)]);
  }
  return height;
}

static void check(const uint8_t *framebuffer, bool tones) {
  for (int bar = 0; bar < BARS; ++bar) {
    int height = barHeight(framebuffer, bar);
    bool isTone = bar == LOW_BIN / BINS_PER_BAR || bar == HIGH_BIN / BINS_PER_BAR;
    bool nearTone = abs(bar - LOW_BIN / BINS_PER_BAR) == 1 || abs(bar - HIGH_BIN / BINS_PER_BAR) == 1;
    if (tones && nearTone) continue; // Hann window leaks into adjacent bins
    if (tones && isTone ? height < SCREEN_HEIGHT - 2 : height > 0) {
      printf("FAIL: %s, bar %d is %d px high\n", tones ? "tones" : "silence", bar, height);
      exit(EXIT_FAILURE);
    }
  }
}

void displayShow(const uint8_t framebuffer[FRAMEBUFFER_SIZE]) {
  ++frame;
  if (frame == FRAMES) check(framebuffer, true);
  if (frame == 2 * FRAMES) {
    check(framebuffer, false);
    puts("OK");
    exit(EXIT_SUCCESS);
  }
}

extern "C" void app_main(void);

int main(void) {
  app_main();
}

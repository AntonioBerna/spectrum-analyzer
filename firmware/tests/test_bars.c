// Bars: scale in dB, automatic zoom, geometry, colors
#include "test.h"
#include "ui/bars.h"

#include <string.h>

#define GUARD 0x1234

static double magnitudes[SAMPLES];
static uint16_t memory[SCREEN_PIXELS + 2 * SCREEN_WIDTH];
static uint16_t *const framebuffer = memory + SCREEN_WIDTH;

static double from_db(double level) {
  return pow(10.0, level / 20.0) * (SAMPLES / 4);
}

static void draw(void) {
  // Garbage in the framebuffer: it must be cleared
  memset(memory, 0x5A, sizeof(memory));
  for (int i = 0; i < SCREEN_WIDTH; ++i) memory[i] = framebuffer[SCREEN_PIXELS + i] = GUARD;
  bars_draw(magnitudes, framebuffer);
  for (int i = 0; i < SCREEN_WIDTH; ++i) CHECK(memory[i] == GUARD && framebuffer[SCREEN_PIXELS + i] == GUARD);
}

// Height of a bar, after checking that it is a full rectangle standing on the bottom
static int height(int bar) {
  int x = bar * (BAR_WIDTH + BAR_SPACING), h = 0;
  while (h < SCREEN_HEIGHT && framebuffer[(SCREEN_HEIGHT - 1 - h) * SCREEN_WIDTH + x]) ++h;
  for (int y = 0; y < SCREEN_HEIGHT; ++y) {
    for (int i = 0; i < BAR_WIDTH + BAR_SPACING; ++i) {
      bool lit = framebuffer[y * SCREEN_WIDTH + x + i] != 0;
      CHECK(lit == (i < BAR_WIDTH && y >= SCREEN_HEIGHT - h));
    }
  }
  return h;
}

static void silence(void) {
  memset(magnitudes, 0, sizeof(magnitudes));
}

static void test_silence_is_black(void) {
  silence();
  draw();
  for (int i = 0; i < SCREEN_PIXELS; ++i) CHECK(framebuffer[i] == 0);
}

static void test_each_bin_has_its_bar(void) {
  for (int bin = 1; bin <= BARS; ++bin) {
    silence();
    magnitudes[bin] = from_db(0.0);
    draw();
    for (int bar = 0; bar < BARS; ++bar) CHECK(height(bar) == (bar == bin - 1 ? SCREEN_HEIGHT : 0));
  }
}

static void test_other_bins_are_ignored(void) {
  silence();
  magnitudes[0] = from_db(0.0); // DC
  for (int bin = BARS + 1; bin < SAMPLES; ++bin) magnitudes[bin] = from_db(0.0);
  draw();
  for (int bar = 0; bar < BARS; ++bar) CHECK(height(bar) == 0);
}

static void test_scale_is_linear_in_db(void) {
  for (int step = 0; step <= 10; ++step) {
    silence();
    magnitudes[1] = from_db(-10.0); // sets the top
    magnitudes[2] = from_db(-10.0 - LEVEL_RANGE * step / 10.0);
    draw();
    CHECK(height(0) == SCREEN_HEIGHT);
    CHECK(abs(height(1) - SCREEN_HEIGHT * (10 - step) / 10) <= 1);
  }
}

static void test_zoom_stops_at_the_minimum_level(void) {
  silence();
  magnitudes[1] = from_db(MIN_TOP_LEVEL + 0.01);
  draw();
  CHECK(height(0) == SCREEN_HEIGHT);
  magnitudes[1] = from_db(MIN_TOP_LEVEL - LEVEL_RANGE / 2);
  draw();
  CHECK(abs(height(0) - SCREEN_HEIGHT / 2) <= 1);
  magnitudes[1] = from_db(MIN_TOP_LEVEL - LEVEL_RANGE - 1.0);
  draw();
  CHECK(height(0) == 0);
}

static void test_out_of_scale_signal_stays_on_screen(void) {
  silence();
  for (int bin = 1; bin <= BARS; ++bin) magnitudes[bin] = 1e6;
  draw();
  for (int bar = 0; bar < BARS; ++bar) CHECK(height(bar) == SCREEN_HEIGHT);
}

static void test_colors(void) {
  silence();
  magnitudes[1] = from_db(0.0);
  draw();
  CHECK(framebuffer[0] == 0xF800);                                    // red at the top
  CHECK(framebuffer[(SCREEN_HEIGHT - 1) * SCREEN_WIDTH] == 0x07E0);   // green at the bottom
  uint16_t middle = framebuffer[SCREEN_HEIGHT / 2 * SCREEN_WIDTH];
  CHECK(middle >> 11 >= 30 && (middle >> 5 & 63) >= 60);              // yellow in the middle
  for (int y = 0; y < SCREEN_HEIGHT; ++y) CHECK((framebuffer[y * SCREEN_WIDTH] & 31) == 0); // never blue
}

int main(void) {
  RUN(test_silence_is_black);
  RUN(test_each_bin_has_its_bar);
  RUN(test_other_bins_are_ignored);
  RUN(test_scale_is_linear_in_db);
  RUN(test_zoom_stops_at_the_minimum_level);
  RUN(test_out_of_scale_signal_stays_on_screen);
  RUN(test_colors);
}

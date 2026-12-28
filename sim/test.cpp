// Runs the firmware on a synthetic tone and checks which bar is the tallest
#include <SDL.h>
#include <stdlib.h>

#include "settings.h"

constexpr int TONE_BIN = 10;

uint32_t micros(void) {
  static uint32_t now = 0;
  return now += 1000;
}

void pinMode(uint8_t, uint8_t) {}

uint16_t analogRead(uint8_t) {
  static uint32_t n = 0;
  return 2048 + 1000 * sin(TWO_PI * TONE_BIN * (n++ % SAMPLES) / SAMPLES);
}

static int barHeight(int bin) {
  Adafruit_SSD1306 display;
  int height = 0;
  for (int y = 0; y < SCREEN_HEIGHT; ++y) height += display.getPixel(bin * (BAR_WIDTH + BAR_SPACING), y);
  return height;
}

int main(int, char **) {
  setup();
  for (int i = 0; i < 10; ++i) loop(); // let the low-pass filter settle

  for (int bin = 0; bin < SCREEN_WIDTH / (BAR_WIDTH + BAR_SPACING); ++bin) {
    int height = barHeight(bin);
    bool nearTone = abs(bin - TONE_BIN) <= 1; // Hann window leaks into adjacent bins
    if (bin == TONE_BIN ? height < SCREEN_HEIGHT - 1 : height >= (nearTone ? SCREEN_HEIGHT - 1 : 8)) {
      printf("FAIL: bar %d is %d px high\n", bin, height);
      return EXIT_FAILURE;
    }
  }
  puts("OK");
  return EXIT_SUCCESS;
}

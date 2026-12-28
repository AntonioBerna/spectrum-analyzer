// The SDL2 side without screen and microphone: the window shows the image, the sound read from a file
// has the right level, and closing the window ends the program
#include "host.h"
#include "test.h"

#include <SDL.h>

#define AUDIO_FILE "build/tone.raw"

static void test_window_shows_the_image(void) {
  static uint16_t image[SCREEN_PIXELS];
  for (int i = 0; i < SCREEN_PIXELS; ++i) image[i] = i * 31;
  host_show(image);

  SDL_Window *window = NULL;
  for (int id = 1; id < 10 && !window; ++id) window = SDL_GetWindowFromID(id); // the first id depends on the version
  CHECK(window);
  int width, height;
  SDL_GetWindowSize(window, &width, &height);
  CHECK(width % SCREEN_WIDTH == 0 && height == width / SCREEN_WIDTH * SCREEN_HEIGHT);

  int scale = width / SCREEN_WIDTH;
  uint16_t *pixels = malloc(width * height * sizeof(uint16_t));
  CHECK(SDL_RenderReadPixels(SDL_GetRenderer(window), NULL, SDL_PIXELFORMAT_RGB565, pixels, width * sizeof(uint16_t)) == 0);
  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < width; ++x) CHECK(pixels[y * width + x] == image[y / scale * SCREEN_WIDTH + x / scale]);
  }
  free(pixels);
}

static void test_sound_level(void) {
  static double pressure[SOUND_RATE / 10];
  double power = 0.0;
  host_read_sound(pressure, SOUND_RATE / 10); // the first one includes the start of the device
  host_read_sound(pressure, SOUND_RATE / 10);
  for (int i = 0; i < SOUND_RATE / 10; ++i) power += pressure[i] * pressure[i] / (SOUND_RATE / 10);
  CHECK_NEAR(94.0 + 10.0 * log10(power), 104.0, 0.2); // half of full scale, that is 110 dB SPL
}

static void write_tone(void) {
  FILE *file = fopen(AUDIO_FILE, "wb");
  CHECK(file);
  for (int i = 0; i < SOUND_RATE * 30; ++i) {
    int16_t sample = 16384 * sin(2.0 * M_PI * 1000 * i / SOUND_RATE);
    fwrite(&sample, sizeof(sample), 1, file);
  }
  fclose(file);
}

int main(int argc, char *argv[]) {
  (void)argc;
  (void)argv;
  write_tone();
  SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
  SDL_setenv("SDL_AUDIODRIVER", "disk", 1);
  SDL_setenv("SDL_DISKAUDIOFILEIN", AUDIO_FILE, 1);       // SDL2
  SDL_setenv("SDL_AUDIO_DISK_INPUT_FILE", AUDIO_FILE, 1); // SDL2 on top of SDL3, as in Homebrew

  RUN(test_window_shows_the_image);
  RUN(test_sound_level);

  static const uint16_t black[SCREEN_PIXELS];
  SDL_Event quit = {.type = SDL_QUIT};
  SDL_PushEvent(&quit);
  puts("  closing the window");
  host_show(black); // exits with success
  return EXIT_FAILURE;
}

#include <SDL.h>
#include <stdlib.h>

#include "display.h"

constexpr int SCALE = 6;
constexpr uint32_t PIXEL_ON = 0xFF40C8FF; // ARGB, blue OLED
constexpr uint32_t PIXEL_OFF = 0xFF000000;

static SDL_Renderer *renderer;
static SDL_Texture *texture;

void displayInit(void) {
  SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "nearest");
  SDL_Window *window = nullptr;
  if (SDL_InitSubSystem(SDL_INIT_VIDEO) == 0) {
    window = SDL_CreateWindow("spectrum-analyzer", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                              SCREEN_WIDTH * SCALE, SCREEN_HEIGHT * SCALE, 0);
  }
  if (window) renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_PRESENTVSYNC);
  if (renderer) {
    texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING,
                                SCREEN_WIDTH, SCREEN_HEIGHT);
  }
  if (!texture) {
    fprintf(stderr, "Display: %s\n", SDL_GetError());
    exit(EXIT_FAILURE);
  }
}

void displayShow(const uint8_t framebuffer[FRAMEBUFFER_SIZE]) {
  // app_main() never returns, so closing the window is handled here
  SDL_Event event;
  while (SDL_PollEvent(&event)) {
    if (event.type == SDL_QUIT) {
      SDL_Quit();
      exit(EXIT_SUCCESS);
    }
  }

  static uint32_t pixels[SCREEN_HEIGHT][SCREEN_WIDTH];
  for (int y = 0; y < SCREEN_HEIGHT; ++y) {
    for (int x = 0; x < SCREEN_WIDTH; ++x) {
      pixels[y][x] = framebuffer[y / 8 * SCREEN_WIDTH + x] >> (y % 8) & 1 ? PIXEL_ON : PIXEL_OFF;
    }
  }
  SDL_UpdateTexture(texture, nullptr, pixels, sizeof(pixels[0]));
  SDL_RenderCopy(renderer, texture, nullptr, nullptr);
  SDL_RenderPresent(renderer);
}

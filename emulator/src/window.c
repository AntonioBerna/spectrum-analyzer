#include "host.h"

#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>

#define SCALE 3

static SDL_Renderer *renderer;
static SDL_Texture *texture;

static void open_window(void) {
  SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "nearest");
  SDL_Window *window = NULL;
  if (SDL_InitSubSystem(SDL_INIT_VIDEO) == 0) {
    window = SDL_CreateWindow("spectrum-analyzer", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                              SCREEN_WIDTH * SCALE, SCREEN_HEIGHT * SCALE, 0);
  }
  if (window) renderer = SDL_CreateRenderer(window, -1, 0);
  if (renderer) {
    texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB565, SDL_TEXTUREACCESS_STREAMING,
                                SCREEN_WIDTH, SCREEN_HEIGHT);
  }
  if (!texture) {
    fprintf(stderr, "Display: %s\n", SDL_GetError());
    exit(EXIT_FAILURE);
  }
}

void host_show(const uint16_t image[SCREEN_PIXELS]) {
  if (!texture) open_window();

  // app_main() never returns, so closing the window is handled here
  SDL_Event event;
  while (SDL_PollEvent(&event)) {
    if (event.type == SDL_QUIT) {
      SDL_Quit();
      exit(EXIT_SUCCESS);
    }
  }

  SDL_UpdateTexture(texture, NULL, image, SCREEN_WIDTH * sizeof(image[0]));
  SDL_RenderCopy(renderer, texture, NULL, NULL);
  SDL_RenderPresent(renderer);
}

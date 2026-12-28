#include <SDL.h>
#include <algorithm>
#include <stdlib.h>

#include "settings.h"

constexpr int SCALE = 6;
constexpr uint32_t PIXEL_ON = 0xFF40C8FF; // ARGB, blue OLED
constexpr uint32_t PIXEL_OFF = 0xFF000000;

static uint32_t ram[SCREEN_HEIGHT][SCREEN_WIDTH];
static SDL_Renderer *renderer;
static SDL_Texture *texture;

bool Adafruit_SSD1306::begin(uint8_t, uint8_t) {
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
    // Returning false would leave the firmware in its infinite error loop
    fprintf(stderr, "Display: %s\n", SDL_GetError());
    exit(EXIT_FAILURE);
  }
  return true;
}

void Adafruit_SSD1306::clearDisplay(void) {
  this->fillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, BLACK);
}

void Adafruit_SSD1306::fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) {
  for (int row = std::max<int>(y, 0); row < std::min(y + h, SCREEN_HEIGHT); ++row) {
    for (int col = std::max<int>(x, 0); col < std::min(x + w, SCREEN_WIDTH); ++col) {
      ram[row][col] = color ? PIXEL_ON : PIXEL_OFF;
    }
  }
}

bool Adafruit_SSD1306::getPixel(int16_t x, int16_t y) {
  return ram[y][x] == PIXEL_ON;
}

void Adafruit_SSD1306::display(void) {
  SDL_UpdateTexture(texture, nullptr, ram, sizeof(ram[0]));
  SDL_RenderCopy(renderer, texture, nullptr, nullptr);
  SDL_RenderPresent(renderer);
}

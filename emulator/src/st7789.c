#include "st7789.h"

#include "settings.h"

#define FIRST_COLUMN ((ST7789_COLUMNS - SCREEN_HEIGHT) / 2)

st7789_t st7789;
static uint16_t memory[ST7789_ROWS][ST7789_COLUMNS];

void st7789_write(int x0, int y0, int x1, int y1, const uint8_t *bytes) {
  for (int y = y0; y < y1; ++y) {
    for (int x = x0; x < x1; ++x, bytes += 2) {
      int column = st7789.swap_xy ? y : x;
      int row = st7789.swap_xy ? x : y;
      if (column < 0 || column >= ST7789_COLUMNS || row < 0 || row >= ST7789_ROWS) continue;
      if (st7789.mirror_x) column = ST7789_COLUMNS - 1 - column;
      if (st7789.mirror_y) row = ST7789_ROWS - 1 - row;
      memory[row][column] = bytes[0] << 8 | bytes[1];
    }
  }
}

void st7789_look(uint16_t *image) {
  for (int y = 0; y < SCREEN_HEIGHT; ++y) {
    for (int x = 0; x < SCREEN_WIDTH; ++x, ++image) {
      uint16_t color = memory[ST7789_ROWS - 1 - x][FIRST_COLUMN + y];
      if (!st7789.inverted) color = ~color; // IPS panel: the inversion of the controller gives the right colors
      *image = st7789.on && st7789.backlight ? color : 0;
    }
  }
}

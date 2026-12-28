#pragma once

#include <stdbool.h>
#include <stdint.h>

#define ST7789_COLUMNS 240
#define ST7789_ROWS 320

// Registers set by the commands of the driver
typedef struct {
  bool on, inverted, swap_xy, mirror_x, mirror_y;
  bool backlight; // of the panel, not of the controller
} st7789_t;

extern st7789_t st7789;

// Writes the pixels, high byte first, in the window with corners (x0, y0) and (x1, y1), the last one excluded
void st7789_write(int x0, int y0, int x1, int y1, const uint8_t *bytes);

// What is seen on the ER-TFT019-1, held in landscape: it shows the 170 columns in the middle of the memory
void st7789_look(uint16_t *image);

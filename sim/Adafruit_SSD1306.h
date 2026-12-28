#pragma once

#include <stdint.h>
#include "Wire.h"

#define BLACK 0
#define WHITE 1
#define SSD1306_SWITCHCAPVCC 0x02

// SSD1306 replacement that shows its RAM in an SDL2 window
class Adafruit_SSD1306 {
public:
  Adafruit_SSD1306(void) {}
  Adafruit_SSD1306(uint8_t, uint8_t, TwoWire *, int8_t) {}
  bool begin(uint8_t vcs, uint8_t address);
  void setTextColor(uint16_t) {}
  void clearDisplay(void);
  void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color);
  bool getPixel(int16_t x, int16_t y);
  void display(void);
};

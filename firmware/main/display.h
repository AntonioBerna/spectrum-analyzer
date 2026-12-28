#pragma once

#include "settings.h"

// SSD1306 layout: one byte is 8 vertical pixels, least significant bit on top
constexpr int FRAMEBUFFER_SIZE = SCREEN_WIDTH * SCREEN_HEIGHT / 8;

void displayInit(void);
void displayShow(const uint8_t framebuffer[FRAMEBUFFER_SIZE]);

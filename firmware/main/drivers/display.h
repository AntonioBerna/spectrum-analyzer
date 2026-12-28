#pragma once

#include "settings.h"

void display_init(void);

// RGB565, from the top left pixel, row by row
void display_show(const uint16_t framebuffer[SCREEN_PIXELS]);

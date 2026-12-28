#pragma once

#include "settings.h"

#define BARS (SCREEN_WIDTH / (BAR_WIDTH + BAR_SPACING))

// Draws the magnitudes of the FFT, one bin per bar starting from bin 1
void bars_draw(const double magnitudes[SAMPLES], uint16_t framebuffer[SCREEN_PIXELS]);

#pragma once

#include <stdbool.h>
#include <stdint.h>

// Microphone Variables (IM69D128S, PDM)
#define PDM_CLOCK_PIN 22
#define PDM_DATA_PIN 23
#define PDM_CLOCK 3000000 // from 1.2MHz to 3.3MHz allowed; 96MHz / 32 is exact: other dividers add jitter, that is noise
#define PDM_OVERSAMPLING 64 // PDM bits per audio sample

// Display Variables (ST7789, IPS 320x170)
#define LCD_CLOCK_PIN 4
#define LCD_DATA_PIN 5
#define LCD_CS_PIN 1
#define LCD_DC_PIN 0
#define LCD_RESET_PIN 2
#define LCD_BACKLIGHT_PIN 3
#define LCD_FLIP false // true turns the image upside down
#define LCD_FREQUENCY 48000000 // the SPI clock is 48MHz or an integer fraction of it
#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 170
#define SCREEN_PIXELS (SCREEN_WIDTH * SCREEN_HEIGHT)

// FFT Variables
#define SAMPLE_RATE (PDM_CLOCK / PDM_OVERSAMPLING) // 46875Hz
#define SAMPLES 256
#define BAR_WIDTH 4
#define BAR_SPACING 1

// Bar Scale Variables, in dB. To be tuned on the noise of the room:
// raise MIN_TOP_LEVEL if the bars move in silence, lower it if quiet sounds do not show
#define LEVEL_RANGE 40.0      // from the bottom to the top of the display
#define MIN_TOP_LEVEL (-65.0) // the display does not zoom in on signals quieter than this (66 dB SPL)

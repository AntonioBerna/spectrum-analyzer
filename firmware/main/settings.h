#pragma once

#include <stdint.h>

// Microphone Variables
constexpr int AUDIO_IN_PIN = 34;
constexpr uint8_t ADC_RESOLUTION = 12;

// OLED Display Variables
constexpr int I2C_SDA_PIN = 21;
constexpr int I2C_SCL_PIN = 22;
constexpr uint32_t I2C_FREQUENCY = 400000;
constexpr uint8_t SCREEN_ADDRESS = 0x3C;
constexpr int SCREEN_WIDTH = 128;
constexpr int SCREEN_HEIGHT = 64;

// FFT Variables
constexpr uint32_t SAMPLE_RATE = 22050; // 22.05kHz (using Nyquist-Shannon Theorem)
constexpr uint16_t SAMPLES = 128;
constexpr uint8_t BAR_WIDTH = 2;
constexpr uint8_t BAR_SPACING = 2;

// Bar Scale Variables, in dB. To be tuned on the noise of the microphone:
// raise MIN_TOP_LEVEL if the bars move in a silent room, lower it if quiet sounds do not show
constexpr double LEVEL_RANGE = 40.0;    // from the bottom to the top of the display
constexpr double MIN_TOP_LEVEL = -30.0; // the display does not zoom in on signals quieter than this

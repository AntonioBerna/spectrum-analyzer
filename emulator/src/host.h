#pragma once

#include "settings.h"

// The computer around the emulated board: real screen and microphone (sound.c, window.c), or a test
#define SOUND_RATE 48000

// Consecutive samples of the sound pressure, in pascal. Waits for them: this keeps the board at its real speed
void host_read_sound(double *pressure, int count);

void host_show(const uint16_t image[SCREEN_PIXELS]);

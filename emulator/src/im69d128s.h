#pragma once

#include <stdint.h>

// The next words of the PDM output, most significant bit first, with the microphone clocked at `clock` Hz
void im69d128s_read(uint16_t *pdm, int words, double clock);

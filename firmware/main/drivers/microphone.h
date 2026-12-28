#pragma once

#include "dsp/pdm.h"

void microphone_init(void);

// Consecutive PDM bits, most significant first
void microphone_read(uint16_t pdm[PDM_WORDS]);

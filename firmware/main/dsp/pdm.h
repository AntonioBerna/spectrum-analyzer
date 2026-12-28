#pragma once

#include "settings.h"

// The low-pass filter spans PDM_TAPS bits, so a block needs some more bits than SAMPLES * PDM_OVERSAMPLING
#define PDM_TAPS 768
#define PDM_WORDS (((SAMPLES - 1) * PDM_OVERSAMPLING + PDM_TAPS) / 16)

void pdm_init(void);

// Low-pass filter and decimation: from consecutive PDM bits, most significant first, to samples from -1 to 1
void pdm_to_samples(const uint16_t pdm[PDM_WORDS], double samples[SAMPLES]);

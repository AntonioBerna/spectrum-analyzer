#pragma once

#include "settings.h"

void microphoneInit(void);
void microphoneRead(uint16_t samples[SAMPLES]); // consecutive samples, SAMPLE_RATE apart

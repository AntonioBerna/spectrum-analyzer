#include <SDL.h>
#include <algorithm>
#include <stdlib.h>

#include "microphone.h"

// Computer microphones are recorded at a much lower level than the range of the ADC
constexpr int GAIN = 8;

static SDL_AudioDeviceID microphone;

void microphoneInit(void) {
  SDL_AudioSpec spec = {};
  spec.freq = SAMPLE_RATE;
  spec.format = AUDIO_S16SYS;
  spec.channels = 1;
  spec.samples = SAMPLES;
  if (SDL_InitSubSystem(SDL_INIT_AUDIO) == 0) {
    microphone = SDL_OpenAudioDevice(nullptr, 1, &spec, nullptr, 0);
  }
  if (!microphone) {
    fprintf(stderr, "Microphone: %s\n", SDL_GetError());
    exit(EXIT_FAILURE);
  }
  SDL_PauseAudioDevice(microphone, 0);
}

void microphoneRead(uint16_t samples[SAMPLES]) {
  int16_t frame[SAMPLES] = {};

  // Like the firmware, drop what was captured while drawing
  SDL_ClearQueuedAudio(microphone);
  while (SDL_GetQueuedAudioSize(microphone) < sizeof(frame) &&
         SDL_GetAudioDeviceStatus(microphone) == SDL_AUDIO_PLAYING) {
    SDL_Delay(1);
  }
  SDL_DequeueAudio(microphone, frame, sizeof(frame));

  for (int i = 0; i < SAMPLES; ++i) {
    int sample = std::clamp(frame[i] * GAIN, INT16_MIN, INT16_MAX);
    samples[i] = (sample >> (16 - ADC_RESOLUTION)) + (1 << (ADC_RESOLUTION - 1));
  }
}

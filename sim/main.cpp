#include <SDL.h>
#include <stdlib.h>

#include "settings.h"

static SDL_AudioDeviceID microphone;

uint32_t micros(void) {
  // Through uint64_t so that it wraps like on the ESP32: double to uint32_t is undefined on overflow
  return static_cast<uint64_t>(SDL_GetPerformanceCounter() * 1000000.0 / SDL_GetPerformanceFrequency());
}

// The only pin the firmware configures is the microphone
void pinMode(uint8_t, uint8_t) {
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

// Blocks until the next sample, so samples are exactly 1 / SAMPLE_RATE apart
uint16_t analogRead(uint8_t) {
  constexpr uint16_t MIDPOINT = 1 << (ADC_RESOLUTION - 1);
  int16_t sample;
  while (SDL_DequeueAudio(microphone, &sample, sizeof(sample)) < sizeof(sample)) {
    if (SDL_GetAudioDeviceStatus(microphone) != SDL_AUDIO_PLAYING) return MIDPOINT;
    SDL_Delay(1);
  }
  return (sample >> (16 - ADC_RESOLUTION)) + MIDPOINT;
}

int main(int, char **) {
  setup();
  for (;;) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
      if (event.type == SDL_QUIT) {
        SDL_Quit();
        return EXIT_SUCCESS;
      }
    }
    // As on the ESP32, audio that arrives while drawing is lost; keeping it would add lag
    SDL_ClearQueuedAudio(microphone);
    loop();
  }
}

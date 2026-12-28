#include "host.h"

#include <SDL.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

// Sound level that gives full scale on the microphone of the computer. To be calibrated, because each computer
// has its own: raise it if the bars are lower than with the real sound level, lower it if they are higher
#define FULL_SCALE_LEVEL 110.0 // dB SPL

static SDL_AudioDeviceID microphone;

static void open_microphone(void) {
  const SDL_AudioSpec spec = {
    .freq = SOUND_RATE,
    .format = AUDIO_S16SYS,
    .channels = 1,
    .samples = 256,
  };
  if (SDL_InitSubSystem(SDL_INIT_AUDIO) == 0) {
    microphone = SDL_OpenAudioDevice(NULL, 1, &spec, NULL, 0);
  }
  if (!microphone) {
    fprintf(stderr, "Microphone: %s\n", SDL_GetError());
    exit(EXIT_FAILURE);
  }
  SDL_PauseAudioDevice(microphone, 0);
}

void host_read_sound(double *pressure, int count) {
  if (!microphone) open_microphone();
  const double peak = sqrt(2.0) * pow(10.0, (FULL_SCALE_LEVEL - 94.0) / 20.0); // 94 dB SPL are 1 pascal RMS

  // After a pause of the computer, for example while the window is dragged, start again from the present
  if (SDL_GetQueuedAudioSize(microphone) > SOUND_RATE / 5 * sizeof(int16_t)) SDL_ClearQueuedAudio(microphone);

  for (int i = 0; i < count; ++i) {
    int16_t sample = 0;
    while (SDL_DequeueAudio(microphone, &sample, sizeof(sample)) == 0) {
      SDL_Delay(1);
      if (SDL_GetAudioDeviceStatus(microphone) != SDL_AUDIO_PLAYING) break; // disconnected: silence
    }
    pressure[i] = sample / 32768.0 * peak;
  }
}

#pragma once

#include "display.h"

class EngineFFT {
public:
  EngineFFT(void);
  void removeDC(void);
  void windowing(void);    // only Hann Window type
  void fft(void);          // only forward direction
  void drawBigBars(uint8_t framebuffer[FRAMEBUFFER_SIZE]);

  double re[SAMPLES];
  double im[SAMPLES];

private:
  void swap(double *x, double *y);
  void createMagnitudes(void);

  uint8_t levels;
};

#pragma once

// Desktop stand-in for the subset of the Arduino API used by the firmware
#include <math.h>
#include <stdint.h>
#include <stdio.h>

#define INPUT 0x01
#define TWO_PI 6.283185307179586476925286766559
#define F(string) (string)
#define sq(x) ((x) * (x))

uint32_t micros(void);
void pinMode(uint8_t pin, uint8_t mode);
uint16_t analogRead(uint8_t pin);

struct HardwareSerial {
  void begin(uint32_t) {}
  void println(const char *message) { puts(message); }
};
inline HardwareSerial Serial;

void setup(void);
void loop(void);

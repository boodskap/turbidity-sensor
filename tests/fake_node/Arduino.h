// Just enough of Arduino to run the sketch on a computer. Time passes only in delay().
#pragma once
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

enum { LOW, HIGH, INPUT, OUTPUT, INPUT_PULLUP, INPUT_PULLDOWN, D0 = 0, D6 = 6, D7 = 7 };
extern uint32_t fakeMs;
void fakeWrite(int pin, int level);
int fakeAnalog(int pin);
inline uint32_t millis() { return fakeMs; }
inline void delay(uint32_t ms) { fakeMs += ms; }
extern int fakeMode[8];
inline void pinMode(int pin, int mode) { fakeMode[pin] = mode; }
inline void digitalWrite(int pin, int level) { fakeWrite(pin, level); }
inline int analogRead(int pin) { return fakeAnalog(pin); }

// The serial port, with a pretend probe for clean water behind it
struct FakeSerial {
  int rx = -1, tx = -1;
  bool open = false;
  uint8_t out[64];
  size_t have = 0, at = 0;
  void setPins(uint8_t r, uint8_t t) { rx = r; tx = t; }
  void begin(uint32_t) { open = true; have = at = 0; }
  void end() { open = false; }
  int available() { return static_cast<int>(have - at); }
  int read() { return at < have ? out[at++] : -1; }
  size_t write(const uint8_t* data, size_t length);
};
extern FakeSerial Serial1;

// A one-wire bus for each pin, with at most one pretend DS18B20 on it. It only answers while the
// probes have power, and loses its measurement and its resolution without.
#pragma once
#include "Arduino.h"

struct FakeProbe {
  bool there = true;
  bool damaged = false;      // answers with a wrong checksum
  bool lazy = false;         // never measures: keeps showing 85 °C
  int16_t raw = 0;           // sixteenths of a degree, the real temperature
  int16_t shown = 0x0550;    // what its memory holds
  uint8_t config = 0x7F;
};
extern FakeProbe fakeProbes[8];  // by pin
extern bool fakePower;

class OneWire {
 public:
  explicit OneWire(uint8_t pin) : pin_(pin) {}
  bool reset() { at_ = 0; command_ = 0; return fakePower && fakeProbes[pin_].there; }
  void skip() {}
  void write(uint8_t b) {
    FakeProbe& p = fakeProbes[pin_];
    if (!command_) {
      command_ = b;
      if (b == 0x44 && !p.lazy) p.shown = p.raw;
    } else if (command_ == 0x4E && ++at_ == 3) {
      p.config = b;
    }
  }
  uint8_t read() {
    const FakeProbe& p = fakeProbes[pin_];
    if (!p.there) return 0xFF;
    uint8_t d[9] = {uint8_t(p.shown & 0xFF), uint8_t(p.shown >> 8), 0, 0, p.config, 0xFF, 0, 0x10, 0};
    d[8] = crc8(d, 8) ^ (p.damaged ? 1 : 0);
    return d[at_++];
  }
  static uint8_t crc8(const uint8_t* data, uint8_t length) {
    uint8_t crc = 0;
    while (length--) {
      crc ^= *data++;
      for (int i = 0; i < 8; i++) crc = crc & 1 ? (crc >> 1) ^ 0x8C : crc >> 1;
    }
    return crc;
  }

 private:
  uint8_t pin_, command_ = 0;
  int at_ = 0;
};

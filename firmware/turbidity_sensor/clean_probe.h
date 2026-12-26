// What the probe for clean water says on its RS485 wires: Modbus RTU, function 3, register 0 the
// turbidity and register 1 the temperature. Only this one question can be asked: there is no code
// here that writes to the probe. From the manual of the Renke RS-ZD-N01, version 1.8.
// It uses no Arduino code, so it can also be tested on a computer.
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace cleanprobe {

inline uint16_t crc16(const uint8_t* data, size_t length) {
  uint16_t crc = 0xFFFF;
  while (length--) {
    crc ^= *data++;
    for (int i = 0; i < 8; i++) crc = crc & 1 ? (crc >> 1) ^ 0xA001 : crc >> 1;
  }
  return crc;
}

constexpr size_t kQuestionBytes = 8;
constexpr size_t kAnswerBytes = 9;

inline void question(uint8_t address, uint8_t (&out)[kQuestionBytes]) {
  const uint8_t q[6] = {address, 3, 0, 0, 0, 2};
  for (int i = 0; i < 6; i++) out[i] = q[i];
  const uint16_t crc = crc16(q, 6);
  out[6] = crc & 0xFF;  // the check sum travels low byte first
  out[7] = crc >> 8;
}

struct Answer {
  uint16_t turbidity;  // in the probe's own steps
  int16_t deciC;
};

// Looks for the answer in everything received so far. Noise before it does no harm: only a run of
// bytes with the right address, function, length and check sum counts, and only with a temperature
// that water can have.
inline bool findAnswer(const uint8_t* got, size_t length, uint8_t address, Answer& a) {
  for (size_t at = 0; at + kAnswerBytes <= length; at++) {
    const uint8_t* p = got + at;
    if (p[0] != address || p[1] != 3 || p[2] != 4) continue;
    if (crc16(p, 7) != (p[7] | p[8] << 8)) continue;
    a.turbidity = static_cast<uint16_t>(p[3] << 8 | p[4]);
    a.deciC = static_cast<int16_t>(p[5] << 8 | p[6]);
    return a.deciC > -100 && a.deciC < 800;
  }
  return false;
}

}  // namespace cleanprobe

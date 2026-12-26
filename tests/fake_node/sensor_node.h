// Stands in for the shared sensor_node.h: settings, one file, and no radio.
#pragma once
#include "Arduino.h"
#include "config.h"
#include "sensor_link.h"

void prepareSensor();
void measure(sensorlink::Report& report, float chipC);

extern int32_t fakeSettings[256];
extern uint8_t fakeFile[64];
extern size_t fakeFileSize;
extern uint16_t fakeBatteryMv;
inline int32_t setting(uint8_t code) { return fakeSettings[code]; }
inline bool readFile(const char*, void* data, size_t size) {
  if (fakeFileSize != size) return false;
  memcpy(data, fakeFile, size);
  return true;
}
inline bool writeFile(const char*, const void* data, size_t size) {
  memcpy(fakeFile, data, size);
  fakeFileSize = size;
  return true;
}
inline uint16_t readBatteryMv() { return fakeBatteryMv; }
inline void stillRunning() {}
inline void beginNode() { prepareSensor(); }
inline void runNode() {}

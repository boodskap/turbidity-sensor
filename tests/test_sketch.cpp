// Runs the sketch itself against two pretend probes. Runs on a computer: tests/run.sh
#include <cstdio>
#include <cstdlib>

#include "turbidity_sensor.ino"

uint32_t fakeMs = 0;
int fakeMode[8];
int32_t fakeSettings[256];
uint8_t fakeFile[64];
size_t fakeFileSize = 0;
uint16_t fakeBatteryMv = 3900;
FakeSerial Serial1;
FakeProbe fakeProbes[8];
bool fakePower = false;

static float volts = 4.0f;       // of the probe for muddy water
static float ntu = 3.2f;         // what the one for clean water sees
static bool cleanThere = false, uncut = false;
static bool dataLow = false;
static uint32_t onSince = 0, onMs = 0;
static int looks = 0;

void fakeWrite(int pin, int level) {
  if (pin == PIN_DATA) dataLow = level == LOW;
  if (pin != PIN_PROBE_POWER) return;
  if (level == HIGH && !fakePower) onSince = fakeMs, looks++;
  if (level == LOW && fakePower) onMs = fakeMs - onSince;
  fakePower = level == HIGH;
  if (!fakePower) for (FakeProbe& p : fakeProbes) { p.shown = 0x0550; p.config = 0x7F; }
}
int fakeAnalog(int) {
  if (uncut) return 3714;
  if (!fakePower) return 0;
  // The RS485 chip only lets go of the signal pin while the data pin is driven low
  if (!(fakeMode[PIN_DATA] == OUTPUT && dataLow)) return 4095;
  return static_cast<int>(volts * 47 / 104 * 4096 / 3);
}
size_t FakeSerial::write(const uint8_t* q, size_t length) {
  if (!open || !fakePower || !cleanThere || rx != PIN_SIGNAL || tx != PIN_DATA || length != 8 || q[1] != 3) return length;
  const uint16_t t = static_cast<uint16_t>(lroundf(ntu * 10));
  uint8_t a[9] = {1, 3, 4, uint8_t(t >> 8), uint8_t(t & 0xFF), 0, 0xDB, 0, 0};
  const uint16_t crc = cleanprobe::crc16(a, 7);
  a[7] = crc & 0xFF;
  a[8] = crc >> 8;
  memcpy(out, a, 9);
  have = 9;
  at = 0;
  return length;
}

static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failures++; } } while (0)

static sensorlink::Report report() {
  sensorlink::Report r;
  measure(r, 25);
  reported(true);
  CHECK(!fakePower && fakeMode[PIN_SIGNAL] == INPUT_PULLDOWN && fakeMode[PIN_DATA] == OUTPUT && dataLow);
  return r;
}
static sensorlink::Report later(uint32_t ms = 900000) {
  for (uint32_t t = 0; t < ms; t += 2000) { delay(2000); if (reportNow()) break; }
  return report();
}
static void restart() { keptLoaded = haveLook = false; }

int main() {
  using namespace sensorlink;
  for (const Item& i : PRODUCT_SETTINGS) fakeSettings[i.code] = i.value;
  fakeProbes[PIN_DATA].raw = 27 * 16;
  setup();

  // Muddy water, before and after the calibration in clear water
  Report r = report();
  CHECK(r.values.count == 4 && r.values.list[0].code == kTurbidity && r.values.list[0].value > 6000);
  CHECK(r.values.get(kTemperature, 0) == 270 && r.values.get(kSensorFault, 9) == 0);
  CHECK(onMs < 2300);
  fakeSettings[kCalibrate] = 1;
  r = report();
  CHECK(r.values.get(kTurbidity, 9999) <= 10);
  volts = 3.5f;
  const int before = looks;
  r = report();  // a report right after the last one does not run the probe again
  CHECK(looks == before);
  r = later();
  const int32_t muddy = r.values.get(kTurbidity, 0);
  CHECK(muddy > 10000 && looks == before + 1);
  r = later();  // the same number still stands in the settings, and does nothing
  CHECK(r.values.get(kTurbidity, 0) == muddy);
  restart();
  r = report();
  CHECK(r.values.get(kTurbidity, 0) == muddy);
  // The file is lost: the old number must not be used on today's water
  fakeFileSize = 0;
  restart();
  r = report();
  CHECK(r.values.get(kTurbidity, 0) > muddy);
  fakeSettings[kCalibrate] = 0;
  volts = 4.0f;
  r = later();
  fakeSettings[kCalibrate] = 1;
  r = report();
  CHECK(r.values.get(kTurbidity, 9999) <= 10);

  // A warning after half an hour, and its end
  fakeSettings[kThreshold] = 500;
  volts = 3.5f;
  r = later();
  CHECK(r.values.get(kAlarm, 9) == 0);
  r = later();
  r = later();
  CHECK(r.values.get(kAlarm, 0) == 1);
  volts = 4.0f;
  r = later();
  CHECK(r.values.get(kAlarm, 9) == 0);

  // The thermometer is broken: the turbidity goes on
  fakeProbes[PIN_DATA].there = false;
  r = later();
  CHECK((r.values.find(kTurbidity) != nullptr) && !(r.values.find(kTemperature) != nullptr));
  fakeProbes[PIN_DATA].there = true;
  // The signal wire is cut: no number, and a fault at the second look
  volts = 0;
  r = later();
  CHECK(!(r.values.find(kTurbidity) != nullptr) && r.values.get(kSensorFault, 9) == 0);
  r = later(400000);
  CHECK(r.values.get(kSensorFault, 0) == 1 && !(r.values.find(kAlarm) != nullptr) && !(r.values.find(kTurbidity) != nullptr));
  volts = 4.0f;
  r = later();
  CHECK(r.values.get(kSensorFault, 9) == 0 && (r.values.find(kTurbidity) != nullptr));
  // The D0 pin was not cut
  uncut = true;
  later();
  r = later(400000);
  CHECK(r.values.get(kSensorFault, 0) == 1);
  uncut = false;

  // Nearly empty battery: the probe stays off
  later();
  fakeBatteryMv = 3200;
  const int then = looks;
  for (uint32_t t = 0; t < 3000000; t += 2000) { delay(2000); CHECK(!reportNow()); }
  CHECK(looks == then);
  fakeBatteryMv = 3900;

  // The other probe
  fakeSettings[kProbeType] = 2;
  fakeSettings[kThreshold] = 0;
  cleanThere = true;
  r = report();
  CHECK(r.values.get(kTurbidity, 0) == 32 && r.values.get(kTemperature, 0) == 219);
  CHECK(onMs >= 30000 && onMs < 34000 && !Serial1.open);
  fakeSettings[kCalibrate] = 400;  // it is really 4.00 NTU
  ntu = 3.2f;
  r = report();
  CHECK(r.values.get(kTurbidity, 0) == 40);
  int runs = looks;
  for (int i = 0; i < 4; i++) r = later();
  CHECK(looks == runs + 1);  // hourly
  cleanThere = false;
  r = later(3700000);
  CHECK(!(r.values.find(kTurbidity) != nullptr));
  r = later(400000);
  CHECK(r.values.get(kSensorFault, 0) == 1 && !(r.values.find(kTemperature) != nullptr));

  std::printf(failures ? "%d checks failed\n" : "Sketch: all checks passed\n", failures);
  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}

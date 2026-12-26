// Runs on a computer: tests/run.sh
#include <cstdio>
#include <cstdlib>

#include "../firmware/turbidity_sensor/clean_probe.h"
#include "../firmware/turbidity_sensor/turbidity_math.h"

static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failures++; } } while (0)
static bool near(float a, float b, float by) { return fabsf(a - b) <= by; }
static uint16_t rawOf(float pinMv) { return static_cast<uint16_t>(pinMv * 4096 / 3000); }

int main() {
  using namespace turbidity;
  const uint32_t MIN = 60000;

  // From the pin back to the probe: 104 k over 47 k
  CHECK(near(probeVolts(rawOf(4200 * 47.0f / 104)), 4.2f, 0.003f));
  CHECK(4500 * 47.0f / 104 < 3000);  // the probe's highest voltage stays inside the range
  CHECK(plausibleVolts(4.5f) && plausibleVolts(0.3f) && !plausibleVolts(0) && !plausibleVolts(6));
  // An uncut D0 pin: 10 k to 3.3 V against 47 k to ground
  CHECK(!quietAtRest(rawOf(3300.0f * 47 / 57)));
  CHECK(quietAtRest(rawOf(100)));

  // DFRobot's formula, and back
  CHECK(near(formula(4.2f), 0.5f, 1) && formula(4.4f) == 0 && formula(2.4f) == kMuddyTop);
  for (float v = 2.7f; v < 4.19f; v += 0.05f) CHECK(near(formulaBack(formula(v)), v, 0.003f));
  float last = kMuddyTop + 1;
  for (float v = 2.56f; v < 4.3f; v += 0.01f) { CHECK(formula(v) <= last); last = formula(v); }

  {  // Muddy: without calibration a probe that gives 3.9 V in clear water is far off
    Calibration c = fresh(kMuddy);
    CHECK(toNtu(c, 3.9f) > 900);
    CHECK(calibrate(c, 3.9f, 0.01f) && toNtu(c, 3.9f) < 1);
    CHECK(near(toNtu(c, 3.9f * 3.5f / 4.2f), formula(3.5f), 5));  // the rest scales with it
    CHECK(calibrate(c, 3.5f, 800) && near(toNtu(c, 3.5f), 800, 1) && toNtu(c, 3.9f) < 1);
    const Calibration before = c;
    CHECK(!calibrate(c, 2.5f, 0.01f));   // mud can't be clear water
    CHECK(!calibrate(c, 3.9f, 500));     // and clear water not muddy
    CHECK(!calibrate(c, 1.0f, 2000));    // beyond the range
    CHECK(!calibrate(c, 3.5f, 9000));
    CHECK(c.zero == before.zero && c.gain == before.gain);
    CHECK(sound(c, kMuddy) && !sound(c, kClean));
    CHECK(toNtu(c, 0.5f) <= kMuddyTop);
  }
  {  // Clean
    Calibration c = fresh(kClean);
    CHECK(toNtu(c, 12.3f) == 12.3f);
    CHECK(calibrate(c, 0.8f, 0.01f) && toNtu(c, 0.8f) < 0.02f && toNtu(c, 0.1f) == 0);
    CHECK(calibrate(c, 95.8f, 100) && near(toNtu(c, 95.8f), 100, 0.1f) && toNtu(c, 0.8f) < 0.05f);
    CHECK(!calibrate(c, 95.8f, 1) && !calibrate(c, 95.8f, 400) && !calibrate(c, 0.9f, 100));
    CHECK(near(toNtu(c, 95.8f), 100, 0.1f) && sound(c, kClean));
  }
  Calibration damaged = {NAN, NAN, kMuddy};
  CHECK(!sound(damaged, kMuddy));

  {  // Warnings
    CloudyWatch w;
    CHECK(!w.update(5000, 0, 0, 0));  // off at first
    CHECK(!w.update(60, 50, 30 * MIN, 0) && !w.update(60, 50, 30 * MIN, 29 * MIN) && w.update(60, 50, 30 * MIN, 30 * MIN));
    CHECK(w.update(46, 50, 30 * MIN, 31 * MIN) && !w.update(45, 50, 30 * MIN, 32 * MIN));
    w.update(60, 50, 30 * MIN, 40 * MIN);
    w.update(40, 50, 30 * MIN, 50 * MIN);  // a short cloud starts over
    CHECK(!w.update(60, 50, 30 * MIN, 75 * MIN));
    const uint32_t late = UINT32_MAX - MIN;
    CloudyWatch v;
    CHECK(!v.update(60, 50, 5 * MIN, late) && v.update(60, 50, 5 * MIN, late + 5 * MIN));
  }
  {
    float list[8] = {100, 900, 102, 0, 101, 99, 100, 100};
    CHECK(near(middleMean(list, 8), 100.25f, 0.5f));
    float three[3] = {5, 90, 6};
    CHECK(middleMean(three, 3) == 6);
    CHECK(middleMean(list, 0) == 0);
  }
  {  // The question and the answer that the maker prints in the manual: 337.4 NTU, 21.9 °C
    using namespace cleanprobe;
    uint8_t q[kQuestionBytes];
    question(1, q);
    const uint8_t manual[8] = {1, 3, 0, 0, 0, 2, 0xC4, 0x0B};
    for (int i = 0; i < 8; i++) CHECK(q[i] == manual[i]);
    uint8_t a[12] = {0x55, 0x01, 1, 3, 4, 0x0D, 0x2E, 0, 0xDB, 0, 0, 0xFF};
    const uint16_t crc = crc16(a + 2, 7);
    a[9] = crc & 0xFF;
    a[10] = crc >> 8;
    CHECK(a[9] == 0xD8 && a[10] == 0xCD);  // as printed there
    Answer got;
    CHECK(findAnswer(a, 12, 1, got) && got.turbidity == 3374 && got.deciC == 219);
    CHECK(!findAnswer(a, 10, 1, got) && !findAnswer(a, 12, 2, got));
    a[6] ^= 1;
    CHECK(!findAnswer(a, 12, 1, got));
  }
  std::printf(failures ? "%d checks failed\n" : "Arithmetic: all checks passed\n", failures);
  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}

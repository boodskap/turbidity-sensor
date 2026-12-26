// Arithmetic and rules of the turbidity sensor. It uses no Arduino code, so it can also be tested on
// a computer. Turbidity is in NTU, the usual unit for cloudy water.
#pragma once
#include <math.h>
#include <stddef.h>
#include <stdint.h>

namespace turbidity {

enum Probe : uint8_t { kMuddy = 1, kClean = 2 };

// ---------- The probe for muddy water ----------

// It shines through the water: the more dirt, the less light arrives, and the lower its voltage.
// DFRobot's formula turns the voltage into NTU. It starts at 4.2 V for clear water and is not made
// for less than 2.5 V. The real voltage in clear water is 3.8 to 4.4 V by the maker's own data, which
// is an error of hundreds of NTU. So the voltage is first compared with that in clear water.
constexpr float kFormulaClearV = 4.2f;
constexpr float kFormulaLowV = 2.5f;
constexpr float kMuddyTop = 3000;  // cloudier than this it only says "at least 3000"

// 12 bits over 3.0 V, behind 10 k + 47 k over 47 k
inline float probeVolts(uint16_t raw) { return raw * (3.0f / 4096) * (104.0f / 47); }

// Below: a cut signal wire. Above: more than the probe can give.
inline bool plausibleVolts(float v) { return v > 0.1f && v < 4.9f; }
// With the probe off there must be next to nothing on the pin. The radio board's resistor on a D0
// pin that was not cut puts 2.7 V there.
inline bool quietAtRest(uint16_t raw) { return raw < 400; }

inline float formula(float v) {
  if (v < kFormulaLowV) return kMuddyTop;
  const float ntu = (-1120.4f * v + 5742.3f) * v - 4352.9f;
  return ntu < 0 ? 0 : ntu > kMuddyTop ? kMuddyTop : ntu;
}
// The voltage at which the formula gives this many NTU
inline float formulaBack(float ntu) {
  const float inside = 5742.3f * 5742.3f - 4 * 1120.4f * (4352.9f + ntu);
  return (5742.3f + sqrtf(inside < 0 ? 0 : inside)) / (2 * 1120.4f);
}

// ---------- Calibration ----------

// One point in clear water, and if wanted a second one in water of known turbidity.
// muddy: zero is the voltage in clear water. clean: zero is what the probe shows at 0 NTU.
struct Calibration {
  float zero;
  float gain;
  uint8_t probe;
};

inline Calibration fresh(uint8_t probe) {
  Calibration c;
  c.probe = probe;
  c.gain = 1;
  c.zero = probe == kMuddy ? kFormulaClearV : 0;
  return c;
}

// signal: volts from the probe for muddy water, or NTU as the one for clean water sends it.
inline float toNtu(const Calibration& c, float signal) {
  float ntu;
  if (c.probe == kMuddy) {
    ntu = formula(signal * kFormulaClearV / c.zero) * c.gain;
    if (ntu > kMuddyTop) ntu = kMuddyTop;
  } else {
    ntu = (signal - c.zero) * c.gain;
  }
  return ntu < 0 ? 0 : ntu;
}

// Up to here the known water counts as the clear one, above it sets the slope.
inline float clearLimit(uint8_t probe) { return probe == kMuddy ? 10 : 2; }

// Returns false, and leaves the calibration as it was, if the probe's value can't belong to that
// water: then the probe is dirty, in the wrong liquid, or the wrong number was typed.
inline bool calibrate(Calibration& c, float signal, float trueNtu) {
  Calibration n = c;
  if (trueNtu <= clearLimit(c.probe)) {
    if (c.probe == kMuddy) {
      n.zero = signal * kFormulaClearV / formulaBack(trueNtu / c.gain);
      if (!(n.zero >= 3.2f && n.zero <= 4.8f)) return false;
    } else {
      n.zero = signal - trueNtu / c.gain;
      if (!(n.zero >= -30 && n.zero <= 30)) return false;
    }
  } else {
    Calibration plain = c;
    plain.gain = 1;
    const float shown = toNtu(plain, signal);
    // Too close to clear water or to the end of the range to say anything about the slope
    if (shown < clearLimit(c.probe) || (c.probe == kMuddy && shown >= kMuddyTop)) return false;
    n.gain = trueNtu / shown;
    const float most = c.probe == kMuddy ? 5 : 2;
    if (!(n.gain >= 1 / most && n.gain <= most)) return false;
  }
  c = n;
  return true;
}

// Whether a calibration from the flash can be used
inline bool sound(const Calibration& c, uint8_t probe) {
  if (c.probe != probe || !(c.gain >= 0.19f && c.gain <= 5.1f)) return false;
  return probe == kMuddy ? c.zero >= 3.1f && c.zero <= 4.9f : c.zero >= -31 && c.zero <= 31;
}

// ---------- Readings ----------

// Mean of the middle half. Leaves out bubbles and specks that pass by. Sorts the list in place.
inline float middleMean(float* values, size_t count) {
  if (count == 0) return 0;
  for (size_t i = 1; i < count; i++) {
    const float v = values[i];
    size_t j = i;
    for (; j > 0 && values[j - 1] > v; j--) values[j] = values[j - 1];
    values[j] = v;
  }
  const size_t from = (count + 1) / 4, to = count - from;
  float sum = 0;
  for (size_t i = from; i < to; i++) sum += values[i];
  return sum / (to - from);
}

// Says yes once the water has been too cloudy for a while. It ends a tenth below the limit.
class CloudyWatch {
 public:
  bool update(float ntu, int32_t limit, uint32_t delayMs, uint32_t now) {
    if (limit <= 0) {
      over_ = alarm_ = false;
    } else if (alarm_) {
      if (ntu <= limit * 0.9f) over_ = alarm_ = false;
    } else if (ntu <= limit) {
      over_ = false;
    } else {
      if (!over_) since_ = now;
      over_ = true;
      alarm_ = now - since_ >= delayMs;
    }
    return alarm_;
  }
  void unknown() { over_ = alarm_ = false; }
  bool alarm() const { return alarm_; }

 private:
  bool over_ = false, alarm_ = false;
  uint32_t since_ = 0;
};

// Two bad looks in a row make a fault, and one good look ends it.
class FaultWatch {
 public:
  void update(bool good) { bad_ = good ? 0 : bad_ < 2 ? bad_ + 1 : 2; }
  bool fault() const { return bad_ >= 2; }

 private:
  uint8_t bad_ = 0;
};

}  // namespace turbidity

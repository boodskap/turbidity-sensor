// Solar turbidity sensor: Seeed XIAO nRF52840 + Wio-SX1262 + one of two bought probes that hang in the
// water. The cheap one shines through muddy water and gives a voltage. The other one measures the light
// that clean water scatters, and answers over RS485. The setting probe_type says which one it is.
// Sleeping, radio, LoRaWAN and settings are in sensor_node.h, which every sensor product shares.
#include <OneWire.h>

#include "clean_probe.h"
#include "sensor_node.h"
#include "turbidity_math.h"

constexpr uint8_t PIN_PROBE_POWER = D6;  // HIGH switches the probe's supply and the RS485 chip on
// Cut the XIAO's D0 pin when wiring by hand: the radio board pulls it to 3V3
constexpr uint8_t PIN_SIGNAL = D0;  // muddy: the probe's voltage, divided. clean: from the RS485 chip
constexpr uint8_t PIN_DATA = D7;    // muddy: the thermometer's data wire. clean: to the RS485 chip.
                                    // LOW keeps the RS485 chip off PIN_SIGNAL
constexpr uint32_t CONVERSION_MS = 400;  // the DS18B20 needs 375 ms for steps of 0.125 °C
constexpr uint32_t ANSWER_MS = 500;
constexpr uint32_t BETWEEN_QUESTIONS_MS = 500;  // the maker asks for more than 200 ms

constexpr const char* CALIBRATION_FILE = "/turbid";
struct Kept {
  turbidity::Calibration calibration;
  int32_t handled;  // the setting `calibrate` that was last acted on
};

OneWire thermometer(PIN_DATA);
turbidity::CloudyWatch cloudy;
turbidity::FaultWatch faultWatch;
Kept kept;
bool keptLoaded = false;

float signalNow = 0;  // volts or NTU, before the calibration
bool good = false;
bool warm = false;    // there is a temperature
int16_t deciC = 0;
bool haveLook = false;
uint32_t lookedAt = 0;

bool alarmTold = false, faultTold = false;  // as the receiver knows them
bool alarmSent = false, faultSent = false;  // as in the report on its way

uint8_t probeType() { return setting(sensorlink::kProbeType) == turbidity::kClean ? turbidity::kClean : turbidity::kMuddy; }

// ---------- The probe for muddy water ----------

void startThermometer() {
  if (!thermometer.reset()) return;
  thermometer.skip();
  thermometer.write(0x4E);  // write the scratchpad: two spare bytes and the resolution
  thermometer.write(0);
  thermometer.write(0);
  thermometer.write(0x5F);
  thermometer.reset();
  thermometer.skip();
  thermometer.write(0x44);  // measure
}

bool readThermometer() {
  uint8_t data[9];
  if (!thermometer.reset()) return false;
  thermometer.skip();
  thermometer.write(0xBE);
  for (uint8_t& b : data) b = thermometer.read();
  if (OneWire::crc8(data, 8) != data[8] || data[4] != 0x5F) return false;
  const int16_t raw = static_cast<int16_t>(data[1] << 8 | data[0]);
  if (raw == 0x0550) return false;  // 85 °C is what it shows when it has not measured
  deciC = lroundf(raw / 1.6f);
  return true;
}

bool lookMuddy() {
  pinMode(PIN_SIGNAL, INPUT);
  delay(20);
  if (!turbidity::quietAtRest(analogRead(PIN_SIGNAL))) return false;
  pinMode(PIN_DATA, INPUT);
  digitalWrite(PIN_PROBE_POWER, HIGH);
  delay(MUDDY_WARM_UP_MS > CONVERSION_MS ? MUDDY_WARM_UP_MS - CONVERSION_MS : 0);
  startThermometer();
  delay(CONVERSION_MS);
  warm = readThermometer();
  digitalWrite(PIN_DATA, LOW);
  pinMode(PIN_DATA, OUTPUT);
  delay(10);
  float volts[MUDDY_SAMPLES];
  for (float& v : volts) {
    v = turbidity::probeVolts(analogRead(PIN_SIGNAL));  // sensor_node.h has set 12 bits over 3.0 V
    delay(MUDDY_SAMPLE_MS);
  }
  signalNow = turbidity::middleMean(volts, MUDDY_SAMPLES);
  return turbidity::plausibleVolts(signalNow);
}

// ---------- The probe for clean water ----------

bool askClean(cleanprobe::Answer& answer) {
  uint8_t question[cleanprobe::kQuestionBytes];
  cleanprobe::question(CLEAN_ADDRESS, question);
  while (Serial1.available()) Serial1.read();
  Serial1.write(question, sizeof question);
  uint8_t got[40];
  size_t length = 0;
  const uint32_t start = millis();
  while (millis() - start < ANSWER_MS) {
    while (Serial1.available() && length < sizeof got) got[length++] = Serial1.read();
    if (cleanprobe::findAnswer(got, length, CLEAN_ADDRESS, answer)) return true;
    delay(5);
  }
  return false;
}

bool lookClean() {
  digitalWrite(PIN_PROBE_POWER, HIGH);
  Serial1.setPins(PIN_SIGNAL, PIN_DATA);
  Serial1.begin(CLEAN_BAUD);
  // The RS485 chip lets go of this wire while it sends
  pinMode(PIN_SIGNAL, INPUT_PULLUP);
  delay(CLEAN_WARM_UP_MS);
  float ntu[3];
  uint8_t count = 0;
  for (uint8_t i = 0; i < CLEAN_TRIES && count < 3; i++) {
    cleanprobe::Answer answer;
    if (askClean(answer)) {
      ntu[count++] = static_cast<float>(answer.turbidity) / CLEAN_STEPS_PER_NTU;
      deciC = answer.deciC;
    }
    delay(BETWEEN_QUESTIONS_MS);
  }
  Serial1.end();
  if (count < 3) return false;
  signalNow = turbidity::middleMean(ntu, 3);
  warm = true;
  return true;
}

// ---------- A look at the water ----------

void allOff() {
  digitalWrite(PIN_PROBE_POWER, LOW);
  digitalWrite(PIN_DATA, LOW);
  pinMode(PIN_DATA, OUTPUT);
  pinMode(PIN_SIGNAL, INPUT_PULLDOWN);
}

void loadCalibration() {
  if (!keptLoaded && !readFile(CALIBRATION_FILE, &kept, sizeof kept)) {
    // Never act on a number whose moment may be long past: the probe is in other water by now
    kept.calibration = turbidity::fresh(probeType());
    kept.handled = setting(sensorlink::kCalibrate);
    writeFile(CALIBRATION_FILE, &kept, sizeof kept);
  }
  keptLoaded = true;
  // The other probe was connected, or the file is damaged
  if (!turbidity::sound(kept.calibration, probeType())) kept.calibration = turbidity::fresh(probeType());
}

bool wantsCalibration() { return keptLoaded && setting(sensorlink::kCalibrate) != kept.handled; }

// Acts once on each new number. The receiver may send the same one many times.
void calibrateIfAsked() {
  if (!wantsCalibration()) return;
  const int32_t wanted = setting(sensorlink::kCalibrate);
  if (wanted != 0) {
    if (!good) return;  // try again at the next look
    turbidity::calibrate(kept.calibration, signalNow, wanted / 100.0f);
  }
  kept.handled = wanted;
  writeFile(CALIBRATION_FILE, &kept, sizeof kept);
}

float ntuNow() { return turbidity::toNtu(kept.calibration, signalNow); }

void look() {
  loadCalibration();
  warm = false;
  good = probeType() == turbidity::kClean ? lookClean() : lookMuddy();
  allOff();
  stillRunning();
  lookedAt = millis();
  haveLook = true;
  faultWatch.update(good);
  calibrateIfAsked();
  if (good) cloudy.update(ntuNow(), setting(sensorlink::kThreshold), setting(sensorlink::kAlarmDelayMin) * 60000UL, lookedAt);
  else if (faultWatch.fault()) cloudy.unknown();
}

uint32_t lookEveryMs() {
  if (!good && !faultWatch.fault()) return LOOK_AFTER_FAULT_MS;
  return probeType() == turbidity::kClean ? LOOK_CLEAN_MS : LOOK_MUDDY_MS;
}

// ---------- What every sensor product has to give ----------

void prepareSensor() {
  digitalWrite(PIN_PROBE_POWER, LOW);
  pinMode(PIN_PROBE_POWER, OUTPUT);
  allOff();
}

void measure(sensorlink::Report& report, float) {
  static uint8_t lastType = 0;
  // A report soon after a look repeats it, to spare the battery
  const bool due = millis() - lookedAt >= lookEveryMs() - 60000;
  if (!haveLook || due || lastType != probeType() || wantsCalibration()) look();
  lastType = probeType();
  alarmSent = cloudy.alarm();
  faultSent = faultWatch.fault();
  if (good) report.values.add(sensorlink::kTurbidity, lroundf(ntuNow() * 10));
  if (warm) report.values.add(sensorlink::kTemperature, deciC);
  // Nothing is known about the water during a fault, so no all-clear is sent then
  if (!faultSent) report.values.add(sensorlink::kAlarm, alarmSent);
  report.values.add(sensorlink::kSensorFault, faultSent);
}

// Asked every two seconds during sleep.
bool reportNow() {
  static bool tooEmpty = false;
  if (haveLook && millis() - lookedAt >= lookEveryMs()) {
    // Leave the probe off when the battery is nearly empty
    tooEmpty = readBatteryMv() < BATTERY_STOP_MV;
    if (tooEmpty) lookedAt = millis();
    else look();
  }
  if (tooEmpty) return false;
  return cloudy.alarm() != alarmTold || faultWatch.fault() != faultTold;
}

void reported(bool delivered) {
  if (!delivered) return;
  alarmTold = alarmSent;
  faultTold = faultSent;
}

void setup() { beginNode(); }
void loop() { runNode(); }

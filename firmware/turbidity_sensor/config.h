// Settings built into the turbidity sensor. The parts marked SAME must match the receiver's config.h.
// The same program goes on every sensor: what differs from home to home (the link, the LoRaWAN
// keys and so on) is set over USB or by radio, and kept on the sensor.
#pragma once
#include <stdint.h>

#include "sensor_link.h"

// SAME: the key that every sensor starts with. It is public, so anybody could pose as your sensor with it.
// You need not change it here: give each sensor the key of your home over USB, which the receiver shows
// under "Add a sensor" on its page. For many units it can be quicker to put your own 16 numbers here.
constexpr uint8_t LINK_KEY[16] = {0x31, 0x9C, 0x47, 0xE0, 0x5B, 0x12, 0xAA, 0x6D,
                                  0x84, 0x3F, 0xC1, 0x70, 0x2E, 0xD9, 0x56, 0x0B};
// SAME: radio settings for the home receiver, inside India's licence-exempt 865-868 MHz band.
constexpr uint32_t LORA_HZ = 865402500;
constexpr uint32_t LORA_BANDWIDTH_HZ = 125000;
constexpr uint8_t LORA_SPREADING = 9;
constexpr uint8_t LORA_CODING = 7;
constexpr uint8_t LORA_SYNC = 0x12;
constexpr uint16_t LORA_PREAMBLE = 12;

constexpr uint32_t ANSWER_WAIT_MS = 1200;  // how long to listen for the receiver's answer

constexpr int8_t POWER_START_DBM = 14;
constexpr int8_t POWER_MIN_DBM = 2;
constexpr int8_t POWER_MAX_DBM = 20;

// LoRaWAN region: IN865, EU868, US915, AU915, AS923, AS923_2, AS923_3, AS923_4, KR920 or CN470.
// US915 and AU915 usually need sub-band 2, CN470 sub-band 1, the others 0.
#define LORAWAN_REGION IN865
constexpr uint8_t LORAWAN_SUB_BAND = 0;
constexpr uint8_t LORAWAN_PORT = 1;
// The Things Network allows 30 s of sending a day, which is 1250 ms an hour.
constexpr uint32_t LORAWAN_AIRTIME_MS_PER_HOUR = 1250;

// What this product is, and its settings with their first values. They can be changed on the
// receiver's web page, from the LoRaWAN gateway and over USB. Codes are in sensor_link.h.
constexpr sensorlink::ProductCode PRODUCT = sensorlink::kTurbidityProduct;
constexpr const char* PRODUCT_NAME = "Turbidity sensor";
static const sensorlink::Item PRODUCT_SETTINGS[] = {
    {sensorlink::kPeriodS, 900},
    {sensorlink::kProbeType, 1},       // 1 the probe for muddy water, 2 the one for clean water
    {sensorlink::kThreshold, 0},       // warn when cloudier than this many NTU, 0 for no warning
    {sensorlink::kAlarmDelayMin, 30},  // but only when it stays that way this long
    {sensorlink::kCalibrate, 0},       // true NTU x 100 of the water that the probe is in now
};

// The probe is only on while it is read. It looks again after this long, also between two reports.
constexpr uint32_t LOOK_MUDDY_MS = 900000;
constexpr uint32_t LOOK_CLEAN_MS = 3600000;  // this probe has to run for half a minute each time
constexpr uint32_t LOOK_AFTER_FAULT_MS = 300000;

// The probe for muddy water: DFRobot SEN0189 and others with a 0 to 4.5 V output
constexpr uint32_t MUDDY_WARM_UP_MS = 1000;  // its maker says that it answers within 0.5 s
constexpr uint16_t MUDDY_SAMPLES = 50;       // spread over a second, so that a passing speck counts little
constexpr uint32_t MUDDY_SAMPLE_MS = 20;

// The probe for clean water: Renke RS-ZD-N01 and the same one from DFRobot, SEN0710
constexpr uint32_t CLEAN_WARM_UP_MS = 30000;  // "response time up to 30 s" in its manual
constexpr uint8_t CLEAN_ADDRESS = 1;          // address and speed as it leaves the factory
constexpr uint32_t CLEAN_BAUD = 4800;
constexpr int32_t CLEAN_STEPS_PER_NTU = 10;   // 100 for the model with a range of 50 NTU
constexpr uint8_t CLEAN_TRIES = 6;            // questions at most, for three good answers

// Battery limits for a 3.7 V lithium cell
constexpr uint16_t BATTERY_SAVE_MV = 3550;    // below this, report hourly
constexpr uint16_t BATTERY_STOP_MV = 3300;    // below this, stop measuring and wait for sun
constexpr uint16_t BATTERY_SAVE_PERIOD_S = 3600;

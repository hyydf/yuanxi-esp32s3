#include "battery_monitor.h"

#ifndef BATTERY_CHARGE_PIN
#define BATTERY_CHARGE_PIN -1
#endif

namespace BatteryMonitor {
namespace {

constexpr uint8_t kAdcPin = 10;
// Placeholder until Config::monitorSeconds() is applied at boot (30 min
// default, 10 s .. 24 h). Keep it in step with config_store.cpp.
constexpr uint32_t kDefaultSampleIntervalMs = 1800UL * 1000UL;
constexpr uint8_t kSamples = 8;

BatteryStatus current = {};
uint16_t samples[kSamples] = {};
uint8_t sampleCount = 0;
uint8_t sampleIndex = 0;
uint32_t lastSampleAt = 0;
volatile uint32_t sampleIntervalMs = kDefaultSampleIntervalMs;
SemaphoreHandle_t mutex = nullptr;

uint8_t percentFromMv(uint16_t mv) {
  static const uint16_t voltage[] = {
      3300, 3450, 3550, 3650, 3700, 3750,
      3800, 3850, 3920, 4000, 4100, 4200};
  static const uint8_t percent[] = {
      0, 5, 10, 20, 30, 40, 50, 60, 70, 82, 92, 100};
  if (mv <= voltage[0]) return 0;
  for (uint8_t i = 1; i < sizeof(voltage) / sizeof(voltage[0]); ++i) {
    if (mv <= voltage[i]) {
      const uint16_t dv = voltage[i] - voltage[i - 1];
      const int16_t dp = percent[i] - percent[i - 1];
      return static_cast<uint8_t>(
          percent[i - 1] + (mv - voltage[i - 1]) * dp / dv);
    }
  }
  return 100;
}

void sample() {
  const uint16_t vbat =
      static_cast<uint16_t>(analogReadMilliVolts(kAdcPin) * 2);
  samples[sampleIndex] = vbat;
  sampleIndex = static_cast<uint8_t>((sampleIndex + 1) % kSamples);
  if (sampleCount < kSamples) sampleCount++;

  uint32_t sum = 0;
  for (uint8_t i = 0; i < sampleCount; ++i) sum += samples[i];
  const uint16_t average = static_cast<uint16_t>(sum / sampleCount);

  BatteryStatus next = {};
  next.voltageMv = average;
  next.percent = percentFromMv(average);
  next.valid = average >= 2500 && average <= 4500;
#if BATTERY_CHARGE_PIN >= 0
  pinMode(BATTERY_CHARGE_PIN, INPUT_PULLUP);
  next.charging = digitalRead(BATTERY_CHARGE_PIN) == LOW;
#endif
  if (mutex && xSemaphoreTake(mutex, pdMS_TO_TICKS(50)) == pdTRUE) {
    current = next;
    xSemaphoreGive(mutex);
  }
}

}  // namespace

void begin() {
  mutex = xSemaphoreCreateMutex();
  analogSetPinAttenuation(kAdcPin, ADC_11db);
  sample();
  lastSampleAt = millis();
}

void loop() {
  if (millis() - lastSampleAt < sampleIntervalMs) return;
  lastSampleAt = millis();
  sample();
}

void setSampleIntervalMs(uint32_t intervalMs) {
  if (intervalMs < 10000UL) intervalMs = 10000UL;
  // Matches the 24-hour ceiling of Config::monitorSeconds().
  if (intervalMs > 86400000UL) intervalMs = 86400000UL;
  sampleIntervalMs = intervalMs;
  // Apply a shortened interval immediately; the next loop iteration samples.
  lastSampleAt = millis() - intervalMs;
}

bool status(BatteryStatus &out) {
  if (!mutex ||
      xSemaphoreTake(mutex, pdMS_TO_TICKS(50)) != pdTRUE)
    return false;
  out = current;
  xSemaphoreGive(mutex);
  return true;
}

void format(char *out, size_t size, bool compact) {
  if (!out || size == 0) return;
  BatteryStatus value = {};
  status(value);
  if (!value.valid) {
    snprintf(out, size, "%s", compact ? "--" : "电量 --");
    return;
  }
  if (compact)
    snprintf(out, size, "%u%% %.2fV",
             static_cast<unsigned>(value.percent),
             value.voltageMv / 1000.0f);
  else
    snprintf(out, size, "%s%u%% %.2fV",
             value.charging ? "充电 " : "",
             static_cast<unsigned>(value.percent),
             value.voltageMv / 1000.0f);
}

}  // namespace BatteryMonitor

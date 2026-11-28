#pragma once

#include <Arduino.h>

struct BatteryStatus {
  bool valid;
  bool charging;
  uint8_t percent;
  uint16_t voltageMv;
};

namespace BatteryMonitor {

void begin();
void loop();
void setSampleIntervalMs(uint32_t intervalMs);
bool status(BatteryStatus &out);
void format(char *out, size_t size, bool compact = false);

}  // namespace BatteryMonitor

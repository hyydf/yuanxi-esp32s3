#pragma once

#include <Arduino.h>

// Two-stage idle sleep:
//   * no user activity for lightIdleSeconds  -> light sleep (any key or web
//     request wakes; Wi-Fi stays associated)
//   * no user activity for deepIdleSeconds   -> deep sleep (Wi-Fi off)
// A button press or a real web action resets the idle clock.
namespace PowerManager {

void begin();
// Call from the Arduino loop. Sleeps once the idle thresholds are crossed.
void loop();

// A button press or a real web action (not background polling) resets idle.
void noteActivity();

bool enabled();
uint32_t lightIdleSeconds();
uint32_t deepIdleSeconds();
uint32_t intervalSeconds();
uint32_t idleSeconds();
uint32_t awakeRemainingSeconds();
const char *stageText();
const char *wakeCauseText();

// True once after a light-sleep timer wake, so the main loop can pull data and
// redraw the panel without rebooting the device.
bool takeTimerRefresh();

void setConfig(bool enabled, uint32_t lightIdleSeconds,
               uint32_t deepIdleSeconds, uint32_t intervalSeconds);
String statusJson();

}  // namespace PowerManager
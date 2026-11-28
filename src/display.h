#pragma once

#include <Arduino.h>

#include "canvas.h"

namespace Display {

// Powers up the SPI bus and initialises the panel. Returns false when the
// controller stays busy, which usually means the FPC is reversed or missing.
bool begin();
bool ready();

// Full refresh. A four-color panel cannot do partial updates reliably, so the
// whole 400x300 frame is pushed and refreshed each time.
bool flush(Canvas &canvas);

// Clears the panel to white.
void clear();

// Puts the controller into its low-power state before deep sleep.
void sleep();

uint32_t refreshCount();
uint32_t lastRefreshDurationMs();
bool busyHealthy();
int busyIdleLevel();
void setController(uint8_t controller);
uint32_t lastRefreshMs();
const char *driverName();

// Shared canvas, so the UI layer never allocates a second 30 KB frame.
Canvas &canvas();

}  // namespace Display

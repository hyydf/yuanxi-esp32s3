#include "display.h"

#include "official_epd_adapter.h"

extern "C" {
#include "epd.h"
}

namespace Display {
namespace {

Canvas sharedCanvas;
uint32_t lastRefreshAt = 0;
uint32_t refreshCounter = 0;
uint32_t lastRefreshDuration = 0;

}  // namespace

bool begin() {
  const bool ok = OfficialEpd::begin();
  lastRefreshAt = millis();
  return ok;
}

bool ready() { return OfficialEpd::isReady(); }

void clear() {
  if (!ready()) return;
  Canvas &c = canvas();
  c.clear(true);
  flush(c);
}

bool flush(Canvas &canvas) {
  if (!ready()) return false;
  const uint32_t started = millis();
  const bool ok = OfficialEpd::flush(canvas);
  lastRefreshAt = millis();
  lastRefreshDuration = lastRefreshAt - started;
  if (ok) refreshCounter++;
  return ok;
}

uint32_t refreshCount() { return refreshCounter; }
uint32_t lastRefreshDurationMs() { return lastRefreshDuration; }
bool busyHealthy() { return true; }
int busyIdleLevel() { return 1; }
void setController(uint8_t controller) {
  (void)controller;
  (void)epd_save_panel_config(EPD_PANEL_REF_JD79668_42_BWRY, 1);
}

void sleep() {}

uint32_t lastRefreshMs() { return lastRefreshAt; }

const char *driverName() { return epd_panel_name(epd_get_panel()); }

Canvas &canvas() { return sharedCanvas; }

}  // namespace Display

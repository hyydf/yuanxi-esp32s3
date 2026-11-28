#pragma once

#include <Arduino.h>

#include "ui.h"

namespace WebConsole {

void begin();

// Must be called from loop(); serves HTTP and the captive-portal DNS.
void loop();

bool configMode();
bool readyForSleep();
bool otaActive();
void requestRefreshAll();
void requestRefreshLocation();
// Called after a light-sleep timer wake: pull fresh data and redraw the panel.
void powerRefresh();

// Page currently shown on the panel.
UiPage currentPage();
void showPage(UiPage page);

// Draws the selected page and pushes it to the panel.
void renderActive();

// True while a full panel refresh is in flight.
bool busy();
void setDisplayReady(bool ready);

void logEvent(const char *format, ...);

}  // namespace WebConsole

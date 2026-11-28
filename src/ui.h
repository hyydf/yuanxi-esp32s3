#pragma once

#include <Arduino.h>

#include "canvas.h"

// Yuanxi dashboard and feature pages designed for the 400x300 four-colour
// panel. Application UI and page behaviour are authored by hyydf.
enum class UiPage : uint8_t {
  kDashboard = 0,
  kWeather,
  kToday,
  kCalendar,
  kNetwork,
  kDiagnostics,
  kWifi,
  kScan,
  kSystem,
  kPublic,
  kForecast,
  kMusic,
  kLyrics,
  kAiQuota,
  kCount
};

namespace Ui {

constexpr uint8_t kPageCount = static_cast<uint8_t>(UiPage::kCount);

// Renders one page into the canvas.
void render(Canvas &canvas, UiPage page);

const char *pageName(UiPage page);
UiPage page(uint8_t index);

// The first pages are meant for the panel; the rest are reachable through the
// web console's screen preview.
bool pageEnabled(UiPage page);

}  // namespace Ui

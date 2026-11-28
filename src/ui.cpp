#include "ui.h"

#include <Arduino.h>
#include <esp_system.h>
#include <WiFi.h>

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "chinese_calendar.h"
#include "config_store.h"
#include "display.h"
#include "media_store.h"
#include "mqtt_bridge.h"
#include "net_monitor.h"
#include "power_manager.h"
#include "serial_bridge.h"
#include "version.h"
#include "weather.h"
#include "ai_quota.h"
#include "battery_monitor.h"
extern "C" {
#include "weather_icons_qw.h"
}

namespace Ui {
namespace {

constexpr int16_t PANEL_W = Canvas::W;
// Keep a narrow right-side rail free for the physical-button legend.
constexpr int16_t W = PANEL_W - 22;
constexpr int16_t H = Canvas::H;
constexpr int16_t MARGIN = 10;
constexpr int16_t HEADER_RULE_Y = 29;
constexpr int16_t CONTENT_TOP = 39;

bool hasText(const char *text) {
  return text && text[0] != '\0';
}

void drawDottedHLine(Canvas &c, int16_t x, int16_t y, int16_t w) {
  for (int16_t px = x; px < x + w; px += 8) {
    const int16_t run = static_cast<int16_t>(x + w - px);
    c.hLine(px, y, run < 6 ? run : 6, true);
  }
}

void drawDottedVLine(Canvas &c, int16_t x, int16_t y, int16_t h) {
  for (int16_t py = y; py < y + h; py += 8) {
    const int16_t run = static_cast<int16_t>(y + h - py);
    c.vLine(x, py, run < 6 ? run : 6, true);
  }
}

int16_t drawBattery(Canvas &c, int16_t y) {
  char batteryText[32];
  BatteryMonitor::format(batteryText, sizeof(batteryText), true);
  BatteryStatus battery = {};
  BatteryMonitor::status(battery);
  const int16_t batteryWidth = c.textWidth(FONT_12, batteryText);
  const int16_t batteryX =
      static_cast<int16_t>(PANEL_W - 9 - batteryWidth);
  const int16_t iconX = static_cast<int16_t>(batteryX - 18);
  const int16_t iconY = static_cast<int16_t>(y + 4);
  c.rect(iconX, iconY, 12, 8, true);
  c.pixel(static_cast<int16_t>(iconX + 12), static_cast<int16_t>(iconY + 2), true);
  c.pixel(static_cast<int16_t>(iconX + 12), static_cast<int16_t>(iconY + 3), true);
  c.pixel(static_cast<int16_t>(iconX + 12), static_cast<int16_t>(iconY + 4), true);
  if (battery.valid && battery.percent > 0) {
    const int16_t fill =
        static_cast<int16_t>((battery.percent * 8 + 99) / 100);
    c.fillRect(static_cast<int16_t>(iconX + 2),
               static_cast<int16_t>(iconY + 2), fill, 4, true);
  }
  if (battery.charging) {
    c.line(static_cast<int16_t>(iconX - 4),
           static_cast<int16_t>(iconY - 1), iconX,
           static_cast<int16_t>(iconY - 1), true);
    c.line(iconX, static_cast<int16_t>(iconY - 1),
           static_cast<int16_t>(iconX - 3),
           static_cast<int16_t>(iconY + 3), true);
    c.line(static_cast<int16_t>(iconX - 3),
           static_cast<int16_t>(iconY + 3), iconX,
           static_cast<int16_t>(iconY + 3), true);
  }
  c.drawText(FONT_12, batteryX, y, batteryText, true);
  return iconX;
}

// The 4.2" header uses three independent top-row regions: title on the left,
// status near the optical centre, and battery on the right. The status is
// clamped between the measured title and battery bounds before drawing.
void drawHeader(Canvas &c, const char *title, const char *badge, bool badgeRed) {
  c.fillRect(0, 0, PANEL_W, HEADER_RULE_Y, false);
  c.fillRectRed(7, 4, 2, 16);

  const int16_t batteryIconX = drawBattery(c, 2);
  constexpr int16_t titleX = 14;
  constexpr int16_t titleMax = 170;
  const int16_t titleWidth = c.textWidth(FONT_16, title);
  const int16_t shownTitleWidth =
      titleWidth > titleMax ? titleMax : titleWidth;
  c.drawTextEllipsis(FONT_16, 14, 2, titleMax, title, true);

  if (badge && badge[0]) {
    constexpr int16_t badgeY = 2;
    constexpr int16_t badgeGap = 10;
    constexpr int16_t badgeCap = 180;
    const int16_t badgeLeft =
        static_cast<int16_t>(titleX + shownTitleWidth + badgeGap);
    const int16_t badgeRight =
        static_cast<int16_t>(batteryIconX - badgeGap);
    const int16_t availableWidth =
        badgeRight > badgeLeft ? static_cast<int16_t>(badgeRight - badgeLeft) : 0;
    const int16_t requestedWidth = c.textWidth(FONT_12, badge);
    if (availableWidth >= 16) {
      int16_t badgeWidth = requestedWidth < badgeCap ? requestedWidth : badgeCap;
      if (badgeWidth > availableWidth) badgeWidth = availableWidth;
      int16_t badgeX = static_cast<int16_t>(PANEL_W / 2 - badgeWidth / 2);
      if (badgeX < badgeLeft) badgeX = badgeLeft;
      if (badgeX + badgeWidth > badgeRight)
        badgeX = static_cast<int16_t>(badgeRight - badgeWidth);

      if (requestedWidth > badgeWidth)
        c.drawTextEllipsis(FONT_12, badgeX, badgeY, badgeWidth, badge, true);
      else if (badgeRed)
        c.drawTextRed(FONT_12, badgeX, badgeY, badge);
      else
        c.drawText(FONT_12, badgeX, badgeY, badge, true);
    }
  }
  drawDottedHLine(c, 12, HEADER_RULE_Y, PANEL_W - 24);
}

void drawButtonGuide(Canvas &c) {
  constexpr int16_t keyW = 14;
  constexpr int16_t keyH = 12;
  constexpr int16_t keyGap = 1;
  constexpr int16_t guideX = PANEL_W - 17;
  constexpr int16_t guideH = keyH * 4 + keyGap * 3;
  constexpr int16_t guideY = H - 25 - guideH;

  // Leave a clean physical-button rail on every page. Page content is laid out
  // within W, which stops 22 px before the panel edge. Clear the full rail so
  // the vertical sleep hint never collides with page content.
  c.fillRect(static_cast<int16_t>(PANEL_W - 22),
             static_cast<int16_t>(HEADER_RULE_Y + 2), 22,
             static_cast<int16_t>(H - 25 - (HEADER_RULE_Y + 2)), false);

  for (int16_t i = 0; i < 4; ++i) {
    const int16_t y = static_cast<int16_t>(guideY + i * (keyH + keyGap));
    if (i < 2) {
      c.fillRectYellow(guideX, y, keyW, keyH);
    } else {
      c.rect(guideX, y, keyW, keyH, true);
    }
    const int16_t cx = static_cast<int16_t>(guideX + keyW / 2);
    const int16_t cy = static_cast<int16_t>(y + keyH / 2);
    if (i == 0 || i == 1) {
      // Double horizontal chevrons: switch feature group.
      for (int16_t offset = 0; offset <= 3; offset += 3) {
        const int16_t tip = i == 0
                                ? static_cast<int16_t>(cx + 1 - offset)
                                : static_cast<int16_t>(cx - 1 + offset);
        const int16_t start =
            i == 0 ? static_cast<int16_t>(tip + 3)
                   : static_cast<int16_t>(tip - 3);
        c.line(start, static_cast<int16_t>(cy - 3), tip, cy, true);
        c.line(tip, cy, start, static_cast<int16_t>(cy + 3), true);
      }
    } else {
      // Single vertical chevron: change a page inside the feature group.
      const int16_t tipY =
          i == 2 ? static_cast<int16_t>(cy - 4)
                 : static_cast<int16_t>(cy + 4);
      const int16_t baseY =
          i == 2 ? static_cast<int16_t>(cy - 1)
                 : static_cast<int16_t>(cy + 1);
      c.line(static_cast<int16_t>(cx - 4), baseY, cx, tipY, true);
      c.line(cx, tipY, static_cast<int16_t>(cx + 4), baseY, true);
    }
  }
}

void drawFooter(Canvas &c, const char *left, const char *right, bool rightRed = false) {
  drawDottedHLine(c, 12, H - 22, PANEL_W - 24);
  constexpr int16_t rightLimit = W - 3;

  int16_t leftMax = rightLimit - 16;
  if (right && right[0]) {
    const int16_t rightW = c.textWidth(FONT_16, right);
    int16_t rightX = static_cast<int16_t>(rightLimit - rightW);
    if (rightX < 120) rightX = 120;
    leftMax = static_cast<int16_t>(rightX - 18);
    if (rightRed) {
      c.drawTextRed(FONT_16, rightX, H - 19, right);
    } else {
      c.drawText(FONT_16, rightX, H - 19, right, true);
    }
  }
  if (left && left[0] && leftMax > 16)
    c.drawTextEllipsis(FONT_16, 14, H - 19, leftMax, left, true);
}

int qweatherIconCode(int16_t code, bool night) {
  if (code == 0) return night ? 150 : 100;
  if (code == 1) return night ? 151 : 101;
  if (code == 2) return night ? 152 : 102;
  if (code == 3) return 104;
  if (code == 45 || code == 48) return 501;
  if (code == 51 || code == 53 || code == 55) return 309;
  if (code == 56 || code == 57) return 313;
  if (code == 61) return 305;
  if (code == 63) return 306;
  if (code == 65) return 307;
  if (code == 66 || code == 67) return 314;
  if (code == 71) return 400;
  if (code == 73) return 401;
  if (code == 75) return 402;
  if (code == 77) return 407;
  if (code == 80 || code == 81 || code == 82) return 300;
  if (code == 85 || code == 86) return 405;
  if (code == 95) return 302;
  if (code == 96 || code == 99) return 304;
  return 999;
}

fb_color_t weatherIconColor(int16_t code, bool night) {
  if (code >= 95) return COLOR_RED;
  if (code == 0 || code == 1 || code == 2 || code == 45 || code == 48) {
    return night ? COLOR_BLACK : COLOR_YELLOW;
  }
  if (code >= 71 && code <= 77) return COLOR_YELLOW;
  return COLOR_BLACK;
}

// Use the qweather-icons v1.8.0 bitmaps distributed with the upstream display
// components. The application reports WMO weather codes, so only the lookup is
// adapted here; the icon artwork itself is untouched.
void drawWeatherIcon(Canvas &c, int16_t cx, int16_t cy, int16_t r,
                     int16_t code, bool night) {
  int actual = 0;
  const int wanted = r >= 20 ? QW_ICON_LARGE_SIZE : QW_ICON_SMALL_SIZE;
  const uint8_t *bitmap =
      qw_icon_bitmap(qweatherIconCode(code, night), wanted, &actual);
  if (!bitmap || actual <= 0) return;
  c.drawBitmap(static_cast<int16_t>(cx - actual / 2),
               static_cast<int16_t>(cy - actual / 2), actual, actual, bitmap,
               weatherIconColor(code, night));
}

void formatDuration(uint32_t seconds, char *out, size_t size) {
  const uint32_t d = seconds / 86400;
  const uint32_t h = (seconds % 86400) / 3600;
  const uint32_t m = (seconds % 3600) / 60;
  if (d > 0) snprintf(out, size, "%lud %02lu:%02lu", static_cast<unsigned long>(d), static_cast<unsigned long>(h), static_cast<unsigned long>(m));
  else snprintf(out, size, "%02lu:%02lu:%02lu", static_cast<unsigned long>(h), static_cast<unsigned long>(m), static_cast<unsigned long>(seconds % 60));
}

bool localTime(struct tm &out) {
  const time_t now = time(nullptr);
  if (now < 1700000000) return false;
  localtime_r(&now, &out);
  return true;
}

const char *resetReasonName(esp_reset_reason_t reason) {
  switch (reason) {
    case ESP_RST_POWERON: return "复位:上电";
    case ESP_RST_EXT: return "复位:外部";
    case ESP_RST_SW: return "复位:软件";
    case ESP_RST_PANIC: return "复位:异常";
    case ESP_RST_INT_WDT: return "复位:中断看门狗";
    case ESP_RST_TASK_WDT: return "复位:任务看门狗";
    case ESP_RST_WDT: return "复位:看门狗";
    case ESP_RST_BROWNOUT: return "复位:欠压";
    default: return "复位:未知";
  }
}

const char *flashModeName(FlashMode_t mode) {
  switch (mode) {
    case FM_QIO: return "QIO";
    case FM_QOUT: return "QOUT";
    case FM_DIO: return "DIO";
    case FM_DOUT: return "DOUT";
    default: return "未知";
  }
}

const uint8_t *numericGlyph(char ch) {
  static const uint8_t kDigits[10][5] = {
      {0x3E, 0x51, 0x49, 0x45, 0x3E},
      {0x00, 0x42, 0x7F, 0x40, 0x00},
      {0x72, 0x49, 0x49, 0x49, 0x46},
      {0x22, 0x41, 0x49, 0x49, 0x36},
      {0x18, 0x14, 0x12, 0x7F, 0x10},
      {0x27, 0x45, 0x45, 0x45, 0x39},
      {0x3E, 0x49, 0x49, 0x49, 0x32},
      {0x01, 0x71, 0x09, 0x05, 0x03},
      {0x36, 0x49, 0x49, 0x49, 0x36},
      {0x26, 0x49, 0x49, 0x49, 0x3E}};
  static const uint8_t kMinus[5] = {0x08, 0x08, 0x08, 0x08, 0x08};
  static const uint8_t kDot[5] = {0x40, 0x00, 0x00, 0x00, 0x00};
  static const uint8_t kColon[5] = {0x36, 0x00, 0x00, 0x00, 0x00};
  static const uint8_t kSlash[5] = {0x20, 0x10, 0x08, 0x04, 0x02};
  if (ch >= '0' && ch <= '9') return kDigits[ch - '0'];
  if (ch == '-') return kMinus;
  if (ch == '.') return kDot;
  if (ch == ':') return kColon;
  if (ch == '/') return kSlash;
  return nullptr;
}

int16_t drawNumericText(Canvas &c, int16_t x, int16_t y, const char *text,
                        int16_t scale, bool red = false) {
  if (!text) return x;
  int16_t cursor = x;
  for (const char *p = text; *p; ++p) {
    if (*p == ' ') {
      cursor = static_cast<int16_t>(cursor + 3 * scale);
      continue;
    }
    const uint8_t *glyph = numericGlyph(*p);
    if (!glyph) continue;
    const int16_t columns = *p == '-' ? 2 : (*p == '.' || *p == ':') ? 1 : 5;
    for (int16_t col = 0; col < columns; ++col) {
      const uint8_t bits = glyph[col];
      for (int16_t row = 0; row < 7; ++row) {
        if (!(bits & (1U << row))) continue;
        const int16_t px = static_cast<int16_t>(cursor + col * scale);
        const int16_t py = static_cast<int16_t>(y + row * scale);
        if (red) {
          c.fillRectRed(px, py, scale, scale);
        } else {
          c.fillRect(px, py, scale, scale, true);
        }
      }
    }
    cursor = static_cast<int16_t>(cursor + (columns + 1) * scale);
  }
  return cursor;
}

void drawLargeTemperature(Canvas &c, int16_t x, int16_t y, int16_t value) {
  char number[8];
  snprintf(number, sizeof(number), "%d", value);
  const int16_t after = drawNumericText(c, x, y, number, 7);
  c.drawText(FONT_16, static_cast<int16_t>(after + 3),
             static_cast<int16_t>(y + 28), "°C", true);
}

void drawCompactMetric(Canvas &c, int16_t x, int16_t y, int16_t w,
                       const char *label, const char *value, bool accent) {
  if (accent) {
    c.fillRectRed(x, static_cast<int16_t>(y + 3), 2, 10);
  } else {
    c.fillRect(x, static_cast<int16_t>(y + 3), 2, 10, true);
  }
  c.drawTextEllipsis(FONT_16, static_cast<int16_t>(x + 6), y, w - 6, label, true);
  c.drawTextEllipsis(FONT_16, static_cast<int16_t>(x + 6),
                     static_cast<int16_t>(y + 16), w - 6, value, true);
}

void drawSunSymbol(Canvas &c, int16_t cx, int16_t cy, bool yellow = true) {
  const int16_t ray = 8;
  if (yellow) {
    c.fillRectYellow(static_cast<int16_t>(cx - 3),
                     static_cast<int16_t>(cy - 3), 7, 7);
  } else {
    c.fillRect(static_cast<int16_t>(cx - 3),
               static_cast<int16_t>(cy - 3), 7, 7, true);
  }
  c.hLine(static_cast<int16_t>(cx - ray), cy, 3, true);
  c.hLine(static_cast<int16_t>(cx + ray - 2), cy, 3, true);
  c.vLine(cx, static_cast<int16_t>(cy - ray), 3, true);
  c.vLine(cx, static_cast<int16_t>(cy + ray - 2), 3, true);
  c.line(static_cast<int16_t>(cx - 6), static_cast<int16_t>(cy - 6),
         static_cast<int16_t>(cx - 4), static_cast<int16_t>(cy - 4), true);
  c.line(static_cast<int16_t>(cx + 4), static_cast<int16_t>(cy - 4),
         static_cast<int16_t>(cx + 6), static_cast<int16_t>(cy - 6), true);
  c.line(static_cast<int16_t>(cx - 6), static_cast<int16_t>(cy + 6),
         static_cast<int16_t>(cx - 4), static_cast<int16_t>(cy + 4), true);
  c.line(static_cast<int16_t>(cx + 4), static_cast<int16_t>(cy + 4),
         static_cast<int16_t>(cx + 6), static_cast<int16_t>(cy + 6), true);
}

void drawRainSymbol(Canvas &c, int16_t cx, int16_t cy) {
  c.line(cx, static_cast<int16_t>(cy - 7),
         static_cast<int16_t>(cx - 5), static_cast<int16_t>(cy - 1), true);
  c.line(static_cast<int16_t>(cx - 5), static_cast<int16_t>(cy - 1),
         static_cast<int16_t>(cx - 3), static_cast<int16_t>(cy + 7), true);
  c.line(static_cast<int16_t>(cx - 3), static_cast<int16_t>(cy + 7),
         static_cast<int16_t>(cx + 3), static_cast<int16_t>(cy + 7), true);
  c.line(static_cast<int16_t>(cx + 3), static_cast<int16_t>(cy + 7),
         static_cast<int16_t>(cx + 5), static_cast<int16_t>(cy - 1), true);
  c.line(static_cast<int16_t>(cx + 5), static_cast<int16_t>(cy - 1),
         cx, static_cast<int16_t>(cy - 7), true);
}

void drawGlobeSymbol(Canvas &c, int16_t cx, int16_t cy, int16_t r) {
  c.line(static_cast<int16_t>(cx - r), cy,
         static_cast<int16_t>(cx - r + 2), static_cast<int16_t>(cy - r), true);
  c.line(static_cast<int16_t>(cx - r + 2), static_cast<int16_t>(cy - r),
         static_cast<int16_t>(cx + r - 2), static_cast<int16_t>(cy - r), true);
  c.line(static_cast<int16_t>(cx + r - 2), static_cast<int16_t>(cy - r),
         static_cast<int16_t>(cx + r), cy, true);
  c.line(static_cast<int16_t>(cx + r), cy,
         static_cast<int16_t>(cx + r - 2), static_cast<int16_t>(cy + r), true);
  c.line(static_cast<int16_t>(cx + r - 2), static_cast<int16_t>(cy + r),
         static_cast<int16_t>(cx - r + 2), static_cast<int16_t>(cy + r), true);
  c.line(static_cast<int16_t>(cx - r + 2), static_cast<int16_t>(cy + r),
         static_cast<int16_t>(cx - r), cy, true);
  c.hLine(static_cast<int16_t>(cx - r + 1), cy, static_cast<int16_t>(2 * r - 1), true);
  c.vLine(cx, static_cast<int16_t>(cy - r + 1),
          static_cast<int16_t>(2 * r - 1), true);
  c.line(static_cast<int16_t>(cx - r + 3), static_cast<int16_t>(cy - 4),
         static_cast<int16_t>(cx + r - 3), static_cast<int16_t>(cy - 4), true);
  c.line(static_cast<int16_t>(cx - r + 3), static_cast<int16_t>(cy + 4),
         static_cast<int16_t>(cx + r - 3), static_cast<int16_t>(cy + 4), true);
}

void drawLocationSymbol(Canvas &c, int16_t cx, int16_t cy) {
  c.line(static_cast<int16_t>(cx - 5), static_cast<int16_t>(cy - 7),
         static_cast<int16_t>(cx + 5), static_cast<int16_t>(cy - 7), true);
  c.line(static_cast<int16_t>(cx + 5), static_cast<int16_t>(cy - 7),
         static_cast<int16_t>(cx + 7), static_cast<int16_t>(cy - 3), true);
  c.line(static_cast<int16_t>(cx + 7), static_cast<int16_t>(cy - 3),
         cx, static_cast<int16_t>(cy + 8), true);
  c.line(cx, static_cast<int16_t>(cy + 8),
         static_cast<int16_t>(cx - 7), static_cast<int16_t>(cy - 3), true);
  c.line(static_cast<int16_t>(cx - 7), static_cast<int16_t>(cy - 3),
         static_cast<int16_t>(cx - 5), static_cast<int16_t>(cy - 7), true);
  c.fillRectRed(static_cast<int16_t>(cx - 2),
                static_cast<int16_t>(cy - 4), 5, 5);
}

void drawCompassSymbol(Canvas &c, int16_t cx, int16_t cy) {
  drawGlobeSymbol(c, cx, cy, 8);
  c.line(static_cast<int16_t>(cx - 4), static_cast<int16_t>(cy + 4),
         cx, static_cast<int16_t>(cy - 5), true);
  c.line(cx, static_cast<int16_t>(cy - 5),
         static_cast<int16_t>(cx + 4), static_cast<int16_t>(cy + 4), true);
  c.fillRectRed(static_cast<int16_t>(cx - 1),
                static_cast<int16_t>(cy - 1), 3, 3);
}

void drawNetworkSymbol(Canvas &c, int16_t cx, int16_t cy) {
  c.rect(static_cast<int16_t>(cx - 8), static_cast<int16_t>(cy - 6),
         17, 14, true);
  c.hLine(static_cast<int16_t>(cx - 5), static_cast<int16_t>(cy - 2), 4, true);
  c.hLine(static_cast<int16_t>(cx + 2), static_cast<int16_t>(cy - 2), 4, true);
  c.hLine(static_cast<int16_t>(cx - 5), static_cast<int16_t>(cy + 3), 4, true);
  c.hLine(static_cast<int16_t>(cx + 2), static_cast<int16_t>(cy + 3), 4, true);
}

// --- pages -----------------------------------------------------------------

void renderDashboard(Canvas &c) {
  const auto &cfg = Config::get();
  WeatherNow now = {};
  Weather::copyNow(now);
  struct tm tmv = {};
  const bool timeOk = localTime(tmv);

  char clock[16] = "--:--";
  char date[32] = "等待 NTP";
  if (timeOk) {
    snprintf(clock, sizeof(clock), "%02d:%02d", tmv.tm_hour, tmv.tm_min);
    snprintf(date, sizeof(date), "%d-%02d-%02d %s", tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday,
             ChineseCalendar::weekdayName(static_cast<uint8_t>(tmv.tm_wday)));
  }

  c.clear(true);
  drawHeader(c, "鸢息 · 总览", Display::ready() ? "墨水屏就绪" : "屏幕未连接", !Display::ready());

  drawNumericText(c, MARGIN, 42, clock, 6);
  c.drawText(FONT_16, MARGIN, 98, date, true);
  drawDottedVLine(c, 210, 42, 82);

  if (now.valid) {
    drawLargeTemperature(c, 224, 40, now.tempC);
    drawWeatherIcon(c, static_cast<int16_t>(PANEL_W - 48), 63, 24, now.code, !now.isDay);
    c.drawTextRight(FONT_16, W - 2, 101, Weather::describe(now.code), true);
  } else {
    c.drawTextRight(FONT_16, W - 2, 60, "天气获取中", true);
  }

  c.hLine(MARGIN, 130, W - MARGIN * 2, true);

  // Three compact status columns for the dashboard.
  const int16_t colW = static_cast<int16_t>((W - MARGIN * 2) / 3);
  const char *labels[3] = {"Wi-Fi", "互联网", "信道"};
  char values[3][24] = {"--", "--", "--"};
  const bool connected = WiFi.status() == WL_CONNECTED;
  if (connected) {
    snprintf(values[0], sizeof(values[0]), "%d dBm", static_cast<int>(WiFi.RSSI()));
    snprintf(values[2], sizeof(values[2]), "%d", static_cast<int>(WiFi.channel()));
  }
  if (Monitor::internetOk()) snprintf(values[1], sizeof(values[1]), "%d ms", Monitor::latency());

  for (int i = 0; i < 3; ++i) {
    const int16_t x = static_cast<int16_t>(MARGIN + i * colW);
    c.drawText(FONT_12, x, 142, labels[i], true);
    if (i == 1 && !Monitor::internetOk()) {
      c.drawTextRed(FONT_16, x, 158, "离线");
    } else {
      c.drawText(FONT_16, x, 158, values[i], true);
    }
  }

  WeatherToday today = {};
  Weather::copyToday(today);
  drawDottedHLine(c, MARGIN, 182, W - MARGIN * 2);
  if (today.valid) {
    char temperatures[48];
    char environment[48];
    snprintf(temperatures, sizeof(temperatures), "今日  最低 %d°C · 最高 %d°C",
             today.lowC, today.highC);
    snprintf(environment, sizeof(environment), "降水 %u%% · UV 指数 %u",
             today.rainChance, today.uvIndex);
    c.drawText(FONT_16, MARGIN, 194, temperatures, true);
    c.drawText(FONT_16, MARGIN, 220, environment, true);
  } else {
    c.drawText(FONT_16, MARGIN, 204, "今日天气等待更新", true);
  }

  char cityLine[64];
  snprintf(cityLine, sizeof(cityLine), "%s  %s", cfg.city[0] ? cfg.city : "未设置", connected ? WiFi.localIP().toString().c_str() : "未联网");
  drawFooter(c, cityLine, "网页: /");
}

void renderWeather(Canvas &c) {
  WeatherNow now = {};
  WeatherToday today = {};
  Weather::copyNow(now);
  Weather::copyToday(today);
  c.clear(true);

  struct tm tmv = {};
  char badge[48];
  if (localTime(tmv)) {
    snprintf(badge, sizeof(badge), "%s  %02d/%02d",
             Config::get().city[0] ? Config::get().city : "本地",
             tmv.tm_mon + 1, tmv.tm_mday);
  } else {
    snprintf(badge, sizeof(badge), "%s", Config::get().city);
  }
  drawHeader(c, "天气", badge, false);

  if (!now.valid) {
    c.drawTextCenter(FONT_48, W / 2, 104, "正在获取天气", true);
    c.drawTextCenter(FONT_16, W / 2, 164, "请稍候", true);
    drawFooter(c, Config::get().city, "Open-Meteo");
    return;
  }

  constexpr int16_t topY = CONTENT_TOP;
  constexpr int16_t topH = 96;
  constexpr int16_t contentX = 14;
  constexpr int16_t contentW = W - 28;
  c.rect(contentX, topY, contentW, topH, true);
  c.fillRectRed(contentX, topY, 76, 2);
  c.fillRectRed(contentX, topY, 2, 34);

  drawWeatherIcon(c, 52, 62, 24, now.code, !now.isDay);
  drawLargeTemperature(c, 88, 45, now.tempC);

  char summary[64];
  if (today.valid) {
    snprintf(summary, sizeof(summary), "%s  %d°C / %d°C",
             Weather::describe(now.code), today.highC, today.lowC);
  } else {
    snprintf(summary, sizeof(summary), "%s", Weather::describe(now.code));
  }
  c.drawTextEllipsis(FONT_12, 88, 105, 126, summary, true);

  for (int16_t y = 50; y < 122; y += 8) c.vLine(220, y, 6, true);

  char feels[20];
  char humidity[20];
  char wind[20];
  char pressure[20];
  snprintf(feels, sizeof(feels), "%d°", now.feelsC);
  snprintf(humidity, sizeof(humidity), "%u%%", now.humidity);
  snprintf(wind, sizeof(wind), "%u km/h", now.windKmh);
  snprintf(pressure, sizeof(pressure), "%u km/h", now.gustKmh);
  drawCompactMetric(c, 228, 50, 64, "体感", feels, true);
  drawCompactMetric(c, 296, 50, 68, "湿度", humidity, false);
  drawCompactMetric(c, 228, 88, 64, "风速", wind, false);
  drawCompactMetric(c, 296, 88, 68, "阵风", pressure, false);

  ForecastDay days[7] = {};
  const uint8_t count = Weather::copyForecast(days, 7);
  c.drawText(FONT_16, 14, 142, "三日预报", true);
  constexpr int16_t cardGap = 8;
  constexpr int16_t cardW = (contentW - cardGap * 2) / 3;
  constexpr int16_t cardY = 163;
  constexpr int16_t cardH = 101;
  static const char *const dayNames[3] = {"今天", "明天", "后天"};

  const uint8_t shownDays = count > 3 ? 3 : count;
  for (uint8_t i = 0; i < shownDays; ++i) {
    const ForecastDay &day = days[i];
    const int16_t x = static_cast<int16_t>(contentX + i * (cardW + cardGap));
    c.rect(x, cardY, cardW, cardH, true);
    if (i == 0) {
      c.fillRectRed(x, cardY, static_cast<int16_t>(cardW / 3), 2);
      c.fillRectRed(x, cardY, 2, 28);
    }
    c.drawText(FONT_16, static_cast<int16_t>(x + 8),
               static_cast<int16_t>(cardY + 7), dayNames[i], true);
    c.drawText(FONT_16, static_cast<int16_t>(x + 8),
               static_cast<int16_t>(cardY + 25), day.date, true);
    drawWeatherIcon(c, static_cast<int16_t>(x + cardW - 16),
                    static_cast<int16_t>(cardY + 20), 10, day.code, false);
    c.drawTextEllipsis(FONT_12, static_cast<int16_t>(x + 8),
                       static_cast<int16_t>(cardY + 49), cardW - 16,
                       Weather::describe(day.code), true);
    char high[24], low[24];
    snprintf(high, sizeof(high), "最高 %d°C", day.highC);
    snprintf(low, sizeof(low), "最低 %d°C", day.lowC);
    c.drawTextEllipsis(FONT_12, static_cast<int16_t>(x + 8),
                       static_cast<int16_t>(cardY + 66), cardW - 16,
                       high, true);
    c.drawTextEllipsis(FONT_12, static_cast<int16_t>(x + 8),
                       static_cast<int16_t>(cardY + 82), cardW - 16,
                       low, true);
  }

  char footer[64];
  snprintf(footer, sizeof(footer), "%s  %s", Config::get().city,
           now.isDay ? "白天" : "夜间");
  drawFooter(c, footer, today.valid ? "天气已更新" : "等待更新", !today.valid);
}

void renderToday(Canvas &c) {
  WeatherToday today = {};
  AirQuality air = {};
  Weather::copyToday(today);
  Weather::copyAir(air);
  c.clear(true);
  drawHeader(c, "今日概览", today.valid ? "已更新" : "等待数据", !today.valid);

  if (!today.valid) {
    c.drawTextCenter(FONT_16, W / 2, 140, "等待天气更新", true);
    drawFooter(c, "", "");
    return;
  }

  char sunrise[16], sunset[16], uv[16], rain[16], daylight[24];
  snprintf(sunrise, sizeof(sunrise), "%s", today.sunrise);
  snprintf(sunset, sizeof(sunset), "%s", today.sunset);
  snprintf(uv, sizeof(uv), "%u", today.uvIndex);
  snprintf(rain, sizeof(rain), "%u%%", today.rainChance);
  snprintf(daylight, sizeof(daylight), "%uh%02um", today.daylightMin / 60, today.daylightMin % 60);

  constexpr int16_t leftX = 10;
  constexpr int16_t cardW = 180;
  constexpr int16_t rightX = leftX + cardW + 7;
  constexpr int16_t cardH = 70;
  constexpr int16_t bottomH = 74;
  constexpr int16_t topY = CONTENT_TOP;
  constexpr int16_t middleY = 114;
  constexpr int16_t bottomY = 192;

  c.rect(leftX, topY, cardW, cardH, true);
  c.rect(rightX, topY, cardW, cardH, true);
  c.fillRectRed(leftX, topY, 52, 2);
  c.fillRect(leftX, topY, 2, 20, true);
  c.fillRectRed(rightX, topY, 52, 2);
  c.fillRect(rightX, topY, 2, 20, true);
  c.drawText(FONT_16, leftX + 8, topY + 5, "日出", true);
  drawNumericText(c, leftX + 8, topY + 22, sunrise, 6);
  c.drawText(FONT_16, rightX + 8, topY + 5, "日落", true);
  drawNumericText(c, rightX + 8, topY + 22, sunset, 6);
  drawSunSymbol(c, static_cast<int16_t>(leftX + cardW - 20),
                static_cast<int16_t>(topY + 13));
  drawSunSymbol(c, static_cast<int16_t>(rightX + cardW - 20),
                static_cast<int16_t>(topY + 13), false);

  c.rect(leftX, middleY, cardW, cardH, true);
  c.rect(rightX, middleY, cardW, cardH, true);
  c.drawText(FONT_16, leftX + 8, middleY + 5, "白昼", true);
  c.drawText(FONT_48, leftX + 8, middleY + 19, daylight, true);
  c.drawText(FONT_16, rightX + 8, middleY + 5, "UV 最大", true);
  c.drawText(FONT_48, rightX + 8, middleY + 19, uv, true);
  drawSunSymbol(c, static_cast<int16_t>(leftX + cardW - 20),
                static_cast<int16_t>(middleY + 13));
  drawSunSymbol(c, static_cast<int16_t>(rightX + cardW - 20),
                static_cast<int16_t>(middleY + 13));

  c.rect(leftX, bottomY, cardW, bottomH, true);
  c.drawText(FONT_16, leftX + 8, bottomY + 5, "降水概率", true);
  c.drawText(FONT_48, leftX + 8, bottomY + 19, rain, true);
  drawRainSymbol(c, static_cast<int16_t>(leftX + cardW - 20),
                 static_cast<int16_t>(bottomY + 18));

  c.rect(rightX, bottomY, cardW, bottomH, true);
  c.drawText(FONT_16, rightX + 8, bottomY + 5, "空气质量", true);
  const char *aqi = air.valid ? Weather::aqiLevel(air.aqi) : "未知";
  const int16_t badgeY = static_cast<int16_t>(bottomY + 22);
  const int16_t badgeW = cardW - 16;
  const bool lightFill = air.valid && air.aqi <= 100;
  if (!air.valid) {
    c.fillRect(rightX + 8, badgeY, badgeW, 22, true);
  } else if (air.aqi <= 100) {
    c.fillRectYellow(rightX + 8, badgeY, badgeW, 22);
    c.rect(rightX + 8, badgeY, badgeW, 22, true);
    if (air.aqi > 50) {
      c.fillRectRed(rightX + 8, badgeY, 5, 22);
    }
  } else if (air.aqi <= 150) {
    c.fillRectRed(rightX + 8, badgeY, badgeW, 22);
  } else if (air.aqi <= 200) {
    c.fillRect(rightX + 8, badgeY, badgeW, 22, true);
  } else {
    c.fillRectRed(rightX + 8, badgeY, badgeW, 22);
    c.fillRect(rightX + 8, badgeY, 5, 22, true);
    c.fillRect(rightX + 8 + badgeW - 5, badgeY, 5, 22, true);
  }
  char aqiText[40];
  if (air.valid) {
    snprintf(aqiText, sizeof(aqiText), "%d  %s", air.aqi, aqi);
  } else {
    snprintf(aqiText, sizeof(aqiText), "暂无数据");
  }
  c.drawTextCenter(FONT_16, rightX + cardW / 2,
                   static_cast<int16_t>(badgeY + 3), aqiText, lightFill);
  if (air.valid) {
    char pm25[16], pm10[16], ozone[24];
    snprintf(pm25, sizeof(pm25), "%d", air.pm25);
    snprintf(pm10, sizeof(pm10), "%d", air.pm10);
    snprintf(ozone, sizeof(ozone), "臭氧 %d", air.ozone);
    c.drawText(FONT_12, rightX + 8, bottomY + 46, "PM2.5", true);
    c.drawText(FONT_16, rightX + 8, bottomY + 56, pm25, true);
    c.drawText(FONT_12, rightX + 88, bottomY + 46, "PM10", true);
    c.drawText(FONT_16, rightX + 88, bottomY + 56, pm10, true);
    c.drawTextRight(FONT_12, rightX + cardW - 8,
                    static_cast<int16_t>(bottomY + 7), ozone, true);
  }

  drawFooter(c, "数据：Open-Meteo", "");
}

void renderCalendar(Canvas &c) {
  struct tm tmv = {};
  c.clear(true);
  if (!localTime(tmv)) {
    drawHeader(c, "日历", "等待 NTP", true);
    c.drawTextCenter(FONT_16, W / 2, 140, "时间同步中…", true);
    drawFooter(c, "", "");
    return;
  }

  const int year = tmv.tm_year + 1900;
  const int month = tmv.tm_mon + 1;
  const int today = tmv.tm_mday;

  ChineseCalendarDay day = {};
  ChineseCalendar::describe(year, month, today, day);

  // Calendar keeps its date-specific header while using the same title,
  // battery and status grid as every other page.
  char dateLine[40];
  snprintf(dateLine, sizeof(dateLine), "%04d年%d月%d日", year, month, today);
  const int isoWeek = (tmv.tm_yday + 7 - (tmv.tm_wday + 6) % 7) / 7 + 1;
  char week[24];
  snprintf(week, sizeof(week), "第%d周", isoWeek);
  drawHeader(c, dateLine, week, true);

  constexpr int16_t gridX = 14;
  constexpr int16_t colW = (W - 28) / 7;
  constexpr int16_t weekY = 42;
  constexpr int16_t weekH = 18;
  constexpr int16_t gridTop = 61;
  constexpr int16_t rowH = 31;
  static const char *kWeekShort[7] = {"日", "一", "二", "三", "四", "五", "六"};

  c.fillRect(gridX, weekY, colW * 7, weekH, true);
  for (int i = 0; i < 7; ++i) {
    const int16_t x = static_cast<int16_t>(gridX + i * colW);
    if (i == 0) c.fillRectRed(x, weekY, colW, weekH);
    c.drawTextCenter(FONT_16, static_cast<int16_t>(x + colW / 2),
                     weekY, kWeekShort[i], false);
  }

  for (int row = 0; row <= 6; ++row)
    drawDottedHLine(c, gridX, static_cast<int16_t>(gridTop + row * rowH), colW * 7);
  for (int col = 1; col < 7; ++col)
    drawDottedVLine(c, static_cast<int16_t>(gridX + col * colW), gridTop, rowH * 6);

  const uint8_t firstWd = ChineseCalendar::weekday(year, month, 1);
  const uint8_t days = ChineseCalendar::daysInMonth(year, month);
  for (uint8_t d = 1; d <= days; ++d) {
    const int slot = firstWd + d - 1;
    const int col = slot % 7;
    const int row = slot / 7;
    const int16_t x = static_cast<int16_t>(gridX + col * colW);
    const int16_t y = static_cast<int16_t>(gridTop + row * rowH);

    char num[4];
    snprintf(num, sizeof(num), "%u", d);
    const bool isToday = d == today;
    if (isToday) {
      c.fillRect(static_cast<int16_t>(x + 1), y,
                 static_cast<int16_t>(colW - 2),
                 static_cast<int16_t>(rowH - 1), true);
    } else {
      const ChineseCalendarDay info = [&] {
        ChineseCalendarDay tmp = {};
        ChineseCalendar::describe(year, month, static_cast<int>(d), tmp);
        return tmp;
      }();
      if (hasText(info.festival) || hasText(info.solarTerm) ||
          hasText(info.statutory)) {
        c.fillRectRed(static_cast<int16_t>(x + 5),
                      static_cast<int16_t>(y + 2), 2, 12);
      }
    }

    const bool weekend = col == 0 || col == 6;
    if (isToday) {
      c.drawTextCenter(FONT_16, static_cast<int16_t>(x + colW / 2),
                       static_cast<int16_t>(y + 1), num, false);
    } else if (weekend) {
      c.drawTextRed(FONT_16,
                    static_cast<int16_t>(x + colW / 2 -
                                         c.textWidth(FONT_16, num) / 2),
                    static_cast<int16_t>(y + 1), num);
    } else {
      c.drawTextCenter(FONT_16, static_cast<int16_t>(x + colW / 2),
                       static_cast<int16_t>(y + 1), num, true);
    }

    ChineseCalendarDay info = {};
    ChineseCalendar::describe(year, month, static_cast<int>(d), info);
    const char *sub = hasText(info.solarTerm) ? info.solarTerm :
                      hasText(info.festival) ? info.festival :
                      hasText(info.statutory) ? info.statutory :
                      info.lunar.dayName;
    if (sub && sub[0] && row < 6) {
      const bool special = hasText(info.solarTerm) || hasText(info.festival) ||
                           hasText(info.statutory);
      if (isToday) {
        c.drawTextEllipsis(FONT_12, static_cast<int16_t>(x + 3),
                           static_cast<int16_t>(y + 17), colW - 6, sub,
                           false);
      } else if (special) {
        c.drawTextEllipsis(FONT_16, static_cast<int16_t>(x + 3),
                           static_cast<int16_t>(y + 15), colW - 6, sub);
      } else if (weekend) {
        c.drawTextRed(FONT_16, static_cast<int16_t>(x + 3),
                      static_cast<int16_t>(y + 15), sub);
      } else {
        c.drawTextEllipsis(FONT_16, static_cast<int16_t>(x + 3),
                           static_cast<int16_t>(y + 15), colW - 6, sub, true);
      }
    }
  }

  drawDottedHLine(c, 12, H - 32, W - 24);
  char footer[48];
  snprintf(footer, sizeof(footer), "农历 %s%s", day.lunar.monthName,
           day.lunar.dayName);
  const char *right = day.isWorkday ? "调休补班" :
                      day.isHoliday ? "法定假日" :
                      ChineseCalendar::weekdayName(static_cast<uint8_t>(tmv.tm_wday));
  c.drawTextEllipsis(FONT_16, 14, H - 29, 240, footer, true);
  if (day.isHoliday || day.isWorkday)
    c.drawTextRed(FONT_16, static_cast<int16_t>(W - 14 - c.textWidth(FONT_16, right)), H - 29, right);
  else
    c.drawTextRight(FONT_16, W - 14, H - 29, right, true);
}

void renderNetwork(Canvas &c) {
  const bool connected = WiFi.status() == WL_CONNECTED;
  c.clear(true);
  drawHeader(c, "网络状态", Monitor::internetOk() ? "在线" : "离线", !Monitor::internetOk());

  if (!connected) {
    c.drawTextCenter(FONT_16, W / 2, 120, "未连接 Wi-Fi", true);
    c.drawTextCenter(FONT_16, W / 2, 150, Config::get().ssid, true);
    drawFooter(c, "", "");
    return;
  }

  struct Row {
    const char *label;
    char value[40];
  };
  char ip[24], gw[24], lat[24], gwlat[24], ssid[36];
  snprintf(ip, sizeof(ip), "%s", WiFi.localIP().toString().c_str());
  snprintf(gw, sizeof(gw), "%s", WiFi.gatewayIP().toString().c_str());
  snprintf(lat, sizeof(lat), Monitor::latency() >= 0 ? "%d ms" : "超时", Monitor::latency());
  snprintf(gwlat, sizeof(gwlat), Monitor::gatewayLatency() >= 0 ? "%d ms" : "超时", Monitor::gatewayLatency());
  snprintf(ssid, sizeof(ssid), "%s", WiFi.SSID().c_str());

  const char *labels[5] = {"Wi-Fi", "设备 IP", "网关", "互联网延迟", "网关延迟"};
  const char *values[5] = {ssid, ip, gw, lat, gwlat};
  for (int i = 0; i < 5; ++i) {
    const int16_t y = static_cast<int16_t>(46 + i * 42);
    c.drawText(FONT_12, MARGIN, y, labels[i], true);
    c.drawTextEllipsis(FONT_16, MARGIN + 100, static_cast<int16_t>(y - 4), W - MARGIN * 2 - 100, values[i], true);
    c.hLine(MARGIN, static_cast<int16_t>(y + 30), W - MARGIN * 2, true);
  }

  char footer[64];
  snprintf(footer, sizeof(footer), "RSSI %d dBm  信道 %d", static_cast<int>(WiFi.RSSI()), static_cast<int>(WiFi.channel()));
  drawFooter(c, footer, Monitor::internetOk() ? "正常" : "异常", !Monitor::internetOk());
}

void renderDiagnostics(Canvas &c) {
  const DiagnosticRecord diag = Monitor::lastDiagnostic();
  c.clear(true);
  drawHeader(c, "DNS / TCP 时延",
             diag.valid ? (diag.dnsOk && diag.tcpOk ? "连接正常" : "连接异常")
                        : "等待测试",
             !diag.valid || !diag.dnsOk || !diag.tcpOk);
  if (!diag.valid) {
    c.drawTextCenter(FONT_20, W / 2, 98, "等待自动诊断", true);
    c.drawTextCenter(FONT_16, W / 2, 136, "设备会定时测试 DNS 解析和 TCP 连接", true);
    c.drawTextCenter(FONT_12, W / 2, 166, "无需在网页手动输入目标地址", true);
    drawFooter(c, "自动诊断", "等待首轮结果", true);
    return;
  }

  char target[96];
  snprintf(target, sizeof(target), "%s:%u", diag.host, diag.port);
  c.drawText(FONT_12, MARGIN, 42, "目标主机", true);
  c.drawTextEllipsis(FONT_16, MARGIN, 56, W - MARGIN * 2, target, true);

  constexpr int16_t cardY = 78;
  constexpr int16_t cardW = 174;
  constexpr int16_t cardH = 106;
  c.rect(MARGIN, cardY, cardW, cardH, true);
  c.rect(196, cardY, cardW, cardH, true);
  c.drawText(FONT_12, 18, cardY + 6, "DNS 解析延迟", true);
  c.drawText(FONT_12, 204, cardY + 6, "TCP 连接延迟", true);

  char dnsValue[16], tcpValue[16];
  snprintf(dnsValue, sizeof(dnsValue), diag.dnsOk ? "%u" : "--", diag.dnsMs);
  snprintf(tcpValue, sizeof(tcpValue), diag.tcpOk ? "%u" : "--", diag.latency);
  const int16_t dnsEnd = drawNumericText(c, 18, cardY + 22, dnsValue, 5,
                                         !diag.dnsOk);
  c.drawText(FONT_16, static_cast<int16_t>(dnsEnd + 5), cardY + 36, "ms", true);
  const int16_t tcpEnd = drawNumericText(c, 204, cardY + 22, tcpValue, 5,
                                         !diag.tcpOk);
  c.drawText(FONT_16, static_cast<int16_t>(tcpEnd + 5), cardY + 36, "ms", true);

  c.drawText(FONT_12, 18, cardY + 62,
             diag.dnsOk ? "解析成功" : "解析失败", diag.dnsOk);
  c.drawText(FONT_12, 204, cardY + 62,
             diag.tcpOk ? "连接成功" : "连接失败", diag.tcpOk);
  char dnsIp[32];
  snprintf(dnsIp, sizeof(dnsIp), "%s", diag.dnsOk ? diag.ip.toString().c_str()
                                                   : "无解析结果");
  c.drawTextEllipsis(FONT_12, 18, cardY + 80, cardW - 20, dnsIp, true);
  char tcpPort[32];
  snprintf(tcpPort, sizeof(tcpPort), "端口 %u", diag.port);
  c.drawText(FONT_12, 204, cardY + 80, tcpPort, true);

  c.hLine(MARGIN, 196, W - MARGIN * 2, true);
  c.drawTextEllipsis(FONT_12, MARGIN, 202, W - MARGIN * 2,
                     "检测顺序：域名 → DNS 解析 → TCP 连接", true);
  char automatic[64];
  // Match the web console wording: hours/minutes when the interval divides
  // evenly, otherwise raw seconds.
  const uint32_t intervalSec = Config::monitorSeconds();
  if (intervalSec >= 3600 && intervalSec % 3600 == 0) {
    snprintf(automatic, sizeof(automatic), "同一目标每 %lu 小时自动复测",
             static_cast<unsigned long>(intervalSec / 3600));
  } else if (intervalSec >= 60 && intervalSec % 60 == 0) {
    snprintf(automatic, sizeof(automatic), "同一目标每 %lu 分钟自动复测",
             static_cast<unsigned long>(intervalSec / 60));
  } else {
    snprintf(automatic, sizeof(automatic), "同一目标每 %lu 秒自动复测",
             static_cast<unsigned long>(intervalSec));
  }
  c.drawText(FONT_12, MARGIN, 222, automatic, true);

  char ago[32];
  const uint32_t seconds = (millis() - diag.testedAt) / 1000UL;
  snprintf(ago, sizeof(ago), "%lu 秒前", static_cast<unsigned long>(seconds));
  drawFooter(c, "自动诊断", ago);
}

void renderWifi(Canvas &c) {
  c.clear(true);
  drawHeader(c, "信号与信道", WiFi.status() == WL_CONNECTED ? "已连接" : "未连接", WiFi.status() != WL_CONNECTED);

  if (WiFi.status() != WL_CONNECTED) {
    c.drawTextCenter(FONT_16, W / 2, 130, "未连接 Wi-Fi", true);
    drawFooter(c, "", "");
    return;
  }

  const int rssi = WiFi.RSSI();
  const char *quality = rssi > -60 ? "优秀" : rssi > -70 ? "良好" : rssi > -80 ? "一般" : "较弱";

  char rssiText[8];
  snprintf(rssiText, sizeof(rssiText), "%d", rssi);
  const int16_t rssiEnd = drawNumericText(c, MARGIN, 44, rssiText, 6);
  c.drawText(FONT_16, static_cast<int16_t>(rssiEnd + 6), 58, "dBm", true);
  char qualityText[24];
  snprintf(qualityText, sizeof(qualityText), "信号%s", quality);
  c.drawTextRight(FONT_16, W - MARGIN, 62, qualityText, true);

  // Per-channel bars for the 1..13 channels found by the last web scan.
  const int16_t chartX = MARGIN;
  const int16_t chartY = 118;
  const int16_t chartH = 100;
  const int16_t chartW = W - MARGIN * 2;
  c.rect(chartX, chartY, chartW, chartH, true);
  const ScanNetwork *networks = nullptr;
  const uint8_t scanned = Monitor::scanResults(networks);
  if (!scanned) {
    c.drawTextCenter(FONT_16, static_cast<int16_t>(chartX + chartW / 2),
                     static_cast<int16_t>(chartY + chartH / 2 - 8),
                     "等待网页扫描 Wi-Fi", true);
  }

  char channelText[32];
  snprintf(channelText, sizeof(channelText), "信道 %d", static_cast<int>(WiFi.channel()));
  c.drawText(FONT_16, MARGIN, 100, channelText, true);

  int counts[14] = {};
  int maxCount = 1;
  for (uint8_t i = 0; i < scanned; ++i) {
    const int ch = networks[i].channel;
    if (ch >= 1 && ch <= 13) {
      counts[ch]++;
      if (counts[ch] > maxCount) maxCount = counts[ch];
    }
  }
  const int16_t slotW = static_cast<int16_t>(chartW / 13);
  for (int ch = 1; ch <= 13; ++ch) {
    const int16_t slotX = static_cast<int16_t>(chartX + (ch - 1) * slotW);
    if (counts[ch]) {
      const int16_t barH = static_cast<int16_t>(12 + (chartH - 18) * counts[ch] / maxCount);
      c.fillRect(static_cast<int16_t>(slotX + 3),
                 static_cast<int16_t>(chartY + chartH - barH - 1),
                 static_cast<int16_t>(slotW - 6), barH, true);
    }
    char label[4];
    snprintf(label, sizeof(label), "%d", ch);
    c.drawTextCenter(FONT_12, static_cast<int16_t>(slotX + slotW / 2),
                     static_cast<int16_t>(chartY + chartH + 4), label, true);
  }

  char scanText[40];
  snprintf(scanText, sizeof(scanText), scanned ? "已扫描 %u 个网络" : "请在网页扫描 Wi-Fi",
           static_cast<unsigned>(scanned));
  drawFooter(c, scanText, WiFi.BSSIDstr().c_str());
}

void renderScan(Canvas &c) {
  const ScanNetwork *networks = nullptr;
  const uint8_t count = Monitor::scanResults(networks);
  c.clear(true);
  drawHeader(c, "附近 2.4 GHz Wi-Fi", count ? "扫描结果" : "等待扫描", count == 0);
  if (!count) {
    c.drawTextCenter(FONT_16, W / 2, 120, "尚未缓存 Wi-Fi 扫描结果", true);
    c.drawTextCenter(FONT_12, W / 2, 150, "打开网页 → 网络诊断 → 扫描 Wi-Fi", true);
    drawFooter(c, "", "");
    return;
  }

  uint8_t order[24];
  for (uint8_t i = 0; i < count; ++i) {
    order[i] = i;
    int j = i;
    while (j > 0 && networks[order[j - 1]].rssi < networks[order[j]].rssi) {
      const uint8_t tmp = order[j - 1];
      order[j - 1] = order[j];
      order[j] = tmp;
      --j;
    }
  }

  const uint8_t rows = count < 8 ? count : 8;
  for (uint8_t row = 0; row < rows; ++row) {
    const ScanNetwork &net = networks[order[row]];
    const int16_t y = static_cast<int16_t>(40 + row * 27);
    char meta[32];
    snprintf(meta, sizeof(meta), "%d dBm  CH%d %s", net.rssi, net.channel,
             net.open ? "开放" : "加密");
    c.drawTextEllipsis(FONT_16, MARGIN, y, 210, net.hidden ? "(隐藏网络)" : net.ssid, true);
    c.drawTextRight(FONT_12, W - MARGIN, static_cast<int16_t>(y + 2), meta, true);
    c.hLine(MARGIN, static_cast<int16_t>(y + 21), W - MARGIN * 2, true);
  }

  char footer[48];
  snprintf(footer, sizeof(footer), "共扫描 %u 个网络", static_cast<unsigned>(count));
  drawFooter(c, footer, "信号强度排序");
}

void renderSystem(Canvas &c) {
  c.clear(true);
  drawHeader(c, "系统信息", resetReasonName(esp_reset_reason()), false);

  char uptime[32];
  formatDuration(millis() / 1000UL, uptime, sizeof(uptime));

  const uint32_t heapTotal = ESP.getHeapSize();
  const uint32_t heapFree = ESP.getFreeHeap();
  const uint32_t heapUsed = heapTotal > heapFree ? heapTotal - heapFree : 0;
  const uint32_t psramTotal = ESP.getPsramSize();
  const uint32_t psramFree = ESP.getFreePsram();
  const uint32_t psramUsed = psramTotal > psramFree ? psramTotal - psramFree : 0;
  const uint32_t sketchUsed = ESP.getSketchSize();
  constexpr uint32_t sketchTotal = 0x300000UL;

  char chip[40];
  snprintf(chip, sizeof(chip), "%s rev%d", ESP.getChipModel(),
           ESP.getChipRevision());
  char cores[32];
  snprintf(cores, sizeof(cores), "%u 核 · %lu MHz",
           static_cast<unsigned>(ESP.getChipCores()),
           static_cast<unsigned long>(ESP.getCpuFreqMHz()));
  char heap[32];
  snprintf(heap, sizeof(heap), "%lu/%lu KB",
           static_cast<unsigned long>(heapUsed / 1024),
           static_cast<unsigned long>(heapTotal / 1024));
  char psram[32];
  if (psramTotal)
    snprintf(psram, sizeof(psram), "%lu/%lu KB",
             static_cast<unsigned long>(psramUsed / 1024),
             static_cast<unsigned long>(psramTotal / 1024));
  else
    snprintf(psram, sizeof(psram), "未检测到");
  char app[32];
  snprintf(app, sizeof(app), "%lu/%lu KB",
           static_cast<unsigned long>(sketchUsed / 1024),
           static_cast<unsigned long>(sketchTotal / 1024));
  char flash[36];
  snprintf(flash, sizeof(flash), "%luMB %uMHz %s",
           static_cast<unsigned long>(ESP.getFlashChipSize() / (1024 * 1024)),
           static_cast<unsigned>(ESP.getFlashChipSpeed() / 1000000UL),
           flashModeName(ESP.getFlashChipMode()));
  char temp[24] = "不可用";
  const float chipTemp = temperatureRead();
  if (chipTemp > -100) snprintf(temp, sizeof(temp), "%.1f °C", chipTemp);
  const bool wifiConnected = WiFi.status() == WL_CONNECTED;
  const int rssi = wifiConnected ? WiFi.RSSI() : 0;
  const char *quality = !wifiConnected ? "未连接" :
                        rssi > -60 ? "优秀" :
                        rssi > -70 ? "良好" :
                        rssi > -80 ? "一般" : "较弱";
  char signal[32];
  if (wifiConnected) {
    snprintf(signal, sizeof(signal), "%d dBm · %s", rssi, quality);
  } else {
    snprintf(signal, sizeof(signal), "未连接");
  }
  char channel[32];
  if (wifiConnected) {
    snprintf(channel, sizeof(channel), "CH%ld · TX %d dBm",
             static_cast<long>(WiFi.channel()),
             static_cast<int>(WiFi.getTxPower() / 4));
  } else {
    snprintf(channel, sizeof(channel), "—");
  }
  char network[32];
  snprintf(network, sizeof(network), "%d / %d ms",
           Monitor::latency(), Monitor::gatewayLatency());
  char health[40];
  snprintf(health, sizeof(health), "成功 %lu · 失败 %lu",
           static_cast<unsigned long>(Monitor::checksSuccess()),
           static_cast<unsigned long>(Monitor::checksFail()));

  static const char *const labels[12] = {
      "芯片型号", "核心 / 频率",
      "内存 已用/总量", "PSRAM 已用/总量",
      "固件 已用/总量", "Flash 容量",
      "芯片温度", "运行时间",
      "Wi-Fi 信号", "信道 / 发射功率",
      "延迟 互联网/网关", "网络检测"};
  const char *values[12] = {
      chip, cores, heap, psram, app, flash,
      temp, uptime, signal, channel, network, health};

  constexpr int16_t startY = 40;
  constexpr int16_t rowH = 34;
  constexpr int16_t leftX = 10;
  constexpr int16_t rightX = 199;
  constexpr int16_t cellW = 171;
  drawDottedVLine(c, 193, startY, rowH * 6 - 3);
  for (uint8_t i = 0; i < 12; ++i) {
    const int16_t x = (i & 1) ? rightX : leftX;
    const int16_t y = static_cast<int16_t>(startY + (i / 2) * rowH);
    c.drawTextEllipsis(FONT_12, x, y, cellW, labels[i], true);
    c.drawTextEllipsis(FONT_16, x, static_cast<int16_t>(y + 17),
                       cellW, values[i], true);
  }

  char footer[64];
  snprintf(footer, sizeof(footer), "MQTT %s · UART %s",
           MqttBridge::connected() ? "在线" : "离线",
           SerialBridge::connected() ? "已连接" : "监听");
  char footerRight[32];
  snprintf(footerRight, sizeof(footerRight), "刷新 %lu · 版本 %s",
           static_cast<unsigned long>(Display::refreshCount()), YUANXI_VERSION);
  drawFooter(c, footer, footerRight, !Display::busyHealthy());
}

void renderPublic(Canvas &c) {
  PublicInfo pub = {};
  Weather::copyPublic(pub);
  c.clear(true);
  drawHeader(c, "公网信息", pub.valid ? pub.countryCode : "获取中", !pub.valid);

  if (!pub.valid) {
    c.drawTextCenter(FONT_16, W / 2, 130, "等待 IP 定位", true);
    drawFooter(c, "", "");
    return;
  }

  constexpr int16_t leftX = 10;
  constexpr int16_t cardW = 176;
  constexpr int16_t rightX = leftX + cardW + 6;

  c.rect(leftX, 40, W - 20, 56, true);
  c.fillRectRed(leftX, 40, 86, 2);
  drawGlobeSymbol(c, 27, 60, 9);
  c.drawText(FONT_12, 42, 43, "公网 IP", true);
  c.drawTextEllipsis(FONT_20, 42, 59, W - 58, pub.ip, true);

  c.rect(leftX, 104, cardW, 70, true);
  c.fillRectRed(leftX, 104, 46, 2);
  drawLocationSymbol(c, static_cast<int16_t>(leftX + cardW - 18), 114);
  c.drawText(FONT_12, leftX + 8, 107, "IP 定位", true);
  c.drawTextEllipsis(FONT_20, leftX + 8, 125, cardW - 16, pub.city, true);
  c.drawText(FONT_12, leftX + 8, 153, pub.countryCode, true);

  c.rect(rightX, 104, cardW, 70, true);
  c.fillRectRed(rightX, 104, 46, 2);
  drawCompassSymbol(c, static_cast<int16_t>(rightX + cardW - 18), 114);
  c.drawText(FONT_12, rightX + 8, 107, "经纬度", true);
  char latitude[32], longitude[32];
  snprintf(latitude, sizeof(latitude), "北纬 %.4f", pub.lat);
  snprintf(longitude, sizeof(longitude), "东经 %.4f", pub.lon);
  c.drawTextEllipsis(FONT_16, rightX + 8, 126, cardW - 16, latitude, true);
  c.drawTextEllipsis(FONT_16, rightX + 8, 147, cardW - 16, longitude, true);

  c.rect(leftX, 182, W - 20, 58, true);
  c.fillRectRed(leftX, 182, 54, 2);
  drawNetworkSymbol(c, 27, 210);
  c.drawText(FONT_12, 42, 185, "运营商 / 组织", true);
  c.drawTextEllipsis(FONT_16, 42, 205, W - 58, pub.isp, true);
  c.drawText(FONT_12, 42, 224, pub.countryCode, true);

  drawFooter(c, pub.countryCode, "ip-api.com");
}

void renderForecast(Canvas &c) {
  ForecastDay days[7] = {};
  const uint8_t count = Weather::copyForecast(days, 7);
  c.clear(true);
  drawHeader(c, "未来 7 天", count ? "已更新" : "等待数据", count == 0);

  if (!count) {
    c.drawTextCenter(FONT_16, W / 2, 140, "等待天气预报", true);
    drawFooter(c, "", "");
    return;
  }

  const int16_t colW = static_cast<int16_t>((W - MARGIN * 2) / count);
  for (uint8_t i = 0; i < count; ++i) {
    const ForecastDay &d = days[i];
    const int16_t x = static_cast<int16_t>(MARGIN + i * colW);
    const int16_t cx = static_cast<int16_t>(x + colW / 2);

    c.drawTextCenter(FONT_12, cx, 40, d.weekday, true);
    c.drawTextCenter(FONT_12, cx, 56, d.date, true);

    const char *description = Weather::describe(d.code);
    const uint16_t descriptionWidth = c.textWidth(FONT_12, description);
    const int16_t descriptionX =
        descriptionWidth <= colW - 6
            ? static_cast<int16_t>(cx - descriptionWidth / 2)
            : static_cast<int16_t>(x + 3);
    c.drawTextEllipsis(FONT_12, descriptionX, 74, colW - 6,
                       description, true);

    drawWeatherIcon(c, cx, 108, 13, d.code, false);

    char high[16], low[16];
    snprintf(high, sizeof(high), "%d°C", d.highC);
    snprintf(low, sizeof(low), "%d°C", d.lowC);
    c.drawTextCenter(FONT_12, cx, 136, "最高", true);
    c.drawTextCenter(FONT_16, cx, 154, high, true);
    c.drawTextCenter(FONT_12, cx, 176, "最低", true);
    c.drawTextCenter(FONT_16, cx, 194, low, true);

    char rain[8];
    snprintf(rain, sizeof(rain), "%u%%", d.rainChance);
    c.drawTextCenter(FONT_12, cx, 214, "降水", true);
    c.drawTextCenter(FONT_12, cx, 232, rain, true);

    if (i > 0) c.vLine(static_cast<int16_t>(x), 36, H - 66, true);
  }

  drawFooter(c, Config::get().city, "Open-Meteo");
}

void renderMusic(Canvas &c) {
  MediaState media = {};
  if (!MediaStore::snapshot(media)) {
    c.clear(true);
    drawHeader(c, "音乐与点歌", "读取中", true);
    c.drawTextCenter(FONT_16, W / 2, 140, "媒体数据忙，请稍后刷新", true);
    drawFooter(c, "", "");
    return;
  }
  c.clear(true);
  drawHeader(c, "音乐与点歌", WiFi.status() == WL_CONNECTED ? "网页在线" : "网页离线",
             WiFi.status() != WL_CONNECTED);

  c.rect(10, 40, W - 20, 52, true);
  c.fillRectRed(10, 40, 64, 2);
  c.fillRectRed(10, 40, 2, 26);
  // Compact music-note glyph drawn with primitives so it is always present.
  c.vLine(24, 49, 24, true);
  c.line(24, 49, 33, 55, true);
  c.fillRect(19, 70, 9, 5, true);
  c.fillRect(20, 75, 5, 2, true);
  c.drawText(FONT_12, 50, 43, "当前歌曲", true);
  c.drawTextEllipsis(FONT_16, 50, 58, W - 70,
                     media.title[0] ? media.title : "尚未推送歌曲", true);

  c.rect(10, 100, W - 20, 38, true);
  c.drawText(FONT_12, 18, 102, "歌手 / 来源", true);
  c.drawTextEllipsis(FONT_16, 18, 117, W - 36,
                     media.artist[0] ? media.artist : "请在网页音乐页选择", true);

  c.rect(10, 148, W - 20, 78, true);
  c.fillRectRed(10, 148, 46, 2);
  c.drawText(FONT_16, 18, 156, "浏览器负责播放与搜索", true);
  c.drawText(FONT_12, 18, 180, "Radio Browser 国内音乐电台", true);
  c.drawText(FONT_12, 18, 198, "网易云快速搜索 / 官方播放器 / 歌词", true);

  char page[48];
  snprintf(page, sizeof(page), "歌词第 %u/%u 页",
           static_cast<unsigned>(media.lyricPage + 1),
           static_cast<unsigned>(MediaStore::lyricPageCount(media)));
  drawFooter(c, page, "下方键翻页");
}

void renderLyrics(Canvas &c) {
  MediaState media = {};
  if (!MediaStore::snapshot(media)) {
    c.clear(true);
    drawHeader(c, "歌词", "读取中", true);
    c.drawTextCenter(FONT_16, W / 2, 140, "媒体数据忙，请稍后刷新", true);
    drawFooter(c, "", "");
    return;
  }
  c.clear(true);
  drawHeader(c, "歌词", media.title[0] ? "已推送" : "等待推送", !media.title[0]);
  char title[160];
  char artist[96];
  snprintf(title, sizeof(title), media.title[0] ? "《%s》" : "《尚未推送歌曲》",
           media.title);
  snprintf(artist, sizeof(artist), "演唱：%.60s",
           media.artist[0] ? media.artist : "请在网页选择歌曲");
  c.fillRectRed(MARGIN, CONTENT_TOP, 3, 21);
  c.drawTextEllipsis(FONT_20, MARGIN + 9, CONTENT_TOP, W - MARGIN * 2 - 9,
                     title, true);
  c.drawTextEllipsis(FONT_12, MARGIN, CONTENT_TOP + 24, W - MARGIN * 2,
                     artist, true);

  const char *cursor =
      MediaStore::lyricPageStart(media, media.lyricPage);
  drawDottedHLine(c, MARGIN, 82, W - MARGIN * 2);
  drawDottedVLine(c, 200, 84, 178);
  for (uint8_t line = 0; line < 20 && cursor && *cursor; ++line) {
    char text[128];
    size_t length = 0;
    while (*cursor && *cursor != '\n' && *cursor != '\r' && length + 1 < sizeof(text)) {
      text[length++] = *cursor++;
    }
    text[length] = '\0';
    while (*cursor == '\r' || *cursor == '\n') ++cursor;
    if (text[0]) {
      const uint8_t row = line % 10;
      const bool rightColumn = line >= 10;
      const int16_t x = rightColumn ? 208 : MARGIN;
      const int16_t width = rightColumn ? W - x : 184;
      const int16_t y = static_cast<int16_t>(88 + row * 18);
      c.drawTextEllipsis(FONT_16, x, y, width, text, true);
    }
  }

  char right[32];
  snprintf(right, sizeof(right), "%u/%u",
           static_cast<unsigned>(media.lyricPage + 1),
           static_cast<unsigned>(MediaStore::lyricPageCount(media)));
  drawFooter(c, media.artist, right);
}

void renderAiQuota(Canvas &c) {
  AiQuotaConfig cfg = {};
  AiQuotaState state = {};
  AiQuota::config(cfg);
  AiQuota::state(state);
  c.clear(true);
  drawHeader(c, "DeepSeek 余额",
             state.valid ? (state.available ? "可用" : "余额不足") : "AI",
             state.valid && !state.available);

  if (!cfg.enabled) {
    c.drawTextCenter(FONT_20, W / 2, 105, "DeepSeek 余额看板未启用", true);
    c.drawTextCenter(FONT_16, W / 2, 145, "请到网页“AI 额度”填写 API Key", true);
    drawFooter(c, "DeepSeek API", "未启用", true);
    return;
  }

  if (state.busy) {
    c.drawTextCenter(FONT_20, W / 2, 112, "正在查询余额", true);
    c.drawTextCenter(FONT_16, W / 2, 150, "请稍候", true);
    drawFooter(c, "DeepSeek API", "刷新中");
    return;
  }

  if (!state.valid) {
    c.drawTextCenter(FONT_20, W / 2, 92, "余额获取失败", true);
    c.drawTextCenter(FONT_16, W / 2, 132,
                     state.error[0] ? state.error : "请检查 API Key", true);
    drawFooter(c, "DeepSeek API", "读取失败", true);
    return;
  }

  char amount[40];
  snprintf(amount, sizeof(amount), "%.2f", state.totalBalance);
  c.drawText(FONT_12, MARGIN, 44, "可用余额", true);
  const int16_t amountEnd =
      drawNumericText(c, MARGIN, 62, amount, 7, !state.available);
  c.drawText(FONT_20, static_cast<int16_t>(amountEnd + 8), 76,
             state.currency, true);

  constexpr int16_t cardY = 132;
  constexpr int16_t cardW = 174;
  c.rect(MARGIN, cardY, cardW, 62, true);
  c.rect(196, cardY, cardW, 62, true);
  c.drawText(FONT_12, 18, cardY + 7, "赠送余额", true);
  c.drawText(FONT_12, 204, cardY + 7, "充值余额", true);
  snprintf(amount, sizeof(amount), "%.2f %s", state.grantedBalance,
           state.currency);
  c.drawTextEllipsis(FONT_20, 18, cardY + 27, cardW - 20, amount, true);
  snprintf(amount, sizeof(amount), "%.2f %s", state.toppedUpBalance,
           state.currency);
  c.drawTextEllipsis(FONT_20, 204, cardY + 27, cardW - 20, amount, true);

  c.drawText(FONT_16, MARGIN, 210,
             state.available ? "账户状态：可用" : "账户状态：余额不足", true);
  c.drawText(FONT_12, MARGIN, 238,
             "余额数据由 DeepSeek 官方接口提供", true);
  drawFooter(c, "DeepSeek", state.updatedAt);
}

}  // namespace

void drawPowerRailHint(Canvas &c) {
  if (!PowerManager::enabled()) return;
  const char *hint = "睡眠时按第4键唤醒网页";
  // Full-size 16 px glyphs with 16 px line spacing, stacked low on the 22 px
  // right rail above the key icons. The rail is cleared before this runs.
  const int16_t x = static_cast<int16_t>(PANEL_W - 16);
  int16_t y = 36;
  const char *p = hint;
  while (p && *p) {
    uint8_t len = 1;
    const uint8_t ch = static_cast<uint8_t>(*p);
    if ((ch & 0xE0) == 0xC0) len = 2;
    else if ((ch & 0xF0) == 0xE0) len = 3;
    else if ((ch & 0xF8) == 0xF0) len = 4;
    char glyph[5] = {0};
    for (uint8_t i = 0; i < len && p[i]; ++i) glyph[i] = p[i];
    // ASCII glyphs are 8 px wide while Chinese glyphs are 16 px; centre the
    // digit inside the same column so "第4键" lines up with the characters.
    const int16_t glyphX =
        static_cast<int16_t>(x + (len == 1 ? 4 : 0));
    c.drawTextRed(FONT_16, glyphX, y, glyph);
    p += len;
    y = static_cast<int16_t>(y + 16);
  }
}

void render(Canvas &canvas, UiPage page) {
  switch (page) {
    case UiPage::kWeather: renderWeather(canvas); break;
    case UiPage::kToday: renderToday(canvas); break;
    case UiPage::kCalendar: renderCalendar(canvas); break;
    case UiPage::kNetwork: renderNetwork(canvas); break;
    case UiPage::kDiagnostics: renderDiagnostics(canvas); break;
    case UiPage::kWifi: renderWifi(canvas); break;
    case UiPage::kScan: renderScan(canvas); break;
    case UiPage::kSystem: renderSystem(canvas); break;
    case UiPage::kPublic: renderPublic(canvas); break;
    case UiPage::kForecast: renderForecast(canvas); break;
    case UiPage::kMusic: renderMusic(canvas); break;
    case UiPage::kLyrics: renderLyrics(canvas); break;
    case UiPage::kAiQuota: renderAiQuota(canvas); break;
    case UiPage::kDashboard:
    default: renderDashboard(canvas); break;
  }
  drawButtonGuide(canvas);
  drawPowerRailHint(canvas);
}

const char *pageName(UiPage page) {
  switch (page) {
    case UiPage::kDashboard: return "总览";
    case UiPage::kWeather: return "实时天气";
    case UiPage::kToday: return "今日概览";
    case UiPage::kCalendar: return "日历";
    case UiPage::kNetwork: return "网络状态";
    case UiPage::kDiagnostics: return "DNS / TCP";
    case UiPage::kWifi: return "信号与信道";
    case UiPage::kScan: return "附近 Wi-Fi";
    case UiPage::kSystem: return "系统信息";
    case UiPage::kPublic: return "公网信息";
    case UiPage::kForecast: return "未来 7 天";
    case UiPage::kMusic: return "音乐";
    case UiPage::kLyrics: return "歌词";
    case UiPage::kAiQuota: return "DeepSeek 余额";
    default: return "未知";
  }
}

UiPage page(uint8_t index) {
  if (index >= kPageCount) return UiPage::kDashboard;
  return static_cast<UiPage>(index);
}

bool pageEnabled(UiPage page) { return page < UiPage::kCount; }

}  // namespace Ui

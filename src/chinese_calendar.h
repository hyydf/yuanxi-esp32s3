#pragma once

#include <stdint.h>

struct LunarDate {
  bool valid;
  int16_t year;       // lunar year
  uint8_t month;      // 1..12
  uint8_t day;        // 1..30
  bool leap;          // leap month flag
  char monthName[16]; // 正月 .. 腊月 (with 闰 prefix when leap)
  char dayName[16];   // 初一 .. 三十
};

struct ChineseCalendarDay {
  LunarDate lunar;
  const char *solarTerm;    // 24 节气 name for the day, or ""
  const char *festival;     // 传统节日 (春节/中秋/…), or ""
  const char *statutory;    // 法定节假日 label, or ""
  bool isWorkday;           // 调休补班
  bool isHoliday;           // 法定放假日
};

namespace ChineseCalendar {

// Gregorian -> lunar conversion for 1900..2100.
LunarDate toLunar(int year, int month, int day);

// Solar term falling on the given date ("" when none).
const char *solarTerm(int year, int month, int day);

// Traditional festival for a solar date (元旦, 春节, 中秋, …).
const char *festival(int year, int month, int day);

// Fills every field for a Gregorian date.
void describe(int year, int month, int day, ChineseCalendarDay &out);

// False outside the bundled 2004-2026 statutory-holiday data range.
bool hasStatutoryData(int year);

// 0 = Sunday .. 6 = Saturday.
uint8_t weekday(int year, int month, int day);

uint8_t daysInMonth(int year, int month);

// ISO-ish weekday label: 周日/周一/…
const char *weekdayName(uint8_t wd);

}  // namespace ChineseCalendar

#include "chinese_calendar.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "chinese_holidays.h"

namespace ChineseCalendar {
namespace {

// Lunar month lengths / leap months for 1900..2100, the widely used public
// domain table (same encoding as the classic "1900-2100 lunar" datasets).
constexpr uint32_t kLunarInfo[] = {
    0x04bd8, 0x04ae0, 0x0a570, 0x054d5, 0x0d260, 0x0d950, 0x16554, 0x056a0, 0x09ad0, 0x055d2,
    0x04ae0, 0x0a5b6, 0x0a4d0, 0x0d250, 0x1d255, 0x0b540, 0x0d6a0, 0x0ada2, 0x095b0, 0x14977,
    0x04970, 0x0a4b0, 0x0b4b5, 0x06a50, 0x06d40, 0x1ab54, 0x02b60, 0x09570, 0x052f2, 0x04970,
    0x06566, 0x0d4a0, 0x0ea50, 0x06e95, 0x05ad0, 0x02b60, 0x186e3, 0x092e0, 0x1c8d7, 0x0c950,
    0x0d4a0, 0x1d8a6, 0x0b550, 0x056a0, 0x1a5b4, 0x025d0, 0x092d0, 0x0d2b2, 0x0a950, 0x0b557,
    0x06ca0, 0x0b550, 0x15355, 0x04da0, 0x0a5b0, 0x14573, 0x052b0, 0x0a9a8, 0x0e950, 0x06aa0,
    0x0aea6, 0x0ab50, 0x04b60, 0x0aae4, 0x0a570, 0x05260, 0x0f263, 0x0d950, 0x05b57, 0x056a0,
    0x096d0, 0x04dd5, 0x04ad0, 0x0a4d0, 0x0d4d4, 0x0d250, 0x0d558, 0x0b540, 0x0b6a0, 0x195a6,
    0x095b0, 0x049b0, 0x0a974, 0x0a4b0, 0x0b27a, 0x06a50, 0x06d40, 0x0af46, 0x0ab60, 0x09570,
    0x04af5, 0x04970, 0x064b0, 0x074a3, 0x0ea50, 0x06b58, 0x05ac0, 0x0ab60, 0x096d5, 0x092e0,
    0x0c960, 0x0d954, 0x0d4a0, 0x0da50, 0x07552, 0x056a0, 0x0abb7, 0x025d0, 0x092d0, 0x0cab5,
    0x0a950, 0x0b4a0, 0x0baa4, 0x0ad50, 0x055d9, 0x04ba0, 0x0a5b0, 0x15176, 0x052b0, 0x0a930,
    0x07954, 0x06aa0, 0x0ad50, 0x05b52, 0x04b60, 0x0a6e6, 0x0a4e0, 0x0d260, 0x0ea65, 0x0d530,
    0x05aa0, 0x076a3, 0x096d0, 0x04afb, 0x04ad0, 0x0a4d0, 0x1d0b6, 0x0d250, 0x0d520, 0x0dd45,
    0x0b5a0, 0x056d0, 0x055b2, 0x049b0, 0x0a577, 0x0a4b0, 0x0aa50, 0x1b255, 0x06d20, 0x0ada0,
    0x14b63, 0x09370, 0x049f8, 0x04970, 0x064b0, 0x168a6, 0x0ea50, 0x06b20, 0x1a6c4, 0x0aae0,
    0x0a2e0, 0x0d2e3, 0x0c960, 0x0d557, 0x0d4a0, 0x0da50, 0x05d55, 0x056a0, 0x0a6d0, 0x055d4,
    0x052d0, 0x0a9b8, 0x0a950, 0x0b4a0, 0x0b6a6, 0x0ad50, 0x055a0, 0x0aba4, 0x0a5b0, 0x052b0,
    0x0b273, 0x06930, 0x07337, 0x06aa0, 0x0ad50, 0x14b55, 0x04b60, 0x0a570, 0x054e4, 0x0d160,
    0x0e968, 0x0d520, 0x0daa0, 0x16aa6, 0x056d0, 0x04ae0, 0x0a9d4, 0x0a2d0, 0x0d150, 0x0f252,
    0x0d520,
};

constexpr int kLunarBaseYear = 1900;
constexpr int kLunarInfoCount = static_cast<int>(sizeof(kLunarInfo) / sizeof(kLunarInfo[0]));

// Standard 24-solar-term minute offsets and tropical-year approximation.
constexpr uint32_t kTermMinutes[24] = {
    0, 21208, 42467, 63836, 85337, 107014, 128867, 150921,
    173149, 195551, 218072, 240693, 263343, 285989, 308563, 331033,
    353350, 375494, 397447, 419210, 440795, 462224, 483532, 504758,
};

constexpr const char *kTermNames[24] = {
    "小寒", "大寒", "立春", "雨水", "惊蛰", "春分",
    "清明", "谷雨", "立夏", "小满", "芒种", "夏至",
    "小暑", "大暑", "立秋", "处暑", "白露", "秋分",
    "寒露", "霜降", "立冬", "小雪", "大雪", "冬至",
};

const char *kMonthNames[] = {"正月", "二月", "三月", "四月", "五月", "六月",
                             "七月", "八月", "九月", "十月", "冬月", "腊月"};
const char *kLeapPrefix = "闰";

const char *kDayTens[] = {"初", "十", "廿", "三"};
const char *kDayDigits[] = {"十", "一", "二", "三", "四", "五", "六", "七", "八", "九"};

const char *kWeekdays[] = {"周日", "周一", "周二", "周三", "周四", "周五", "周六"};

int leapMonth(int year) { return static_cast<int>(kLunarInfo[year - kLunarBaseYear] & 0xf); }

int leapDays(int year) {
  if (!leapMonth(year)) return 0;
  return (kLunarInfo[year - kLunarBaseYear] & 0x10000) ? 30 : 29;
}

int yearDays(int year) {
  int sum = 348;
  const uint32_t info = kLunarInfo[year - kLunarBaseYear];
  for (int i = 0x8000; i > 0x8; i >>= 1) {
    if (info & i) sum += 1;
  }
  return sum + leapDays(year);
}

int monthDays(int year, int month) {
  return (kLunarInfo[year - kLunarBaseYear] & (0x10000 >> month)) ? 30 : 29;
}

bool isGregorianLeap(int year) { return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0; }

// Days since 1970-01-01 (proleptic Gregorian), valid for 1900..2100.
int32_t daysFromEpoch(int year, int month, int day) {
  int32_t y = year;
  int32_t m = month;
  if (m <= 2) {
    y -= 1;
    m += 12;
  }
  const int32_t era = (y >= 0 ? y : y - 399) / 400;
  const int32_t yoe = y - era * 400;
  const int32_t doy = (153 * (m - 3) + 2) / 5 + day - 1;
  const int32_t doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + doe - 719468;
}

uint8_t weekdayOf(int year, int month, int day) {
  int32_t days = daysFromEpoch(year, month, day);
  // 1970-01-01 was a Thursday (4).
  int32_t wd = (days + 4) % 7;
  if (wd < 0) wd += 7;
  return static_cast<uint8_t>(wd);
}

const ChineseHolidayRecord *findHoliday(int year, int month, int day) {
  if (!hasStatutoryData(year)) return nullptr;
  const uint32_t key = static_cast<uint32_t>(year) * 10000UL +
                       static_cast<uint32_t>(month) * 100UL +
                       static_cast<uint32_t>(day);
  int lo = 0;
  int hi = static_cast<int>(kChineseHolidayRecordCount) - 1;
  while (lo <= hi) {
    const int mid = (lo + hi) / 2;
    const uint32_t value = kChineseHolidayRecords[mid].key;
    if (value == key) return &kChineseHolidayRecords[mid];
    if (value < key) lo = mid + 1;
    else hi = mid - 1;
  }
  return nullptr;
}

}  // namespace

LunarDate toLunar(int year, int month, int day) {
  LunarDate out = {};
  if (year < kLunarBaseYear + 1 || year >= kLunarBaseYear + kLunarInfoCount) return out;
  if (month < 1 || month > 12 || day < 1 || day > daysInMonth(year, month)) return out;

  // Offset in days from 1900-01-31 (lunar 1900-01-01).
  int32_t offset = daysFromEpoch(year, month, day) - daysFromEpoch(1900, 1, 31);
  if (offset < 0) return out;

  int lunarYear = kLunarBaseYear;
  while (lunarYear < kLunarBaseYear + kLunarInfoCount) {
    const int yd = yearDays(lunarYear);
    if (offset < yd) break;
    offset -= yd;
    lunarYear++;
  }
  if (lunarYear >= kLunarBaseYear + kLunarInfoCount) return out;

  const int leap = leapMonth(lunarYear);
  bool isLeap = false;
  int lunarMonth = 1;
  while (lunarMonth <= 12) {
    int md;
    if (leap > 0 && lunarMonth == leap + 1 && !isLeap) {
      isLeap = true;
      md = leapDays(lunarYear);
      lunarMonth--;
    } else {
      md = monthDays(lunarYear, lunarMonth);
    }
    if (offset < md) break;
    offset -= md;
    lunarMonth++;
    if (isLeap) isLeap = false;
  }
  if (isLeap && offset == leapDays(lunarYear)) {
    // Guard against the rare month-end rounding case.
    offset = leapDays(lunarYear) - 1;
  }

  out.valid = true;
  out.year = static_cast<int16_t>(lunarYear);
  out.month = static_cast<uint8_t>(lunarMonth);
  out.day = static_cast<uint8_t>(offset + 1);
  out.leap = isLeap;

  if (lunarMonth >= 1 && lunarMonth <= 12) {
    if (isLeap) {
      snprintf(out.monthName, sizeof(out.monthName), "%s%s", kLeapPrefix, kMonthNames[lunarMonth - 1]);
    } else {
      snprintf(out.monthName, sizeof(out.monthName), "%s", kMonthNames[lunarMonth - 1]);
    }
  }

  const int d = static_cast<int>(out.day);
  if (d == 10) {
    snprintf(out.dayName, sizeof(out.dayName), "初十");
  } else if (d == 20) {
    snprintf(out.dayName, sizeof(out.dayName), "二十");
  } else if (d == 30) {
    snprintf(out.dayName, sizeof(out.dayName), "三十");
  } else {
    snprintf(out.dayName, sizeof(out.dayName), "%s%s", kDayTens[d / 10], kDayDigits[d % 10]);
  }
  return out;
}

const char *solarTerm(int year, int month, int day) {
  if (year < 1900 || year > 2100) return "";
  const int32_t target = daysFromEpoch(year, month, day);
  constexpr int64_t kDayMs = 86400000LL;
  const int64_t baseMs = static_cast<int64_t>(daysFromEpoch(1900, 1, 6)) * kDayMs +
                         2LL * 3600000LL + 5LL * 60000LL;
  for (int i = 0; i < 24; ++i) {
    const int64_t tropicalMs = static_cast<int64_t>(31556925974.7 * (year - 1900));
    const int64_t termMs = baseMs + tropicalMs + static_cast<int64_t>(kTermMinutes[i]) * 60000LL;
    const int64_t termDay = termMs >= 0
                                ? termMs / kDayMs
                                : -(((-termMs) + kDayMs - 1) / kDayMs);
    if (termDay == target) return kTermNames[i];
  }
  return "";
}

const char *festival(int year, int month, int day) {
  const LunarDate lunar = toLunar(year, month, day);

  if (month == 1 && day == 1) return "元旦";
  if (month == 3 && day == 8) return "妇女节";
  if (month == 5 && day == 1) return "劳动节";
  if (month == 5 && day == 4) return "青年节";
  if (month == 6 && day == 1) return "儿童节";
  if (month == 7 && day == 1) return "建党节";
  if (month == 8 && day == 1) return "建军节";
  if (month == 9 && day == 10) return "教师节";
  if (month == 10 && day == 1) return "国庆节";
  if (month == 12 && day == 25) return "圣诞节";

  if (!lunar.valid || lunar.leap) return "";
  if (lunar.month == 1 && lunar.day == 1) return "春节";
  if (lunar.month == 1 && lunar.day == 15) return "元宵节";
  if (lunar.month == 5 && lunar.day == 5) return "端午节";
  if (lunar.month == 7 && lunar.day == 7) return "七夕";
  if (lunar.month == 8 && lunar.day == 15) return "中秋节";
  if (lunar.month == 9 && lunar.day == 9) return "重阳节";
  if (lunar.month == 12 && lunar.day == 8) return "腊八节";
  if (lunar.month == 12 && lunar.day == 23) return "小年";
  return "";
}

void describe(int year, int month, int day, ChineseCalendarDay &out) {
  out = {};
  out.lunar = toLunar(year, month, day);
  out.solarTerm = solarTerm(year, month, day);
  out.festival = festival(year, month, day);
  const ChineseHolidayRecord *holiday = findHoliday(year, month, day);
  if (holiday) {
    out.statutory = holiday->name;
    out.isWorkday = holiday->workday;
    out.isHoliday = !holiday->workday;
  }
}

bool hasStatutoryData(int year) { return year >= 2004 && year <= 2026; }

uint8_t weekday(int year, int month, int day) { return weekdayOf(year, month, day); }

uint8_t daysInMonth(int year, int month) {
  static const uint8_t kDays[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  if (month < 1 || month > 12) return 31;
  if (month == 2 && isGregorianLeap(year)) return 29;
  return kDays[month - 1];
}

const char *weekdayName(uint8_t wd) { return kWeekdays[wd % 7]; }

}  // namespace ChineseCalendar

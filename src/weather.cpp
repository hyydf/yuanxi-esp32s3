#include "weather.h"

#include <Arduino.h>
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>

#include <math.h>
#include <stdio.h>
#include <string.h>

namespace Weather {
namespace {

constexpr uint32_t kHttpTimeoutMs = 8000;
constexpr char kUserAgent[] = "hyydf-Yuanxi/1.1";

WeatherNow gNow = {};
WeatherToday gToday = {};
ForecastDay gForecast[7] = {};
uint8_t gForecastCount = 0;
AirQuality gAir = {};
PublicInfo gPublic = {};

uint32_t gLastForecastAt = 0;
uint32_t gLastAirAt = 0;
uint32_t gLastPublicAt = 0;
char gLastError[128] = {};
SemaphoreHandle_t dataMutex = nullptr;

// Location used for Open-Meteo queries; replaced by IP geolocation when the
// user picks the automatic mode.
float gLat = 39.9042f;
float gLon = 116.4074f;

void copyText(char *dst, size_t size, const char *src) {
  if (!dst || size == 0) return;
  if (!src) src = "";
  size_t length = strlen(src);
  if (length >= size) length = size - 1;
  memcpy(dst, src, length);
  dst[length] = '\0';
}

// Extracts "HH:MM" from an ISO-8601 timestamp such as 2026-11-13T06:42.
void copyClockText(char *dst, size_t size, const char *iso) {
  if (!iso || strlen(iso) < 5) {
    copyText(dst, size, "--:--");
    return;
  }
  copyText(dst, size, iso + strlen(iso) - 5);
}

void setLastError(const char *text) {
  if (!dataMutex ||
      xSemaphoreTake(dataMutex, pdMS_TO_TICKS(250)) != pdTRUE)
    return;
  copyText(gLastError, sizeof(gLastError), text);
  xSemaphoreGive(dataMutex);
}

bool httpGetJson(const char *url, JsonDocument &doc, size_t capacity) {
  WiFiClientSecure secure;
  secure.setInsecure();  // certificate bundle is optional for these mirrors
  secure.setTimeout(kHttpTimeoutMs / 1000);

  HTTPClient http;
  http.setTimeout(kHttpTimeoutMs);
  http.setReuse(false);
  if (!http.begin(secure, url)) {
    setLastError("TLS client begin failed");
    return false;
  }
  http.setUserAgent(kUserAgent);
  http.addHeader("Accept", "application/json");
  const int status = http.GET();
  if (status != HTTP_CODE_OK) {
    char error[128];
    snprintf(error, sizeof(error), "HTTP %d from %.80s", status, url);
    setLastError(error);
    Serial.printf("[weather] HTTP %d for %s\n", status, url);
    http.end();
    return false;
  }
  String payload = http.getString();
  const int contentLength = http.getSize();
  http.end();
  if (payload.length() < 2) {
    char error[128];
    snprintf(error, sizeof(error), "empty body (%d bytes) from %.80s",
             contentLength, url);
    setLastError(error);
    return false;
  }
  doc.clear();
  const DeserializationError err = deserializeJson(doc, payload);
  if (err) {
    char error[128];
    snprintf(error, sizeof(error), "JSON %s, %u bytes, %.64s",
             err.c_str(), static_cast<unsigned>(payload.length()), payload.c_str());
    setLastError(error);
    Serial.printf("[weather] JSON error: %s, %u bytes\n", err.c_str(),
                  static_cast<unsigned>(payload.length()));
    return false;
  }
  (void)capacity;
  return true;
}

}  // namespace

void begin() {
  dataMutex = xSemaphoreCreateMutex();
  gNow = {};
  gToday = {};
  gAir = {};
  gPublic = {};
  gForecastCount = 0;
  if (!dataMutex ||
      xSemaphoreTake(dataMutex, pdMS_TO_TICKS(250)) == pdTRUE) {
    gLastError[0] = '\0';
    if (dataMutex) xSemaphoreGive(dataMutex);
  }
}

void setLocation(float lat, float lon) {
  if (lat >= -90.0f && lat <= 90.0f && lon >= -180.0f && lon <= 180.0f) {
    if (dataMutex &&
        xSemaphoreTake(dataMutex, pdMS_TO_TICKS(250)) != pdTRUE)
      return;
    gLat = lat;
    gLon = lon;
    if (dataMutex) xSemaphoreGive(dataMutex);
  }
}

void location(float &lat, float &lon) {
  if (dataMutex &&
      xSemaphoreTake(dataMutex, pdMS_TO_TICKS(250)) != pdTRUE) {
    lat = 39.9042f;
    lon = 116.4074f;
    return;
  }
  lat = gLat;
  lon = gLon;
  if (dataMutex) xSemaphoreGive(dataMutex);
}

bool fetchForecast() {
  if (WiFi.status() != WL_CONNECTED) return false;

  float lat = 0;
  float lon = 0;
  location(lat, lon);
  char url[512];
  snprintf(url, sizeof(url),
           "https://api.open-meteo.com/v1/forecast?latitude=%.4f&longitude=%.4f"
           "&current=temperature_2m,relative_humidity_2m,apparent_temperature,is_day,"
           "weather_code,wind_speed_10m,wind_gusts_10m"
           "&daily=weather_code,temperature_2m_max,temperature_2m_min,"
           "precipitation_probability_max,sunrise,sunset,daylight_duration,uv_index_max"
           "&timezone=auto&forecast_days=7",
           lat, lon);

  JsonDocument doc;
  if (!httpGetJson(url, doc, 8192)) return false;

  JsonObjectConst current = doc["current"];
  JsonObjectConst daily = doc["daily"];
  if (current.isNull() || daily.isNull()) {
    setLastError("forecast JSON fields missing");
    return false;
  }

  const float temp = current["temperature_2m"] | -999.0f;
  if (temp < -100.0f) {
    setLastError("forecast temperature invalid");
    return false;
  }

  if (!dataMutex ||
      xSemaphoreTake(dataMutex, pdMS_TO_TICKS(1000)) != pdTRUE)
    return false;
  gNow.valid = true;
  gNow.code = static_cast<int16_t>(current["weather_code"] | -1);
  gNow.tempC = static_cast<int16_t>(lroundf(temp));
  gNow.feelsC = static_cast<int16_t>(lroundf(current["apparent_temperature"] | temp));
  gNow.humidity = static_cast<uint8_t>(constrain(static_cast<int>(lroundf(current["relative_humidity_2m"] | 0.0f)), 0, 100));
  gNow.windKmh = static_cast<uint16_t>(constrain(static_cast<int>(lroundf(current["wind_speed_10m"] | 0.0f)), 0, 999));
  gNow.gustKmh = static_cast<uint16_t>(constrain(static_cast<int>(lroundf(current["wind_gusts_10m"] | 0.0f)), 0, 999));
  gNow.isDay = (current["is_day"] | 1) != 0;

  gToday.valid = true;
  gToday.highC = static_cast<int16_t>(lroundf(daily["temperature_2m_max"][0] | temp));
  gToday.lowC = static_cast<int16_t>(lroundf(daily["temperature_2m_min"][0] | temp));
  gToday.rainChance = static_cast<uint8_t>(constrain(static_cast<int>(lroundf(daily["precipitation_probability_max"][0] | 0.0f)), 0, 100));
  gToday.uvIndex = static_cast<uint8_t>(constrain(static_cast<int>(lroundf(daily["uv_index_max"][0] | 0.0f)), 0, 99));
  gToday.daylightMin = static_cast<uint16_t>(constrain(static_cast<int>(lroundf((daily["daylight_duration"][0] | 0.0f) / 60.0f)), 0, 1440));
  copyClockText(gToday.sunrise, sizeof(gToday.sunrise), daily["sunrise"][0] | "");
  copyClockText(gToday.sunset, sizeof(gToday.sunset), daily["sunset"][0] | "");

  static const char *kWeekdays[] = {"周日", "周一", "周二", "周三", "周四", "周五", "周六"};
  gForecastCount = 0;
  JsonArrayConst dates = daily["time"];
  JsonArrayConst codes = daily["weather_code"];
  JsonArrayConst maxs = daily["temperature_2m_max"];
  JsonArrayConst mins = daily["temperature_2m_min"];
  JsonArrayConst rains = daily["precipitation_probability_max"];
  for (size_t i = 0; i < dates.size() && i < 7; ++i) {
    ForecastDay &d = gForecast[i];
    d.valid = true;
    d.code = static_cast<int16_t>(codes[i] | -1);
    d.highC = static_cast<int16_t>(lroundf(maxs[i] | 0.0f));
    d.lowC = static_cast<int16_t>(lroundf(mins[i] | 0.0f));
    d.rainChance = static_cast<uint8_t>(constrain(static_cast<int>(lroundf(rains[i] | 0.0f)), 0, 100));

    const char *iso = dates[i] | "";
    int y = 0, m = 0, d2 = 0;
    if (sscanf(iso, "%d-%d-%d", &y, &m, &d2) == 3) {
      snprintf(d.date, sizeof(d.date), "%02d/%02d", m, d2);
      // Days since 1970-01-01 to derive the weekday without <time.h> zones.
      struct tm tmv = {};
      tmv.tm_year = y - 1900;
      tmv.tm_mon = m - 1;
      tmv.tm_mday = d2;
      tmv.tm_hour = 12;
      const time_t epoch = mktime(&tmv);
      if (epoch > 0) {
        copyText(d.weekday, sizeof(d.weekday), kWeekdays[(epoch / 86400 + 4) % 7]);
      } else {
        copyText(d.weekday, sizeof(d.weekday), "");
      }
    } else {
      copyText(d.date, sizeof(d.date), "--");
      copyText(d.weekday, sizeof(d.weekday), "");
    }
    gForecastCount++;
  }

  gLastForecastAt = millis();
  gLastError[0] = '\0';
  const int16_t committedTemp = gNow.tempC;
  const int16_t committedCode = gNow.code;
  const uint8_t committedCount = gForecastCount;
  xSemaphoreGive(dataMutex);
  Serial.printf("[weather] %d C, code %d, %u forecast days\n",
                committedTemp, committedCode, committedCount);
  return true;
}

bool fetchAirQuality() {
  if (WiFi.status() != WL_CONNECTED) return false;

  float lat = 0;
  float lon = 0;
  location(lat, lon);
  char url[384];
  snprintf(url, sizeof(url),
           "https://air-quality-api.open-meteo.com/v1/air-quality?latitude=%.4f&longitude=%.4f"
           "&current=us_aqi,pm10,pm2_5,ozone&timezone=auto",
           lat, lon);

  JsonDocument doc;
  if (!httpGetJson(url, doc, 2048)) return false;
  JsonObjectConst current = doc["current"];
  if (current.isNull()) {
    setLastError("air-quality JSON missing current");
    return false;
  }

  if (!dataMutex ||
      xSemaphoreTake(dataMutex, pdMS_TO_TICKS(1000)) != pdTRUE)
    return false;
  gAir.valid = true;
  gAir.aqi = static_cast<int16_t>(lroundf(current["us_aqi"] | -1.0f));
  gAir.pm25 = static_cast<int16_t>(lroundf(current["pm2_5"] | -1.0f));
  gAir.pm10 = static_cast<int16_t>(lroundf(current["pm10"] | -1.0f));
  gAir.ozone = static_cast<int16_t>(lroundf(current["ozone"] | -1.0f));
  gLastAirAt = millis();
  const int16_t aqi = gAir.aqi;
  xSemaphoreGive(dataMutex);
  Serial.printf("[weather] AQI %d\n", aqi);
  return true;
}

bool fetchPublicInfo() {
  if (WiFi.status() != WL_CONNECTED) return false;

  float currentLat = 0;
  float currentLon = 0;
  location(currentLat, currentLon);
  JsonDocument doc;
  // ip-api.com is plain HTTP only on the free tier.
  {
    WiFiClient client;
    client.setTimeout(5);
    HTTPClient http;
    http.setTimeout(5000);
    if (http.begin(client, "http://ip-api.com/json/?fields=status,country,countryCode,regionName,city,isp,org,query,lat,lon&lang=en")) {
      http.setUserAgent(kUserAgent);
      const int status = http.GET();
      if (status == HTTP_CODE_OK) {
        const DeserializationError err = deserializeJson(doc, http.getStream());
        if (!err && String(doc["status"] | "") == "success") {
          PublicInfo next = {};
          next.valid = true;
          copyText(next.ip, sizeof(next.ip), doc["query"] | "");
          copyText(next.isp, sizeof(next.isp), doc["isp"] | doc["org"] | "未知");
          copyText(next.city, sizeof(next.city), doc["city"] | "");
          copyText(next.countryCode, sizeof(next.countryCode), doc["countryCode"] | "");
          next.lat = doc["lat"] | currentLat;
          next.lon = doc["lon"] | currentLon;
          if (next.ip[0] && next.city[0]) {
            if (!dataMutex ||
                xSemaphoreTake(dataMutex, pdMS_TO_TICKS(1000)) != pdTRUE) {
              http.end();
              return false;
            }
            gPublic = next;
            gLat = next.lat;
            gLon = next.lon;
            gLastPublicAt = millis();
            xSemaphoreGive(dataMutex);
            http.end();
            Serial.printf("[weather] IP %s (%s)\n", next.ip, next.city);
            return true;
          }
        }
      }
      http.end();
    }
  }

  // Fallback provider.
  doc.clear();
  if (httpGetJson("https://ipinfo.io/json", doc, 1024)) {
    const char *loc = doc["loc"] | "";
    float lat = currentLat;
    float lon = currentLon;
    if (sscanf(loc, "%f,%f", &lat, &lon) == 2) {
      PublicInfo next = {};
      next.valid = true;
      copyText(next.ip, sizeof(next.ip), doc["ip"] | "");
      copyText(next.isp, sizeof(next.isp), doc["org"] | "未知");
      copyText(next.city, sizeof(next.city), doc["city"] | "");
      copyText(next.countryCode, sizeof(next.countryCode), doc["country"] | "");
      next.lat = lat;
      next.lon = lon;
      if (next.ip[0]) {
        if (!dataMutex ||
            xSemaphoreTake(dataMutex, pdMS_TO_TICKS(1000)) != pdTRUE)
          return false;
        gPublic = next;
        gLat = lat;
        gLon = lon;
        gLastPublicAt = millis();
        xSemaphoreGive(dataMutex);
        return true;
      }
    }
  }
  return false;
}

bool copyNow(WeatherNow &out) {
  if (!dataMutex ||
      xSemaphoreTake(dataMutex, pdMS_TO_TICKS(250)) != pdTRUE)
    return false;
  out = gNow;
  xSemaphoreGive(dataMutex);
  return true;
}

bool copyToday(WeatherToday &out) {
  if (!dataMutex ||
      xSemaphoreTake(dataMutex, pdMS_TO_TICKS(250)) != pdTRUE)
    return false;
  out = gToday;
  xSemaphoreGive(dataMutex);
  return true;
}

uint8_t copyForecast(ForecastDay *out, uint8_t capacity) {
  if (!out || capacity == 0 || !dataMutex ||
      xSemaphoreTake(dataMutex, pdMS_TO_TICKS(250)) != pdTRUE)
    return 0;
  uint8_t count = gForecastCount < capacity ? gForecastCount : capacity;
  memcpy(out, gForecast, count * sizeof(ForecastDay));
  xSemaphoreGive(dataMutex);
  return count;
}

bool copyAir(AirQuality &out) {
  if (!dataMutex ||
      xSemaphoreTake(dataMutex, pdMS_TO_TICKS(250)) != pdTRUE)
    return false;
  out = gAir;
  xSemaphoreGive(dataMutex);
  return true;
}

bool copyPublic(PublicInfo &out) {
  if (!dataMutex ||
      xSemaphoreTake(dataMutex, pdMS_TO_TICKS(250)) != pdTRUE)
    return false;
  out = gPublic;
  xSemaphoreGive(dataMutex);
  return true;
}

uint32_t lastForecastAt() {
  if (!dataMutex ||
      xSemaphoreTake(dataMutex, pdMS_TO_TICKS(250)) != pdTRUE)
    return 0;
  const uint32_t value = gLastForecastAt;
  xSemaphoreGive(dataMutex);
  return value;
}

uint32_t lastAirAt() {
  if (!dataMutex ||
      xSemaphoreTake(dataMutex, pdMS_TO_TICKS(250)) != pdTRUE)
    return 0;
  const uint32_t value = gLastAirAt;
  xSemaphoreGive(dataMutex);
  return value;
}

uint32_t lastPublicAt() {
  if (!dataMutex ||
      xSemaphoreTake(dataMutex, pdMS_TO_TICKS(250)) != pdTRUE)
    return 0;
  const uint32_t value = gLastPublicAt;
  xSemaphoreGive(dataMutex);
  return value;
}

void copyLastError(char *out, size_t size) {
  if (!out || size == 0) return;
  if (!dataMutex ||
      xSemaphoreTake(dataMutex, pdMS_TO_TICKS(250)) != pdTRUE) {
    copyText(out, size, "数据忙");
    return;
  }
  copyText(out, size, gLastError);
  xSemaphoreGive(dataMutex);
}

const char *describe(int16_t code) {
  switch (code) {
    case 0: return "晴";
    case 1: return "少云";
    case 2: return "多云";
    case 3: return "阴";
    case 45: return "雾";
    case 48: return "霜雾";
    case 51: return "毛毛雨";
    case 53: return "小雨";
    case 55: return "中雨";
    case 56: return "冻毛毛雨";
    case 57: return "冻雨";
    case 61: return "小雨";
    case 63: return "中雨";
    case 65: return "大雨";
    case 66: return "冻雨";
    case 67: return "强冻雨";
    case 71: return "小雪";
    case 73: return "中雪";
    case 75: return "大雪";
    case 77: return "米雪";
    case 80: return "阵雨";
    case 81: return "强阵雨";
    case 82: return "暴雨";
    case 85: return "阵雪";
    case 86: return "强阵雪";
    case 95: return "雷阵雨";
    case 96: return "雷雨冰雹";
    case 99: return "强雷雨冰雹";
    default: return "未知";
  }
}

const char *iconTag(int16_t code) {
  if (code == 0) return "sun";
  if (code == 1 || code == 2) return "cloud-sun";
  if (code == 3) return "cloud";
  if (code == 45 || code == 48) return "fog";
  if (code >= 51 && code <= 67) return "rain";
  if (code >= 71 && code <= 77) return "snow";
  if (code >= 80 && code <= 82) return "rain";
  if (code >= 85 && code <= 86) return "snow";
  if (code >= 95) return "storm";
  return "cloud";
}

const char *aqiLevel(int16_t aqi) {
  if (aqi < 0) return "暂无";
  if (aqi <= 50) return "优";
  if (aqi <= 100) return "良";
  if (aqi <= 150) return "轻度污染";
  if (aqi <= 200) return "中度污染";
  if (aqi <= 300) return "重度污染";
  return "严重污染";
}

}  // namespace Weather

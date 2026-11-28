#pragma once

#include <Arduino.h>

struct WeatherNow {
  bool valid;
  int16_t code;
  int16_t tempC;
  int16_t feelsC;
  uint8_t humidity;
  uint16_t windKmh;
  uint16_t gustKmh;
  bool isDay;
};

struct WeatherToday {
  bool valid;
  int16_t highC;
  int16_t lowC;
  uint8_t rainChance;
  uint8_t uvIndex;
  uint16_t daylightMin;
  char sunrise[6];
  char sunset[6];
};

struct ForecastDay {
  bool valid;
  int16_t code;
  int16_t highC;
  int16_t lowC;
  uint8_t rainChance;
  char weekday[12];
  char date[6];
};

struct AirQuality {
  bool valid;
  int16_t aqi;
  int16_t pm25;
  int16_t pm10;
  int16_t ozone;
};

struct PublicInfo {
  bool valid;
  char ip[48];
  char isp[48];
  char city[40];
  char countryCode[8];
  float lat;
  float lon;
};

namespace Weather {

void begin();

// Active query location. Automatic mode replaces it with the IP-derived
// coordinates after fetchPublicInfo() succeeds.
void setLocation(float lat, float lon);
void location(float &lat, float &lon);

// Blocking fetches; called from the worker task so the UI stays responsive.
bool fetchForecast();
bool fetchAirQuality();
bool fetchPublicInfo();

bool copyNow(WeatherNow &out);
bool copyToday(WeatherToday &out);
uint8_t copyForecast(ForecastDay *out, uint8_t capacity);
bool copyAir(AirQuality &out);
bool copyPublic(PublicInfo &out);

uint32_t lastForecastAt();
uint32_t lastAirAt();
uint32_t lastPublicAt();
void copyLastError(char *out, size_t size);

// Localised descriptions and emoji-free glyph tags for the OLED/EPD pages.
const char *describe(int16_t code);
const char *iconTag(int16_t code);
const char *aqiLevel(int16_t aqi);

}  // namespace Weather

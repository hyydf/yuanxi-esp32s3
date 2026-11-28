#pragma once

#include <Arduino.h>

struct AppConfig {
  uint32_t magic;
  uint16_t version;

  char ssid[33];
  char password[65];

  char adminUser[17];
  char adminPass[33];

  uint8_t mqttEnabled;
  char mqttHost[65];
  uint16_t mqttPort;
  char mqttUser[33];
  char mqttPass[49];
  char mqttBase[33];
  char mqttDiscovery[33];

  uint32_t serialBaud;
  char hostname[33];

  uint8_t locationAuto;
  float latitude;
  float longitude;
  char city[32];

  uint16_t pageSeconds;   // dwell time per page
  uint8_t autoRotate;     // cycle pages on the panel

  uint32_t crc;
};

namespace Config {

void begin();

AppConfig &get();
// Interval for every device-side periodic task (Wi-Fi scan, gateway/Internet
// probes, battery sample, MQTT publish, panel housekeeping). Stored as 32-bit
// because the ceiling is a full day (86400 s), which no longer fits uint16_t.
uint32_t monitorSeconds();
void setMonitorSeconds(uint32_t seconds);

void save();
void reset();

// Serialises the config (credentials included) as JSON for backup/restore.
String toJson();
bool fromJson(const String &json);

}  // namespace Config

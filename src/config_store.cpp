#include "config_store.h"

#include <ArduinoJson.h>
#include <Preferences.h>
#include <string.h>

#include "power_manager.h"
#include "weather.h"

namespace Config {
namespace {

constexpr uint32_t kMagic = 0x4E534332UL;  // "NSC2"
constexpr uint16_t kVersion = 1;
// Battery-powered builds must not wake the radio every half minute: each
// sample runs a full active Wi-Fi scan, which alone can pull >100 mA for a few
// seconds. 30 minutes keeps network state fresh enough for a desk panel while
// letting modem sleep do its job. The ceiling is a full day so a panel left on
// a shelf can trade freshness for runtime.
constexpr uint32_t kDefaultMonitorSeconds = 1800;
// Devices flashed with the old firmware still carry 30 s in NVS; migrate that
// one value once so upgrading does not silently keep the battery-hostile rate.
constexpr uint32_t kLegacyDefaultMonitorSeconds = 30;
constexpr uint32_t kMinMonitorSeconds = 10;
constexpr uint32_t kMaxMonitorSeconds = 86400;  // 24 hours
constexpr uint32_t kMissingUInt = 0xFFFFFFFFUL;
constexpr char kNamespace[] = "yuanxi";
constexpr char kLegacyNamespace[] = {
    'n', 'e', 't', 's', 'c', 'o', 'p', 'e', '\0'};
constexpr char kLegacyDefaultPassword[] = {
    'n', 'e', 't', 's', 'c', 'o', 'p', 'e', '\0'};
constexpr char kLegacyTopicPrefix[] = {
    'n', 'e', 't', 's', 'c', 'o', 'p', 'e', '/', '\0'};
constexpr char kLegacyHostnamePrefix[] = {
    'n', 'e', 't', 's', 'c', 'o', 'p', 'e', '-', '\0'};

AppConfig cfg = {};
uint32_t monitorIntervalSeconds = kDefaultMonitorSeconds;

uint32_t crc32(const uint8_t *data, size_t length) {
  uint32_t crc = 0xFFFFFFFFUL;
  for (size_t i = 0; i < length; ++i) {
    crc ^= data[i];
    for (uint8_t b = 0; b < 8; ++b) {
      crc = (crc >> 1) ^ (0xEDB88320UL & (0 - (crc & 1)));
    }
  }
  return ~crc;
}

void copyText(char *dst, size_t size, const char *src) {
  if (!dst || size == 0) return;
  if (!src) src = "";
  size_t n = strlen(src);
  if (n >= size) n = size - 1;
  memcpy(dst, src, n);
  dst[n] = '\0';
}

uint32_t configCrc() {
  return crc32(reinterpret_cast<const uint8_t *>(&cfg), offsetof(AppConfig, crc));
}

void applyDefaults() {
  memset(&cfg, 0, sizeof(cfg));
  cfg.magic = kMagic;
  cfg.version = kVersion;
  copyText(cfg.adminUser, sizeof(cfg.adminUser), "admin");
  copyText(cfg.adminPass, sizeof(cfg.adminPass), "yuanxi");
  cfg.mqttPort = 1883;
  copyText(cfg.mqttDiscovery, sizeof(cfg.mqttDiscovery), "homeassistant");
  cfg.serialBaud = 115200;
  cfg.locationAuto = 1;
  cfg.latitude = 39.9042f;
  cfg.longitude = 116.4074f;
  copyText(cfg.city, sizeof(cfg.city), "北京");
  cfg.pageSeconds = 600;
  cfg.autoRotate = 1;
  cfg.crc = configCrc();
}

}  // namespace

void begin() {
  bool ok = false;
  auto loadFrom = [&](const char *namespaceName) {
    Preferences prefs;
    if (!prefs.begin(namespaceName, true)) return false;
    const size_t stored = prefs.getBytesLength("cfg");
    bool valid = false;
    if (stored == sizeof(AppConfig)) {
      AppConfig loaded = {};
      if (prefs.getBytes("cfg", &loaded, sizeof(loaded)) == sizeof(loaded)) {
        if (loaded.magic == kMagic && loaded.version == kVersion) {
          const uint32_t saved = loaded.crc;
          loaded.crc = 0;
          memcpy(&cfg, &loaded, sizeof(cfg));
          cfg.crc = configCrc();
          valid = cfg.crc == saved;
        }
      }
    }
    prefs.end();
    return valid;
  };

  ok = loadFrom(kNamespace);
  const bool migrated = !ok && loadFrom(kLegacyNamespace);
  if (migrated) ok = true;

  if (!ok) {
    Serial.println("[config] no valid config, loading defaults");
    applyDefaults();
    save();
  }

  Preferences options;
  bool intervalNeedsTypeUpgrade = false;
  if (options.begin(kNamespace, true)) {
    // Older firmware stored this key as a 16-bit value. Read wide first and
    // fall back, so an interval the user already picked survives the upgrade.
    uint32_t stored = options.getUInt("monitor_s", kMissingUInt);
    if (stored == kMissingUInt) {
      intervalNeedsTypeUpgrade = options.isKey("monitor_s");
      stored = intervalNeedsTypeUpgrade
                   ? options.getUShort("monitor_s", kDefaultMonitorSeconds)
                   : kDefaultMonitorSeconds;
    }
    monitorIntervalSeconds = stored;
    // One-shot migration of the old 30 s default. The marker is written on the
    // first boot after this firmware, so a rate the user picks afterwards
    // (even 30 s) is never overwritten again.
    if (options.getUChar("mon_s_v2", 0) == 0 &&
        monitorIntervalSeconds == kLegacyDefaultMonitorSeconds) {
      monitorIntervalSeconds = kDefaultMonitorSeconds;
    }
    options.end();
  }
  if (monitorIntervalSeconds < kMinMonitorSeconds)
    monitorIntervalSeconds = kMinMonitorSeconds;
  if (monitorIntervalSeconds > kMaxMonitorSeconds)
    monitorIntervalSeconds = kMaxMonitorSeconds;

  // Persist the migrated (or first-boot) value and arm the marker. Rewrite as
  // 32-bit so the 24-hour ceiling actually fits.
  Preferences intervalPrefs;
  if (intervalPrefs.begin(kNamespace, false)) {
    if (intervalPrefs.getUChar("mon_s_v2", 0) == 0 || intervalNeedsTypeUpgrade) {
      intervalPrefs.remove("monitor_s");
      intervalPrefs.putUInt("monitor_s", monitorIntervalSeconds);
      intervalPrefs.putUChar("mon_s_v2", 1);
      Serial.printf("[config] monitor interval set to %lu s\n",
                    static_cast<unsigned long>(monitorIntervalSeconds));
    }
    intervalPrefs.end();
  }

  if (migrated) {
    if (strcmp(cfg.adminPass, kLegacyDefaultPassword) == 0)
      copyText(cfg.adminPass, sizeof(cfg.adminPass), "yuanxi");
    uint64_t mac = ESP.getEfuseMac();
    char unique[33];
    if (strncmp(cfg.mqttBase, kLegacyTopicPrefix,
                strlen(kLegacyTopicPrefix)) == 0) {
      snprintf(unique, sizeof(unique), "yuanxi/%04X",
               static_cast<unsigned>(mac & 0xFFFF));
      copyText(cfg.mqttBase, sizeof(cfg.mqttBase), unique);
    }
    if (strncmp(cfg.hostname, kLegacyHostnamePrefix,
                strlen(kLegacyHostnamePrefix)) == 0) {
      snprintf(unique, sizeof(unique), "yuanxi-%04X",
               static_cast<unsigned>(mac & 0xFFFF));
      copyText(cfg.hostname, sizeof(cfg.hostname), unique);
    }
    save();
    Serial.println("[config] migrated settings to yuanxi namespace");
  }

  // Keep the weather module in sync with the stored location.
  if (!cfg.locationAuto) Weather::setLocation(cfg.latitude, cfg.longitude);

  // mqttBase defaults to a per-device topic so multiple nodes never collide.
  if (cfg.mqttBase[0] == '\0') {
    char unique[33];
    uint64_t mac = ESP.getEfuseMac();
    snprintf(unique, sizeof(unique), "yuanxi/%04X", static_cast<unsigned>(mac & 0xFFFF));
    copyText(cfg.mqttBase, sizeof(cfg.mqttBase), unique);
    save();
  }
  if (cfg.hostname[0] == '\0') {
    uint64_t mac = ESP.getEfuseMac();
    char host[33];
    snprintf(host, sizeof(host), "yuanxi-%04X", static_cast<unsigned>(mac & 0xFFFF));
    copyText(cfg.hostname, sizeof(cfg.hostname), host);
    save();
  }
}

AppConfig &get() { return cfg; }

uint32_t monitorSeconds() { return monitorIntervalSeconds; }

void setMonitorSeconds(uint32_t seconds) {
  if (seconds < kMinMonitorSeconds) seconds = kMinMonitorSeconds;
  if (seconds > kMaxMonitorSeconds) seconds = kMaxMonitorSeconds;
  monitorIntervalSeconds = seconds;
  Preferences prefs;
  if (prefs.begin(kNamespace, false)) {
    // remove() first: a key written as 16-bit by older firmware rejects a
    // 32-bit overwrite with a type mismatch.
    prefs.remove("monitor_s");
    prefs.putUInt("monitor_s", monitorIntervalSeconds);
    prefs.putUChar("mon_s_v2", 1);
    prefs.end();
  }
}

void save() {
  cfg.magic = kMagic;
  cfg.version = kVersion;
  cfg.crc = configCrc();
  Preferences prefs;
  if (!prefs.begin(kNamespace, false)) return;
  prefs.putBytes("cfg", &cfg, sizeof(cfg));
  prefs.end();
}

void reset() {
  applyDefaults();
  setMonitorSeconds(kDefaultMonitorSeconds);
  save();
  Preferences prefs;
  if (prefs.begin(kNamespace, false)) {
    prefs.remove("cfg");
    prefs.end();
  }
  applyDefaults();
  save();
}

String toJson() {
  JsonDocument doc;
  doc["format"] = "hyydf-yuanxi";
  doc["version"] = kVersion;
  doc["monitorSeconds"] = monitorIntervalSeconds;

  JsonObject power = doc["power"].to<JsonObject>();
  power["enabled"] = PowerManager::enabled();
  power["lightIdleSeconds"] = PowerManager::lightIdleSeconds();
  power["deepIdleSeconds"] = PowerManager::deepIdleSeconds();
  power["intervalSeconds"] = PowerManager::intervalSeconds();

  JsonObject wifi = doc["wifi"].to<JsonObject>();
  wifi["ssid"] = cfg.ssid;
  wifi["password"] = cfg.password;

  JsonObject admin = doc["admin"].to<JsonObject>();
  admin["user"] = cfg.adminUser;
  admin["password"] = cfg.adminPass;

  JsonObject mqtt = doc["mqtt"].to<JsonObject>();
  mqtt["enabled"] = cfg.mqttEnabled != 0;
  mqtt["host"] = cfg.mqttHost;
  mqtt["port"] = cfg.mqttPort;
  mqtt["user"] = cfg.mqttUser;
  mqtt["password"] = cfg.mqttPass;
  mqtt["base"] = cfg.mqttBase;
  mqtt["discovery"] = cfg.mqttDiscovery;

  JsonObject serial = doc["serial"].to<JsonObject>();
  serial["baud"] = cfg.serialBaud;

  JsonObject panel = doc["panel"].to<JsonObject>();
  panel["locationAuto"] = cfg.locationAuto != 0;
  panel["city"] = cfg.city;
  panel["latitude"] = cfg.latitude;
  panel["longitude"] = cfg.longitude;
  panel["pageSeconds"] = cfg.pageSeconds;
  panel["autoRotate"] = cfg.autoRotate != 0;

  doc["hostname"] = cfg.hostname;

  String out;
  out.reserve(1024);
  serializeJson(doc, out);
  return out;
}

bool fromJson(const String &json) {
  JsonDocument doc;
  if (deserializeJson(doc, json)) return false;
  if (String(doc["format"] | "") != "hyydf-yuanxi") return false;
  setMonitorSeconds(doc["monitorSeconds"] | monitorIntervalSeconds);
  if (doc["power"].is<JsonObject>()) {
    PowerManager::setConfig(
        doc["power"]["enabled"] | PowerManager::enabled(),
        doc["power"]["lightIdleSeconds"] | PowerManager::lightIdleSeconds(),
        doc["power"]["deepIdleSeconds"] | PowerManager::deepIdleSeconds(),
        monitorIntervalSeconds);
  }

  copyText(cfg.ssid, sizeof(cfg.ssid), doc["wifi"]["ssid"] | cfg.ssid);
  copyText(cfg.password, sizeof(cfg.password), doc["wifi"]["password"] | cfg.password);
  copyText(cfg.adminUser, sizeof(cfg.adminUser), doc["admin"]["user"] | cfg.adminUser);
  copyText(cfg.adminPass, sizeof(cfg.adminPass), doc["admin"]["password"] | cfg.adminPass);

  cfg.mqttEnabled = (doc["mqtt"]["enabled"] | (cfg.mqttEnabled != 0)) ? 1 : 0;
  copyText(cfg.mqttHost, sizeof(cfg.mqttHost), doc["mqtt"]["host"] | cfg.mqttHost);
  cfg.mqttPort = doc["mqtt"]["port"] | cfg.mqttPort;
  copyText(cfg.mqttUser, sizeof(cfg.mqttUser), doc["mqtt"]["user"] | cfg.mqttUser);
  copyText(cfg.mqttPass, sizeof(cfg.mqttPass), doc["mqtt"]["password"] | cfg.mqttPass);
  copyText(cfg.mqttBase, sizeof(cfg.mqttBase), doc["mqtt"]["base"] | cfg.mqttBase);
  copyText(cfg.mqttDiscovery, sizeof(cfg.mqttDiscovery), doc["mqtt"]["discovery"] | cfg.mqttDiscovery);

  cfg.serialBaud = doc["serial"]["baud"] | cfg.serialBaud;

  cfg.locationAuto = (doc["panel"]["locationAuto"] | (cfg.locationAuto != 0)) ? 1 : 0;
  copyText(cfg.city, sizeof(cfg.city), doc["panel"]["city"] | cfg.city);
  cfg.latitude = doc["panel"]["latitude"] | cfg.latitude;
  cfg.longitude = doc["panel"]["longitude"] | cfg.longitude;
  cfg.pageSeconds = doc["panel"]["pageSeconds"] | cfg.pageSeconds;
  cfg.autoRotate = (doc["panel"]["autoRotate"] | (cfg.autoRotate != 0)) ? 1 : 0;
  copyText(cfg.hostname, sizeof(cfg.hostname), doc["hostname"] | cfg.hostname);

  if (cfg.mqttPort == 0) cfg.mqttPort = 1883;
  if (cfg.pageSeconds < 5) cfg.pageSeconds = 5;
  if (cfg.pageSeconds > 43200) cfg.pageSeconds = 43200;
  if (!(cfg.latitude >= -90.0f && cfg.latitude <= 90.0f)) cfg.latitude = 39.9042f;
  if (!(cfg.longitude >= -180.0f && cfg.longitude <= 180.0f)) cfg.longitude = 116.4074f;

  if (!cfg.locationAuto) Weather::setLocation(cfg.latitude, cfg.longitude);
  save();
  return true;
}

}  // namespace Config

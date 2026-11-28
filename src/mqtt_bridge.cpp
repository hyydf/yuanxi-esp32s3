#include "mqtt_bridge.h"

#include <PubSubClient.h>
#include <WiFi.h>
#include <esp_heap_caps.h>

#include "config_store.h"
#include "display.h"
#include "media_store.h"
#include "net_monitor.h"
#include "version.h"
#include "weather.h"
#include "web_console.h"

namespace MqttBridge {
namespace {

WiFiClient transport;
PubSubClient client(transport);

bool lastEnabled = false;
bool everPublished = false;
uint32_t lastAttemptAt = 0;
uint32_t lastPublishAt = 0;
uint32_t publishCount = 0;

constexpr uint32_t kRetryMs = 15000;
constexpr size_t kPayloadBuffer = 3072;

String nodeId() {
  char value[20];
  snprintf(value, sizeof(value), "%06llX",
           static_cast<unsigned long long>(ESP.getEfuseMac() & 0xFFFFFFULL));
  return String(value);
}

String escapeJson(const String &value) {
  String out;
  out.reserve(value.length() + 8);
  for (size_t i = 0; i < value.length(); ++i) {
    const uint8_t ch = static_cast<uint8_t>(value[i]);
    if (ch == '"' || ch == '\\') {
      out += '\\';
      out += static_cast<char>(ch);
    } else if (ch == '\n' || ch == '\r') {
      out += ' ';
    } else if (ch >= 0x20) {
      out += static_cast<char>(ch);
    }
  }
  return out;
}

String availabilityTopic() {
  return String(Config::get().mqttBase) + F("/status");
}

String stateTopic() {
  return String(Config::get().mqttBase) + F("/state");
}

String deviceBlock() {
  String out = F("\"device\":{\"identifiers\":[\"hyydf_yuanxi_");
  out += nodeId();
  out += F("\"],\"name\":\"Yuanxi\",\"manufacturer\":\"hyydf\",");
  out += F("\"model\":\"Yuanxi four-colour display on MiaooAim ESP32-S3 hardware\",\"sw_version\":\"");
  out += YUANXI_VERSION;
  out += F("\"}");
  return out;
}

String availabilityBlock() {
  String out = F("\"availability_topic\":\"");
  out += availabilityTopic();
  out += F("\",\"payload_available\":\"online\",\"payload_not_available\":\"offline\"");
  return out;
}

bool publishDiscovery(const char *component, const char *object,
                      const char *name, const char *field,
                      const char *unit, const char *deviceClass,
                      const char *stateClass, bool binary) {
  if (!client.connected()) return false;
  const String uid = String("hyydf_yuanxi_") + nodeId() + "_" + object;
  const String topic = String(Config::get().mqttDiscovery) + "/" + component +
                       "/" + uid + "/config";
  String payload;
  payload.reserve(700);
  payload = F("{\"name\":\"");
  payload += name;
  payload += F("\",\"unique_id\":\"");
  payload += uid;
  payload += F("\",\"state_topic\":\"");
  payload += stateTopic();
  payload += F("\",\"value_template\":\"{{ value_json.");
  payload += field;
  payload += F(" }}\"");
  if (binary) {
    payload += F(",\"payload_on\":\"ON\",\"payload_off\":\"OFF\"");
  } else {
    if (unit && unit[0]) {
      payload += F(",\"unit_of_measurement\":\"");
      payload += unit;
      payload += '"';
    }
    if (deviceClass && deviceClass[0]) {
      payload += F(",\"device_class\":\"");
      payload += deviceClass;
      payload += '"';
    }
    if (stateClass && stateClass[0]) {
      payload += F(",\"state_class\":\"");
      payload += stateClass;
      payload += '"';
    }
  }
  payload += ',';
  payload += availabilityBlock();
  payload += ',';
  payload += deviceBlock();
  payload += '}';
  return client.publish(topic.c_str(), payload.c_str(), true);
}

void publishDiscoveryAll() {
  publishDiscovery("binary_sensor", "internet", "互联网在线", "internet", "", "", "", true);
  publishDiscovery("binary_sensor", "gateway", "网关在线", "gateway", "", "", "", true);
  publishDiscovery("sensor", "rssi", "Wi-Fi 信号", "rssi", "dBm", "signal_strength", "measurement", false);
  publishDiscovery("sensor", "latency", "互联网延迟", "latency", "ms", "", "measurement", false);
  publishDiscovery("sensor", "gateway_latency", "网关延迟", "gateway_latency", "ms", "", "measurement", false);
  publishDiscovery("sensor", "uptime", "运行时间", "uptime", "s", "duration", "total_increasing", false);
  publishDiscovery("sensor", "heap", "可用内存", "heap", "B", "data_size", "measurement", false);
  publishDiscovery("sensor", "psram", "可用 PSRAM", "psram", "B", "data_size", "measurement", false);
  publishDiscovery("sensor", "weather_temp", "室外温度", "weather_temp", "°C", "temperature", "measurement", false);
  publishDiscovery("sensor", "humidity", "室外湿度", "humidity", "%", "humidity", "measurement", false);
  publishDiscovery("sensor", "aqi", "空气质量指数", "aqi", "AQI", "aqi", "measurement", false);
  publishDiscovery("sensor", "panel_page", "墨水屏页面", "panel_page", "", "", "", false);
  publishDiscovery("sensor", "panel_refreshes", "墨水屏刷新次数", "panel_refreshes", "", "", "total_increasing", false);
}

bool publishState() {
  if (!client.connected()) return false;
  WeatherNow weather = {};
  AirQuality air = {};
  Weather::copyNow(weather);
  Weather::copyAir(air);
  String payload;
  payload.reserve(900);
  payload = F("{\"internet\":\"");
  payload += Monitor::internetOk() ? F("ON") : F("OFF");
  payload += F("\",\"gateway\":\"");
  payload += Monitor::gatewayOk() ? F("ON") : F("OFF");
  payload += F("\",\"rssi\":");
  payload += WiFi.status() == WL_CONNECTED ? WiFi.RSSI() : 0;
  payload += F(",\"latency\":");
  payload += Monitor::latency();
  payload += F(",\"gateway_latency\":");
  payload += Monitor::gatewayLatency();
  payload += F(",\"uptime\":");
  payload += millis() / 1000UL;
  payload += F(",\"heap\":");
  payload += ESP.getFreeHeap();
  payload += F(",\"psram\":");
  payload += ESP.getFreePsram();
  payload += F(",\"weather_temp\":");
  payload += weather.valid ? weather.tempC : -999;
  payload += F(",\"humidity\":");
  payload += weather.valid ? weather.humidity : 0;
  payload += F(",\"aqi\":");
  payload += air.valid ? air.aqi : -1;
  payload += F(",\"panel_page\":");
  payload += static_cast<uint8_t>(WebConsole::currentPage());  // resolved below
  payload += F(",\"panel_refreshes\":");
  payload += Display::refreshCount();
  payload += F(",\"media_title\":\"");
  MediaSummary media = {};
  MediaStore::summary(media);
  payload += escapeJson(String(media.title));
  payload += F("\"}");
  const bool ok = client.publish(stateTopic().c_str(), payload.c_str(), true);
  if (ok) {
    lastPublishAt = millis();
    publishCount++;
    everPublished = true;
  }
  return ok;
}

void callback(char *topic, uint8_t *payload, unsigned int length) {
  const String incomingTopic(topic);
  String incoming;
  incoming.reserve(length);
  for (unsigned int i = 0; i < length; ++i) incoming += static_cast<char>(payload[i]);
  if (incoming == "online" &&
      (incomingTopic == String(Config::get().mqttDiscovery) + F("/status") ||
       incomingTopic == F("homeassistant/status"))) {
    publishDiscoveryAll();
  }
}

bool connectClient() {
  auto &cfg = Config::get();
  if (!cfg.mqttEnabled || cfg.mqttHost[0] == '\0' || WiFi.status() != WL_CONNECTED) return false;

  client.setServer(cfg.mqttHost, cfg.mqttPort);
  client.setBufferSize(kPayloadBuffer);
  client.setKeepAlive(30);
  client.setSocketTimeout(2);
  client.setCallback(callback);

  const String clientId = String("hyydf-yuanxi-") + nodeId();
  const String lwt = availabilityTopic();
  const bool ok = client.connect(
      clientId.c_str(),
      cfg.mqttUser[0] ? cfg.mqttUser : nullptr,
      cfg.mqttPass[0] ? cfg.mqttPass : nullptr,
      lwt.c_str(), 0, true, "offline");
  if (!ok) return false;

  client.publish(lwt.c_str(), "online", true);
  client.subscribe((String(cfg.mqttDiscovery) + F("/status")).c_str());
  if (String(cfg.mqttDiscovery) != "homeassistant") client.subscribe("homeassistant/status");
  publishDiscoveryAll();
  publishState();
  return true;
}

}  // namespace

void begin() {
  client.setBufferSize(kPayloadBuffer);
  client.setSocketTimeout(2);
  lastEnabled = Config::get().mqttEnabled != 0;
}

void loop() {
  auto &cfg = Config::get();
  const bool enabled = cfg.mqttEnabled != 0;
  if (!enabled) {
    if (client.connected()) disconnect();
    lastEnabled = false;
    return;
  }
  if (!lastEnabled) {
    lastEnabled = true;
    lastAttemptAt = 0;
  }
  if (WiFi.status() != WL_CONNECTED) return;

  if (!client.connected()) {
    const uint32_t now = millis();
    if (lastAttemptAt == 0 || now - lastAttemptAt >= kRetryMs) {
      lastAttemptAt = now;
      connectClient();
    }
    return;
  }

  client.loop();
  const uint32_t publishIntervalMs =
      static_cast<uint32_t>(Config::monitorSeconds()) * 1000UL;
  if (!everPublished || millis() - lastPublishAt >= publishIntervalMs)
    publishState();
}

void requestPublish() {
  everPublished = false;
  if (client.connected()) publishState();
}

void disconnect() {
  if (client.connected()) {
    client.publish(availabilityTopic().c_str(), "offline", true);
    client.disconnect();
  }
}

bool connected() { return client.connected(); }
int state() { return client.state(); }

const char *stateText() {
  if (client.connected()) return "已连接";
  switch (client.state()) {
    case -4: return "服务器超时";
    case -3: return "连接丢失";
    case -2: return "TCP 连接失败";
    case -1: return "未连接";
    case 1: return "协议版本错误";
    case 2: return "客户端 ID 被拒绝";
    case 3: return "服务器不可用";
    case 4: return "用户名或密码错误";
    case 5: return "未授权";
    default: return "未知错误";
  }
}

uint32_t publishedCount() { return publishCount; }

}  // namespace MqttBridge

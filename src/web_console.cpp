#include "web_console.h"

#include <ArduinoJson.h>
#include <Arduino.h>
#include <atomic>
#include <DNSServer.h>
#include <esp_system.h>
#include <ESPmDNS.h>
#include <WiFi.h>
#include <Update.h>
#include <stdarg.h>
#include <time.h>

#include "config_store.h"
#include "ai_quota.h"
#include "battery_monitor.h"
#include "buttons.h"
#include "chinese_calendar.h"
#include "display.h"
#include "media_store.h"
#include "httpd_compat.h"
#include "mqtt_bridge.h"
#include "net_monitor.h"
#include "power_manager.h"
#include "serial_bridge.h"
#include "weather.h"
#include "version.h"
#include "web_ui.h"

namespace WebConsole {
namespace {

constexpr uint8_t kEventCount = 20;
constexpr char kApPassword[] = "yuanxi1234";
constexpr char kFirmwareVersion[] = YUANXI_VERSION;
constexpr uint32_t kApplicationPartitionBytes = 0x300000UL;

struct EventEntry {
  uint32_t atSeconds;
  char text[80];
};

HttpdCompatServer server(80);
DNSServer dns;
std::atomic<bool> configPortal{false};
bool uplinkReady = false;
bool mdnsReady = false;
bool otaStarted = false;
bool otaSucceeded = false;
char otaError[96] = {};

UiPage shownPage = UiPage::kDashboard;
UiPage requestedPage = UiPage::kDashboard;
uint32_t panelRequestEpoch = 0;
uint32_t panelCompletedEpoch = 0;
uint32_t panelCanceledEpoch = 0;
uint32_t panelDroppedEpoch = 0;
bool refreshInFlight = false;
std::atomic<bool> displayReady{false};
SemaphoreHandle_t panelStateMutex = nullptr;
QueueHandle_t panelRequestQueue = nullptr;
TaskHandle_t displayTaskHandle = nullptr;
TaskHandle_t networkTaskHandle = nullptr;
TaskHandle_t buttonTaskHandle = nullptr;

struct PanelRequest {
  UiPage page;
  uint8_t testPattern;
  uint32_t epoch;
};

struct PanelSnapshot {
  UiPage shown;
  UiPage requested;
  uint32_t requestEpoch;
  uint32_t completedEpoch;
  uint32_t canceledEpoch;
  uint32_t droppedEpoch;
  bool inFlight;
  UBaseType_t queued;
};

uint8_t *previewEncoded = nullptr;
uint8_t *previewSendBuffer = nullptr;
uint8_t *previewStaging = nullptr;
SemaphoreHandle_t previewMutex = nullptr;
SemaphoreHandle_t frameSendMutex = nullptr;
bool previewReady = false;
uint8_t previewPage = 0;
uint32_t previewRevision = 0;
uint32_t previewEncodedLength = 0;

EventEntry events[kEventCount];
uint8_t eventNext = 0;
uint8_t eventCount = 0;
SemaphoreHandle_t eventMutex = nullptr;

unsigned long lastSampleAt = 0;
std::atomic<unsigned long> lastForecastAttempt{0};
std::atomic<unsigned long> lastAirAttempt{0};
std::atomic<unsigned long> lastPublicAttempt{0};
std::atomic<bool> networkBusy{false};
std::atomic<unsigned long> lastPageAt{0};
unsigned long lastMqttAttempt = 0;
unsigned long wifiDownSince = 0;
unsigned long lastReconnectAttempt = 0;
uint32_t wifiRecoveryAttempts = 0;

// Every device-side task (Wi-Fi scan, channel/RSSI, gateway and Internet TCP
// probes, battery sample, MQTT publish) runs on Config::monitorSeconds().
// External HTTP services are additionally floored to one hour, so a short
// heartbeat cannot hammer Open-Meteo or the DeepSeek balance endpoint.
constexpr unsigned long kMinExternalIntervalMs = 60UL * 60UL * 1000UL;

unsigned long externalIntervalMs() {
  const unsigned long sampled =
      static_cast<unsigned long>(Config::monitorSeconds()) * 1000UL;
  return sampled < kMinExternalIntervalMs ? kMinExternalIntervalMs : sampled;
}

// Runs every periodic task once, then lets the configured intervals take over.
// Called at power-on and again if the uplink only comes up after boot, so a
// 30 minute heartbeat never means "wait 30 minutes for the first reading".
void kickPeriodicTasks() {
  const uint32_t monitorMs = Config::monitorSeconds() * 1000UL;
  lastSampleAt = millis() - static_cast<unsigned long>(monitorMs);
  lastPublicAttempt = 0;
  lastForecastAttempt = 0;
  lastAirAttempt = 0;
  Monitor::setRefreshIntervalMs(monitorMs);
  Monitor::requestScan();
  BatteryMonitor::setSampleIntervalMs(monitorMs);
  AiQuota::setIntervalMs(externalIntervalMs());
  AiQuota::requestRefresh();
  MqttBridge::requestPublish();
}

String jsonEscape(const String &value) {
  String out;
  out.reserve(value.length() + 8);
  for (size_t i = 0; i < value.length(); ++i) {
    const uint8_t ch = static_cast<uint8_t>(value[i]);
    switch (ch) {
      case '"': out += F("\\\""); break;
      case '\\': out += F("\\\\"); break;
      case '\n': out += F("\\n"); break;
      case '\r': out += F("\\r"); break;
      case '\t': out += F("\\t"); break;
      default:
        if (ch < 0x20) {
          char buf[8];
          snprintf(buf, sizeof(buf), "\\u%04x", ch);
          out += buf;
        } else {
          out += static_cast<char>(ch);
        }
    }
  }
  return out;
}

const char *resetReasonText(esp_reset_reason_t reason) {
  switch (reason) {
    case ESP_RST_POWERON: return "上电启动";
    case ESP_RST_EXT: return "外部复位";
    case ESP_RST_SW: return "软件重启";
    case ESP_RST_PANIC: return "异常崩溃";
    case ESP_RST_INT_WDT: return "中断看门狗";
    case ESP_RST_TASK_WDT: return "任务看门狗";
    case ESP_RST_WDT: return "看门狗";
    case ESP_RST_BROWNOUT: return "欠压复位";
    case ESP_RST_SDIO: return "SDIO 复位";
    default: return "未知";
  }
}

const char *flashModeText(FlashMode_t mode) {
  switch (mode) {
    case FM_QIO: return "QIO";
    case FM_QOUT: return "QOUT";
    case FM_DIO: return "DIO";
    case FM_DOUT: return "DOUT";
    default: return "未知";
  }
}

bool requireAuth() {
  const String uri = server.uri();
  // Polling reads must not keep the device awake. Only opening the page or a
  // real action (save, page change, refresh, upload) extends the sleep window.
  const bool polling =
      uri == "/api/status" || uri == "/api/events" ||
      uri == "/api/public-ip" || uri == "/api/panel/frame" ||
      uri == "/api/ai/quota" || uri == "/api/scan" ||
      uri == "/api/calendar" || uri == "/api/weather" ||
      uri == "/api/air-quality" ||
      (uri == "/api/media" && server.isGet());
  if (!polling) PowerManager::noteActivity();
  auto &cfg = Config::get();
  if (server.authenticate(cfg.adminUser, cfg.adminPass)) return true;
  server.requestAuthentication(BASIC_AUTH, "Yuanxi", "Authentication required");
  return false;
}

void copyText(char *dst, size_t size, const char *src) {
  if (!dst || size == 0) return;
  if (!src) src = "";
  strncpy(dst, src, size - 1);
  dst[size - 1] = '\0';
}

bool validTopicPrefix(const String &value) {
  if (value.length() == 0 || value.length() > 32) return false;
  for (size_t i = 0; i < value.length(); ++i) {
    const char c = value[i];
    if (!(isalnum(static_cast<unsigned char>(c)) || c == '/' || c == '_' ||
          c == '-' || c == '.')) {
      return false;
    }
  }
  return true;
}

// --- panel -----------------------------------------------------------------

PanelSnapshot panelSnapshot() {
  PanelSnapshot out = {
      shownPage, requestedPage, panelRequestEpoch, panelCompletedEpoch,
      panelCanceledEpoch, panelDroppedEpoch, refreshInFlight, 0};
  if (panelStateMutex &&
      xSemaphoreTake(panelStateMutex, pdMS_TO_TICKS(200)) == pdTRUE) {
    out = {shownPage, requestedPage, panelRequestEpoch, panelCompletedEpoch,
           panelCanceledEpoch, panelDroppedEpoch, refreshInFlight, 0};
    xSemaphoreGive(panelStateMutex);
  }
  if (panelRequestQueue)
    out.queued = uxQueueMessagesWaiting(panelRequestQueue);
  return out;
}

UiPage requestedPageNow() {
  UiPage page = UiPage::kDashboard;
  if (panelStateMutex &&
      xSemaphoreTake(panelStateMutex, pdMS_TO_TICKS(200)) == pdTRUE) {
    page = requestedPage;
    xSemaphoreGive(panelStateMutex);
  }
  return page;
}

bool submitPanelRequest(UiPage page, uint8_t testPattern = 0) {
  if (!panelStateMutex || !panelRequestQueue) return false;
  PanelRequest request = {page, testPattern, 0};
  if (xSemaphoreTake(panelStateMutex, pdMS_TO_TICKS(250)) != pdTRUE)
    return false;
  ++panelRequestEpoch;
  if (panelRequestEpoch == 0) ++panelRequestEpoch;
  requestedPage = page;
  request.page = page;
  request.testPattern = testPattern;
  request.epoch = panelRequestEpoch;
  const BaseType_t queued = xQueueOverwrite(panelRequestQueue, &request);
  if (queued != pdPASS) ++panelDroppedEpoch;
  xSemaphoreGive(panelStateMutex);
  return queued == pdPASS;
}

size_t encodePreviewFrame(Canvas &canvas, uint8_t *destination, size_t capacity) {
  if (!destination || capacity == 0) return 0;
  const uint8_t *black = canvas.monoPlane();
  const uint8_t *red = canvas.redPlane();
  const uint8_t *yellow = canvas.yellowPlane();
  size_t out = 0;
  uint8_t runColor = 0;
  uint16_t runLength = 0;

  auto flushRun = [&]() {
    if (!runLength || out >= capacity) return;
    destination[out++] =
        static_cast<uint8_t>((runColor << 6) | (runLength - 1));
    runLength = 0;
  };

  for (uint16_t y = 0; y < Canvas::H; ++y) {
    for (uint16_t x = 0; x < Canvas::W; ++x) {
      const uint32_t offset =
          static_cast<uint32_t>(y) * Canvas::kStride + (x >> 3);
      const uint8_t mask = static_cast<uint8_t>(0x80 >> (x & 7));
      uint8_t color;
      if (red[offset] & mask) {
        color = 2;  // red
      } else if (yellow[offset] & mask) {
        color = 3;  // yellow
      } else if (black[offset] & mask) {
        color = 0;  // white
      } else {
        color = 1;  // black
      }
      if (!runLength) {
        runColor = color;
        runLength = 1;
      } else if (color == runColor && runLength < 64) {
        ++runLength;
      } else {
        flushRun();
        runColor = color;
        runLength = 1;
      }
    }
  }
  flushRun();
  return out;
}

// Runs on the render task: draws one immutable request and pushes it to the
// panel. A newer request in the one-slot queue supersedes the frame before
// hardware refresh starts.
void renderNow(const PanelRequest &request) {
  if (!displayReady || !Display::ready()) return;
  if (panelStateMutex &&
      xSemaphoreTake(panelStateMutex, pdMS_TO_TICKS(250)) == pdTRUE) {
    refreshInFlight = true;
    xSemaphoreGive(panelStateMutex);
  }
  Canvas &canvas = Display::canvas();
  const uint8_t pattern = request.testPattern;
  if (pattern == 1) {
    canvas.clear(true);
  } else if (pattern == 2) {
    canvas.clear(false);
  } else if (pattern == 3) {
    canvas.clear(true);
    canvas.fillRectRed(0, 0, Canvas::W, Canvas::H);
  } else if (pattern == 4) {
    canvas.clear(true);
    canvas.fillRect(0, 0, Canvas::W, 100, true);
    canvas.fillRectYellow(0, 100, Canvas::W, 100);
    for (int16_t y = 200; y < Canvas::H; y += 20) {
      for (int16_t x = 0; x < Canvas::W; x += 20) {
        if (((x / 20) + (y / 20)) & 1) canvas.fillRectRed(x, y, 10, 10);
      }
    }
  } else if (pattern == 5) {
    canvas.clear(true);
    canvas.fillRectYellow(0, 0, Canvas::W, Canvas::H);
  } else {
    Ui::render(canvas, request.page);
  }

  PanelRequest newer = {};
  if (xQueuePeek(panelRequestQueue, &newer, 0) == pdTRUE &&
      newer.epoch != request.epoch) {
    if (panelStateMutex &&
        xSemaphoreTake(panelStateMutex, pdMS_TO_TICKS(250)) == pdTRUE) {
      ++panelCanceledEpoch;
      refreshInFlight = false;
      xSemaphoreGive(panelStateMutex);
    }
    return;
  }

  const size_t stagedLength = encodePreviewFrame(
      canvas, previewStaging, Canvas::kPlaneBytes * 3);
  if (xQueuePeek(panelRequestQueue, &newer, 0) == pdTRUE &&
      newer.epoch != request.epoch) {
    if (panelStateMutex &&
        xSemaphoreTake(panelStateMutex, pdMS_TO_TICKS(250)) == pdTRUE) {
      ++panelCanceledEpoch;
      refreshInFlight = false;
      xSemaphoreGive(panelStateMutex);
    }
    return;
  }
  if (previewMutex && previewEncoded &&
      xSemaphoreTake(previewMutex, pdMS_TO_TICKS(1000)) == pdTRUE) {
    if (stagedLength) {
      memcpy(previewEncoded, previewStaging, stagedLength);
      previewEncodedLength = stagedLength;
      previewPage = static_cast<uint8_t>(request.page);
      previewRevision = Display::refreshCount() + 1;
      previewReady = true;
    } else {
      previewEncodedLength = 0;
      previewReady = false;
    }
    xSemaphoreGive(previewMutex);
  }

  const bool ok = Display::flush(Display::canvas());
  lastPageAt = millis();
  if (panelStateMutex &&
      xSemaphoreTake(panelStateMutex, pdMS_TO_TICKS(250)) == pdTRUE) {
    if (ok) shownPage = request.page;
    panelCompletedEpoch = request.epoch;
    refreshInFlight = false;
    xSemaphoreGive(panelStateMutex);
  }
  Serial.printf("[ui] page %u epoch=%lu flushed=%d\n",
                static_cast<unsigned>(request.page),
                static_cast<unsigned long>(request.epoch), ok ? 1 : 0);
}

// Callers only overwrite the one-slot request; the render task alone owns the
// framebuffer and blocking panel I/O.
void renderCurrentPage() { submitPanelRequest(requestedPageNow()); }

// --- handlers --------------------------------------------------------------

void handleRoot() {
  if (!requireAuth()) return;
  server.sendHeader("Cache-Control", "no-cache, no-store, must-revalidate");
  server.send_P(200, "text/html; charset=utf-8", INDEX_HTML);
}

void handleStatus() {
  if (!requireAuth()) return;

  auto &cfg = Config::get();
  const bool connected = WiFi.status() == WL_CONNECTED;
  const time_t now = time(nullptr);
  const uint32_t epoch = now > 1700000000 ? static_cast<uint32_t>(now) : 0;
  const PanelSnapshot panel = panelSnapshot();

  String json;
  json.reserve(7000);

  json += F("{\"connected\":");
  json += connected ? F("true") : F("false");
  json += F(",\"configMode\":");
  json += configPortal ? F("true") : F("false");
  json += F(",\"ssid\":\"");
  json += jsonEscape(connected ? WiFi.SSID() : String(cfg.ssid));
  json += F("\",\"ip\":\"");
  json += connected ? WiFi.localIP().toString() : WiFi.softAPIP().toString();
  json += F("\",\"gateway\":\"");
  json += connected ? WiFi.gatewayIP().toString() : String("");
  json += F("\",\"rssi\":");
  json += connected ? WiFi.RSSI() : 0;
  json += F(",\"wifiRecoveryAttempts\":");
  json += static_cast<unsigned long>(wifiRecoveryAttempts);
  json += F(",\"channel\":");
  json += connected ? WiFi.channel() : 0;
  json += F(",\"txPower\":");
  json += connected ? WiFi.getTxPower() / 4 : 0;
  json += F(",\"bssid\":\"");
  json += jsonEscape(connected ? WiFi.BSSIDstr() : String(""));
  json += F("\",\"wifiMac\":\"");
  json += jsonEscape(WiFi.macAddress());
  json += F("\",\"subnet\":\"");
  json += connected ? WiFi.subnetMask().toString() : String("");
  json += F("\",\"dns\":\"");
  json += connected ? WiFi.dnsIP().toString() : String("");
  json += '"';
  json += F(",\"uptime\":");
  json += millis() / 1000UL;
  json += F(",\"time\":");
  json += epoch;
  json += F(",\"heap\":");
  json += ESP.getFreeHeap();
  json += F(",\"minHeap\":");
  json += ESP.getMinFreeHeap();
  json += F(",\"psram\":");
  json += ESP.getFreePsram();
  json += F(",\"flash\":");
  json += ESP.getFlashChipSize();
  json += F(",\"chipModel\":\"");
  json += jsonEscape(String(ESP.getChipModel()));
  json += F("\",\"chipRevision\":");
  json += ESP.getChipRevision();
  json += F(",\"chipCores\":");
  json += ESP.getChipCores();
  json += F(",\"cpuMhz\":");
  json += ESP.getCpuFreqMHz();
  json += F(",\"sdkVersion\":\"");
  json += jsonEscape(String(ESP.getSdkVersion()));
  json += F("\",\"firmwareVersion\":\"");
  json += kFirmwareVersion;
  json += F("\",\"buildDate\":\"");
  json += __DATE__ " " __TIME__;
  json += F("\",\"resetReason\":\"");
  json += resetReasonText(esp_reset_reason());
  json += F("\",\"heapTotal\":");
  json += ESP.getHeapSize();
  json += F(",\"heapUsed\":");
  json += ESP.getHeapSize() - ESP.getFreeHeap();
  json += F(",\"maxAllocHeap\":");
  json += ESP.getMaxAllocHeap();
  json += F(",\"psramTotal\":");
  json += ESP.getPsramSize();
  json += F(",\"psramUsed\":");
  json += ESP.getPsramSize() - ESP.getFreePsram();
  json += F(",\"sketchUsed\":");
  json += ESP.getSketchSize();
  json += F(",\"sketchTotal\":");
  json += kApplicationPartitionBytes;
  json += F(",\"sketchFree\":");
  json += ESP.getSketchSize() < kApplicationPartitionBytes
              ? kApplicationPartitionBytes - ESP.getSketchSize()
              : 0;
  json += F(",\"flashSpeedMhz\":");
  json += ESP.getFlashChipSpeed() / 1000000UL;
  json += F(",\"flashMode\":\"");
  json += flashModeText(ESP.getFlashChipMode());
  json += F("\",\"chipTemperature\":");
  json += temperatureRead();
  BatteryStatus battery = {};
  BatteryMonitor::status(battery);
  json += F(",\"batteryValid\":");
  json += battery.valid ? F("true") : F("false");
  json += F(",\"batteryPercent\":");
  json += battery.percent;
  json += F(",\"batteryVoltageMv\":");
  json += battery.voltageMv;
  json += F(",\"batteryCharging\":");
  json += battery.charging ? F("true") : F("false");
  json += F(",\"chipId\":\"");
  {
    char chip[24];
    snprintf(chip, sizeof(chip), "%llX", static_cast<unsigned long long>(ESP.getEfuseMac()));
    json += chip;
  }
  json += F("\",\"mdns\":\"");
  json += jsonEscape(String(cfg.hostname) + ".local");
  json += F("\",\"apSsid\":\"");
  json += jsonEscape(String("Yuanxi-") + String(static_cast<unsigned>(ESP.getEfuseMac() & 0xFFFF), HEX));
  json += F("\",\"adminUser\":\"");
  json += jsonEscape(String(cfg.adminUser));

  // Panel state.
  json += F("\",\"panelDetected\":");
  json += Display::ready() ? F("true") : F("false");
  json += F(",\"panelDriver\":\"");
  json += jsonEscape(String(Display::driverName()));
  json += F("\",\"panelPage\":");
  json += static_cast<uint8_t>(panel.shown);
  json += F(",\"panelRequestedPage\":");
  json += static_cast<uint8_t>(panel.requested);
  json += F(",\"panelPages\":");
  json += Ui::kPageCount;
  json += F(",\"panelPageName\":\"");
  json += jsonEscape(String(Ui::pageName(panel.shown)));
  json += F("\",\"panelRequestedPageName\":\"");
  json += jsonEscape(String(Ui::pageName(panel.requested)));
  json += F("\",\"panelBusy\":");
  json += panel.inFlight ? F("true") : F("false");
  json += F(",\"panelPending\":");
  json += panel.queued ? F("true") : F("false");
  json += F(",\"panelRequestEpoch\":");
  json += static_cast<unsigned long>(panel.requestEpoch);
  json += F(",\"panelCompletedEpoch\":");
  json += static_cast<unsigned long>(panel.completedEpoch);
  json += F(",\"panelCanceledEpoch\":");
  json += static_cast<unsigned long>(panel.canceledEpoch);
  json += F(",\"panelDroppedEpoch\":");
  json += static_cast<unsigned long>(panel.droppedEpoch);
  json += F(",\"panelRefreshes\":");
  json += Display::refreshCount();
  json += F(",\"panelBusyHealthy\":");
  json += Display::busyHealthy() ? F("true") : F("false");
  json += F(",\"panelBusyIdle\":");
  json += Display::busyIdleLevel();
  json += F(",\"panelRefreshMs\":");
  json += Display::lastRefreshDurationMs();
  json += F(",\"displayTaskStackFree\":");
  json += displayTaskHandle
              ? static_cast<unsigned long>(uxTaskGetStackHighWaterMark(displayTaskHandle) *
                                           sizeof(StackType_t))
              : 0UL;
  json += F(",\"networkTaskStackFree\":");
  json += networkTaskHandle
              ? static_cast<unsigned long>(uxTaskGetStackHighWaterMark(networkTaskHandle) *
                                           sizeof(StackType_t))
              : 0UL;
  json += F(",\"buttonTaskStackFree\":");
  json += buttonTaskHandle
              ? static_cast<unsigned long>(uxTaskGetStackHighWaterMark(buttonTaskHandle) *
                                           sizeof(StackType_t))
              : 0UL;
  json += F(",\"buttonMask\":");
  json += Buttons::pressedMask();
  const Buttons::Diagnostics buttons = Buttons::diagnostics();
  json += F(",\"buttonPresses\":");
  json += static_cast<unsigned long>(buttons.stablePresses);
  json += F(",\"buttonQueued\":");
  json += static_cast<unsigned long>(buttons.queuedEvents);
  json += F(",\"buttonDropped\":");
  json += static_cast<unsigned long>(buttons.droppedEvents);
  json += F(",\"buttonLastKey\":");
  json += static_cast<unsigned>(buttons.lastQueuedKey);
  json += F(",\"buttonLastActionAge\":");
  json += buttons.lastQueuedAt
              ? static_cast<unsigned long>(millis() - buttons.lastQueuedAt)
              : 0UL;
  json += F(",\"buttonPinMask\":");
  json += buttons.pinMask;
  json += F(",\"buttonActiveLowMask\":");
  json += buttons.activeLowMask;
  json += F(",\"buttonQueueDepth\":");
  json += buttons.queueDepth;

  // Network health.
  json += F(",\"internetOk\":");
  json += Monitor::internetOk() ? F("true") : F("false");
  json += F(",\"gatewayOk\":");
  json += Monitor::gatewayOk() ? F("true") : F("false");
  json += F(",\"latency\":");
  json += Monitor::latency();
  json += F(",\"gatewayLatency\":");
  json += Monitor::gatewayLatency();
  json += F(",\"checksSuccess\":");
  json += Monitor::checksSuccess();
  json += F(",\"checksFail\":");
  json += Monitor::checksFail();
  json += F(",\"scanCount\":");
  json += Monitor::lastScanCount();
  json += F(",\"scanRevision\":");
  json += static_cast<unsigned long>(Monitor::scanRevision());
  json += F(",\"scanAgeSeconds\":");
  json += Monitor::scanRevision()
              ? Monitor::lastScanAgeMs() / 1000UL
              : 0UL;
  json += F(",\"scanInProgress\":");
  json += Monitor::scanInProgress() ? F("true") : F("false");
  json += F(",\"scanAutoIntervalSeconds\":");
  json += Config::monitorSeconds();
  json += F(",\"sampleRevision\":");
  json += static_cast<unsigned long>(Monitor::sampleRevision());
  json += F(",\"sampleAgeSeconds\":");
  json += Monitor::sampleRevision()
              ? Monitor::lastSampleAgeMs() / 1000UL
              : 0UL;
  json += F(",\"heartbeatIntervalSeconds\":");
  json += Config::monitorSeconds();
  json += F(",\"monitorSeconds\":");
  json += Config::monitorSeconds();
  json += F(",\"externalIntervalSeconds\":");
  json += static_cast<unsigned long>(externalIntervalMs() / 1000UL);
  json += F(",\"powerEnabled\":");
  json += PowerManager::enabled() ? F("true") : F("false");
  json += F(",\"powerStage\":\"");
  json += PowerManager::stageText();
  json += F("\",\"powerLightIdleSeconds\":");
  json += static_cast<unsigned long>(PowerManager::lightIdleSeconds());
  json += F(",\"powerDeepIdleSeconds\":");
  json += static_cast<unsigned long>(PowerManager::deepIdleSeconds());
  json += F(",\"powerIdleSeconds\":");
  json += static_cast<unsigned long>(PowerManager::idleSeconds());
  json += F(",\"powerIntervalSeconds\":");
  json += static_cast<unsigned long>(PowerManager::intervalSeconds());
  json += F(",\"powerAwakeRemainingSeconds\":");
  json += static_cast<unsigned long>(PowerManager::awakeRemainingSeconds());
  json += F(",\"powerWakeCause\":\"");
  json += PowerManager::wakeCauseText();
  json += '"';
  const DiagnosticRecord diag = Monitor::lastDiagnostic();
  json += F(",\"diagnosticValid\":");
  json += diag.valid ? F("true") : F("false");
  json += F(",\"diagnosticHost\":\"");
  json += jsonEscape(String(diag.host));
  json += F("\",\"diagnosticPort\":");
  json += diag.port;
  json += F(",\"diagnosticDnsServer\":\"");
  json += jsonEscape(String(diag.dnsServer));
  json += F("\",\"diagnosticDnsOk\":");
  json += diag.dnsOk ? F("true") : F("false");
  json += F(",\"diagnosticDnsMs\":");
  json += diag.dnsMs;
  json += F(",\"diagnosticIp\":\"");
  json += jsonEscape(diag.dnsOk ? diag.ip.toString() : String(""));
  json += F("\",\"diagnosticTcpOk\":");
  json += diag.tcpOk ? F("true") : F("false");
  json += F(",\"diagnosticLatency\":");
  json += diag.latency;
  json += F(",\"diagnosticAgeSeconds\":");
  json += diag.testedAt ? (millis() - diag.testedAt) / 1000UL : 0UL;

  // Weather + air.
  WeatherNow wNow = {};
  AirQuality air = {};
  PublicInfo pub = {};
  Weather::copyNow(wNow);
  Weather::copyAir(air);
  Weather::copyPublic(pub);
  json += F(",\"weatherValid\":");
  json += wNow.valid ? F("true") : F("false");
  json += F(",\"weatherCode\":");
  json += wNow.code;
  json += F(",\"weatherWind\":");
  json += wNow.windKmh;
  json += F(",\"weatherGust\":");
  json += wNow.gustKmh;
  json += F(",\"weatherIsDay\":");
  json += wNow.isDay ? F("true") : F("false");
  json += F(",\"weatherAge\":");
  json += Weather::lastForecastAt() ? (millis() - Weather::lastForecastAt()) / 1000UL : 0;
  json += F(",\"airValid\":");
  json += air.valid ? F("true") : F("false");
  json += F(",\"publicValid\":");
  json += pub.valid ? F("true") : F("false");
  json += F(",\"weatherError\":\"");
  char weatherError[128] = {};
  Weather::copyLastError(weatherError, sizeof(weatherError));
  json += jsonEscape(String(weatherError));
  json += '"';

  // Settings echoed back to the UI.
  json += F(",\"panelLocationAuto\":");
  json += cfg.locationAuto ? F("true") : F("false");
  json += F(",\"panelCity\":\"");
  json += jsonEscape(String(cfg.city));
  json += F("\",\"panelLat\":");
  json += String(cfg.latitude, 4);
  json += F(",\"panelLon\":");
  json += String(cfg.longitude, 4);
  json += F(",\"panelPageSeconds\":");
  json += cfg.pageSeconds;
  json += F(",\"panelAutoRotate\":");
  json += cfg.autoRotate ? F("true") : F("false");

  // MQTT + serial.
  json += F(",\"mqttEnabled\":");
  json += cfg.mqttEnabled ? F("true") : F("false");
  json += F(",\"mqttConnected\":");
  json += MqttBridge::connected() ? F("true") : F("false");
  json += F(",\"mqttState\":\"");
  json += jsonEscape(String(MqttBridge::stateText()));
  json += F("\",\"mqttPublishes\":");
  json += MqttBridge::publishedCount();
  json += F(",\"mqttHost\":\"");
  json += jsonEscape(String(cfg.mqttHost));
  json += F("\",\"mqttPort\":");
  json += cfg.mqttPort;
  json += F(",\"mqttUser\":\"");
  json += jsonEscape(String(cfg.mqttUser));
  json += F("\",\"mqttBase\":\"");
  json += jsonEscape(String(cfg.mqttBase));
  json += F("\",\"mqttDiscovery\":\"");
  json += jsonEscape(String(cfg.mqttDiscovery));
  json += F("\",\"serialBaud\":");
  json += cfg.serialBaud;
  json += F(",\"serialConnected\":");
  json += SerialBridge::connected() ? F("true") : F("false");
  json += F(",\"serialState\":\"");
  json += jsonEscape(String(SerialBridge::stateText()));
  json += F("\",\"serialToUart\":");
  json += SerialBridge::bytesToUart();
  json += F(",\"serialFromUart\":");
  json += SerialBridge::bytesFromUart();

  MediaSummary media = {};
  MediaStore::summary(media);
  json += F(",\"mediaTitle\":\"");
  json += jsonEscape(String(media.title));
  json += F("\",\"mediaArtist\":\"");
  json += jsonEscape(String(media.artist));
  json += F("\",\"lyricPage\":");
  json += media.lyricPage;
  json += F(",\"lyricPages\":");
  json += media.lyricPages;

  AiQuotaState aiState = {};
  AiQuota::state(aiState);
  json += F(",\"aiQuotaValid\":");
  json += aiState.valid ? F("true") : F("false");
  json += F(",\"aiQuotaBusy\":");
  json += aiState.busy ? F("true") : F("false");
  json += F(",\"aiQuotaAvailable\":");
  json += aiState.available ? F("true") : F("false");
  json += F(",\"aiQuotaBalance\":");
  json += String(aiState.totalBalance, 2);
  json += F(",\"aiQuotaCurrency\":\"");
  json += jsonEscape(String(aiState.currency));
  json += F("\",\"aiQuotaError\":\"");
  json += jsonEscape(String(aiState.error));
  json += F("\",\"aiQuotaUpdated\":\"");
  json += jsonEscape(String(aiState.updatedAt));
  json += F("\",\"aiQuotaRevision\":");
  json += static_cast<unsigned long>(aiState.revision);

  // History for the latency chart.
  uint8_t count = 0;
  uint8_t start = 0;
  const MetricPoint *ring = Monitor::history(count, start);

  json += F(",\"rssiHistory\":[");
  for (uint8_t i = 0; i < count; ++i) {
    if (i) json += ',';
    json += ring[(start + i) % Monitor::kHistorySize].rssi;
  }
  json += F("],\"latencyHistory\":[");
  for (uint8_t i = 0; i < count; ++i) {
    if (i) json += ',';
    json += ring[(start + i) % Monitor::kHistorySize].latency;
  }
  json += F("],\"gatewayHistory\":[");
  for (uint8_t i = 0; i < count; ++i) {
    if (i) json += ',';
    json += ring[(start + i) % Monitor::kHistorySize].gatewayLatency;
  }
  json += F("]}");

  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json; charset=utf-8", json);
}

void handlePanelFrame() {
  if (!requireAuth()) return;
  if (!frameSendMutex ||
      xSemaphoreTake(frameSendMutex, pdMS_TO_TICKS(1000)) != pdTRUE) {
    server.send(503, "application/json", "{\"error\":\"frame busy\"}");
    return;
  }
  if (!previewMutex ||
      xSemaphoreTake(previewMutex, pdMS_TO_TICKS(500)) != pdTRUE) {
    xSemaphoreGive(frameSendMutex);
    server.send(503, "application/json", "{\"error\":\"preview not ready\"}");
    return;
  }
  if (!previewReady || !previewSendBuffer ||
      previewEncodedLength > Canvas::kPlaneBytes * 3) {
    xSemaphoreGive(previewMutex);
    xSemaphoreGive(frameSendMutex);
    server.send(503, "application/json", "{\"error\":\"preview not ready\"}");
    return;
  }

  uint8_t header[24] = {};
  memcpy(header, "NSR1", 4);
  const uint16_t width = Canvas::W;
  const uint16_t height = Canvas::H;
  memcpy(header + 4, &width, sizeof(width));
  memcpy(header + 6, &height, sizeof(height));
  header[8] = static_cast<uint8_t>(previewPage);
  const uint32_t revision = previewRevision;
  memcpy(header + 12, &revision, sizeof(revision));
  const uint32_t encodedLength = previewEncodedLength;
  memcpy(header + 16, &encodedLength, sizeof(encodedLength));
  const uint8_t framePage = previewPage;
  memcpy(previewSendBuffer, previewEncoded, encodedLength);
  xSemaphoreGive(previewMutex);

  server.sendHeader("Cache-Control", "no-store");
  server.sendHeader("X-Yuanxi-Frame", "canvas");
  server.sendHeader("X-Yuanxi-Page", String(framePage));
  server.sendHeader("X-Yuanxi-Refreshes", String(revision));
  server.setContentLength(sizeof(header) + encodedLength);
  server.send(200, "application/octet-stream", "");
  server.sendContent(reinterpret_cast<const char *>(header), sizeof(header));
  server.sendContent(reinterpret_cast<const char *>(previewSendBuffer),
                     encodedLength);
  server.sendContent("");
  xSemaphoreGive(frameSendMutex);
}

void handlePublicIp() {
  if (!requireAuth()) return;
  PublicInfo pub = {};
  Weather::copyPublic(pub);
  if (!pub.valid) {
    server.send(200, "application/json; charset=utf-8",
                "{\"valid\":false,\"pending\":true}");
    return;
  }
  JsonDocument doc;
  doc["valid"] = true;
  doc["ip"] = pub.ip;
  doc["city"] = pub.city;
  doc["countryCode"] = pub.countryCode;
  doc["isp"] = pub.isp;
  doc["lat"] = pub.lat;
  doc["lon"] = pub.lon;
  String out;
  serializeJson(doc, out);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json; charset=utf-8", out);
}

// The web UI asks for its 7 day forecast through the device so the browser
// never needs to know the panel's coordinates.
void handleWeatherProxy() {
  if (!requireAuth()) return;
  WeatherNow now = {};
  Weather::copyNow(now);
  float lat = now.valid ? Config::get().latitude : Config::get().latitude;
  float lon = Config::get().longitude;
  if (server.hasArg("latitude")) lat = server.arg("latitude").toFloat();
  if (server.hasArg("longitude")) lon = server.arg("longitude").toFloat();
  if (!(lat >= -90.0f && lat <= 90.0f)) {
    server.send(400, "application/json", "{\"error\":\"invalid latitude\"}");
    return;
  }
  if (!(lon >= -180.0f && lon <= 180.0f)) {
    server.send(400, "application/json", "{\"error\":\"invalid longitude\"}");
    return;
  }
  server.send(200, "application/json; charset=utf-8",
              "{\"source\":\"device\",\"note\":\"browser fetches Open-Meteo directly\"}");
}

void handleAirQualityProxy() {
  if (!requireAuth()) return;
  // The web console queries Open-Meteo air quality directly from the browser,
  // which keeps the ESP free of the 24 hour hourly series.
  server.send(200, "application/json; charset=utf-8",
              "{\"source\":\"browser\",\"note\":\"fetched directly by the web console\"}");
}

void handleScan() {
  if (!requireAuth()) return;
  // Scanning is the whole point of the configuration portal, so it has to work
  // while the device is in AP-only mode too.
  if (WiFi.getMode() == WIFI_OFF) {
    server.send(503, "application/json", "{\"error\":\"radio off\"}");
    return;
  }
  // Automatic scanning runs every 10 seconds. Return its completed double-
  // buffered snapshot instead of starting a second blocking scan while the
  // radio may already be busy.
  if (Monitor::scanRevision() == 0 && !Monitor::scanNow()) {
    server.send(500, "application/json", "{\"error\":\"scan failed\"}");
    return;
  }
  const ScanNetwork *networks = nullptr;
  const int found = Monitor::scanResults(networks);
  String json;
  json.reserve(static_cast<size_t>(found) * 180 + 8);
  json += '[';
  for (int i = 0; i < found; ++i) {
    if (i) json += ',';
    json += F("{\"ssid\":\"");
    json += jsonEscape(String(networks[i].ssid));
    json += F("\",\"bssid\":\"");
    json += networks[i].bssid;
    json += F("\",\"rssi\":");
    json += networks[i].rssi;
    json += F(",\"channel\":");
    json += networks[i].channel;
    json += F(",\"open\":");
    json += networks[i].open ? F("true") : F("false");
    json += F(",\"hidden\":");
    json += networks[i].hidden ? F("true") : F("false");
    json += '}';
  }
  json += ']';
  logEvent("Wi-Fi 扫描：%d 个网络", found);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json; charset=utf-8", json);
}

void handleTool() {
  if (!requireAuth()) return;
  String host = server.arg("host");
  host.trim();
  int port = server.arg("port").toInt();
  if (port == 0) port = 80;
  if (host.length() == 0 || host.length() > 96 || port < 1 || port > 65535 ||
      host.indexOf(' ') >= 0 || host.indexOf('/') >= 0) {
    server.send(400, "application/json", "{\"error\":\"invalid host or port\"}");
    return;
  }
  const ProbeResult result = Monitor::probeTcp(host.c_str(), static_cast<uint16_t>(port), 1600);
  Monitor::rememberDiagnostic(host.c_str(), result, static_cast<uint16_t>(port));
  JsonDocument doc;
  doc["host"] = host;
  doc["port"] = port;
  doc["dnsOk"] = result.dnsOk;
  doc["dnsMs"] = result.dnsMs;
  doc["ip"] = result.dnsOk ? result.ip.toString() : String("");
  doc["tcpOk"] = result.tcpOk;
  doc["latency"] = result.latency;
  String out;
  serializeJson(doc, out);
  logEvent("TCP %s:%d %s (%d ms)", host.c_str(), port, result.tcpOk ? "OK" : "FAIL", result.latency);
  server.send(200, "application/json; charset=utf-8", out);
}

void handleCalendar() {
  if (!requireAuth()) return;
  struct tm now = {};
  const time_t epoch = time(nullptr);
  if (epoch > 1700000000) localtime_r(&epoch, &now);
  int year = server.hasArg("year") ? server.arg("year").toInt() : now.tm_year + 1900;
  int month = server.hasArg("month") ? server.arg("month").toInt() : now.tm_mon + 1;
  if (year < 1900 || year > 2100 || month < 1 || month > 12) {
    server.send(400, "application/json", "{\"error\":\"invalid year or month\"}");
    return;
  }

  const uint8_t days = ChineseCalendar::daysInMonth(year, month);
  String json;
  json.reserve(6500);
  json += F("{\"year\":");
  json += year;
  json += F(",\"month\":");
  json += month;
  json += F(",\"firstWeekday\":");
  json += ChineseCalendar::weekday(year, month, 1);
  json += F(",\"days\":");
  json += days;
  json += F(",\"holidayDataAvailable\":");
  json += ChineseCalendar::hasStatutoryData(year) ? F("true") : F("false");
  json += F(",\"items\":[");
  for (uint8_t d = 1; d <= days; ++d) {
    ChineseCalendarDay day = {};
    ChineseCalendar::describe(year, month, d, day);
    if (d > 1) json += ',';
    json += F("{\"day\":");
    json += d;
    json += F(",\"weekday\":\"");
    json += ChineseCalendar::weekdayName(ChineseCalendar::weekday(year, month, d));
    json += F("\",\"lunarMonth\":\"");
    json += jsonEscape(String(day.lunar.monthName));
    json += F("\",\"lunarDay\":\"");
    json += jsonEscape(String(day.lunar.dayName));
    json += F("\",\"leap\":");
    json += day.lunar.leap ? F("true") : F("false");
    json += F(",\"solarTerm\":\"");
    json += jsonEscape(String(day.solarTerm));
    json += F("\",\"festival\":\"");
    json += jsonEscape(String(day.festival));
    json += F("\",\"statutory\":\"");
    json += jsonEscape(String(day.statutory));
    json += F("\",\"holiday\":");
    json += day.isHoliday ? F("true") : F("false");
    json += F(",\"workday\":");
    json += day.isWorkday ? F("true") : F("false");
    json += '}';
  }
  json += F("]}");
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json; charset=utf-8", json);
}

void handleMediaGet() {
  if (!requireAuth()) return;
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json; charset=utf-8", MediaStore::stateJson(true));
}

void handleMediaSet() {
  if (!requireAuth()) return;
  String title;
  String artist;
  String lyrics;
  int requestedPage = -1;
  bool clear = server.hasArg("clear");
  const String body = server.arg("plain");
  if (body.startsWith("{")) {
    JsonDocument doc;
    const DeserializationError err = deserializeJson(doc, body);
    if (err) {
      server.send(400, "application/json", "{\"error\":\"invalid media json\"}");
      return;
    }
    title = String(doc["title"] | "");
    artist = String(doc["artist"] | "");
    lyrics = String(doc["lyrics"] | "");
    requestedPage = doc["page"] | -1;
    clear = doc["clear"] | false;
  } else {
    title = server.arg("title");
    artist = server.arg("artist");
    lyrics = server.arg("lyrics");
    if (server.hasArg("page")) requestedPage = server.arg("page").toInt();
  }
  if (requestedPage < -1 || requestedPage > 999) {
    server.send(400, "application/json", "{\"error\":\"invalid lyric page\"}");
    return;
  }
  if (clear || title.length() > 95 || artist.length() > 95 ||
      lyrics.length() > 4095) {
    if (clear) {
      MediaStore::clear();
      submitPanelRequest(UiPage::kLyrics);
      server.send(200, "application/json", "{\"ok\":true,\"cleared\":true}");
      return;
    }
    server.send(400, "application/json", "{\"error\":\"media text too long\"}");
    return;
  }
  if (title.length() == 0) {
    server.send(400, "application/json", "{\"error\":\"title required\"}");
    return;
  }
  if (lyrics.length() == 0) lyrics = F("当前内容正在浏览器中播放\n歌词页可在网易云点歌后推送");
  if (!MediaStore::set(title.c_str(), artist.c_str(), lyrics.c_str(),
                       requestedPage < 0, requestedPage)) {
    server.send(500, "application/json", "{\"error\":\"save failed\"}");
    return;
  }
  submitPanelRequest(UiPage::kLyrics);
  MediaSummary summary = {};
  MediaStore::summary(summary);
  logEvent("歌词已推送到墨水屏：%s（第 %u/%u 页）", title.c_str(),
           static_cast<unsigned>(summary.lyricPage + 1),
           static_cast<unsigned>(summary.lyricPages));
  server.send(200, "application/json; charset=utf-8", MediaStore::stateJson(false));
}

void handleMediaPage() {
  if (!requireAuth()) return;
  uint16_t page = 0;
  uint16_t pages = 1;
  bool changed = false;
  if (server.hasArg("delta")) {
    const int delta = server.arg("delta").toInt();
    if (delta == 0 || delta < -999 || delta > 999 ||
        !MediaStore::stepLyricPage(delta, page, pages, changed)) {
      server.send(400, "application/json", "{\"error\":\"invalid lyric delta\"}");
      return;
    }
  } else {
    const int requested = server.arg("page").toInt();
    if (requested < 0 || requested > 999 ||
        !MediaStore::setLyricPage(static_cast<uint16_t>(requested))) {
      server.send(400, "application/json", "{\"error\":\"invalid lyric page\"}");
      return;
    }
    MediaSummary media = {};
    MediaStore::summary(media);
    page = media.lyricPage;
    pages = media.lyricPages;
    changed = true;
  }
  if (changed) submitPanelRequest(UiPage::kLyrics);
  char json[96];
  snprintf(json, sizeof(json),
           "{\"ok\":true,\"lyricPage\":%u,\"lyricPages\":%u,\"changed\":%s}",
           static_cast<unsigned>(page), static_cast<unsigned>(pages),
           changed ? "true" : "false");
  server.send(200, "application/json; charset=utf-8", json);
}

void handleEvents() {
  if (!requireAuth()) return;
  String json;
  if (!eventMutex ||
      xSemaphoreTake(eventMutex, pdMS_TO_TICKS(500)) != pdTRUE) {
    server.send(503, "application/json", "{\"error\":\"events busy\"}");
    return;
  }
  const uint8_t count = eventCount;
  const uint8_t next = eventNext;
  json.reserve(static_cast<size_t>(count) * 120 + 4);
  json += '[';
  const uint32_t nowSeconds = millis() / 1000UL;
  for (uint8_t i = 0; i < count; ++i) {
    if (i) json += ',';
    const uint8_t idx = (next + kEventCount - 1 - i) % kEventCount;
    const uint32_t ago = nowSeconds >= events[idx].atSeconds ? nowSeconds - events[idx].atSeconds : 0;
    json += F("{\"ago\":");
    json += ago;
    json += F(",\"text\":\"");
    json += jsonEscape(String(events[idx].text));
    json += F("\"}");
  }
  json += ']';
  xSemaphoreGive(eventMutex);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json; charset=utf-8", json);
}

void handleConfigSave() {
  if (!requireAuth()) return;
  if (!server.hasArg("ssid") || !server.hasArg("password")) {
    server.send(400, "application/json", "{\"error\":\"missing credentials\"}");
    return;
  }
  String ssid = server.arg("ssid");
  String password = server.arg("password");
  ssid.trim();
  if (ssid.length() == 0 || ssid.length() > 32 || password.length() > 64) {
    server.send(400, "application/json", "{\"error\":\"invalid length\"}");
    return;
  }

  auto &cfg = Config::get();
  copyText(cfg.ssid, sizeof(cfg.ssid), ssid.c_str());
  copyText(cfg.password, sizeof(cfg.password), password.c_str());
  Config::save();
  logEvent("保存 Wi-Fi：%s", ssid.c_str());

  // Try the new network before rebooting, so the browser learns whether the
  // credentials work instead of the device silently falling back to its AP.
  WiFi.disconnect(true, false);
  delay(200);
  WiFi.mode(WIFI_AP_STA);
  WiFi.begin(ssid.c_str(), password.c_str());

  bool joined = false;
  const unsigned long started = millis();
  while (millis() - started < 15000UL) {
    if (WiFi.status() == WL_CONNECTED) {
      joined = true;
      break;
    }
    delay(100);
  }

  String json = F("{\"ok\":");
  json += joined ? F("true") : F("false");
  json += F(",\"joined\":");
  json += joined ? F("true") : F("false");
  if (joined) {
    json += F(",\"ip\":\"");
    json += WiFi.localIP().toString();
    json += '"';
    logEvent("已连接 %s, IP %s", ssid.c_str(), WiFi.localIP().toString().c_str());
  } else {
    json += F(",\"status\":");
    json += static_cast<int>(WiFi.status());
    logEvent("连接 %s 失败，保持配网模式", ssid.c_str());
  }
  json += '}';
  server.send(200, "application/json; charset=utf-8", json);

  if (joined) {
    delay(600);
    ESP.restart();
  }
}

void handleSettings() {
  if (!requireAuth()) return;
  auto &cfg = Config::get();

  String host = server.arg("mqttHost");
  host.trim();
  const int port = server.arg("mqttPort").toInt();
  const bool enabled = server.hasArg("mqttEnabled");
  if (enabled && (host.length() == 0 || host.length() > 64)) {
    server.send(400, "application/json", "{\"error\":\"invalid mqtt host\"}");
    return;
  }
  if (port < 1 || port > 65535) {
    server.send(400, "application/json", "{\"error\":\"invalid mqtt port\"}");
    return;
  }
  const String mqttBase = server.arg("mqttBase");
  const String discovery = server.arg("mqttDiscovery");
  if ((enabled && !validTopicPrefix(mqttBase)) ||
      !validTopicPrefix(discovery)) {
    server.send(400, "application/json", "{\"error\":\"invalid mqtt topic prefix\"}");
    return;
  }

  cfg.mqttEnabled = enabled ? 1 : 0;
  copyText(cfg.mqttHost, sizeof(cfg.mqttHost), host.c_str());
  cfg.mqttPort = static_cast<uint16_t>(port);
  copyText(cfg.mqttUser, sizeof(cfg.mqttUser), server.arg("mqttUser").c_str());
  const String pass = server.arg("mqttPassword");
  if (pass.length() > 0 && pass != "__KEEP__") {
    copyText(cfg.mqttPass, sizeof(cfg.mqttPass), pass.c_str());
  }
  copyText(cfg.mqttBase, sizeof(cfg.mqttBase), server.arg("mqttBase").c_str());
  copyText(cfg.mqttDiscovery, sizeof(cfg.mqttDiscovery), server.arg("mqttDiscovery").c_str());

  const uint32_t baud = static_cast<uint32_t>(server.arg("serialBaud").toInt());
  if (baud == 9600 || baud == 19200 || baud == 38400 || baud == 57600 || baud == 74880 || baud == 115200) {
    cfg.serialBaud = baud;
    SerialBridge::setBaud(baud);
  }
  Config::save();
  MqttBridge::disconnect();
  MqttBridge::requestPublish();
  logEvent("保存集成设置");
  server.send(200, "application/json", "{\"ok\":true}");
}

void handleMonitorSettings() {
  if (!requireAuth()) return;
  const long seconds = server.arg("seconds").toInt();
  if (seconds < 10 || seconds > 86400) {
    server.send(400, "application/json",
                "{\"error\":\"monitor interval must be 10..86400 seconds\"}");
    return;
  }
  const uint32_t interval = static_cast<uint32_t>(seconds);
  Config::setMonitorSeconds(interval);
  Monitor::setRefreshIntervalMs(interval * 1000UL);
  BatteryMonitor::setSampleIntervalMs(interval * 1000UL);
  AiQuota::setIntervalMs(externalIntervalMs());
  // The low-power sleep timer follows the same global period.
  PowerManager::setConfig(PowerManager::enabled(),
                          PowerManager::lightIdleSeconds(),
                          PowerManager::deepIdleSeconds(), interval);
  lastSampleAt = millis() - static_cast<unsigned long>(interval) * 1000UL;
  logEvent("全局刷新周期已设为 %lu 秒", static_cast<unsigned long>(interval));
  String json = F("{\"ok\":true,\"monitorSeconds\":");
  json += static_cast<unsigned long>(interval);
  json += F(",\"externalIntervalSeconds\":");
  json += externalIntervalMs() / 1000UL;
  json += '}';
  server.send(200, "application/json; charset=utf-8", json);
}

void handlePowerGet() {
  if (!requireAuth()) return;
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json; charset=utf-8",
              PowerManager::statusJson());
}

void handlePowerSave() {
  if (!requireAuth()) return;
  const bool enabled = server.hasArg("enabled") && server.arg("enabled") != "0";
  uint32_t interval = 0;
  if (server.hasArg("minutes")) {
    const long minutes = server.arg("minutes").toInt();
    if (minutes < 1 || minutes > 1440) {
      server.send(400, "application/json",
                  "{\"error\":\"minutes must be 1..1440\"}");
      return;
    }
    interval = static_cast<uint32_t>(minutes) * 60UL;
  } else if (server.hasArg("hours")) {
    const long hours = server.arg("hours").toInt();
    if (hours < 1 || hours > 24) {
      server.send(400, "application/json",
                  "{\"error\":\"hours must be 1..24\"}");
      return;
    }
    interval = static_cast<uint32_t>(hours) * 3600UL;
  } else {
    // No separate interval: follow the global refresh/heartbeat setting.
    interval = Config::monitorSeconds();
  }

  uint32_t lightIdle = 0;
  if (server.hasArg("lightIdleSeconds")) {
    const long seconds = server.arg("lightIdleSeconds").toInt();
    if (seconds < 60 || seconds > 12L * 3600L) {
      server.send(400, "application/json",
                  "{\"error\":\"lightIdleSeconds must be 60..43200\"}");
      return;
    }
    lightIdle = static_cast<uint32_t>(seconds);
  } else {
    const long hours = server.arg("lightIdleHours").toInt();
    if (hours < 1 || hours > 12) {
      server.send(400, "application/json",
                  "{\"error\":\"lightIdleHours must be 1..12\"}");
      return;
    }
    lightIdle = static_cast<uint32_t>(hours) * 3600UL;
  }

  uint32_t deepIdle = 0;
  if (server.hasArg("deepIdleSeconds")) {
    const long seconds = server.arg("deepIdleSeconds").toInt();
    if (seconds < 120 || seconds > 48L * 3600L) {
      server.send(400, "application/json",
                  "{\"error\":\"deepIdleSeconds must be 120..172800\"}");
      return;
    }
    deepIdle = static_cast<uint32_t>(seconds);
  } else {
    const long hours = server.arg("deepIdleHours").toInt();
    if (hours < 2 || hours > 48) {
      server.send(400, "application/json",
                  "{\"error\":\"deepIdleHours must be 2..48\"}");
      return;
    }
    deepIdle = static_cast<uint32_t>(hours) * 3600UL;
  }
  if (deepIdle <= lightIdle) {
    server.send(400, "application/json",
                "{\"error\":\"deepIdle must be greater than lightIdle\"}");
    return;
  }

  PowerManager::setConfig(enabled, lightIdle, deepIdle, interval);
  const uint32_t appliedInterval = PowerManager::intervalSeconds();
  // The global refresh/heartbeat card owns the period. Enabling low power
  // applies that period to the sleep wake cycle; disabling leaves it alone.
  uint32_t monitorSeconds = Config::monitorSeconds();
  if (enabled) {
    monitorSeconds = appliedInterval;
    Config::setMonitorSeconds(monitorSeconds);
    Monitor::setRefreshIntervalMs(monitorSeconds * 1000UL);
    BatteryMonitor::setSampleIntervalMs(monitorSeconds * 1000UL);
    AiQuota::setIntervalMs(externalIntervalMs());
  }
  submitPanelRequest(requestedPageNow());
  if (enabled)
    logEvent("低功耗已启用：%lu 分钟浅睡 / %lu 分钟深睡",
             static_cast<unsigned long>(lightIdle / 60UL),
             static_cast<unsigned long>(deepIdle / 60UL));
  else
    logEvent("低功耗已关闭");
  String json = F("{\"ok\":true,\"enabled\":");
  json += enabled ? F("true") : F("false");
  json += F(",\"lightIdleSeconds\":");
  json += static_cast<unsigned long>(lightIdle);
  json += F(",\"deepIdleSeconds\":");
  json += static_cast<unsigned long>(deepIdle);
  json += F(",\"intervalSeconds\":");
  json += static_cast<unsigned long>(appliedInterval);
  json += F(",\"monitorSeconds\":");
  json += static_cast<unsigned long>(monitorSeconds);
  json += '}';
  server.send(200, "application/json; charset=utf-8", json);
}

void handlePanelSettings() {
  if (!requireAuth()) return;
  auto &cfg = Config::get();

  const String source = server.arg("source");
  if (source != "auto" && source != "manual") {
    server.send(400, "application/json", "{\"error\":\"invalid source\"}");
    return;
  }
  const float lat = server.arg("lat").toFloat();
  const float lon = server.arg("lon").toFloat();
  long pageSeconds = server.arg("pageSeconds").toInt();
  if (!(lat >= -90.0f && lat <= 90.0f) || !(lon >= -180.0f && lon <= 180.0f)) {
    server.send(400, "application/json", "{\"error\":\"invalid coordinates\"}");
    return;
  }
  if (pageSeconds < 5) pageSeconds = 5;
  if (pageSeconds > 43200) pageSeconds = 43200;

  cfg.locationAuto = source == "auto" ? 1 : 0;
  cfg.latitude = lat;
  cfg.longitude = lon;
  cfg.pageSeconds = static_cast<uint16_t>(pageSeconds);
  cfg.autoRotate = server.hasArg("autoRotate") ? 1 : 0;
  copyText(cfg.city, sizeof(cfg.city), server.arg("city").c_str());

  if (!cfg.locationAuto) Weather::setLocation(lat, lon);
  Config::save();
  requestRefreshAll();
  renderCurrentPage();
  logEvent("保存屏幕设置");
  server.send(200, "application/json", "{\"ok\":true}");
}

void handlePanelPage() {
  if (!requireAuth()) return;
  if (!server.hasArg("page")) {
    server.send(400, "application/json", "{\"error\":\"missing page\"}");
    return;
  }
  const int idx = server.arg("page").toInt();
  if (idx < 0 || idx >= Ui::kPageCount) {
    server.send(400, "application/json", "{\"error\":\"page out of range\"}");
    return;
  }
  const bool queued = submitPanelRequest(Ui::page(static_cast<uint8_t>(idx)));
  String json = F("{\"ok\":");
  json += queued ? F("true") : F("false");
  json += F(",\"queued\":");
  json += queued ? F("true") : F("false");
  json += F(",\"page\":");
  json += idx;
  json += F(",\"epoch\":");
  json += static_cast<unsigned long>(panelSnapshot().requestEpoch);
  json += '}';
  server.send(200, "application/json", json);
}

void handleAdmin() {
  if (!requireAuth()) return;
  String user = server.arg("user");
  const String pass = server.arg("password");
  const String confirm = server.arg("confirm");
  user.trim();
  if (user.length() == 0 || user.length() > 16 || user.indexOf(':') >= 0 || user.indexOf(' ') >= 0) {
    server.send(400, "application/json", "{\"error\":\"invalid username\"}");
    return;
  }
  if (pass.length() < 6 || pass.length() > 32 || pass != confirm) {
    server.send(400, "application/json", "{\"error\":\"invalid password\"}");
    return;
  }
  auto &cfg = Config::get();
  copyText(cfg.adminUser, sizeof(cfg.adminUser), user.c_str());
  copyText(cfg.adminPass, sizeof(cfg.adminPass), pass.c_str());
  Config::save();
  logEvent("更新管理员账号：%s", user.c_str());
  server.send(200, "application/json", "{\"ok\":true}");
}

void handleBackup() {
  if (!requireAuth()) return;
  server.sendHeader("Content-Disposition", "attachment; filename=yuanxi-backup.json");
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json; charset=utf-8", Config::toJson());
}

void handleRestore() {
  if (!requireAuth()) return;
  if (!Config::fromJson(server.arg("plain"))) {
    server.send(400, "application/json", "{\"error\":\"invalid backup file\"}");
    return;
  }
  server.send(200, "application/json", "{\"ok\":true}");
  delay(400);
  ESP.restart();
}

void handleReset() {
  if (!requireAuth()) return;
  Config::reset();
  server.send(200, "application/json", "{\"ok\":true}");
  delay(400);
  ESP.restart();
}

void handleReboot() {
  if (!requireAuth()) return;
  logEvent("请求重启");
  server.send(200, "application/json", "{\"ok\":true}");
  delay(400);
  ESP.restart();
}

void handleRefresh() {
  if (!requireAuth()) return;
  requestRefreshAll();
  const bool queued = submitPanelRequest(requestedPageNow());
  server.send(200, "application/json",
              queued ? "{\"ok\":true,\"queued\":true}"
                     : "{\"ok\":false,\"queued\":false}");
}

void handleAiQuotaGet() {
  if (!requireAuth()) return;
  String json = F("{\"config\":");
  json += AiQuota::configJson();
  json += F(",\"state\":");
  json += AiQuota::stateJson();
  json += '}';
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json; charset=utf-8", json);
}

void handleAiQuotaSave() {
  if (!requireAuth()) return;
  AiQuotaConfig cfg = {};
  if (!AiQuota::config(cfg, true)) {
    server.send(503, "application/json", "{\"error\":\"AI quota busy\"}");
    return;
  }
  cfg.enabled = server.hasArg("enabled");
  const String apiBase = server.arg("apiBase");
  const String apiKey = server.arg("apiKey");
  const bool clearKey = server.hasArg("clearKey");
  if (apiBase.length() == 0 || apiBase.length() >= sizeof(cfg.apiBase) ||
      (!apiBase.startsWith("http://") && !apiBase.startsWith("https://")) ||
      (!clearKey && apiKey.length() >= sizeof(cfg.apiKey))) {
    server.send(400, "application/json",
                "{\"error\":\"invalid AI quota settings\"}");
    return;
  }
  copyText(cfg.apiBase, sizeof(cfg.apiBase), apiBase.c_str());
  if (clearKey)
    cfg.apiKey[0] = '\0';
  else if (apiKey.length())
    copyText(cfg.apiKey, sizeof(cfg.apiKey), apiKey.c_str());
  // The refresh cadence is no longer a separate setting: it follows the
  // device heartbeat, floored to one hour for external services.
  if (!AiQuota::save(cfg)) {
    server.send(503, "application/json", "{\"error\":\"save failed\"}");
    return;
  }
  logEvent("DeepSeek 余额设置已保存");
  handleAiQuotaGet();
}

void handleAiQuotaRefresh() {
  if (!requireAuth()) return;
  AiQuota::requestRefresh();
  submitPanelRequest(UiPage::kAiQuota);
  server.send(200, "application/json",
              "{\"ok\":true,\"queued\":true}");
}

void handlePanelTest() {
  if (!requireAuth()) return;
  const int pattern = server.arg("pattern").toInt();
  if (pattern < 1 || pattern > 5) {
    server.send(400, "application/json", "{\"error\":\"pattern must be 1..5\"}");
    return;
  }
  const bool queued =
      submitPanelRequest(requestedPageNow(), static_cast<uint8_t>(pattern));
  server.send(200, "application/json",
              queued ? "{\"ok\":true,\"queued\":true}"
                     : "{\"ok\":false,\"queued\":false}");
}

void handleOtaUpload() {
  if (!requireAuth()) return;
  HTTPUpload &upload = server.upload();
  if (upload.status == UPLOAD_FILE_START) {
    otaStarted = true;
    otaSucceeded = false;
    otaError[0] = '\0';
    if (!upload.filename.endsWith(".bin")) {
      snprintf(otaError, sizeof(otaError), "只允许 .bin 固件文件");
      return;
    }
    if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
      snprintf(otaError, sizeof(otaError), "OTA 初始化失败：%s", Update.errorString());
      return;
    }
    logEvent("开始 OTA：%s", upload.filename.c_str());
  } else if (!otaStarted || otaError[0]) {
    return;
  } else if (upload.status == UPLOAD_FILE_WRITE) {
    if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
      snprintf(otaError, sizeof(otaError), "写入失败：%s", Update.errorString());
    }
  } else if (upload.status == UPLOAD_FILE_END) {
    if (!otaError[0] && Update.end(true)) {
      otaSucceeded = true;
      logEvent("OTA 写入完成：%u 字节", static_cast<unsigned>(upload.totalSize));
    } else if (!otaError[0]) {
      snprintf(otaError, sizeof(otaError), "校验失败：%s", Update.errorString());
    }
  } else if (upload.status == UPLOAD_FILE_ABORTED) {
    Update.abort();
    snprintf(otaError, sizeof(otaError), "上传已中止");
  }
}

void handleOtaDone() {
  if (!requireAuth()) return;
  if (otaSucceeded) {
    server.send(200, "application/json", "{\"ok\":true,\"restarting\":true}");
    delay(700);
    ESP.restart();
    return;
  }
  String json = F("{\"ok\":false,\"error\":\"");
  json += jsonEscape(String(otaError[0] ? otaError : "没有收到固件"));
  json += F("\"}");
  server.send(500, "application/json; charset=utf-8", json);
}

void handleNotFound() {
  if (configPortal) {
    server.sendHeader("Location", String("http://") + WiFi.softAPIP().toString() + "/", true);
    server.send(302, "text/plain", "");
    return;
  }
  server.send(404, "text/plain; charset=utf-8", "Not found");
}

void setupRoutes() {
  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/panel/frame", HTTP_GET, handlePanelFrame);
  server.on("/api/public-ip", HTTP_GET, handlePublicIp);
  server.on("/api/weather", HTTP_GET, handleWeatherProxy);
  server.on("/api/air-quality", HTTP_GET, handleAirQualityProxy);
  server.on("/api/calendar", HTTP_GET, handleCalendar);
  server.on("/api/media", HTTP_GET, handleMediaGet);
  server.on("/api/media", HTTP_POST, handleMediaSet);
  server.on("/api/media/page", HTTP_POST, handleMediaPage);
  server.on("/api/scan", HTTP_GET, handleScan);
  server.on("/api/tool", HTTP_GET, handleTool);
  server.on("/api/events", HTTP_GET, handleEvents);
  server.on("/api/config", HTTP_POST, handleConfigSave);
  server.on("/api/settings", HTTP_POST, handleSettings);
  server.on("/api/monitor", HTTP_POST, handleMonitorSettings);
  server.on("/api/power", HTTP_GET, handlePowerGet);
  server.on("/api/power", HTTP_POST, handlePowerSave);
  server.on("/api/panel", HTTP_POST, handlePanelSettings);
  server.on("/api/page", HTTP_POST, handlePanelPage);
  server.on("/api/admin", HTTP_POST, handleAdmin);
  server.on("/api/backup", HTTP_GET, handleBackup);
  server.on("/api/restore", HTTP_POST, handleRestore);
  server.on("/api/reset", HTTP_POST, handleReset);
  server.on("/api/reboot", HTTP_POST, handleReboot);
  server.on("/api/refresh", HTTP_POST, handleRefresh);
  server.on("/api/ai/quota", HTTP_GET, handleAiQuotaGet);
  server.on("/api/ai/config", HTTP_POST, handleAiQuotaSave);
  server.on("/api/ai/refresh", HTTP_POST, handleAiQuotaRefresh);
  server.on("/api/panel/test", HTTP_POST, handlePanelTest);
  server.on("/api/ota", HTTP_POST, handleOtaDone, handleOtaUpload);
  server.on("/favicon.ico", HTTP_GET, []() { server.send(204, "text/plain", ""); });
  server.onNotFound(handleNotFound);
  server.begin();
}

void startConfigPortal() {
  configPortal = true;
  auto &cfg = Config::get();
  char apSsid[33];
  snprintf(apSsid, sizeof(apSsid), "Yuanxi-%04X", static_cast<unsigned>(ESP.getEfuseMac() & 0xFFFF));

  WiFi.mode(WIFI_AP_STA);
  const IPAddress apIp(192, 168, 4, 1);
  WiFi.softAPConfig(apIp, apIp, IPAddress(255, 255, 255, 0));
  const bool apUp = WiFi.softAP(apSsid, kApPassword);
  dns.start(53, "*", apIp);
  Serial.printf("[ap] softAP(%s) -> %s, ip=%s\n", apSsid, apUp ? "ok" : "FAILED",
                WiFi.softAPIP().toString().c_str());
  if (!apUp) {
    // A failed softAP() leaves the radio in STA-only mode and the device is
    // unreachable; retry with the defaults the reference firmware relies on.
    WiFi.mode(WIFI_AP_STA);
    delay(200);
    Serial.printf("[ap] retry -> %s\n", WiFi.softAP(apSsid, kApPassword) ? "ok" : "FAILED");
  }
  logEvent("配置热点：%s", apSsid);
  Serial.printf("[web] config portal %s -> http://%s/\n", apSsid, apIp.toString().c_str());
  (void)cfg;
}

void beginMdns() {
  auto &cfg = Config::get();
  if (MDNS.begin(cfg.hostname)) {
    MDNS.addService("http", "tcp", 80);
    mdnsReady = true;
    Serial.printf("[web] http://%s.local/\n", cfg.hostname);
  }
}

void displayTask(void *) {
  Serial.println("[worker] display task started");
  for (;;) {
    PanelRequest request = {};
    if (!panelRequestQueue ||
        xQueueReceive(panelRequestQueue, &request, portMAX_DELAY) != pdTRUE)
      continue;
    if (displayReady) renderNow(request);
  }
}

// Blocking HTTP work stays on its own task and can never delay a queued panel
// refresh. It only publishes immutable data snapshots consumed by the UI.
void networkTask(void *) {
  Serial.println("[worker] network task started");
  for (;;) {
    networkBusy.store(true);
    // DNS/TCP health probes are blocking. Keep them off the Arduino loop task,
    // because that task also owns WebServer::handleClient().
    if (WiFi.status() == WL_CONNECTED && !configPortal &&
        millis() - lastSampleAt >=
            static_cast<unsigned long>(Config::monitorSeconds()) * 1000UL) {
      lastSampleAt = millis();
      Monitor::sample();
    }

    if (WiFi.status() == WL_CONNECTED && !configPortal) {
      PublicInfo publicInfo = {};
      WeatherNow weatherNow = {};
      AirQuality air = {};
      Weather::copyPublic(publicInfo);
      Weather::copyNow(weatherNow);
      Weather::copyAir(air);
      const unsigned long externalMs = externalIntervalMs();
      const bool locationDue =
          lastPublicAttempt == 0 ||
          millis() - lastPublicAttempt >=
              (publicInfo.valid ? externalMs : 60000UL);
      const bool forecastDue =
          lastForecastAttempt == 0 ||
          millis() - lastForecastAttempt >=
              (weatherNow.valid ? externalMs : 60000UL);
      const bool airDue =
          lastAirAttempt == 0 ||
          millis() - lastAirAttempt >=
              (air.valid ? externalMs : 60000UL);

      if (locationDue) {
        lastPublicAttempt = millis();
        if (Weather::fetchPublicInfo() && Config::get().locationAuto) {
          float lat = 0;
          float lon = 0;
          Weather::location(lat, lon);
          Config::get().latitude = lat;
          Config::get().longitude = lon;
          lastForecastAttempt = 0;
          lastAirAttempt = 0;
        }
      }
      if (forecastDue) {
        lastForecastAttempt = millis();
        Weather::fetchForecast();
      }
      if (airDue) {
        lastAirAttempt = millis();
        Weather::fetchAirQuality();
      }
      AiQuota::pollDue();
    }
    networkBusy.store(false);
    vTaskDelay(pdMS_TO_TICKS(200));
  }
}

constexpr UiPage kHomePages[] = {UiPage::kDashboard};
constexpr UiPage kWeatherPages[] = {
    UiPage::kWeather, UiPage::kToday, UiPage::kForecast};
constexpr UiPage kCalendarPages[] = {UiPage::kCalendar};
constexpr UiPage kNetworkPages[] = {
    UiPage::kNetwork, UiPage::kDiagnostics, UiPage::kWifi, UiPage::kScan};
constexpr UiPage kSystemPages[] = {UiPage::kSystem, UiPage::kPublic};
constexpr UiPage kMusicPages[] = {UiPage::kMusic, UiPage::kLyrics};
constexpr UiPage kAiPages[] = {UiPage::kAiQuota};

struct FeatureGroup {
  const UiPage *pages;
  uint8_t count;
};

constexpr FeatureGroup kFeatureGroups[] = {
    {kHomePages, 1},
    {kWeatherPages, 3},
    {kCalendarPages, 1},
    {kNetworkPages, 4},
    {kSystemPages, 2},
    {kMusicPages, 2},
    {kAiPages, 1},
};
constexpr uint8_t kFeatureGroupCount =
    sizeof(kFeatureGroups) / sizeof(kFeatureGroups[0]);

int featureGroupFor(UiPage page) {
  for (uint8_t group = 0; group < kFeatureGroupCount; ++group) {
    for (uint8_t i = 0; i < kFeatureGroups[group].count; ++i) {
      if (kFeatureGroups[group].pages[i] == page)
        return static_cast<int>(group);
    }
  }
  return 0;
}

int featurePageIndex(int group, UiPage page) {
  if (group < 0 || group >= kFeatureGroupCount) return -1;
  for (uint8_t i = 0; i < kFeatureGroups[group].count; ++i) {
    if (kFeatureGroups[group].pages[i] == page)
      return static_cast<int>(i);
  }
  return -1;
}

void handleButtonAction(Buttons::Key key) {
  PowerManager::noteActivity();
  const UiPage activePage = requestedPageNow();
  if (activePage == UiPage::kLyrics &&
      (key == Buttons::Key::kPagePrev || key == Buttons::Key::kPageNext)) {
    uint16_t page = 0;
    uint16_t pages = 1;
    bool changed = false;
    const int delta = key == Buttons::Key::kPageNext ? 1 : -1;
    if (MediaStore::stepLyricPage(delta, page, pages, changed)) {
      if (changed) {
        submitPanelRequest(UiPage::kLyrics);
        logEvent("按键：歌词%s → 第 %u/%u 页",
                 delta > 0 ? "下一页" : "上一页",
                 static_cast<unsigned>(page + 1),
                 static_cast<unsigned>(pages));
      } else {
        logEvent("按键：歌词已到%s", delta > 0 ? "最后一页" : "第一页");
      }
    }
    return;
  }

  const int activeGroup = featureGroupFor(activePage);
  switch (key) {
    case Buttons::Key::kGroupPrev:
    case Buttons::Key::kGroupNext: {
      const int direction = key == Buttons::Key::kGroupNext ? 1 : -1;
      const int nextGroup = static_cast<int>(
          (activeGroup + direction + kFeatureGroupCount) % kFeatureGroupCount);
      const UiPage page = kFeatureGroups[nextGroup].pages[0];
      submitPanelRequest(page);
      logEvent("按键：功能组%s → %s", direction > 0 ? "下一个" : "上一个",
               Ui::pageName(page));
      break;
    }
    case Buttons::Key::kPagePrev:
    case Buttons::Key::kPageNext: {
      const int direction = key == Buttons::Key::kPageNext ? 1 : -1;
      const int current = featurePageIndex(activeGroup, activePage);
      const int count = kFeatureGroups[activeGroup].count;
      const int target = current < 0
                             ? 0
                             : (current + direction + count) % count;
      const UiPage page = kFeatureGroups[activeGroup].pages[target];
      submitPanelRequest(page);
      logEvent("按键：组内%s → %s", direction > 0 ? "下一页" : "上一页",
               Ui::pageName(page));
      break;
    }
    default:
      break;
  }
}

// Keep sampling independent from the Arduino loop. This follows the upstream
// firmware architecture and prevents stalled HTTP or housekeeping work from
// making physical button presses disappear.
void buttonTask(void *) {
  for (;;) {
    Buttons::Key key;
    if (Buttons::poll(key) != Buttons::Event::kNone)
      handleButtonAction(key);
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

}  // namespace

void begin() {
  auto &cfg = Config::get();
  previewEncoded =
      static_cast<uint8_t *>(ps_malloc(Canvas::kPlaneBytes * 3));
  previewSendBuffer =
      static_cast<uint8_t *>(ps_malloc(Canvas::kPlaneBytes * 3));
  previewStaging =
      static_cast<uint8_t *>(ps_malloc(Canvas::kPlaneBytes * 3));
  previewMutex = xSemaphoreCreateMutex();
  frameSendMutex = xSemaphoreCreateMutex();
  eventMutex = xSemaphoreCreateMutex();
  panelStateMutex = xSemaphoreCreateMutex();
  panelRequestQueue = xQueueCreate(1, sizeof(PanelRequest));
  if (!previewEncoded || !previewSendBuffer || !previewStaging || !previewMutex ||
      !frameSendMutex || !eventMutex || !panelStateMutex ||
      !panelRequestQueue) {
    Serial.println("[web] panel preview buffer unavailable");
  }

  WiFi.persistent(false);
  WiFi.setAutoReconnect(true);

  bool connected = false;
  if (cfg.ssid[0] != '\0') {
    WiFi.mode(WIFI_STA);
    // This panel runs from a 2000 mAh cell. With modem sleep disabled the radio
    // draws continuously and the pack is flat within a day no matter how long
    // the sample interval is, so let the modem doze between beacons instead.
    // The trade-off is that connections initiated from the network may take a
    // few hundred extra milliseconds to land. In low-power mode the device is
    // awake for short windows only, so use the deepest modem sleep available.
    WiFi.setSleep(PowerManager::enabled() ? WIFI_PS_MAX_MODEM
                                          : WIFI_PS_MIN_MODEM);
    WiFi.setHostname(cfg.hostname);
    WiFi.begin(cfg.ssid, cfg.password);
    const unsigned long started = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - started < 20000UL) {
      delay(50);
    }
    connected = WiFi.status() == WL_CONNECTED;
  }

  if (connected) {
    configPortal = false;
    configTime(8 * 3600, 0, "ntp.aliyun.com", "cn.pool.ntp.org", "pool.ntp.org");
    beginMdns();
    Serial.printf("[net] connected %s ip=%s\n", WiFi.SSID().c_str(), WiFi.localIP().toString().c_str());
    logEvent("Wi-Fi 已连接：%s", WiFi.SSID().c_str());
  } else {
    startConfigPortal();
  }

  setupRoutes();
  // One stored interval drives every device-side task. External services
  // (weather, DeepSeek) use the same value with a one-hour floor. The kick
  // samples everything immediately so the first frame is not blank until the
  // next heartbeat.
  kickPeriodicTasks();
  uplinkReady = connected;

  // Render the first useful frame before the worker starts blocking network
  // fetches. Setting this after task creation can let the worker enter a
  // 20+ second weather/IP fetch before it ever sees the boot render request.
  submitPanelRequest(UiPage::kDashboard);

  const BaseType_t displayOk =
      xTaskCreatePinnedToCore(displayTask, "display", 12288, nullptr, 3,
                              &displayTaskHandle, 0);
  const BaseType_t networkOk =
      xTaskCreatePinnedToCore(networkTask, "network", 10240, nullptr, 1,
                              &networkTaskHandle, 0);
  const BaseType_t buttonOk =
      xTaskCreatePinnedToCore(buttonTask, "buttons", 4096, nullptr, 2,
                              &buttonTaskHandle, 1);
  if (displayOk != pdPASS || networkOk != pdPASS || buttonOk != pdPASS) {
    Serial.println("[worker] display/network/button task creation FAILED");
  }
}

void loop() {
  server.handleClient();
  if (configPortal) dns.processNextRequest();

  const bool connected = WiFi.status() == WL_CONNECTED;
  // Boot may finish before the router is up; in that case the device sits in
  // config-portal mode. Leave it and run the immediate refresh as soon as the
  // station link appears, instead of silently waiting for the first interval.
  if (connected && !uplinkReady) {
    uplinkReady = true;
    if (configPortal) {
      configPortal = false;
      configTime(8 * 3600, 0, "ntp.aliyun.com", "cn.pool.ntp.org", "pool.ntp.org");
      if (!mdnsReady) beginMdns();
      Serial.println("[net] uplink ready, resuming periodic tasks");
      logEvent("网络已恢复，立即采样");
    }
    kickPeriodicTasks();
  } else if (!connected) {
    uplinkReady = false;
  }
  if (connected || configPortal) {
    wifiDownSince = 0;
  } else {
    const unsigned long now = millis();
    if (!wifiDownSince) wifiDownSince = now;
    if (now - lastReconnectAttempt >= 15000UL) {
      lastReconnectAttempt = now;
      ++wifiRecoveryAttempts;
      WiFi.reconnect();
      logEvent("Wi-Fi 连接中断，自动重连第 %lu 次",
               static_cast<unsigned long>(wifiRecoveryAttempts));
    }
    if (now - wifiDownSince >= 180000UL) {
      logEvent("Wi-Fi 连续 3 分钟无法恢复，自动重启");
      delay(150);
      ESP.restart();
    }
  }
  const PanelSnapshot panel = panelSnapshot();
  if (connected && !configPortal && displayReady &&
      Config::get().autoRotate && !panel.inFlight && !panel.queued &&
      millis() - lastPageAt >=
          static_cast<unsigned long>(Config::get().pageSeconds) * 1000UL) {
    uint8_t next = static_cast<uint8_t>(panel.requested) + 1;
    if (next >= Ui::kPageCount) next = 0;
    submitPanelRequest(Ui::page(next));
    return;
  }

  // Refresh the panel when new online data arrives.
  static uint32_t seenForecastAt = 0;
  if (Weather::lastForecastAt() != seenForecastAt) {
    seenForecastAt = Weather::lastForecastAt();
    renderCurrentPage();
  }

  static uint32_t seenAiRevision = 0;
  const uint32_t aiRevision = AiQuota::revision();
  if (aiRevision != seenAiRevision) {
    seenAiRevision = aiRevision;
    if (requestedPageNow() == UiPage::kAiQuota)
      submitPanelRequest(UiPage::kAiQuota);
  }

  (void)lastMqttAttempt;
}

bool configMode() { return configPortal; }

bool readyForSleep() {
  if (server.activeRequests() != 0) return false;
  if (networkBusy.load()) return false;
  if (Monitor::scanInProgress()) return false;
  const PanelSnapshot panel = panelSnapshot();
  return !panel.inFlight && panel.queued == 0;
}

bool otaActive() { return otaStarted && !otaSucceeded && otaError[0] == '\0'; }

void requestRefreshAll() {
  lastPublicAttempt = 0;
  lastForecastAttempt = 0;
  lastAirAttempt = 0;
}

void powerRefresh() {
  requestRefreshAll();
  kickPeriodicTasks();
  submitPanelRequest(requestedPageNow());
}

void requestRefreshLocation() {
  lastPublicAttempt = 0;
  lastForecastAttempt = 0;
}

UiPage currentPage() { return panelSnapshot().shown; }

void showPage(UiPage page) { submitPanelRequest(page); }

void renderActive() { submitPanelRequest(requestedPageNow()); }

bool busy() { return panelSnapshot().inFlight; }

void setDisplayReady(bool ready) {
  displayReady = ready && Display::ready();
  if (displayReady) submitPanelRequest(requestedPageNow());
}

void logEvent(const char *format, ...) {
  if (!eventMutex ||
      xSemaphoreTake(eventMutex, pdMS_TO_TICKS(250)) != pdTRUE)
    return;
  EventEntry &entry = events[eventNext];
  va_list args;
  va_start(args, format);
  vsnprintf(entry.text, sizeof(entry.text), format, args);
  va_end(args);
  entry.atSeconds = millis() / 1000UL;
  eventNext = (eventNext + 1) % kEventCount;
  if (eventCount < kEventCount) eventCount++;
  char line[sizeof(entry.text)] = {};
  memcpy(line, entry.text, sizeof(line));
  line[sizeof(line) - 1] = '\0';
  xSemaphoreGive(eventMutex);
  Serial.printf("[event] %s\n", line);
}

}  // namespace WebConsole

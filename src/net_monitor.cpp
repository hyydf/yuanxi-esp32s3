#include "net_monitor.h"

#include <WiFi.h>
#include <esp_wifi.h>
#include <atomic>
#include <string.h>

namespace Monitor {
namespace {

constexpr char kInternetHost[] = "www.baidu.com";
constexpr uint16_t kInternetPort = 80;
constexpr uint16_t kGatewayPort = 80;
constexpr uint32_t kDnsTimeoutMs = 1800;

MetricPoint ring[kHistorySize];
uint8_t ringNext = 0;
uint8_t ringCount = 0;

int16_t currentLatency = -1;
int16_t currentGatewayLatency = -1;
bool currentInternetOk = false;
bool currentGatewayOk = false;
uint32_t okCount = 0;
uint32_t failCount = 0;

volatile bool scanRequested = false;
volatile bool scanning = false;
std::atomic<uint16_t> scanCount{0};
std::atomic<uint32_t> scanRevisionValue{0};
std::atomic<uint32_t> lastScanAt{0};
std::atomic<uint32_t> sampleRevisionValue{0};
std::atomic<uint32_t> lastSampleAt{0};
std::atomic<uint32_t> refreshInterval{kDefaultRefreshIntervalMs};
constexpr uint8_t kScanCapacity = 24;
ScanNetwork scanCaches[2][kScanCapacity] = {};
uint8_t scanCacheCounts[2] = {};
std::atomic<uint8_t> activeScanCache{0};
SemaphoreHandle_t scanMutex = nullptr;
SemaphoreHandle_t radioMutex = nullptr;
uint32_t nextAutoScanAt = 0;
DiagnosticRecord diagnostic = {};
SemaphoreHandle_t diagnosticMutex = nullptr;

bool resolveHost(const char *host, IPAddress &out, uint16_t &elapsedMs) {
  // Fast path: the caller already gave us a literal address.
  if (out.fromString(host)) {
    elapsedMs = 0;
    return true;
  }
  const uint32_t started = millis();
  IPAddress resolved;
  // WiFi.hostByName() blocks until the resolver answers or times out.
  bool ok = WiFi.hostByName(host, resolved) == 1;
  elapsedMs = static_cast<uint16_t>(min<uint32_t>(millis() - started, 65535));
  if (ok) out = resolved;
  return ok;
}

ProbeResult probeTcpImpl(const char *host, uint16_t port, uint32_t timeoutMs) {
  ProbeResult result = {};
  result.latency = 0;
  result.dnsMs = 0;
  if (!host || !host[0]) return result;

  const uint32_t dnsStarted = millis();
  result.dnsOk = resolveHost(host, result.ip, result.dnsMs);
  if (!result.dnsOk) {
    result.dnsMs = static_cast<uint16_t>(min<uint32_t>(millis() - dnsStarted, 65535));
    return result;
  }

  WiFiClient client;
  client.setTimeout(timeoutMs / 1000 + 1);
  const uint32_t tcpStarted = millis();
  result.tcpOk = client.connect(result.ip, port, timeoutMs);
  const uint32_t elapsed = millis() - tcpStarted;
  result.latency = static_cast<uint16_t>(min<uint32_t>(elapsed, 65535));
  client.stop();
  return result;
}

}  // namespace

void begin() {
  memset(ring, 0, sizeof(ring));
  ringNext = 0;
  ringCount = 0;
  scanMutex = xSemaphoreCreateMutex();
  radioMutex = xSemaphoreCreateMutex();
  diagnosticMutex = xSemaphoreCreateMutex();
  scanRequested = false;
  scanning = false;
  scanCount.store(0);
  scanRevisionValue.store(0);
  lastScanAt.store(0);
  sampleRevisionValue.store(0);
  lastSampleAt.store(0);
  nextAutoScanAt = millis();
}

ProbeResult probeTcp(const char *host, uint16_t port, uint32_t timeoutMs) {
  if (!radioMutex ||
      xSemaphoreTake(radioMutex, pdMS_TO_TICKS(6000)) != pdTRUE)
    return {};
  const ProbeResult result = probeTcpImpl(host, port, timeoutMs);
  xSemaphoreGive(radioMutex);
  return result;
}

void sample() {
  if (WiFi.status() != WL_CONNECTED) {
    currentInternetOk = false;
    currentGatewayOk = false;
    currentLatency = -1;
    currentGatewayLatency = -1;
    return;
  }

  if (!radioMutex ||
      xSemaphoreTake(radioMutex, pdMS_TO_TICKS(6000)) != pdTRUE)
    return;
  const IPAddress gateway = WiFi.gatewayIP();
  ProbeResult gw = {};
  if (gateway != IPAddress(0, 0, 0, 0)) {
    gw = probeTcpImpl(gateway.toString().c_str(), kGatewayPort, 700);
  }
  ProbeResult net = probeTcpImpl(kInternetHost, kInternetPort, 1400);
  xSemaphoreGive(radioMutex);

  currentGatewayOk = gw.tcpOk;
  currentGatewayLatency = gw.tcpOk ? static_cast<int16_t>(gw.latency) : -1;
  currentInternetOk = net.tcpOk;
  currentLatency = net.tcpOk ? static_cast<int16_t>(net.latency) : -1;

  if (net.tcpOk) okCount++; else failCount++;
  rememberDiagnostic(kInternetHost, net, kInternetPort);

  MetricPoint &p = ring[ringNext];
  p.rssi = static_cast<int16_t>(WiFi.RSSI());
  p.latency = currentLatency;
  p.gatewayLatency = currentGatewayLatency;
  p.internetOk = currentInternetOk;
  p.gatewayOk = currentGatewayOk;
  ringNext = (ringNext + 1) % kHistorySize;
  if (ringCount < kHistorySize) ringCount++;
  lastSampleAt.store(millis());
  sampleRevisionValue.fetch_add(1);
}

void requestScan() {
  if (!scanRequested && !scanning) scanRequested = true;
}

bool scanInProgress() { return scanning || scanRequested; }

uint16_t lastScanCount() { return scanCount; }

bool scanNow() {
  if (WiFi.getMode() == WIFI_OFF || !scanMutex) return false;
  if (xSemaphoreTake(scanMutex, pdMS_TO_TICKS(6000)) != pdTRUE)
    return false;
  if (!radioMutex ||
      xSemaphoreTake(radioMutex, pdMS_TO_TICKS(6000)) != pdTRUE) {
    xSemaphoreGive(scanMutex);
    return false;
  }
  const uint32_t startedAt = millis();
  scanning = true;
  const int found = WiFi.scanNetworks(false, true);
  const uint8_t source = activeScanCache.load();
  const uint8_t target = static_cast<uint8_t>(source ^ 1);
  uint8_t targetCount = 0;
  if (found > 0) {
    const int limit = found < kScanCapacity ? found : kScanCapacity;
    for (int i = 0; i < limit; ++i) {
      ScanNetwork &out = scanCaches[target][targetCount++];
      const String ssid = WiFi.SSID(i);
      const String bssid = WiFi.BSSIDstr(i);
      strncpy(out.ssid, ssid.c_str(), sizeof(out.ssid) - 1);
      out.ssid[sizeof(out.ssid) - 1] = '\0';
      strncpy(out.bssid, bssid.c_str(), sizeof(out.bssid) - 1);
      out.bssid[sizeof(out.bssid) - 1] = '\0';
      out.rssi = static_cast<int16_t>(WiFi.RSSI(i));
      out.channel = static_cast<int16_t>(WiFi.channel(i));
      out.open = WiFi.encryptionType(i) == WIFI_AUTH_OPEN;
      out.hidden = ssid.length() == 0;
    }
  }
  scanCacheCounts[target] = targetCount;
  activeScanCache.store(target);
  scanCount.store(found > 0 ? static_cast<uint16_t>(found) : 0);
  WiFi.scanDelete();
  const uint32_t completedAt = millis();
  lastScanAt.store(completedAt);
  nextAutoScanAt = startedAt + refreshInterval.load();
  scanRevisionValue.fetch_add(1);
  scanning = false;
  xSemaphoreGive(radioMutex);
  xSemaphoreGive(scanMutex);
  return found >= 0;
}

uint8_t scanResults(const ScanNetwork *&networks) {
  const uint8_t active = activeScanCache.load();
  networks = scanCaches[active];
  return scanCacheCounts[active];
}

uint32_t lastScanAgeMs() {
  const uint32_t last = lastScanAt.load();
  return last ? millis() - last : 0;
}

uint32_t scanRevision() { return scanRevisionValue.load(); }

uint32_t refreshIntervalMs() { return refreshInterval.load(); }

void setRefreshIntervalMs(uint32_t intervalMs) {
  if (intervalMs < kMinRefreshIntervalMs) intervalMs = kMinRefreshIntervalMs;
  if (intervalMs > kMaxRefreshIntervalMs) intervalMs = kMaxRefreshIntervalMs;
  refreshInterval.store(intervalMs);
  const uint32_t last = lastScanAt.load();
  nextAutoScanAt = last ? last + intervalMs : millis();
}

uint32_t sampleRevision() { return sampleRevisionValue.load(); }

uint32_t lastSampleAgeMs() {
  const uint32_t last = lastSampleAt.load();
  return last ? millis() - last : 0;
}

void rememberDiagnostic(const char *host, const ProbeResult &result, uint16_t port) {
  if (!diagnosticMutex ||
      xSemaphoreTake(diagnosticMutex, pdMS_TO_TICKS(500)) != pdTRUE)
    return;
  diagnostic = {};
  diagnostic.valid = true;
  diagnostic.dnsOk = result.dnsOk;
  diagnostic.tcpOk = result.tcpOk;
  diagnostic.dnsMs = result.dnsMs;
  diagnostic.latency = result.latency;
  diagnostic.port = port;
  diagnostic.ip = result.ip;
  diagnostic.testedAt = millis();
  const String dnsServer = WiFi.dnsIP().toString();
  strncpy(diagnostic.dnsServer, dnsServer.c_str(),
          sizeof(diagnostic.dnsServer) - 1);
  diagnostic.dnsServer[sizeof(diagnostic.dnsServer) - 1] = '\0';
  if (host) {
    strncpy(diagnostic.host, host, sizeof(diagnostic.host) - 1);
    diagnostic.host[sizeof(diagnostic.host) - 1] = '\0';
  }
  xSemaphoreGive(diagnosticMutex);
}

DiagnosticRecord lastDiagnostic() {
  DiagnosticRecord out = {};
  if (diagnosticMutex &&
      xSemaphoreTake(diagnosticMutex, pdMS_TO_TICKS(200)) == pdTRUE) {
    out = diagnostic;
    xSemaphoreGive(diagnosticMutex);
  }
  return out;
}

void loop() {
  const uint32_t now = millis();
  if (!scanRequested && !scanning && WiFi.status() == WL_CONNECTED &&
      static_cast<int32_t>(now - nextAutoScanAt) >= 0) {
    scanRequested = true;
  }
  if (!scanRequested || scanning) return;
  if (WiFi.status() != WL_CONNECTED) {
    scanRequested = false;
    return;
  }
  scanRequested = false;
  scanNow();
}

const MetricPoint *history(uint8_t &count, uint8_t &start) {
  count = ringCount;
  start = ringCount < kHistorySize ? 0 : ringNext;
  return ring;
}

int16_t latency() { return currentLatency; }
int16_t gatewayLatency() { return currentGatewayLatency; }
bool internetOk() { return currentInternetOk; }
bool gatewayOk() { return currentGatewayOk; }
uint32_t checksSuccess() { return okCount; }
uint32_t checksFail() { return failCount; }

}  // namespace Monitor

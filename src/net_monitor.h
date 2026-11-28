#pragma once

#include <Arduino.h>

// Result of a DNS + TCP probe used by the Yuanxi diagnostics page.
struct ProbeResult {
  bool dnsOk;
  bool tcpOk;
  uint16_t dnsMs;
  uint16_t latency;
  IPAddress ip;
};

// One 10 second sample of the network health ring buffer.
struct MetricPoint {
  int16_t rssi;
  int16_t latency;
  int16_t gatewayLatency;
  bool internetOk;
  bool gatewayOk;
};

struct ScanNetwork {
  char ssid[33];
  char bssid[18];
  int16_t rssi;
  int16_t channel;
  bool open;
  bool hidden;
};

struct DiagnosticRecord {
  char host[80];
  char dnsServer[24];
  uint16_t port;
  bool valid;
  bool dnsOk;
  bool tcpOk;
  uint16_t dnsMs;
  uint16_t latency;
  uint32_t testedAt;
  IPAddress ip;
};

namespace Monitor {

void begin();

// Blocking probe used by runMonitor() and the HTTP tool endpoint.
ProbeResult probeTcp(const char *host, uint16_t port, uint32_t timeoutMs = 1500);

// Samples gateway + internet latency into the history ring.
void sample();

// Background loop: triggers a Wi-Fi scan when requested.
void loop();

void requestScan();
bool scanInProgress();
uint16_t lastScanCount();
bool scanNow();
uint32_t lastScanAgeMs();
uint32_t scanRevision();
uint8_t scanResults(const ScanNetwork *&networks);
void rememberDiagnostic(const char *host, const ProbeResult &result, uint16_t port);
DiagnosticRecord lastDiagnostic();

constexpr uint8_t kHistorySize = 60;
// Mirrors Config::monitorSeconds() (30 min default, 10 s .. 24 h). The value is
// replaced from the stored config once the web console starts.
constexpr uint32_t kDefaultRefreshIntervalMs = 1800UL * 1000UL;
constexpr uint32_t kMinRefreshIntervalMs = 10UL * 1000UL;
constexpr uint32_t kMaxRefreshIntervalMs = 24UL * 60UL * 60UL * 1000UL;
const MetricPoint *history(uint8_t &count, uint8_t &start);
uint32_t refreshIntervalMs();
void setRefreshIntervalMs(uint32_t intervalMs);
uint32_t sampleRevision();
uint32_t lastSampleAgeMs();

int16_t latency();
int16_t gatewayLatency();
bool internetOk();
bool gatewayOk();
uint32_t checksSuccess();
uint32_t checksFail();

}  // namespace Monitor

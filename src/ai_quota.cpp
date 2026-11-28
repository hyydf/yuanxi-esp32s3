#include "ai_quota.h"

#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <atomic>
#include <time.h>

namespace AiQuota {
namespace {

constexpr const char *kNamespace = "yuanxi_ai";
constexpr char kLegacyNamespace[] = {
    'n', 'e', 't', 's', 'c', 'o', 'p', 'e', '_', 'a', 'i', '\0'};
constexpr uint32_t kHttpTimeoutMs = 12000;
// The balance endpoint is an external service: it follows the heartbeat but is
// never polled more often than once an hour, and never rarer than once a day.
constexpr uint32_t kDefaultIntervalMs = 60UL * 60UL * 1000UL;
constexpr uint32_t kMinIntervalMs = 60UL * 60UL * 1000UL;
constexpr uint32_t kMaxIntervalMs = 24UL * 60UL * 60UL * 1000UL;
// A failed read (boot has no DNS yet, API hiccup) is retried a minute later
// instead of being stuck until the next full interval.
constexpr uint32_t kRetryIntervalMs = 60UL * 1000UL;

AiQuotaConfig cfg = {
    false, "https://api.deepseek.com", ""};
AiQuotaState status = {};
SemaphoreHandle_t mutex = nullptr;
std::atomic<uint32_t> refreshInterval{kDefaultIntervalMs};
uint32_t lastAttemptMs = 0;
bool retryPending = false;
bool forceRequested = false;

void copyText(char *dst, size_t size, const char *src) {
  if (!dst || size == 0) return;
  if (!src) src = "";
  const size_t length = strlen(src);
  const size_t n = length < size ? length : size - 1;
  memcpy(dst, src, n);
  dst[n] = '\0';
}

bool lock(TickType_t ticks = pdMS_TO_TICKS(500)) {
  return mutex &&
         xSemaphoreTake(mutex, ticks) == pdTRUE;
}

void unlock() {
  if (mutex) xSemaphoreGive(mutex);
}

void normalize(AiQuotaConfig &value) {
  value.apiBase[sizeof(value.apiBase) - 1] = '\0';
  value.apiKey[sizeof(value.apiKey) - 1] = '\0';
  if (!value.apiBase[0])
    copyText(value.apiBase, sizeof(value.apiBase), "https://api.deepseek.com");
}

void persist(const AiQuotaConfig &value);

void load() {
  bool loaded = false;
  auto loadFrom = [&](const char *namespaceName) {
    Preferences prefs;
    if (!prefs.begin(namespaceName, true)) return false;
    const bool present = prefs.isKey("enabled") || prefs.isKey("base") ||
                         prefs.isKey("key") || prefs.isKey("refresh");
    if (present) {
      cfg.enabled = prefs.getBool("enabled", false);
      copyText(cfg.apiBase, sizeof(cfg.apiBase),
               prefs.getString("base", "https://api.deepseek.com").c_str());
      copyText(cfg.apiKey, sizeof(cfg.apiKey),
               prefs.getString("key", "").c_str());
      // "refresh" is intentionally ignored: the interval now follows the
      // device heartbeat instead of a separate setting.
    }
    prefs.end();
    return present;
  };
  loaded = loadFrom(kNamespace);
  const bool migrated = !loaded && loadFrom(kLegacyNamespace);
  normalize(cfg);
  if (migrated) persist(cfg);
}

void persist(const AiQuotaConfig &value) {
  Preferences prefs;
  if (!prefs.begin(kNamespace, false)) return;
  prefs.putBool("enabled", value.enabled);
  prefs.putString("base", value.apiBase);
  prefs.putString("key", value.apiKey);
  prefs.end();
}

String endpoint(const AiQuotaConfig &value) {
  String base(value.apiBase);
  base.trim();
  // The docs page URL is not an API base. Accept it defensively so copying
  // the browser address from the official documentation cannot break lookup.
  if (base.indexOf("api-docs.deepseek.com") >= 0)
    return F("https://api.deepseek.com/user/balance");
  while (base.endsWith("/")) base.remove(base.length() - 1);
  if (base.endsWith("/v1")) base.remove(base.length() - 3);
  if (base.endsWith("/user/balance"))
    return base;
  return base + "/user/balance";
}

float parseAmount(JsonVariantConst value) {
  if (value.is<float>() || value.is<int>() || value.is<long>())
    return value.as<float>();
  const char *text = value | "";
  return strtof(text, nullptr);
}

void setError(AiQuotaState &out, const char *message) {
  out.busy = false;
  out.error[0] = '\0';
  copyText(out.error, sizeof(out.error), message);
}

bool fetch(const AiQuotaConfig &value, AiQuotaState &out) {
  String url = endpoint(value);
  WiFiClient plain;
  WiFiClientSecure secure;
  const bool https = url.startsWith("https://");
  if (https) {
    secure.setInsecure();
    secure.setTimeout(kHttpTimeoutMs / 1000);
  } else {
    plain.setTimeout(kHttpTimeoutMs / 1000);
  }
  HTTPClient http;
  http.setTimeout(kHttpTimeoutMs);
  http.setReuse(false);
  const bool started = https ? http.begin(secure, url) : http.begin(plain, url);
  if (!started) {
    setError(out, "余额接口连接初始化失败");
    return false;
  }
  http.addHeader("Authorization", String("Bearer ") + value.apiKey);
  http.addHeader("Accept", "application/json");
  http.addHeader("Accept-Encoding", "identity");
  const int code = http.GET();
  const String payload = http.getString();
  if (code != HTTP_CODE_OK) {
    JsonDocument errorDoc;
    const char *detail = "";
    if (!deserializeJson(errorDoc, payload))
      detail = errorDoc["error"]["message"] | errorDoc["message"] | "";
    char error[128];
    if (detail[0])
      snprintf(error, sizeof(error), "HTTP %d：%s", code, detail);
    else
      snprintf(error, sizeof(error), "HTTP %d，请检查 Key 与余额接口", code);
    http.end();
    setError(out, error);
    return false;
  }
  http.end();

  JsonDocument doc;
  const DeserializationError parseError =
      deserializeJson(doc, payload);
  if (parseError) {
    setError(out, "余额响应不是有效 JSON");
    return false;
  }

  JsonArrayConst balances = doc["balance_infos"].as<JsonArrayConst>();
  if (balances.isNull() || balances.size() == 0) {
    const char *message = doc["error"]["message"] |
                          doc["message"] | "余额响应缺少 balance_infos";
    setError(out, message);
    return false;
  }

  JsonObjectConst selected = balances[0];
  for (JsonObjectConst item : balances) {
    if (String(item["currency"] | "") == "CNY") {
      selected = item;
      break;
    }
  }

  out.available = doc["is_available"] | false;
  out.totalBalance = parseAmount(selected["total_balance"]);
  out.grantedBalance = parseAmount(selected["granted_balance"]);
  out.toppedUpBalance = parseAmount(selected["topped_up_balance"]);
  copyText(out.currency, sizeof(out.currency),
           selected["currency"] | "CNY");
  out.valid = true;
  out.busy = false;
  out.error[0] = '\0';
  struct tm now = {};
  if (getLocalTime(&now, 10))
    snprintf(out.updatedAt, sizeof(out.updatedAt),
             "%02d:%02d", now.tm_hour, now.tm_min);
  else
    copyText(out.updatedAt, sizeof(out.updatedAt), "--:--");
  return true;
}

}  // namespace

void begin() {
  mutex = xSemaphoreCreateMutex();
  load();
}

bool config(AiQuotaConfig &out, bool includeKey) {
  if (!lock()) return false;
  out = cfg;
  if (!includeKey) out.apiKey[0] = '\0';
  unlock();
  return true;
}

bool save(const AiQuotaConfig &value) {
  if (!lock()) return false;
  cfg = value;
  normalize(cfg);
  const AiQuotaConfig snapshot = cfg;
  unlock();
  persist(snapshot);
  if (!snapshot.enabled || !snapshot.apiKey[0]) {
    if (lock()) {
      const uint32_t revision = status.revision + 1;
      status = {};
      status.revision = revision;
      copyText(status.error, sizeof(status.error),
               snapshot.enabled ? "请填写 DeepSeek API Key" : "额度页未启用");
      unlock();
    }
  }
  forceRequested = true;
  return true;
}

bool state(AiQuotaState &out) {
  if (!lock(pdMS_TO_TICKS(200))) return false;
  out = status;
  unlock();
  return true;
}

void requestRefresh() {
  forceRequested = true;
  lastAttemptMs = 0;
}

void setIntervalMs(uint32_t intervalMs) {
  if (intervalMs < kMinIntervalMs) intervalMs = kMinIntervalMs;
  if (intervalMs > kMaxIntervalMs) intervalMs = kMaxIntervalMs;
  refreshInterval.store(intervalMs);
}

uint32_t intervalMs() { return refreshInterval.load(); }

void pollDue() {
  if (WiFi.status() != WL_CONNECTED) return;
  AiQuotaConfig snapshot = {};
  AiQuotaState pending = {};
  if (!lock()) return;
  snapshot = cfg;
  const uint32_t interval = refreshInterval.load();
  const uint32_t effectiveInterval = retryPending ? kRetryIntervalMs : interval;
  const bool due = forceRequested ||
                   (snapshot.enabled && snapshot.apiKey[0] &&
                    (lastAttemptMs == 0 ||
                     millis() - lastAttemptMs >= effectiveInterval));
  if (!due) {
    unlock();
    return;
  }
  forceRequested = false;
  lastAttemptMs = millis();
  if (!snapshot.enabled || !snapshot.apiKey[0]) {
    retryPending = false;
    const uint32_t revision = status.revision + 1;
    status = {};
    status.revision = revision;
    copyText(status.error, sizeof(status.error),
             snapshot.enabled ? "请填写 DeepSeek API Key" : "额度页未启用");
    unlock();
    return;
  }
  pending = status;
  pending.busy = true;
  pending.error[0] = '\0';
  status.busy = true;
  status.revision++;
  unlock();
  const bool ok = fetch(snapshot, pending);
  if (!lock()) return;
  retryPending = !ok;
  pending.revision = status.revision + 1;
  status = pending;
  unlock();
}

uint32_t revision() {
  if (!lock(pdMS_TO_TICKS(100))) return 0;
  const uint32_t value = status.revision;
  unlock();
  return value;
}

String configJson() {
  AiQuotaConfig snapshot = {};
  if (!config(snapshot, true)) return F("{\"error\":\"busy\"}");
  JsonDocument doc;
  doc["enabled"] = snapshot.enabled;
  doc["apiBase"] = snapshot.apiBase;
  doc["hasKey"] = snapshot.apiKey[0] != '\0';
  doc["refreshIntervalSeconds"] = intervalMs() / 1000UL;
  String out;
  serializeJson(doc, out);
  return out;
}

String stateJson() {
  AiQuotaState snapshot = {};
  state(snapshot);
  JsonDocument doc;
  doc["valid"] = snapshot.valid;
  doc["busy"] = snapshot.busy;
  doc["available"] = snapshot.available;
  doc["totalBalance"] = snapshot.totalBalance;
  doc["grantedBalance"] = snapshot.grantedBalance;
  doc["toppedUpBalance"] = snapshot.toppedUpBalance;
  doc["currency"] = snapshot.currency;
  doc["error"] = snapshot.error;
  doc["updatedAt"] = snapshot.updatedAt;
  doc["revision"] = snapshot.revision;
  String out;
  serializeJson(doc, out);
  return out;
}

}  // namespace AiQuota

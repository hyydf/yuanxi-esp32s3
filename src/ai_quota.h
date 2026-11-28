#pragma once

#include <Arduino.h>

struct AiQuotaConfig {
  bool enabled;
  char apiBase[128];
  char apiKey[192];
};

struct AiQuotaState {
  bool valid;
  bool busy;
  bool available;
  float totalBalance;
  float grantedBalance;
  float toppedUpBalance;
  char currency[8];
  char error[96];
  char updatedAt[8];
  uint32_t revision;
};

namespace AiQuota {

void begin();

bool config(AiQuotaConfig &out, bool includeKey = false);
bool save(const AiQuotaConfig &cfg);
bool state(AiQuotaState &out);

void requestRefresh();
void pollDue();
// Balance polling follows the device heartbeat through this setter. The module
// clamps it to 1 h .. 24 h so a short heartbeat never floods the API.
void setIntervalMs(uint32_t intervalMs);
uint32_t intervalMs();
uint32_t revision();

String configJson();
String stateJson();

}  // namespace AiQuota

#include "power_manager.h"

#include <Preferences.h>
#include <WiFi.h>
#include <driver/gpio.h>
#include <esp_rtc_time.h>
#include <esp_sleep.h>
#include <hal/usb_serial_jtag_ll.h>

#include "config_store.h"
#include "web_console.h"

namespace PowerManager {
namespace {

constexpr char kNamespace[] = "power";
constexpr uint32_t kDefaultLightIdleSeconds = 10UL * 60UL;
constexpr uint32_t kDefaultDeepIdleSeconds = 30UL * 60UL;
constexpr uint32_t kDefaultIntervalSeconds = 3UL * 60UL * 60UL;
constexpr uint32_t kMinLightIdleSeconds = 60UL;
constexpr uint32_t kMaxLightIdleSeconds = 12UL * 60UL * 60UL;
constexpr uint32_t kMinDeepIdleSeconds = 2UL * 60UL;
constexpr uint32_t kMaxDeepIdleSeconds = 48UL * 60UL * 60UL;
constexpr uint32_t kMinIntervalSeconds = 60UL;
constexpr uint32_t kMaxIntervalSeconds = 24UL * 60UL * 60UL;
constexpr uint32_t kTimerSettleMs = 30UL * 1000UL;
constexpr uint32_t kWebWakeGraceMs = 2000;
constexpr uint32_t kActivityGraceMs = 2000;
constexpr uint64_t kDeepWakeMask = (1ULL << 3);
// The fourth physical key (IO3 / page-next) is the only sleep wake key.
constexpr gpio_num_t kLightWakePin = GPIO_NUM_3;
constexpr gpio_int_type_t kLightWakeLevel = GPIO_INTR_HIGH_LEVEL;

constexpr gpio_num_t kButtonPins[] = {
    GPIO_NUM_0, GPIO_NUM_9, GPIO_NUM_46, GPIO_NUM_3};
// GPIO0 (BOOT) is active-low; the other three are active-high.
constexpr gpio_int_type_t kButtonWakeLevels[] = {
    GPIO_INTR_LOW_LEVEL, GPIO_INTR_HIGH_LEVEL,
    GPIO_INTR_HIGH_LEVEL, GPIO_INTR_HIGH_LEVEL};
constexpr size_t kButtonCount = sizeof(kButtonPins) / sizeof(kButtonPins[0]);

bool s_enabled = true;
uint32_t s_lightIdleSeconds = kDefaultLightIdleSeconds;
uint32_t s_deepIdleSeconds = kDefaultDeepIdleSeconds;
uint32_t s_intervalSeconds = kDefaultIntervalSeconds;
// The RTC counter keeps running through both light and deep sleep, so the idle
// clock stays correct even while the CPU is stopped.
RTC_DATA_ATTR uint64_t s_lastActivityRtcUs = 0;
uint32_t s_awakeUntilMs = 0;
esp_sleep_wakeup_cause_t s_wakeCause = ESP_SLEEP_WAKEUP_UNDEFINED;
esp_sleep_wakeup_cause_t s_lightWakeCause = ESP_SLEEP_WAKEUP_UNDEFINED;
bool s_timerRefresh = false;
uint32_t s_buttonWakes = 0;
uint32_t s_wifiWakes = 0;
uint32_t s_timerWakes = 0;
uint8_t s_lastButtonMask = 0;
uint8_t s_seenButtonMask = 0;

uint32_t clampLight(uint32_t seconds) {
  if (seconds < kMinLightIdleSeconds) return kMinLightIdleSeconds;
  if (seconds > kMaxLightIdleSeconds) return kMaxLightIdleSeconds;
  return seconds;
}

uint32_t clampDeep(uint32_t seconds) {
  if (seconds < kMinDeepIdleSeconds) return kMinDeepIdleSeconds;
  if (seconds > kMaxDeepIdleSeconds) return kMaxDeepIdleSeconds;
  return seconds;
}

uint32_t clampInterval(uint32_t seconds) {
  if (seconds < kMinIntervalSeconds) return kMinIntervalSeconds;
  if (seconds > kMaxIntervalSeconds) return kMaxIntervalSeconds;
  return seconds;
}

uint32_t currentIdleSeconds() {
  const uint64_t now = esp_rtc_get_time_us();
  if (s_lastActivityRtcUs == 0 || s_lastActivityRtcUs > now)
    s_lastActivityRtcUs = now;
  const uint64_t delta = now - s_lastActivityRtcUs;
  const uint64_t seconds = delta / 1000000ULL;
  return seconds > 0xFFFFFFFFULL ? 0xFFFFFFFFUL
                                 : static_cast<uint32_t>(seconds);
}

uint8_t pressedButtonMask() {
  uint8_t mask = 0;
  for (size_t i = 0; i < kButtonCount; ++i) {
    const int level = digitalRead(kButtonPins[i]);
    const bool pressed =
        kButtonWakeLevels[i] == GPIO_INTR_LOW_LEVEL ? level == LOW
                                                    : level == HIGH;
    if (pressed) mask |= static_cast<uint8_t>(1u << i);
  }
  return mask;
}

void load() {
  Preferences prefs;
  if (!prefs.begin(kNamespace, true)) return;
  s_enabled = prefs.getUChar("en", s_enabled ? 1 : 0) != 0;
  s_lightIdleSeconds = prefs.getUInt("light", s_lightIdleSeconds);
  s_deepIdleSeconds = prefs.getUInt("deep", s_deepIdleSeconds);
  s_intervalSeconds = prefs.getUInt("intv", s_intervalSeconds);
  prefs.end();
  s_lightIdleSeconds = clampLight(s_lightIdleSeconds);
  s_deepIdleSeconds = clampDeep(s_deepIdleSeconds);
  if (s_deepIdleSeconds <= s_lightIdleSeconds)
    s_deepIdleSeconds = s_lightIdleSeconds + 3600UL;
  s_intervalSeconds = clampInterval(s_intervalSeconds);
}

void save() {
  Preferences prefs;
  if (!prefs.begin(kNamespace, false)) return;
  prefs.putUChar("en", s_enabled ? 1 : 0);
  prefs.putUInt("light", s_lightIdleSeconds);
  prefs.putUInt("deep", s_deepIdleSeconds);
  prefs.putUInt("intv", s_intervalSeconds);
  prefs.end();
}

void enterDeepSleep() {
  if (!WebConsole::readyForSleep()) {
    s_awakeUntilMs = millis() + 1000;
    return;
  }
  Serial.printf("[power] deep sleep (idle %lu s), timer %lu s\n",
                static_cast<unsigned long>(currentIdleSeconds()),
                static_cast<unsigned long>(s_intervalSeconds));
  Serial.flush();
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  delay(100);
  usb_serial_jtag_ll_phy_enable_pad(false);
  esp_sleep_enable_ext1_wakeup(kDeepWakeMask, ESP_EXT1_WAKEUP_ANY_HIGH);
  esp_sleep_enable_timer_wakeup(
      static_cast<uint64_t>(s_intervalSeconds) * 1000000ULL);
  delay(20);
  esp_deep_sleep_start();
}

void enterLightSleep() {
  if (!WebConsole::readyForSleep()) {
    s_awakeUntilMs = millis() + 1000;
    return;
  }
  gpio_wakeup_enable(kLightWakePin, kLightWakeLevel);
  esp_sleep_enable_gpio_wakeup();
  const uint32_t idle = currentIdleSeconds();
  uint32_t sleepSeconds = s_intervalSeconds;
  if (idle < s_deepIdleSeconds) {
    const uint32_t toDeep = s_deepIdleSeconds - idle;
    if (toDeep < sleepSeconds) sleepSeconds = toDeep;
  }
  if (sleepSeconds < 1) sleepSeconds = 1;
  esp_sleep_enable_timer_wakeup(
      static_cast<uint64_t>(sleepSeconds) * 1000000ULL);
  Serial.printf("[power] light sleep (idle %lu s, timer %lu s)\n",
                static_cast<unsigned long>(idle),
                static_cast<unsigned long>(sleepSeconds));
  Serial.flush();
  usb_serial_jtag_ll_phy_enable_pad(false);
  const esp_err_t err = esp_light_sleep_start();
  usb_serial_jtag_ll_phy_enable_pad(true);
  s_lightWakeCause = esp_sleep_get_wakeup_cause();
  gpio_wakeup_disable(kLightWakePin);
  if (err != ESP_OK) {
    Serial.printf("[power] light sleep failed: %d\n", static_cast<int>(err));
    s_awakeUntilMs = millis() + 5000;
    return;
  }
  if (s_lightWakeCause == ESP_SLEEP_WAKEUP_TIMER) {
    ++s_timerWakes;
    s_timerRefresh = true;
    s_awakeUntilMs = millis() + kTimerSettleMs;
    Serial.println("[power] light timer wake");
  } else if (s_lightWakeCause == ESP_SLEEP_WAKEUP_GPIO) {
    ++s_buttonWakes;
    s_lastButtonMask = pressedButtonMask();
    s_seenButtonMask |= s_lastButtonMask;
    noteActivity();
    Serial.println("[power] light button wake");
  } else if (s_lightWakeCause == ESP_SLEEP_WAKEUP_WIFI) {
    ++s_wifiWakes;
    s_awakeUntilMs = millis() + kWebWakeGraceMs;
    Serial.println("[power] light Wi-Fi wake");
  } else {
    s_awakeUntilMs = millis() + kWebWakeGraceMs;
    Serial.printf("[power] light wake cause %d\n",
                  static_cast<int>(s_lightWakeCause));
  }
}

}  // namespace

void begin() {
  load();
  s_wakeCause = esp_sleep_get_wakeup_cause();
  setCpuFrequencyMhz(80);
  const uint64_t now = esp_rtc_get_time_us();
  if (s_lastActivityRtcUs == 0 || s_lastActivityRtcUs > now)
    s_lastActivityRtcUs = now;
  if (s_wakeCause == ESP_SLEEP_WAKEUP_EXT1) {
    noteActivity();
    Serial.println("[power] deep button wake");
  } else if (s_wakeCause == ESP_SLEEP_WAKEUP_TIMER) {
    s_awakeUntilMs = millis() + kTimerSettleMs;
    Serial.println("[power] timer wake");
  } else {
    noteActivity();
    Serial.printf("[power] power-on (cause %d)\n", static_cast<int>(s_wakeCause));
  }
  Serial.printf("[power] enabled=%d light=%lu s deep=%lu s interval=%lu s\n",
                s_enabled ? 1 : 0,
                static_cast<unsigned long>(s_lightIdleSeconds),
                static_cast<unsigned long>(s_deepIdleSeconds),
                static_cast<unsigned long>(s_intervalSeconds));
}

void loop() {
  if (!s_enabled) return;
  if (Config::get().ssid[0] == '\0') return;
  if (WebConsole::otaActive()) {
    s_awakeUntilMs = millis() + 5000;
    return;
  }
  if (!WebConsole::readyForSleep()) {
    s_awakeUntilMs = millis() + 1000;
    return;
  }
  if (static_cast<int32_t>(millis() - s_awakeUntilMs) < 0) return;

  const uint32_t idle = currentIdleSeconds();
  if (idle < s_lightIdleSeconds) return;
  if (idle >= s_deepIdleSeconds) {
    enterDeepSleep();
    return;
  }
  enterLightSleep();
}

void noteActivity() {
  s_lastActivityRtcUs = esp_rtc_get_time_us();
  s_awakeUntilMs = millis() + kActivityGraceMs;
}

bool enabled() { return s_enabled; }
uint32_t lightIdleSeconds() { return s_lightIdleSeconds; }
uint32_t deepIdleSeconds() { return s_deepIdleSeconds; }
uint32_t intervalSeconds() { return s_intervalSeconds; }
uint32_t idleSeconds() { return currentIdleSeconds(); }

uint32_t awakeRemainingSeconds() {
  if (!s_enabled) return 0;
  const uint32_t idle = currentIdleSeconds();
  if (idle >= s_lightIdleSeconds) return 0;
  return s_lightIdleSeconds - idle;
}

const char *stageText() {
  if (!s_enabled) return "关闭";
  const uint32_t idle = currentIdleSeconds();
  if (idle >= s_deepIdleSeconds) return "深睡";
  if (idle >= s_lightIdleSeconds) return "浅睡";
  return "常在线";
}

const char *wakeCauseText() {
  const esp_sleep_wakeup_cause_t cause =
      s_lightWakeCause != ESP_SLEEP_WAKEUP_UNDEFINED ? s_lightWakeCause
                                                     : s_wakeCause;
  switch (cause) {
    case ESP_SLEEP_WAKEUP_TIMER: return "定时唤醒";
    case ESP_SLEEP_WAKEUP_EXT1:
    case ESP_SLEEP_WAKEUP_GPIO: return "按键唤醒";
    case ESP_SLEEP_WAKEUP_WIFI: return "网页唤醒";
    default: return "上电启动";
  }
}

bool takeTimerRefresh() {
  const bool due = s_timerRefresh;
  s_timerRefresh = false;
  return due;
}

void setConfig(bool on, uint32_t nextLight, uint32_t nextDeep,
               uint32_t nextInterval) {
  s_enabled = on;
  s_lightIdleSeconds = clampLight(nextLight);
  s_deepIdleSeconds = clampDeep(nextDeep);
  if (s_deepIdleSeconds <= s_lightIdleSeconds)
    s_deepIdleSeconds = s_lightIdleSeconds + 3600UL;
  s_intervalSeconds = clampInterval(nextInterval);
  save();
  if (s_enabled) s_awakeUntilMs = millis() + kActivityGraceMs;
}

String statusJson() {
  String out = F("{\"enabled\":");
  out += s_enabled ? F("true") : F("false");
  out += F(",\"stage\":\"");
  out += stageText();
  out += F("\",\"lightIdleSeconds\":");
  out += static_cast<unsigned long>(s_lightIdleSeconds);
  out += F(",\"deepIdleSeconds\":");
  out += static_cast<unsigned long>(s_deepIdleSeconds);
  out += F(",\"intervalSeconds\":");
  out += static_cast<unsigned long>(s_intervalSeconds);
  out += F(",\"idleSeconds\":");
  out += static_cast<unsigned long>(currentIdleSeconds());
  out += F(",\"awakeRemainingSeconds\":");
  out += static_cast<unsigned long>(awakeRemainingSeconds());
  out += F(",\"wakeCause\":\"");
  out += wakeCauseText();
  out += F("\",\"buttonWakes\":");
  out += static_cast<unsigned long>(s_buttonWakes);
  out += F(",\"wifiWakes\":");
  out += static_cast<unsigned long>(s_wifiWakes);
  out += F(",\"timerWakes\":");
  out += static_cast<unsigned long>(s_timerWakes);
  out += F(",\"lastButtonMask\":");
  out += static_cast<unsigned>(s_lastButtonMask);
  out += F(",\"seenButtonMask\":");
  out += static_cast<unsigned>(s_seenButtonMask);
  out += '}';
  return out;
}

}  // namespace PowerManager
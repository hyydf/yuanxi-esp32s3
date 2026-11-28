#include "serial_bridge.h"

#include <WiFi.h>
#include <WiFiServer.h>

#include "config_store.h"
#include "power_manager.h"

namespace SerialBridge {
namespace {

constexpr uint8_t kUartRxPin = 44;
constexpr uint8_t kUartTxPin = 43;
constexpr uint32_t kAuthTimeoutMs = 120000;

enum class State : uint8_t { kIdle, kUser, kPassword, kBridge };

WiFiServer telnetServer(23);
WiFiClient client;
State state = State::kIdle;
String line;
uint32_t sessionStartedAt = 0;
uint32_t toUart = 0;
uint32_t fromUart = 0;

void closeSession() {
  if (client) client.stop();
  state = State::kIdle;
  line = "";
}

void beginSession() {
  state = State::kUser;
  line = "";
  sessionStartedAt = millis();
  client.print(F("\r\nYuanxi Telnet / UART bridge\r\n"));
  client.print(F("UART1: TX GPIO43, RX GPIO44, 3.3V TTL\r\nUsername: "));
}

void processLine() {
  line.trim();
  auto &cfg = Config::get();
  if (state == State::kUser) {
    if (line == cfg.adminUser) {
      state = State::kPassword;
      line = "";
      client.print(F("\r\nPassword: "));
    } else {
      client.print(F("\r\nAuthentication failed\r\n"));
      closeSession();
    }
    return;
  }
  if (state == State::kPassword) {
    if (line == cfg.adminPass) {
      state = State::kBridge;
      line = "";
      client.print(F("\r\nBridge active. Ctrl+] then close your telnet client to exit.\r\n"));
    } else {
      client.print(F("\r\nAuthentication failed\r\n"));
      closeSession();
    }
  }
}

}  // namespace

void begin() {
  Serial1.begin(Config::get().serialBaud, SERIAL_8N1, kUartRxPin, kUartTxPin);
  telnetServer.begin();
  telnetServer.setNoDelay(true);
  Serial.printf("[uart] telnet :23 <-> UART1 TX=%u RX=%u @ %lu baud\n",
                kUartTxPin, kUartRxPin,
                static_cast<unsigned long>(Config::get().serialBaud));
}

void setBaud(uint32_t baud) {
  Serial1.end();
  Serial1.begin(baud, SERIAL_8N1, kUartRxPin, kUartTxPin);
}

void loop() {
  if (!client || !client.connected()) {
    if (client) closeSession();
    if (WiFi.status() == WL_CONNECTED) {
      client = telnetServer.accept();
      if (client) {
        client.setNoDelay(true);
        beginSession();
        PowerManager::noteActivity();
      }
    }
    return;
  }

  // An open telnet session must not be cut off by the deep-sleep timer.
  PowerManager::noteActivity();

  if (state != State::kBridge && millis() - sessionStartedAt >= kAuthTimeoutMs) {
    client.print(F("\r\nAuthentication timeout\r\n"));
    closeSession();
    return;
  }

  while (client.available()) {
    int value = client.read();
    if (value < 0) break;
    uint8_t ch = static_cast<uint8_t>(value);
    if (ch == 255) {  // Telnet IAC: consume option byte and ignore negotiation.
      if (client.available()) client.read();
      continue;
    }
    if (state == State::kBridge) {
      Serial1.write(ch);
      toUart++;
      continue;
    }
    if (ch == '\r') continue;
    if (ch == '\n') {
      processLine();
      continue;
    }
    if (ch == 8 || ch == 127) {
      if (line.length()) line.remove(line.length() - 1);
      continue;
    }
    if (line.length() < 64) {
      line += static_cast<char>(ch);
      if (state == State::kUser) client.write(ch);
    }
  }

  if (state == State::kBridge) {
    while (Serial1.available()) {
      const uint8_t ch = static_cast<uint8_t>(Serial1.read());
      client.write(ch);
      fromUart++;
    }
  }
}

bool listening() { return true; }
bool connected() { return client && client.connected() && state == State::kBridge; }

const char *stateText() {
  if (connected()) return "串口桥已连接";
  if (client && client.connected()) return "等待认证";
  return "监听 :23";
}

uint32_t bytesToUart() { return toUart; }
uint32_t bytesFromUart() { return fromUart; }

}  // namespace SerialBridge

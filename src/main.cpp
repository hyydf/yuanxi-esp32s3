#include <Arduino.h>
#include <WiFi.h>
#include <driver/usb_serial_jtag.h>

#include "buttons.h"
#include "ai_quota.h"
#include "battery_monitor.h"
#include "config_store.h"
#include "display.h"
#include "media_store.h"
#include "mqtt_bridge.h"
#include "net_monitor.h"
#include "power_manager.h"
#include "serial_bridge.h"
#include "ui.h"
#include "version.h"
#include "weather.h"
#include "web_console.h"

// The prebuilt Arduino framework pins the ESP console to UART0, and this board
// does not break those pins out, so logging goes straight to the USB
// Serial/JTAG peripheral instead.
static void up(const char *format, ...) {
  char buf[192];
  va_list args;
  va_start(args, format);
  vsnprintf(buf, sizeof(buf), format, args);
  va_end(args);
  usb_serial_jtag_write_bytes(buf, strlen(buf), portMAX_DELAY);
}

void setup() {
  usb_serial_jtag_driver_config_t usbCfg = {};
  usbCfg.tx_buffer_size = 1024;
  usbCfg.rx_buffer_size = 256;
  usb_serial_jtag_driver_install(&usbCfg);

  up("\r\n==============================\r\n");
  up(" Yuanxi %s\r\n", YUANXI_VERSION_SHORT);
  up(" software: 会咬鸢的风 (hyydf)\r\n");
  up(" display: 4.2-inch four-colour panel\r\n");
  up(" hardware: MiaooAim ESP32-S3 platform\r\n");
  up("==============================\r\n");
  up("chip  : %s rev %d\r\n", ESP.getChipModel(), ESP.getChipRevision());
  up("flash : %lu MB\r\n", static_cast<unsigned long>(ESP.getFlashChipSize() / (1024 * 1024)));
  up("psram : %lu KB\r\n", static_cast<unsigned long>(ESP.getPsramSize() / 1024));

  Config::begin();
  PowerManager::begin();
  AiQuota::begin();
  BatteryMonitor::begin();
  MediaStore::begin();
  MqttBridge::begin();
  Weather::begin();
  Monitor::begin();
  Buttons::begin();

  // Bring up Wi-Fi and HTTP first so diagnostics remain reachable even when
  // the panel BUSY line is stuck or the FPC is not responding.
  WebConsole::begin();
  // WiFi() must initialise lwIP before a NetworkServer socket is created.
  SerialBridge::begin();
  up("web   : started\r\n");

  const bool panelUp = Display::begin();
  up("panel : %s\r\n", panelUp ? "ready" : "FAILED");
  WebConsole::setDisplayReady(panelUp);
  WebConsole::renderActive();
  up("boot  : complete\r\n");
}

void loop() {
  WebConsole::loop();
  Monitor::loop();
  MqttBridge::loop();
  SerialBridge::loop();
  BatteryMonitor::loop();

  static uint32_t last = 0;
  if (millis() - last >= 30000) {
    last = millis();
    const bool sta = WiFi.status() == WL_CONNECTED;
    up("[net] sta=%d ssid=%s ip=%s ap=%s heap=%lu\r\n",
       static_cast<int>(sta),
       sta ? WiFi.SSID().c_str() : "-",
       sta ? WiFi.localIP().toString().c_str() : "-",
       WiFi.softAPIP().toString().c_str(),
       static_cast<unsigned long>(ESP.getFreeHeap()));
  }

  if (PowerManager::takeTimerRefresh()) WebConsole::powerRefresh();
  PowerManager::loop();
  delay(2);
}

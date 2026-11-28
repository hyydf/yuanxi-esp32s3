#pragma once

#include <Arduino.h>

namespace MqttBridge {

void begin();
void loop();
void requestPublish();
void disconnect();

bool connected();
int state();
const char *stateText();
uint32_t publishedCount();

}  // namespace MqttBridge

#pragma once

#include <Arduino.h>

namespace SerialBridge {

void begin();
void loop();
void setBaud(uint32_t baud);

bool listening();
bool connected();
const char *stateText();
uint32_t bytesToUart();
uint32_t bytesFromUart();

}  // namespace SerialBridge

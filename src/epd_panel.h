#pragma once

#include <Arduino.h>

// SSD1619 4.2" 400x300 panel wiring, taken from the vendor driver
// (epd_stub.c: PIN_EPD_*). The same lines are used by the external driver
// board and by the onboard 24-pin FPC variant.
constexpr int8_t EPD_PIN_SCK  = 4;
constexpr int8_t EPD_PIN_MOSI = 5;
constexpr int8_t EPD_PIN_DC   = 7;
constexpr int8_t EPD_PIN_CS   = 15;
constexpr int8_t EPD_PIN_RST  = 6;
constexpr int8_t EPD_PIN_BUSY = 16;

constexpr uint16_t EPD_WIDTH  = 400;
constexpr uint16_t EPD_HEIGHT = 300;

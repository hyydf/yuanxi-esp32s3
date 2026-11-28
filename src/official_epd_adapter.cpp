#include <Arduino.h>

extern "C" {
#include "epd.h"
}

#include "canvas.h"
#include "display.h"
#include "epd_panel.h"
#include "official_epd_adapter.h"

namespace OfficialEpd {
namespace {

uint8_t blackPlane[Canvas::kPlaneBytes];
uint8_t redPlane[Canvas::kPlaneBytes];
uint8_t yellowPlane[Canvas::kPlaneBytes];
bool ready = false;

}  // namespace

bool begin() {
  epd_panel_t ignored = EPD_PANEL_42_BWR;
  int savedBusy = 0;
  (void)epd_get_saved_panel_config(&ignored, &savedBusy);
  if (epd_save_panel_config(EPD_PANEL_REF_JD79668_42_BWRY, 1) != ESP_OK) return false;
  ready = epd_init() == ESP_OK;
  return ready;
}

bool flush(Canvas &canvas) {
  if (!ready) return false;
  canvas.exportTo(blackPlane, redPlane, yellowPlane);
  fb_t framebuffer = {};
  framebuffer.black = blackPlane;
  framebuffer.red = redPlane;
  framebuffer.yellow = yellowPlane;
  framebuffer.width = Canvas::W;
  framebuffer.height = Canvas::H;
  framebuffer.row_bytes = Canvas::stride();
  framebuffer.plane_bytes = Canvas::kPlaneBytes;
  return epd_display_from_buffer_mode(&framebuffer, EPD_REFRESH_FULL) == ESP_OK;
}

bool isReady() { return ready; }

}  // namespace OfficialEpd

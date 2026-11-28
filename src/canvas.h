#pragma once

#include <Arduino.h>

extern "C" {
#include "fb_render.h"
}

// Logical text sizes used by the application pages. Rendering uses the
// upstream fb_render/ft_utf8 component and its bundled font assets.
enum : uint8_t { FONT_12, FONT_16, FONT_20, FONT_48, FONT_COUNT };

// 1-bit monochrome plane plus independent red and yellow selector planes.
class Canvas {
 public:
  static constexpr uint16_t W = 400;
  static constexpr uint16_t H = 300;
  static constexpr uint16_t kStride = (W + 7) / 8;
  static constexpr uint32_t kPlaneBytes = static_cast<uint32_t>(kStride) * H;

  void clear(bool white = true);

  void pixel(int16_t x, int16_t y, bool ink = true);
  void pixelRed(int16_t x, int16_t y);
  void pixelYellow(int16_t x, int16_t y);
  bool pixelAt(int16_t x, int16_t y) const;

  void hLine(int16_t x, int16_t y, int16_t w, bool ink = true);
  void vLine(int16_t x, int16_t y, int16_t h, bool ink = true);
  void line(int16_t x0, int16_t y0, int16_t x1, int16_t y1, bool ink = true);
  void rect(int16_t x, int16_t y, int16_t w, int16_t h, bool ink = true);
  void rectRed(int16_t x, int16_t y, int16_t w, int16_t h);
  void rectYellow(int16_t x, int16_t y, int16_t w, int16_t h);
  void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, bool ink = true);
  void fillRectRed(int16_t x, int16_t y, int16_t w, int16_t h);
  void fillRectYellow(int16_t x, int16_t y, int16_t w, int16_t h);
  void roundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, bool ink = true);
  void fillRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, bool ink = true);
  void invertRect(int16_t x, int16_t y, int16_t w, int16_t h);
  void drawBitmap(int16_t x, int16_t y, int16_t w, int16_t h,
                  const uint8_t *data, fb_color_t color);

  // Text helpers. All coordinates are top-left of the text box.
  uint16_t textWidth(uint8_t font, const char *utf8) const;
  int16_t textHeight(uint8_t font) const;
  int16_t drawText(uint8_t font, int16_t x, int16_t y, const char *utf8, bool ink = true);
  // Half-size crisp glyphs for compact side hints.
  int16_t drawTextSmall(int16_t x, int16_t y, const char *utf8, bool ink = true);
  int16_t drawTextSmallRed(int16_t x, int16_t y, const char *utf8);
  int16_t drawTextRed(uint8_t font, int16_t x, int16_t y, const char *utf8);
  int16_t drawTextYellow(uint8_t font, int16_t x, int16_t y, const char *utf8);
  int16_t drawTextRight(uint8_t font, int16_t right, int16_t y, const char *utf8, bool ink = true);
  int16_t drawTextCenter(uint8_t font, int16_t cx, int16_t y, const char *utf8, bool ink = true);
  // Draws a single line, truncating with an ellipsis when it overflows maxW.
  void drawTextEllipsis(uint8_t font, int16_t x, int16_t y, int16_t maxW, const char *utf8, bool ink = true);

  const uint8_t *monoPlane() const { return mono_; }
  const uint8_t *redPlane() const { return red_; }
  const uint8_t *yellowPlane() const { return yellow_; }

  // Build the black/red/yellow planes consumed by the JD79668 driver adapter.
  void exportTo(uint8_t *blackPlane, uint8_t *redPlane, uint8_t *yellowPlane) const;

  static uint16_t stride() { return kStride; }
  static uint32_t planeBytes() { return kPlaneBytes; }

 private:
  uint8_t mono_[kPlaneBytes] = {};
  uint8_t red_[kPlaneBytes] = {};
  uint8_t yellow_[kPlaneBytes] = {};
};

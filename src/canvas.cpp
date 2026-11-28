#include "canvas.h"

#include <string.h>

extern "C" {
#include "ui_crisp_font.h"
}

namespace {

int fontPixels(uint8_t font) {
  switch (font) {
    case FONT_48: return 48;
    case FONT_12:
    case FONT_16:
    case FONT_20:
    default: return 16;
  }
}

fb_color_t textColor(bool ink) {
  return ink ? COLOR_BLACK : COLOR_WHITE;
}

size_t previousUtf8Start(const char *text, size_t end) {
  if (end == 0) return 0;
  --end;
  while (end > 0 && (static_cast<uint8_t>(text[end]) & 0xC0) == 0x80) --end;
  return end;
}

}  // namespace

void Canvas::clear(bool white) {
  memset(mono_, white ? 0xFF : 0x00, sizeof(mono_));
  memset(red_, 0x00, sizeof(red_));
  memset(yellow_, 0x00, sizeof(yellow_));
}

void Canvas::pixel(int16_t x, int16_t y, bool ink) {
  if (x < 0 || x >= W || y < 0 || y >= H) return;
  const uint16_t s = stride();
  const uint32_t off = static_cast<uint32_t>(y) * s + (x >> 3);
  uint8_t *p = &mono_[off];
  uint8_t *r = &red_[off];
  uint8_t *yy = &yellow_[off];
  const uint8_t mask = static_cast<uint8_t>(0x80 >> (x & 7));
  if (ink) {
    *p &= static_cast<uint8_t>(~mask);
    *r &= static_cast<uint8_t>(~mask);
    *yy &= static_cast<uint8_t>(~mask);
  } else {
    *p |= mask;
    *r &= static_cast<uint8_t>(~mask);
    *yy &= static_cast<uint8_t>(~mask);
  }
}

void Canvas::pixelRed(int16_t x, int16_t y) {
  if (x < 0 || x >= W || y < 0 || y >= H) return;
  const uint16_t s = stride();
  const uint32_t off = static_cast<uint32_t>(y) * s + (x >> 3);
  const uint8_t mask = static_cast<uint8_t>(0x80 >> (x & 7));
  mono_[off] &= static_cast<uint8_t>(~mask);
  red_[off] |= mask;
  yellow_[off] &= static_cast<uint8_t>(~mask);
}

void Canvas::pixelYellow(int16_t x, int16_t y) {
  if (x < 0 || x >= W || y < 0 || y >= H) return;
  const uint16_t s = stride();
  const uint32_t off = static_cast<uint32_t>(y) * s + (x >> 3);
  const uint8_t mask = static_cast<uint8_t>(0x80 >> (x & 7));
  mono_[off] &= static_cast<uint8_t>(~mask);
  red_[off] &= static_cast<uint8_t>(~mask);
  yellow_[off] |= mask;
}

bool Canvas::pixelAt(int16_t x, int16_t y) const {
  if (x < 0 || x >= W || y < 0 || y >= H) return false;
  const uint16_t s = stride();
  return (mono_[static_cast<uint32_t>(y) * s + (x >> 3)] & (0x80 >> (x & 7))) != 0;
}

void Canvas::hLine(int16_t x, int16_t y, int16_t w, bool ink) {
  if (y < 0 || y >= H) return;
  if (w < 0) {
    x += w;
    w = -w;
  }
  if (x < 0) {
    w += x;
    x = 0;
  }
  if (x + w > W) w = W - x;
  for (int16_t i = 0; i < w; ++i) pixel(x + i, y, ink);
}

void Canvas::vLine(int16_t x, int16_t y, int16_t h, bool ink) {
  if (x < 0 || x >= W) return;
  if (h < 0) {
    y += h;
    h = -h;
  }
  if (y < 0) {
    h += y;
    y = 0;
  }
  if (y + h > H) h = H - y;
  for (int16_t i = 0; i < h; ++i) pixel(x, y + i, ink);
}

void Canvas::line(int16_t x0, int16_t y0, int16_t x1, int16_t y1, bool ink) {
  int16_t dx = static_cast<int16_t>(abs(x1 - x0));
  int16_t sx = x0 < x1 ? 1 : -1;
  int16_t dy = static_cast<int16_t>(-abs(y1 - y0));
  int16_t sy = y0 < y1 ? 1 : -1;
  int16_t err = static_cast<int16_t>(dx + dy);
  for (;;) {
    pixel(x0, y0, ink);
    if (x0 == x1 && y0 == y1) break;
    int16_t e2 = static_cast<int16_t>(err * 2);
    if (e2 >= dy) {
      err = static_cast<int16_t>(err + dy);
      x0 = static_cast<int16_t>(x0 + sx);
    }
    if (e2 <= dx) {
      err = static_cast<int16_t>(err + dx);
      y0 = static_cast<int16_t>(y0 + sy);
    }
  }
}

void Canvas::rect(int16_t x, int16_t y, int16_t w, int16_t h, bool ink) {
  if (w <= 0 || h <= 0) return;
  hLine(x, y, w, ink);
  hLine(x, static_cast<int16_t>(y + h - 1), w, ink);
  vLine(x, y, h, ink);
  vLine(static_cast<int16_t>(x + w - 1), y, h, ink);
}

void Canvas::rectRed(int16_t x, int16_t y, int16_t w, int16_t h) {
  if (w <= 0 || h <= 0) return;
  for (int16_t i = 0; i < w; ++i) {
    pixelRed(x + i, y);
    pixelRed(x + i, static_cast<int16_t>(y + h - 1));
  }
  for (int16_t i = 0; i < h; ++i) {
    pixelRed(x, y + i);
    pixelRed(static_cast<int16_t>(x + w - 1), y + i);
  }
}

void Canvas::rectYellow(int16_t x, int16_t y, int16_t w, int16_t h) {
  if (w <= 0 || h <= 0) return;
  for (int16_t i = 0; i < w; ++i) {
    pixelYellow(x + i, y);
    pixelYellow(x + i, static_cast<int16_t>(y + h - 1));
  }
  for (int16_t i = 0; i < h; ++i) {
    pixelYellow(x, y + i);
    pixelYellow(static_cast<int16_t>(x + w - 1), y + i);
  }
}

void Canvas::fillRect(int16_t x, int16_t y, int16_t w, int16_t h, bool ink) {
  if (w <= 0 || h <= 0) return;
  for (int16_t i = 0; i < h; ++i) hLine(x, y + i, w, ink);
}

void Canvas::fillRectRed(int16_t x, int16_t y, int16_t w, int16_t h) {
  if (w <= 0 || h <= 0) return;
  for (int16_t row = 0; row < h; ++row) {
    for (int16_t col = 0; col < w; ++col) pixelRed(x + col, y + row);
  }
}

void Canvas::fillRectYellow(int16_t x, int16_t y, int16_t w, int16_t h) {
  if (w <= 0 || h <= 0) return;
  for (int16_t row = 0; row < h; ++row) {
    for (int16_t col = 0; col < w; ++col) pixelYellow(x + col, y + row);
  }
}

void Canvas::roundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, bool ink) {
  if (w <= 0 || h <= 0) return;
  if (r <= 0) {
    rect(x, y, w, h, ink);
    return;
  }
  if (r * 2 > w) r = w / 2;
  if (r * 2 > h) r = h / 2;
  hLine(static_cast<int16_t>(x + r), y, static_cast<int16_t>(w - 2 * r), ink);
  hLine(static_cast<int16_t>(x + r), static_cast<int16_t>(y + h - 1), static_cast<int16_t>(w - 2 * r), ink);
  vLine(x, static_cast<int16_t>(y + r), static_cast<int16_t>(h - 2 * r), ink);
  vLine(static_cast<int16_t>(x + w - 1), static_cast<int16_t>(y + r), static_cast<int16_t>(h - 2 * r), ink);
  // corner arcs
  int16_t cx[4] = {static_cast<int16_t>(x + r), static_cast<int16_t>(x + w - 1 - r),
                   static_cast<int16_t>(x + w - 1 - r), static_cast<int16_t>(x + r)};
  int16_t cy[4] = {static_cast<int16_t>(y + r), static_cast<int16_t>(y + r),
                   static_cast<int16_t>(y + h - 1 - r), static_cast<int16_t>(y + h - 1 - r)};
  for (int16_t dy = -r; dy <= r; ++dy) {
    int16_t dx = static_cast<int16_t>(sqrt(static_cast<double>(r) * r - static_cast<double>(dy) * dy));
    pixel(static_cast<int16_t>(cx[0] - dx), static_cast<int16_t>(cy[0] + dy), ink);
    pixel(static_cast<int16_t>(cx[1] + dx), static_cast<int16_t>(cy[1] + dy), ink);
    pixel(static_cast<int16_t>(cx[2] + dx), static_cast<int16_t>(cy[2] + dy), ink);
    pixel(static_cast<int16_t>(cx[3] - dx), static_cast<int16_t>(cy[3] + dy), ink);
  }
}

void Canvas::fillRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, bool ink) {
  if (w <= 0 || h <= 0) return;
  if (r <= 0) {
    fillRect(x, y, w, h, ink);
    return;
  }
  if (r * 2 > w) r = w / 2;
  if (r * 2 > h) r = h / 2;
  fillRect(static_cast<int16_t>(x + r), y, static_cast<int16_t>(w - 2 * r), h, ink);
  for (int16_t dy = -r; dy <= r; ++dy) {
    int16_t dx = static_cast<int16_t>(sqrt(static_cast<double>(r) * r - static_cast<double>(dy) * dy));
    hLine(static_cast<int16_t>(x + r - dx), static_cast<int16_t>(y + r + dy), static_cast<int16_t>(dx * 2), ink);
    hLine(static_cast<int16_t>(x + w - r - dx), static_cast<int16_t>(y + r + dy), static_cast<int16_t>(dx * 2), ink);
  }
}

void Canvas::invertRect(int16_t x, int16_t y, int16_t w, int16_t h) {
  if (w <= 0 || h <= 0) return;
  for (int16_t row = 0; row < h; ++row) {
    for (int16_t col = 0; col < w; ++col) {
      int16_t px = static_cast<int16_t>(x + col);
      int16_t py = static_cast<int16_t>(y + row);
      if (px < 0 || px >= W || py < 0 || py >= H) continue;
      bool v = pixelAt(px, py);
      pixel(px, py, !v);
    }
  }
}

int16_t Canvas::textHeight(uint8_t font) const {
  return static_cast<int16_t>(fontPixels(font));
}

uint16_t Canvas::textWidth(uint8_t font, const char *utf8) const {
  if (!utf8) return 0;
  const int px = fontPixels(font);
  const int width = px < 24 ? ui_crisp_font_width(utf8, 1)
                            : fb_utf8_px_width(utf8, px);
  return static_cast<uint16_t>(width > 4096 ? 4096 : width);
}

int16_t Canvas::drawText(uint8_t font, int16_t x, int16_t y, const char *utf8, bool ink) {
  if (!utf8) return x;
  fb_t view = {};
  view.black = mono_;
  view.red = red_;
  view.yellow = yellow_;
  view.width = W;
  view.height = H;
  view.row_bytes = kStride;
  view.plane_bytes = kPlaneBytes;
  const int px = fontPixels(font);
  const int width = px < 24
      ? ui_crisp_font_draw(&view, x, y, utf8, textColor(ink), 1)
      : fb_utf8_px(&view, x, y, utf8, textColor(ink), px);
  return static_cast<int16_t>(x + width);
}

int16_t Canvas::drawTextSmall(int16_t x, int16_t y, const char *utf8, bool ink) {
  if (!utf8) return x;
  fb_t view = {};
  view.black = mono_;
  view.red = red_;
  view.yellow = yellow_;
  view.width = W;
  view.height = H;
  view.row_bytes = kStride;
  view.plane_bytes = kPlaneBytes;
  const int width = ui_crisp_font_draw_12(&view, x, y, utf8, textColor(ink));
  return static_cast<int16_t>(x + width);
}

int16_t Canvas::drawTextSmallRed(int16_t x, int16_t y, const char *utf8) {
  if (!utf8) return x;
  fb_t view = {};
  view.black = mono_;
  view.red = red_;
  view.yellow = yellow_;
  view.width = W;
  view.height = H;
  view.row_bytes = kStride;
  view.plane_bytes = kPlaneBytes;
  const int width = ui_crisp_font_draw_12(&view, x, y, utf8, COLOR_RED);
  return static_cast<int16_t>(x + width);
}

int16_t Canvas::drawTextRed(uint8_t font, int16_t x, int16_t y, const char *utf8) {
  if (!utf8) return x;
  fb_t view = {};
  view.black = mono_;
  view.red = red_;
  view.yellow = yellow_;
  view.width = W;
  view.height = H;
  view.row_bytes = kStride;
  view.plane_bytes = kPlaneBytes;
  const int px = fontPixels(font);
  const int width = px < 24
      ? ui_crisp_font_draw(&view, x, y, utf8, COLOR_RED, 1)
      : fb_utf8_px(&view, x, y, utf8, COLOR_RED, px);
  return static_cast<int16_t>(x + width);
}

int16_t Canvas::drawTextYellow(uint8_t font, int16_t x, int16_t y, const char *utf8) {
  if (!utf8) return x;
  fb_t view = {};
  view.black = mono_;
  view.red = red_;
  view.yellow = yellow_;
  view.width = W;
  view.height = H;
  view.row_bytes = kStride;
  view.plane_bytes = kPlaneBytes;
  const int px = fontPixels(font);
  const int width = px < 24
      ? ui_crisp_font_draw(&view, x, y, utf8, COLOR_YELLOW, 1)
      : fb_utf8_px(&view, x, y, utf8, COLOR_YELLOW, px);
  return static_cast<int16_t>(x + width);
}

int16_t Canvas::drawTextRight(uint8_t font, int16_t right, int16_t y, const char *utf8, bool ink) {
  const uint16_t w = textWidth(font, utf8);
  return drawText(font, static_cast<int16_t>(right - w), y, utf8, ink);
}

int16_t Canvas::drawTextCenter(uint8_t font, int16_t cx, int16_t y, const char *utf8, bool ink) {
  const uint16_t w = textWidth(font, utf8);
  return drawText(font, static_cast<int16_t>(cx - w / 2), y, utf8, ink);
}

void Canvas::drawTextEllipsis(uint8_t font, int16_t x, int16_t y, int16_t maxW, const char *utf8, bool ink) {
  if (!utf8 || maxW <= 0) return;
  if (textWidth(font, utf8) <= static_cast<uint16_t>(maxW)) {
    drawText(font, x, y, utf8, ink);
    return;
  }
  char clipped[256];
  size_t length = strlen(utf8);
  if (length >= sizeof(clipped) - 4) length = sizeof(clipped) - 4;
  memcpy(clipped, utf8, length);
  clipped[length] = '\0';
  while (length > 0 &&
         textWidth(font, clipped) + textWidth(font, "...") >
             static_cast<uint16_t>(maxW)) {
    length = previousUtf8Start(clipped, length);
    clipped[length] = '\0';
  }
  strncat(clipped, "...", sizeof(clipped) - strlen(clipped) - 1);
  drawText(font, x, y, clipped, ink);
}

void Canvas::drawBitmap(int16_t x, int16_t y, int16_t w, int16_t h,
                        const uint8_t *data, fb_color_t color) {
  if (!data || w <= 0 || h <= 0) return;
  fb_t view = {};
  view.black = mono_;
  view.red = red_;
  view.yellow = yellow_;
  view.width = W;
  view.height = H;
  view.row_bytes = kStride;
  view.plane_bytes = kPlaneBytes;
  fb_bitmap(&view, x, y, w, h, data, color);
}

void Canvas::exportTo(uint8_t *blackPlane, uint8_t *redPlane, uint8_t *yellowPlane) const {
  const uint32_t bytes = planeBytes();
  // Official framebuffer convention: black plane bit 1 means paper, 0 means
  // black; colour selectors are independent one-bit planes.
  for (uint32_t i = 0; i < bytes; ++i) {
    const uint8_t red = red_[i];
    const uint8_t yellow = yellow_[i];
    blackPlane[i] = static_cast<uint8_t>(mono_[i] | red | yellow);
    redPlane[i] = red;
    if (yellowPlane) yellowPlane[i] = yellow;
  }
}

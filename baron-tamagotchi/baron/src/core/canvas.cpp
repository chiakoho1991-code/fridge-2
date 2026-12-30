#include "canvas.h"

#include <math.h>

#include <algorithm>

namespace baron {

// 讀一個 UTF-8 字並前進；只支援三位元組以內（中文夠用），壞掉的位元組當成 0xFFFD。
static uint16_t nextCode(const char*& p) {
  const uint8_t a = static_cast<uint8_t>(*p++);
  if (a < 0x80) return a;
  const int more = (a & 0xE0) == 0xC0 ? 1 : (a & 0xF0) == 0xE0 ? 2 : 0;
  if (!more) return 0xFFFD;
  uint32_t v = a & (more == 1 ? 0x1F : 0x0F);
  for (int i = 0; i < more; i++) {
    const uint8_t b = static_cast<uint8_t>(*p);
    if ((b & 0xC0) != 0x80) return 0xFFFD;  // 字串提早結束也停在這裡
    v = v << 6 | (b & 0x3F);
    p++;
  }
  return static_cast<uint16_t>(v);
}

static int advance(uint16_t code) { return code < 0x80 ? 7 : kGlyphSize; }

static const Glyph* findGlyph(uint16_t code) {
  const Glyph* end = kGlyphs + kGlyphCount;
  const Glyph* g = std::lower_bound(kGlyphs, end, code, [](const Glyph& a, uint16_t c) { return a.code < c; });
  return g != end && g->code == code ? g : nullptr;
}

void Canvas::rect(int x, int y, int w, int h, uint16_t c) {
  const int x0 = std::max(0, x), x1 = std::min(kScreenW, x + w);
  const int y0 = std::max(0, y), y1 = std::min(kScreenH, y + h);
  if (x0 >= x1) return;
  for (int yy = y0; yy < y1; yy++) std::fill(px_ + yy * kScreenW + x0, px_ + yy * kScreenW + x1, c);
}

void Canvas::roundRect(const Rect& r, int radius, uint16_t c) {
  for (int i = 0; i < r.h; i++) {
    const int fromEdge = std::min(i, r.h - 1 - i);
    int inset = 0;
    if (fromEdge < radius) {
      const float d = radius - fromEdge - 0.5f;
      inset = static_cast<int>(lroundf(radius - sqrtf(radius * radius - d * d)));
    }
    rect(r.x + inset, r.y + i, r.w - 2 * inset, 1, c);
  }
}

void Canvas::sprite(const Sprite& s, int frame, int x, int y, int scale) {
  if (frame < 0 || frame >= s.frames) return;
  const uint8_t* p = s.pixels + static_cast<size_t>(frame) * s.w * s.h;
  for (int j = 0; j < s.h; j++)
    for (int i = 0; i < s.w; i++, p++)
      if (*p) rect(x + i * scale, y + j * scale, scale, scale, s.palette[*p]);
}

bool Canvas::text(const char* str, int x, int y, int scale, uint16_t c) {
  bool all = true;
  while (*str) {
    const uint16_t code = nextCode(str);
    if (const Glyph* g = findGlyph(code)) {
      for (int j = 0; j < kGlyphSize; j++)
        for (int i = 0; i < kGlyphSize; i++)
          if (g->rows[j] >> (kGlyphSize - 1 - i) & 1) rect(x + i * scale, y + j * scale, scale, scale, c);
    } else if (code != ' ') {
      all = false;
    }
    x += advance(code) * scale;
  }
  return all;
}

int Canvas::textWidth(const char* str, int scale) {
  int w = 0;
  while (*str) w += advance(nextCode(str));
  return w * scale;
}

}  // namespace baron

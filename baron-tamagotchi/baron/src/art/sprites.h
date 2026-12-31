// sprites.h：圖和字的格式。資料由 tools/make_art.py 與 tools/make_font.py 產生。
#pragma once

#include <stddef.h>
#include <stdint.h>

namespace baron {

struct Sprite {
  uint8_t w, h;
  uint8_t frames;
  uint16_t frameMs;         // 不是動畫的圖為 0
  const uint16_t* palette;  // RGB565；第 0 色是透明
  const uint8_t* pixels;    // 每像素一個色號，影格依序排列
};

extern const Sprite kIdle, kEat, kPet, kHappy, kHungry, kSleep, kCookieIcon, kHeartIcon;
extern const Sprite kBgDay, kBgNight, kBgClock, kMeterFood, kMeterLove, kPlate;
extern const Sprite kPlus, kMinus, kSmall;  // 兩格：一般、按下

constexpr int kGlyphSize = 12;
struct Glyph {
  uint16_t code;               // Unicode
  uint16_t rows[kGlyphSize];   // 每列 12 個點，最左邊是 bit 11
};
extern const Glyph kGlyphs[];  // 依 code 排序
extern const size_t kGlyphCount;

}  // namespace baron

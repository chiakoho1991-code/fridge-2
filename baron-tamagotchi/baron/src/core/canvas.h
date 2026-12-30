// canvas.h：畫進 240×280 的 RGB565 畫面。所有圖形都會裁切在畫面內。
#pragma once

#include <stdint.h>

#include "../art/sprites.h"
#include "layout.h"

namespace baron {

constexpr uint16_t rgb(uint32_t c) {
  return static_cast<uint16_t>(((c >> 19 & 0x1F) << 11) | ((c >> 10 & 0x3F) << 5) | (c >> 3 & 0x1F));
}

class Canvas {
 public:
  explicit Canvas(uint16_t* px) : px_(px) {}

  void rect(int x, int y, int w, int h, uint16_t c);
  void roundRect(const Rect& r, int radius, uint16_t c);
  void sprite(const Sprite& s, int frame, int x, int y, int scale);
  // UTF-8 文字，x、y 是左上角；中文寬 12，數字和空白寬 7。字型裡沒有的字會空一格，並回傳 false。
  bool text(const char* str, int x, int y, int scale, uint16_t c);
  static int textWidth(const char* str, int scale);

 private:
  uint16_t* px_;
};

}  // namespace baron

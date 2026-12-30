// layout.h：240×280 畫面的位置，畫圖和觸控共用同一份。
#pragma once

namespace baron {

constexpr int kScreenW = 240, kScreenH = 280;

struct Rect {
  int x, y, w, h;
  constexpr bool has(int px, int py) const { return px >= x && px < x + w && py >= y && py < y + h; }
};

constexpr int kCatScale = 2;
constexpr int kCatX = 48, kCatY = 74;           // 72×72 的圖放大兩倍
constexpr Rect kCatArea{36, 70, 168, 146};      // 可以摸的範圍
constexpr Rect kFeedButton{44, 228, 152, 38};   // 畫出來的按鈕
constexpr Rect kFeedTouch{28, 220, 184, 60};    // 按得到的範圍，比按鈕大一圈

}  // namespace baron

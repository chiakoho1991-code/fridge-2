// layout.h：240×280 畫面的位置，畫圖和觸控共用同一份。
#pragma once

namespace baron {

constexpr int kScreenW = 240, kScreenH = 280;

struct Rect {
  int x, y, w, h;
  constexpr bool has(int px, int py) const { return px >= x && px < x + w && py >= y && py < y + h; }
};

constexpr int kScale = 2;                       // 所有的圖和字都放大兩倍
constexpr int kCatX = 48, kCatY = 74;           // 72×72 的圖
constexpr Rect kCatArea{36, 70, 168, 146};      // 可以摸的範圍
constexpr Rect kFeedButton{44, 228, 152, 42};   // 畫出來的按鈕
constexpr Rect kFeedTouch{28, 220, 184, 60};    // 按得到的範圍，比按鈕大一圈

constexpr Rect kPlateBox{32, 40, 176, 34};
constexpr Rect kClockTouch{32, 36, 176, 34};    // 名字和時間那一行，點了可以設定時間

// 設定時間的畫面
constexpr Rect kHourUp{44, 72, 64, 44}, kHourDown{44, 172, 64, 44};
constexpr Rect kMinuteUp{132, 72, 64, 44}, kMinuteDown{132, 172, 64, 44};
constexpr Rect kCancel{24, 228, 88, 38}, kDone{128, 228, 88, 38};

}  // namespace baron

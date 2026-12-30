// gesture.h：把觸控取樣變成「按了餵餅乾」和「摸了幾個像素」。
#pragma once

#include <stdint.h>

namespace baron {

struct Touch {
  bool down = false;
  int x = 0, y = 0;
};

struct Gesture {
  bool feed = false;  // 在按鈕上按下並放開
  int strokePx = 0;   // 這次取樣在男爵身上滑了多遠
};

class GestureReader {
 public:
  static constexpr uint32_t kReleaseMs = 50;  // 觸控偶爾漏讀一次，連續沒讀到這麼久才算放開
  static constexpr int kStrokeStartPx = 12;   // 手指至少移動這麼遠才算摸，避免點一下也算

  Gesture update(const Touch& t, uint32_t nowMs);
  bool feedPressed() const { return down_ && onButton_; }  // 按鈕要畫成按下的樣子

 private:
  bool down_ = false;
  bool startedOnButton_ = false;
  bool onButton_ = false;
  bool startedOnCat_ = false;
  bool stroking_ = false;
  int startX_ = 0, startY_ = 0;
  int lastX_ = 0, lastY_ = 0;
  uint32_t lastDownMs_ = 0;
};

}  // namespace baron

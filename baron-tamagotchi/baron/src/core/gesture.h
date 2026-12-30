// gesture.h：把觸控取樣變成手指的按下與放開，再變成「餵餅乾」「摸了幾個像素」「點了時間」。
#pragma once

#include <stdint.h>

namespace baron {

struct Touch {
  bool down = false;
  int x = 0, y = 0;
};

// 一根手指。觸控偶爾漏讀一次，連續沒讀到 kReleaseMs 才算放開。
class Finger {
 public:
  static constexpr uint32_t kReleaseMs = 50;

  void update(const Touch& t, uint32_t nowMs);
  bool down() const { return down_; }
  bool pressed() const { return pressed_; }    // 這次取樣剛按下
  bool released() const { return released_; }  // 這次取樣剛放開；x、y 是最後的位置
  int x() const { return x_; }
  int y() const { return y_; }
  int startX() const { return startX_; }
  int startY() const { return startY_; }

 private:
  bool down_ = false, pressed_ = false, released_ = false;
  int x_ = 0, y_ = 0, startX_ = 0, startY_ = 0;
  uint32_t seenMs_ = 0;
};

struct Gesture {
  bool feed = false;   // 在按鈕上按下並放開
  bool clock = false;  // 在時間上按下並放開
  int strokePx = 0;    // 這次取樣在男爵身上滑了多遠
};

class GestureReader {
 public:
  static constexpr int kStrokeStartPx = 12;  // 手指至少移動這麼遠才算摸，避免點一下也算

  Gesture update(const Touch& t, uint32_t nowMs);
  bool feedPressed() const;  // 按鈕要畫成按下的樣子

 private:
  Finger finger_;
  bool stroking_ = false;
  int lastX_ = 0, lastY_ = 0;
};

}  // namespace baron

// view.h：把男爵的狀態畫成畫面。
#pragma once

#include <stdint.h>

#include "canvas.h"
#include "pet.h"
#include "time_setter.h"

namespace baron {

struct Scene {
  bool night = false;
  int minuteOfDay = -1;  // -1：時鐘還沒設定
  bool knockOk = true;   // 感測得到敲擊
};

// 目前狀態顯示的字；待機和睡覺時後面還會加上時間。
const char* message(Action a);

// 兩個畫面都回傳是否所有文字都在字型裡。
bool drawHome(Canvas& c, const Pet& pet, const Scene& s, uint32_t nowMs);
bool drawTimeSetter(Canvas& c, const TimeSetter& t);

}  // namespace baron

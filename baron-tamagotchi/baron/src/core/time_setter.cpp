#include "time_setter.h"

#include "layout.h"

namespace baron {

// 分鐘只在 0 到 59 之間繞，不會進位到小時。
void TimeSetter::step() {
  const int x = finger_.startX(), y = finger_.startY();
  int h = minutes_ / 60, m = minutes_ % 60;
  if (kHourUp.has(x, y)) h = (h + 1) % 24;
  if (kHourDown.has(x, y)) h = (h + 23) % 24;
  if (kMinuteUp.has(x, y)) m = (m + 1) % 60;
  if (kMinuteDown.has(x, y)) m = (m + 59) % 60;
  minutes_ = h * 60 + m;
}

TimeSetter::Result TimeSetter::update(const Touch& t, uint32_t nowMs) {
  finger_.update(t, nowMs);
  if (finger_.pressed()) {
    step();
    nextStepMs_ = nowMs + kRepeatAfterMs;
  } else if (finger_.down() && t.down && static_cast<int32_t>(nowMs - nextStepMs_) >= 0) {
    step();
    nextStepMs_ = nowMs + kRepeatEveryMs;
  }
  if (finger_.released()) {
    auto tapped = [this](const Rect& r) {
      return r.has(finger_.startX(), finger_.startY()) && r.has(finger_.x(), finger_.y());
    };
    if (tapped(kDone)) return Result::Done;
    if (tapped(kCancel)) return Result::Cancel;
  }
  return Result::None;
}

}  // namespace baron

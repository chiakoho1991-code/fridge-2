// time_setter.h：「現在幾點」畫面的操作。+ − 按住會連續跳。
#pragma once

#include <stdint.h>

#include "gesture.h"

namespace baron {

class TimeSetter {
 public:
  static constexpr uint32_t kRepeatAfterMs = 500, kRepeatEveryMs = 90;
  enum class Result : uint8_t { None, Cancel, Done };

  explicit TimeSetter(int minuteOfDay = 12 * 60) : minutes_(minuteOfDay) {}
  Result update(const Touch& t, uint32_t nowMs);
  int minutes() const { return minutes_; }  // 從午夜起算
  const Finger& finger() const { return finger_; }

 private:
  void step();

  Finger finger_;
  int minutes_;
  uint32_t nextStepMs_ = 0;
};

}  // namespace baron

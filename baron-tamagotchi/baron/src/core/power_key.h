// power_key.h：PWR 長按關機。開機那一次按住不算，要先放開過。
#pragma once

#include <stdint.h>

namespace baron {

class PowerKey {
 public:
  static constexpr uint32_t kHoldMs = 5000;  // 和原作一樣按住 5 秒
  static constexpr uint32_t kReleaseMs = 30;

  // 回傳 true 表示該關機了（一次長按只回報一次）。
  bool update(bool down, uint32_t nowMs) {
    if (!down) {
      if (!up_) {
        up_ = true;
        upSinceMs_ = nowMs;
      }
      if (nowMs - upSinceMs_ >= kReleaseMs) {
        armed_ = true;
        holding_ = false;
      }
      return false;
    }
    up_ = false;
    if (!armed_) return false;
    if (!holding_) {
      holding_ = true;
      downSinceMs_ = nowMs;
    }
    if (nowMs - downSinceMs_ < kHoldMs) return false;
    armed_ = holding_ = false;
    return true;
  }

 private:
  bool armed_ = false, holding_ = false, up_ = false;
  uint32_t upSinceMs_ = 0, downSinceMs_ = 0;
};

}  // namespace baron

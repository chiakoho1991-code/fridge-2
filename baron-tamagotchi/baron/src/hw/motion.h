// motion.h：QMI8658 六軸感測器，只用加速度計。
// FIFO 的讀法改寫自 CatWalk with-the-app/catwalk_egg/src/hw/imu_steps（Copyright 2026 Bryan Lin，見 LICENSE.md）。
#pragma once

#include <Wire.h>
#include <stdint.h>

#include "../core/knock.h"

namespace motion {

bool begin(TwoWire& wire);
// 把累積的取樣交給 knocks，回傳有沒有敲兩下。FIFO 只放得下約 0.25 秒，要常常呼叫。
bool update(baron::KnockDetector& knocks, uint32_t nowMs);
bool ok();

}  // namespace motion

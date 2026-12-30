// touch_panel.h：CST816T 觸控，座標轉成畫面的方向。
// 改寫自 CatWalk on-its-own/catwalk_egg/src/hw/touch_panel（Copyright 2026 Bryan Lin，見 LICENSE.md）。
#pragma once

#include <Wire.h>

#include "../core/gesture.h"

namespace touch_panel {

bool begin(TwoWire& wire);
baron::Touch read();

}  // namespace touch_panel

// display.h：ST7789 螢幕與 PSRAM 裡的畫面。
// 螢幕設定取自 CatWalk on-its-own/catwalk_egg/src/hw/screen_ui（Copyright 2026 Bryan Lin，見 LICENSE.md）。
#pragma once

#include <stdint.h>

namespace display {

bool begin();       // 沒有 PSRAM 或螢幕沒啟動時回傳 false
uint16_t* frame();  // 240×280，RGB565
void push();        // 只送有變動的列

}  // namespace display

// rtc_clock.h：PCF85063 時鐘晶片。讀取失敗時從上次讀到的時間繼續走。
// 晶片的讀法參考 CatWalk on-its-own/catwalk_egg/src/hw/rtc_clock（Copyright 2026 Bryan Lin，見 LICENSE.md）。
#pragma once

#include <Wire.h>
#include <stdint.h>

namespace rtc_clock {

bool begin(TwoWire& wire);  // 找不到晶片時回傳 false；設定的時間只維持到關機
void update(uint32_t nowMs);  // 每次 loop() 呼叫，一秒讀一次晶片
bool valid();                 // 時間設定過，而且可信
uint32_t now();               // 當地時間，從 1970-01-01 起算的秒數；valid() 時才有意義
// 設定現在幾點；日期沿用，沒有就用韌體的編譯日期。沒寫進晶片時回傳 false，時間只維持到關機。
bool setMinutes(int minuteOfDay);

}  // namespace rtc_clock

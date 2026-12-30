// board.h：電源鎖定、PWR 鍵、背光、電池電壓。
// 改寫自 CatWalk on-its-own/catwalk_egg/src/hw/board（Copyright 2026 Bryan Lin，見 LICENSE.md）。
#pragma once

namespace board {

void holdPower();  // setup() 的第一件事：用電池時不鎖定電源，放開 PWR 就會斷電
void begin();
void backlight(bool on);
bool pwrDown();
int batteryMv();
// 切斷電池供電。接著 USB 時晶片還活著，會等下一次按 PWR 再重新啟動；不會返回。
[[noreturn]] void powerOff();

}  // namespace board

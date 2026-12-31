#include "board.h"

#include <Arduino.h>
#include <driver/gpio.h>

#include "../../config.h"

namespace board {

void holdPower() {
  pinMode(PIN_SYS_EN, OUTPUT);
  digitalWrite(PIN_SYS_EN, HIGH);
  gpio_hold_en(static_cast<gpio_num_t>(PIN_SYS_EN));  // 重新啟動期間也維持 HIGH
}

void begin() {
  pinMode(PIN_SYS_OUT, INPUT);  // 板子上已有上拉
  ledcAttach(PIN_LCD_BL, 5000, 8);
  ledcWrite(PIN_LCD_BL, 0);
  analogReadResolution(12);
  analogSetAttenuation(ADC_6db);  // 三分之一的電池電壓最高約 1.41 V，落在 6 dB 範圍
}

void backlight(bool on) { ledcWrite(PIN_LCD_BL, on ? BACKLIGHT_DUTY : 0); }

bool pwrDown() { return digitalRead(PIN_SYS_OUT) == LOW; }

int batteryMv() {
  uint32_t mv = 0;
  for (int i = 0; i < 8; i++) mv += analogReadMilliVolts(PIN_BAT_ADC);
  return static_cast<int>(mv / 8 * 3);
}

void powerOff() {
  backlight(false);
  gpio_hold_dis(static_cast<gpio_num_t>(PIN_SYS_EN));
  digitalWrite(PIN_SYS_EN, LOW);
  // 用電池時，手一放開 PWR 就斷電。還跑得到後面，代表接著 USB。
  for (int up = 0; up < 5; delay(20)) up = pwrDown() ? 0 : up + 1;
  for (int down = 0; down < 3; delay(20)) down = pwrDown() ? down + 1 : 0;
  ESP.restart();
  for (;;) delay(1000);
}

}  // namespace board

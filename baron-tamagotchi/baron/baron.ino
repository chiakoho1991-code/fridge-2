// 男爵電子雞 第一版：待機、餵餅乾、摸摸。
// 硬體：Waveshare ESP32-S3-Touch-LCD-1.69 V2.1。編譯與燒錄方式見 ../README.md。
//
// 編譯時略過 Arduino 的自動函式原型（ctags），所以函式都要先定義再使用。
#include <Wire.h>

#include "config.h"
#include "src/core/canvas.h"
#include "src/core/gesture.h"
#include "src/core/pet.h"
#include "src/core/power_key.h"
#include "src/core/view.h"
#include "src/hw/board.h"
#include "src/hw/display.h"
#include "src/hw/touch_panel.h"

static constexpr uint32_t kFrameMs = 33;
static constexpr uint32_t kStatusMs = 10000;

static baron::Pet pet;
static baron::GestureReader gestures;
static baron::PowerKey powerKey;
static bool screenOk = false, touchOk = false;

static bool answers(uint8_t address) {
  Wire.beginTransmission(address);
  return Wire.endTransmission() == 0;
}

static void printStatus() {
  Serial.printf("[男爵 %s] 飽足 %d 好感 %d 電池 %d mV | 螢幕 %s 觸控 %s 六軸 %s 時鐘 %s\n", BARON_VERSION, pet.satiety(),
                pet.affection(), board::batteryMv(), screenOk ? "正常" : "失敗", touchOk ? "正常" : "沒找到",
                answers(0x6B) || answers(0x6A) ? "正常" : "沒找到", answers(0x51) ? "正常" : "沒找到");
}

void setup() {
  board::holdPower();
  board::begin();
  Serial.setTxBufferSize(1024);
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);  // 沒開序列埠視窗時直接丟棄，不要卡住

  screenOk = display::begin();
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  Wire.setTimeout(10);
  touchOk = touch_panel::begin(Wire);
  Wire.setClock(400000);

  pet.begin(millis());
}

void loop() {
  static uint32_t drawnMs = 0, statusMs = 0;
  static bool lit = false, wasDown = false;
  const uint32_t now = millis();

  if (powerKey.update(board::pwrDown(), now)) board::powerOff();

  const baron::Touch touch = touch_panel::read();
  if (touch.down && !wasDown) Serial.printf("觸控 x=%d y=%d\n", touch.x, touch.y);
  wasDown = touch.down;

  const baron::Gesture g = gestures.update(touch, now);
  pet.update(now);
  if (g.feed) pet.feed(now);
  if (g.strokePx) pet.stroke(g.strokePx, now);

  if (screenOk && (!lit || now - drawnMs >= kFrameMs)) {
    drawnMs = now;
    baron::Canvas canvas(display::frame());
    baron::draw(canvas, pet, gestures.feedPressed(), now);
    display::push();
    if (!lit) board::backlight(true);  // 第一張畫面送完才開燈，不會閃雜訊
    lit = true;
  }

  if (now - statusMs >= kStatusMs) {
    statusMs = now;
    printStatus();
  }
  delay(5);
}

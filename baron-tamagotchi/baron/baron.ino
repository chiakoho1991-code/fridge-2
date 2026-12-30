// 男爵電子雞：待機、餵餅乾、摸摸、晚上睡覺、存檔。
// 硬體：Waveshare ESP32-S3-Touch-LCD-1.69 V2.1。編譯與燒錄方式見 ../README.md。
//
// 編譯時略過 Arduino 的自動函式原型（ctags），所以函式都要先定義再使用。
#include <Wire.h>

#include "config.h"
#include "src/core/canvas.h"
#include "src/core/clock.h"
#include "src/core/gesture.h"
#include "src/core/pet.h"
#include "src/core/power_key.h"
#include "src/core/time_setter.h"
#include "src/core/view.h"
#include "src/hw/board.h"
#include "src/hw/display.h"
#include "src/hw/rtc_clock.h"
#include "src/hw/storage.h"
#include "src/hw/touch_panel.h"

static constexpr uint32_t kFrameMs = 33;
static constexpr uint32_t kStatusMs = 10000;
static constexpr uint32_t kSaveAfterMs = 5000;  // 有變動後等一下再存，連續摸的時候不會一直寫

static baron::Pet pet;
static baron::GestureReader gestures;
static baron::PowerKey powerKey;
static baron::TimeSetter setter;
static bool setting = false;  // 正在設定時間
static baron::SaveData saved;  // 上次存的內容
static bool screenOk = false, touchOk = false, clockOk = false, storageOk = false;

static bool night() { return rtc_clock::valid() && baron::isNight(rtc_clock::now()); }

static void save() {
  baron::SaveData s = pet.save();
  s.epoch = rtc_clock::valid() ? rtc_clock::now() : 0;
  storageOk = storage::store(s);
  if (!storageOk) Serial.println("存檔失敗");
  saved = s;
}

static void openSetter() {
  setter = baron::TimeSetter(rtc_clock::valid() ? baron::minuteOfDay(rtc_clock::now()) : 12 * 60);
  setting = true;
}

static bool answers(uint8_t address) {
  Wire.beginTransmission(address);
  return Wire.endTransmission() == 0;
}

static void printStatus() {
  char time[16] = "未設定";
  if (rtc_clock::valid()) {
    const int m = baron::minuteOfDay(rtc_clock::now());
    snprintf(time, sizeof(time), "%02d:%02d", m / 60, m % 60);
  }
  Serial.printf("[男爵 %s] %s 飽足 %d 好感 %d 電池 %d mV | 螢幕 %s 觸控 %s 六軸 %s 時鐘 %s 存檔 %s\n", BARON_VERSION, time,
                pet.satiety(), pet.affection(), board::batteryMv(), screenOk ? "正常" : "失敗", touchOk ? "正常" : "沒找到",
                answers(0x6B) || answers(0x6A) ? "正常" : "沒找到", clockOk ? "正常" : "沒找到",
                storageOk ? "正常" : "失敗");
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
  clockOk = rtc_clock::begin(Wire);
  touchOk = touch_panel::begin(Wire);
  Wire.setClock(400000);

  storageOk = storage::begin();
  const bool loaded = storage::load(saved);
  // 存檔和現在都有時間，才算得出離開多久。
  const uint32_t away =
      loaded && saved.epoch && rtc_clock::valid() ? baron::awakeSeconds(saved.epoch, rtc_clock::now()) : 0;
  pet.begin(saved, away, night(), millis());
  Serial.printf("%s，離開期間醒著 %lu 分鐘\n", loaded ? "讀到存檔" : "沒有存檔，從頭開始",
                static_cast<unsigned long>(away / 60));
  save();
  if (!rtc_clock::valid() && screenOk && touchOk) openSetter();
}

void loop() {
  static uint32_t drawnMs = 0, statusMs = 0, changedMs = 0;
  static bool lit = false, wasDown = false, changed = false;
  const uint32_t now = millis();

  if (powerKey.update(board::pwrDown(), now)) {
    save();
    board::powerOff();
  }

  rtc_clock::update(now);
  pet.update(night(), now);

  const baron::Touch touch = touch_panel::read();
  if (touch.down && !wasDown) Serial.printf("觸控 x=%d y=%d\n", touch.x, touch.y);
  wasDown = touch.down;

  if (setting) {
    const auto result = setter.update(touch, now);
    if (result != baron::TimeSetter::Result::None) setting = false;
    if (result == baron::TimeSetter::Result::Done) {
      clockOk = rtc_clock::setMinutes(setter.minutes());
      save();  // 之後的離開時間從新的時間算起
    }
  } else {
    const baron::Gesture g = gestures.update(touch, now);
    if (g.feed) pet.feed(now);
    if (g.strokePx) pet.stroke(g.strokePx, now);
    if (g.clock) openSetter();
  }

  if (pet.satiety() == saved.satiety && pet.affection() == saved.affection) {
    changed = false;
  } else if (!changed) {
    changed = true;
    changedMs = now;
  } else if (now - changedMs >= kSaveAfterMs) {
    changed = false;
    save();
  }

  if (screenOk && (!lit || now - drawnMs >= kFrameMs)) {
    drawnMs = now;
    baron::Canvas canvas(display::frame());
    if (setting) {
      baron::drawTimeSetter(canvas, setter);
    } else {
      const int minute = rtc_clock::valid() ? baron::minuteOfDay(rtc_clock::now()) : -1;
      baron::drawHome(canvas, pet, {night(), minute, gestures.feedPressed()}, now);
    }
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

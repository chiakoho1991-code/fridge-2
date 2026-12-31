// 男爵電子雞：待機、敲兩下餵餅乾、摸摸、晚上睡覺、存檔。
// 硬體：Waveshare ESP32-S3-Touch-LCD-1.69 V2.1。編譯與燒錄方式見 ../README.md。
//
// 編譯時略過 Arduino 的自動函式原型（ctags），所以函式都要先定義再使用。
#include <Wire.h>

#include "config.h"
#include "src/core/autosave.h"
#include "src/core/canvas.h"
#include "src/core/clock.h"
#include "src/core/gesture.h"
#include "src/core/knock.h"
#include "src/core/pet.h"
#include "src/core/power_key.h"
#include "src/core/time_setter.h"
#include "src/core/view.h"
#include "src/hw/board.h"
#include "src/hw/display.h"
#include "src/hw/motion.h"
#include "src/hw/rtc_clock.h"
#include "src/hw/storage.h"
#include "src/hw/touch_panel.h"

static constexpr uint32_t kFrameMs = 33;
static constexpr uint32_t kStatusMs = 10000;
static constexpr uint32_t kTouchQuietMs = 300;  // 碰過螢幕後這麼久，才開始聽敲擊

static baron::Pet pet;
static baron::GestureReader gestures;
static baron::KnockDetector knocks;
static baron::PowerKey powerKey;
static baron::TimeSetter setter;
static bool setting = false;  // 正在設定時間
static baron::SaveData saved;  // 上次成功存的內容
static baron::Autosave autosave;
static bool screenOk = false, touchOk = false, clockOk = false, storageOk = false;

static bool night() { return rtc_clock::valid() && baron::isNight(rtc_clock::now()); }

static void save() {
  baron::SaveData s = pet.save();
  s.epoch = rtc_clock::valid() ? rtc_clock::now() : 0;
  storageOk = storage::store(s);
  autosave.stored(storageOk, millis());  // 失敗的話稍後會再試
  if (storageOk)
    saved = s;
  else
    Serial.println("存檔失敗");
}

static void openSetter() {
  setter = baron::TimeSetter(rtc_clock::valid() ? baron::minuteOfDay(rtc_clock::now()) : 12 * 60);
  setting = true;
}

static void printStatus() {
  char time[16] = "未設定";
  if (rtc_clock::valid()) {
    const int m = baron::minuteOfDay(rtc_clock::now());
    snprintf(time, sizeof(time), "%02d:%02d", m / 60, m % 60);
  }
  Serial.printf("[男爵 %s] %s 飽足 %d 好感 %d 電池 %d mV | 螢幕 %s 觸控 %s 六軸 %s 時鐘 %s 存檔 %s\n", BARON_VERSION, time,
                pet.satiety(), pet.affection(), board::batteryMv(), screenOk ? "正常" : "失敗", touchOk ? "正常" : "沒找到",
                motion::ok() ? "正常" : "沒反應", clockOk ? "正常" : "沒找到",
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
  motion::begin(Wire);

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
  static uint32_t drawnMs = 0, statusMs = 0, touchedMs = 0, pulses = 0;
  static bool lit = false, wasDown = false;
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

  // 碰螢幕、按 PWR 和設定時間時也會震動，都不算敲。
  if (touch.down || setting || board::pwrDown()) touchedMs = now;
  if (now - touchedMs < kTouchQuietMs) knocks.ignore();
  if (motion::update(knocks, now) && now - touchedMs >= kTouchQuietMs) pet.feed(now);
  if (knocks.pulses() != pulses) {
    pulses = knocks.pulses();
    const auto& p = knocks.last();
    Serial.printf("震動 %.0f mg，上下 %.0f%%，%d ms%s\n", p.peakMg, p.vertical * 100, p.lengthMs, p.knock ? "，敲一下" : "");
  }

  if (setting) {
    const auto result = setter.update(touch, now);
    if (result != baron::TimeSetter::Result::None) setting = false;
    if (result == baron::TimeSetter::Result::Done) {
      clockOk = rtc_clock::setMinutes(setter.minutes());
      save();  // 之後的離開時間從新的時間算起
    }
  } else {
    const baron::Gesture g = gestures.update(touch, now);
    if (g.strokePx) pet.stroke(g.strokePx, now);
    if (g.clock) openSetter();
  }

  if (pet.satiety() != saved.satiety || pet.affection() != saved.affection) autosave.changed(now);
  if (autosave.due(millis())) save();

  if (screenOk && (!lit || now - drawnMs >= kFrameMs)) {
    drawnMs = now;
    baron::Canvas canvas(display::frame());
    if (setting) {
      baron::drawTimeSetter(canvas, setter);
    } else {
      const int minute = rtc_clock::valid() ? baron::minuteOfDay(rtc_clock::now()) : -1;
      baron::drawHome(canvas, pet, {night(), minute, motion::ok()}, now);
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

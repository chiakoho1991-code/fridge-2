#include "view.h"

#include <stdio.h>

#include <algorithm>

namespace baron {

namespace {

constexpr uint16_t kInk = rgb(0x4A2F23), kWhite = rgb(0xFFFFFF), kTrack = rgb(0xE6CFA6), kSatietyBar = rgb(0xE0903C),
                   kLowBar = rgb(0xD64545), kLoveBar = rgb(0xEC6A8B);

const Sprite& clip(Action a) {
  switch (a) {
    case Action::Hungry: return kHungry;
    case Action::Sleeping: return kSleep;
    case Action::Eating: return kEat;
    case Action::Petting: return kPet;
    case Action::Happy: return kHappy;
    case Action::Idle:
    case Action::Full: break;
  }
  return kIdle;
}

// 先填色，再蓋上中間鏤空的外框。
void meter(Canvas& c, const Sprite& frame, int x, int value, uint16_t color) {
  constexpr int kY = 14, kFillX = 26, kFillY = 8, kFillW = 56, kFillH = 8;
  c.rect(x + kFillX, kY + kFillY, kFillW, kFillH, kTrack);
  c.rect(x + kFillX, kY + kFillY, kFillW * std::clamp(value, 0, Pet::kMax) / Pet::kMax, kFillH, color);
  c.sprite(frame, 0, x, kY, kScale);
}

bool centered(Canvas& c, const char* str, int centerX, int y, int scale, uint16_t color) {
  return c.text(str, centerX - Canvas::textWidth(str, scale) / 2, y, scale, color);
}

// 畫按鈕；回傳按下時往下沉的距離，讓上面的字一起動。
int button(Canvas& c, const Sprite& s, const Rect& r, bool pressed) {
  c.sprite(s, pressed, r.x, r.y, kScale);
  return pressed ? kScale : 0;
}

}  // namespace

const char* message(Action a) {
  switch (a) {
    case Action::Hungry: return "肚子餓了";
    case Action::Sleeping: return "睡著了";
    case Action::Eating: return "好吃好吃";
    case Action::Petting: return "呼嚕呼嚕";
    case Action::Happy: return "最喜歡你";
    case Action::Full: return "吃飽囉";
    case Action::Idle: break;
  }
  return "男爵";
}

bool drawHome(Canvas& c, const Pet& pet, const Scene& scene, uint32_t nowMs) {
  c.sprite(scene.night ? kBgNight : kBgDay, 0, 0, 0, kScale);
  meter(c, kMeterFood, 24, pet.satiety(), pet.satiety() <= Pet::kHungryAt ? kLowBar : kSatietyBar);
  meter(c, kMeterLove, 128, pet.affection(), kLoveBar);

  char line[40];
  if (pet.action() != Action::Idle && pet.action() != Action::Sleeping)
    snprintf(line, sizeof(line), "%s", message(pet.action()));
  else if (scene.minuteOfDay < 0)
    snprintf(line, sizeof(line), "%s --:--", message(pet.action()));
  else
    snprintf(line, sizeof(line), "%s %02d:%02d", message(pet.action()), scene.minuteOfDay / 60, scene.minuteOfDay % 60);
  c.sprite(kPlate, 0, kPlateBox.x, kPlateBox.y, kScale);
  bool ok = centered(c, line, kScreenW / 2, 44, kScale, kInk);

  uint32_t t = nowMs - pet.actionSinceMs();
  const bool dropping = pet.action() == Action::Eating && t < Pet::kDropMs;
  const Sprite& s = dropping ? kIdle : clip(pet.action());
  if (pet.action() == Action::Eating && !dropping) t -= Pet::kDropMs;
  c.sprite(s, static_cast<int>(t / s.frameMs % s.frames), kCatX, kCatY, kScale);

  if (dropping) {  // 越掉越快
    const int half = kCookieIcon.w * kScale / 2;
    const int fall = static_cast<int>((kMouthY + half) * t * t / (Pet::kDropMs * Pet::kDropMs));
    c.sprite(kCookieIcon, 0, kMouthX - half, fall - 2 * half, kScale);
  }

  if (pet.action() == Action::Petting) {  // 愛心從頭的兩側往上飄
    for (uint32_t i = 0; i < 3; i++) {
      const int rise = static_cast<int>((t / 40 + i * 14) % 42);
      constexpr int kX[3] = {22, 190, 34};
      c.sprite(kHeartIcon, 0, kX[i], 118 - rise, kScale);
    }
  }

  const char* hint = !scene.knockOk ? "感測器沒反應" : pet.action() == Action::Hungry ? "敲兩下餵餅乾" : nullptr;
  if (hint) {
    c.sprite(kPlate, 0, kHintBox.x, kHintBox.y, kScale);
    ok &= centered(c, hint, kScreenW / 2, kHintBox.y + 4, kScale, kInk);
  }
  return ok;
}

bool drawTimeSetter(Canvas& c, const TimeSetter& t) {
  c.sprite(kBgClock, 0, 0, 0, kScale);
  bool ok = centered(c, "現在幾點", kScreenW / 2, 28, kScale, kInk);

  const Finger& f = t.finger();
  auto pressed = [&f](const Rect& r) { return f.down() && r.has(f.startX(), f.startY()) && r.has(f.x(), f.y()); };
  for (const Rect* r : {&kHourUp, &kMinuteUp}) button(c, kPlus, *r, pressed(*r));
  for (const Rect* r : {&kHourDown, &kMinuteDown}) button(c, kMinus, *r, pressed(*r));

  char two[12];
  snprintf(two, sizeof(two), "%02d", t.minutes() / 60);
  ok &= centered(c, two, kHourUp.x + kHourUp.w / 2, 120, 2 * kScale, kInk);
  snprintf(two, sizeof(two), "%02d", t.minutes() % 60);
  ok &= centered(c, two, kMinuteUp.x + kMinuteUp.w / 2, 120, 2 * kScale, kInk);
  ok &= centered(c, ":", kScreenW / 2 + 4, 120, 2 * kScale, kInk);

  auto label = [&](const Rect& r, const char* str) {
    const int push = button(c, kSmall, r, pressed(r));
    ok &= centered(c, str, r.x + r.w / 2, r.y + 6 + push, kScale, kWhite);
  };
  label(kCancel, "取消");
  label(kDone, "完成");
  return ok;
}

}  // namespace baron

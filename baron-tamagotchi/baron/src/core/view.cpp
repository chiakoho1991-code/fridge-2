#include "view.h"

#include <stdio.h>

#include <algorithm>

namespace baron {

namespace {

constexpr uint16_t kWall = rgb(0xFBEFD5), kWallDot = rgb(0xF3DFB9), kFloor = rgb(0xD9A871), kFloorLine = rgb(0xBF8C58),
                   kRug = rgb(0x9CC5A1), kRugEdge = rgb(0x7BA883), kInk = rgb(0x4A2F23), kTrack = rgb(0xE6CFA6),
                   kSatietyBar = rgb(0xE0903C), kLowBar = rgb(0xD64545), kLoveBar = rgb(0xEC6A8B),
                   kButton = rgb(0xE8833A), kButtonDown = rgb(0xB9601F), kButtonEdge = rgb(0x8A4516),
                   kWhite = rgb(0xFFFFFF), kNightWall = rgb(0x39406B), kNightDot = rgb(0xC9CDEB),
                   kNightFloor = rgb(0x6B5568), kNightLine = rgb(0x564355), kNightInk = rgb(0xF4EFDC),
                   kNightRug = rgb(0x557A83), kNightRugEdge = rgb(0x45636D);
constexpr int kFloorY = 192;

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

void meter(Canvas& c, const Sprite& icon, int x, int value, uint16_t color) {
  constexpr int kY = 18, kW = 64, kH = 12;
  c.sprite(icon, 0, x + (16 - icon.w) / 2, kY + (kH - icon.h) / 2, 1);
  c.rect(x + 20, kY, kW, kH, kInk);
  c.rect(x + 22, kY + 2, kW - 4, kH - 4, kTrack);
  c.rect(x + 22, kY + 2, (kW - 4) * std::clamp(value, 0, Pet::kMax) / Pet::kMax, kH - 4, color);
}

void background(Canvas& c, bool night) {
  c.rect(0, 0, kScreenW, kFloorY, night ? kNightWall : kWall);
  for (int row = 0; row * 24 + 12 < kFloorY; row++)
    for (int x = row % 2 ? 24 : 12; x < kScreenW; x += night ? 72 : 24)  // 晚上的點少一些，像星星
      c.rect(x, row * 24 + 12, 2, 2, night ? kNightDot : kWallDot);
  c.rect(0, kFloorY, kScreenW, kScreenH - kFloorY, night ? kNightFloor : kFloor);
  c.rect(0, kFloorY, kScreenW, 2, night ? kNightLine : kFloorLine);
  c.roundRect({30, 198, 180, 20}, 10, night ? kNightRugEdge : kRugEdge);
  c.roundRect({32, 200, 176, 16}, 8, night ? kNightRug : kRug);
}

bool centered(Canvas& c, const char* str, int centerX, int y, int scale, uint16_t color) {
  return c.text(str, centerX - Canvas::textWidth(str, scale) / 2, y, scale, color);
}

// 圓角按鈕；按下時往下沉 2px。回傳這個位移，讓上面的圖和字一起動。
int button(Canvas& c, const Rect& r, bool pressed) {
  const int push = pressed ? 2 : 0;
  c.roundRect({r.x, r.y + 2, r.w, r.h}, 12, kButtonEdge);
  c.roundRect({r.x, r.y + push, r.w, r.h - 2}, 12, pressed ? kButtonDown : kButton);
  return push;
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
  background(c, scene.night);
  meter(c, kCookieIcon, 26, pet.satiety(), pet.satiety() <= Pet::kHungryAt ? kLowBar : kSatietyBar);
  meter(c, kHeartIcon, 130, pet.affection(), kLoveBar);

  char line[40];
  if (pet.action() != Action::Idle && pet.action() != Action::Sleeping)
    snprintf(line, sizeof(line), "%s", message(pet.action()));
  else if (scene.minuteOfDay < 0)
    snprintf(line, sizeof(line), "%s --:--", message(pet.action()));
  else
    snprintf(line, sizeof(line), "%s %02d:%02d", message(pet.action()), scene.minuteOfDay / 60, scene.minuteOfDay % 60);
  bool ok = centered(c, line, kScreenW / 2, 42, 2, scene.night ? kNightInk : kInk);

  const Sprite& s = clip(pet.action());
  const uint32_t t = nowMs - pet.actionSinceMs();
  c.sprite(s, static_cast<int>(t / s.frameMs % s.frames), kCatX, kCatY, kCatScale);

  if (pet.action() == Action::Petting) {  // 愛心從頭的兩側往上飄
    for (uint32_t i = 0; i < 3; i++) {
      const int rise = static_cast<int>((t / 40 + i * 14) % 42);
      constexpr int kX[3] = {32, 190, 44};
      c.sprite(kHeartIcon, 0, kX[i], 122 - rise, 1);
    }
  }

  const Rect& b = kFeedButton;
  const int push = button(c, b, scene.feedPressed);
  c.sprite(kCookieIcon, 0, b.x + 20, b.y + 10 + push, 1);
  ok &= c.text("餵餅乾", b.x + 48, b.y + 6 + push, 2, kWhite);
  return ok;
}

bool drawTimeSetter(Canvas& c, const TimeSetter& t) {
  c.rect(0, 0, kScreenW, kScreenH, kWall);
  bool ok = centered(c, "現在幾點", kScreenW / 2, 30, 2, kInk);

  const Finger& f = t.finger();
  auto pressed = [&f](const Rect& r) { return f.down() && r.has(f.startX(), f.startY()) && r.has(f.x(), f.y()); };
  for (const Rect* r : {&kHourUp, &kMinuteUp, &kHourDown, &kMinuteDown}) {
    const int push = button(c, *r, pressed(*r));
    const int cx = r->x + r->w / 2, cy = r->y + r->h / 2 - 1 + push;
    c.rect(cx - 9, cy - 2, 18, 4, kWhite);
    if (r == &kHourUp || r == &kMinuteUp) c.rect(cx - 2, cy - 9, 4, 18, kWhite);
  }

  char two[12];
  snprintf(two, sizeof(two), "%02d", t.minutes() / 60);
  ok &= centered(c, two, kHourUp.x + kHourUp.w / 2, 120, 4, kInk);
  snprintf(two, sizeof(two), "%02d", t.minutes() % 60);
  ok &= centered(c, two, kMinuteUp.x + kMinuteUp.w / 2, 120, 4, kInk);
  ok &= centered(c, ":", kScreenW / 2 + 4, 118, 4, kInk);

  ok &= centered(c, "取消", kCancel.x + kCancel.w / 2, kCancel.y + 6 + button(c, kCancel, pressed(kCancel)), 2, kWhite);
  ok &= centered(c, "完成", kDone.x + kDone.w / 2, kDone.y + 6 + button(c, kDone, pressed(kDone)), 2, kWhite);
  return ok;
}

}  // namespace baron

#include "view.h"

#include <algorithm>

namespace baron {

namespace {

constexpr uint16_t kWall = rgb(0xFBEFD5), kWallDot = rgb(0xF3DFB9), kFloor = rgb(0xD9A871), kFloorLine = rgb(0xBF8C58),
                   kRug = rgb(0x9CC5A1), kRugEdge = rgb(0x7BA883), kInk = rgb(0x4A2F23), kTrack = rgb(0xE6CFA6),
                   kSatietyBar = rgb(0xE0903C), kLowBar = rgb(0xD64545), kLoveBar = rgb(0xEC6A8B),
                   kButton = rgb(0xE8833A), kButtonDown = rgb(0xB9601F), kButtonEdge = rgb(0x8A4516),
                   kWhite = rgb(0xFFFFFF);
constexpr int kFloorY = 192;

const Sprite& clip(Action a) {
  switch (a) {
    case Action::Hungry: return kHungry;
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

void background(Canvas& c) {
  c.rect(0, 0, kScreenW, kFloorY, kWall);
  for (int row = 0; row * 24 + 12 < kFloorY; row++)
    for (int x = row % 2 ? 24 : 12; x < kScreenW; x += 24) c.rect(x, row * 24 + 12, 2, 2, kWallDot);
  c.rect(0, kFloorY, kScreenW, kScreenH - kFloorY, kFloor);
  c.rect(0, kFloorY, kScreenW, 2, kFloorLine);
  c.roundRect({30, 198, 180, 20}, 10, kRugEdge);
  c.roundRect({32, 200, 176, 16}, 8, kRug);
}

}  // namespace

const char* message(Action a) {
  switch (a) {
    case Action::Hungry: return "肚子餓了";
    case Action::Eating: return "好吃好吃";
    case Action::Petting: return "呼嚕呼嚕";
    case Action::Happy: return "最喜歡你";
    case Action::Full: return "吃飽囉";
    case Action::Idle: break;
  }
  return "男爵";
}

void draw(Canvas& c, const Pet& pet, bool feedPressed, uint32_t nowMs) {
  background(c);
  meter(c, kCookieIcon, 26, pet.satiety(), pet.satiety() <= Pet::kHungryAt ? kLowBar : kSatietyBar);
  meter(c, kHeartIcon, 130, pet.affection(), kLoveBar);

  const char* msg = message(pet.action());
  c.text(msg, (kScreenW - Canvas::textWidth(msg, 2)) / 2, 42, 2, kInk);

  const Sprite& s = clip(pet.action());
  const uint32_t t = nowMs - pet.actionSinceMs();
  c.sprite(s, static_cast<int>(t / s.frameMs % s.frames), kCatX, kCatY, kCatScale);

  if (pet.action() == Action::Petting) {  // 愛心從頭的兩側往上飄
    for (uint32_t i = 0; i < 3; i++) {
      const int rise = static_cast<int>((t / 40 + i * 14) % 42);
      constexpr int kX[3] = {40, 188, 50};
      c.sprite(kHeartIcon, 0, kX[i], 122 - rise, 1);
    }
  }

  const int push = feedPressed ? 2 : 0;
  const Rect& b = kFeedButton;
  c.roundRect({b.x, b.y + 2, b.w, b.h}, 12, kButtonEdge);
  c.roundRect({b.x, b.y + push, b.w, b.h - 2}, 12, feedPressed ? kButtonDown : kButton);
  c.sprite(kCookieIcon, 0, b.x + 20, b.y + 10 + push, 1);
  c.text("餵餅乾", b.x + 48, b.y + 6 + push, 2, kWhite);
}

}  // namespace baron

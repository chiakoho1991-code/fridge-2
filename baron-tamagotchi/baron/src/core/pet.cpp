#include "pet.h"

#include <algorithm>

namespace baron {

void Pet::begin(uint32_t nowMs) {
  decayedMs_ = nowMs;
  enter(satiety_ <= kHungryAt ? Action::Hungry : Action::Idle, nowMs);
}

void Pet::enter(Action a, uint32_t nowMs) {
  action_ = a;
  sinceMs_ = nowMs;
}

void Pet::rest(uint32_t nowMs) {
  const Action want = satiety_ <= kHungryAt ? Action::Hungry : Action::Idle;
  if (action_ != want) enter(want, nowMs);
}

void Pet::update(uint32_t nowMs) {
  const uint32_t lost = (nowMs - decayedMs_) / kDecayMs;
  if (lost) {
    decayedMs_ += lost * kDecayMs;
    satiety_ = lost >= static_cast<uint32_t>(satiety_) ? 0 : satiety_ - static_cast<int>(lost);
  }

  switch (action_) {
    case Action::Idle:
    case Action::Hungry:
      rest(nowMs);
      break;
    case Action::Eating:
      if (reached(nowMs, untilMs_)) {
        satiety_ = std::min(kMax, satiety_ + kCookie);
        enter(Action::Happy, nowMs);
        untilMs_ = nowMs + kHappyMs;
      }
      break;
    case Action::Petting:
      if (reached(nowMs, untilMs_)) {
        enter(Action::Happy, nowMs);
        untilMs_ = nowMs + kHappyMs;
      }
      break;
    case Action::Happy:
    case Action::Full:
      if (reached(nowMs, untilMs_)) rest(nowMs);
      break;
  }
}

bool Pet::feed(uint32_t nowMs) {
  if (action_ == Action::Eating) return false;
  if (satiety_ >= kMax) {
    enter(Action::Full, nowMs);
    untilMs_ = nowMs + kFullMs;
    return false;
  }
  enter(Action::Eating, nowMs);
  untilMs_ = nowMs + kEatMs;
  return true;
}

void Pet::stroke(int px, uint32_t nowMs) {
  if (px <= 0 || action_ == Action::Eating) return;
  if (action_ != Action::Petting) enter(Action::Petting, nowMs);
  untilMs_ = nowMs + kPetHoldMs;
  strokePx_ += px;
  affection_ = std::min(kMax, affection_ + strokePx_ / kStrokePxPerPoint);
  strokePx_ %= kStrokePxPerPoint;
}

}  // namespace baron

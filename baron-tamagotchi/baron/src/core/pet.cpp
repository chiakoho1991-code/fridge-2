#include "pet.h"

#include <algorithm>

namespace baron {

void Pet::begin(const SaveData& saved, uint32_t awaySec, bool night, uint32_t nowMs) {
  satiety_ = saved.satiety;
  affection_ = saved.affection;
  strokePx_ = saved.strokePx;
  hungerMs_ = saved.hungerMs;
  night_ = night;
  updatedMs_ = nowMs;
  getHungrier(static_cast<uint64_t>(awaySec) * 1000);
  enter(Action::Idle, nowMs);
  rest(nowMs);
}

void Pet::getHungrier(uint64_t ms) {
  ms += hungerMs_;
  const uint64_t lost = ms / kDecayMs;
  hungerMs_ = static_cast<uint32_t>(ms % kDecayMs);
  satiety_ = lost >= static_cast<uint64_t>(satiety_) ? 0 : satiety_ - static_cast<int>(lost);
}

SaveData Pet::save() const {
  SaveData s;
  s.satiety = satiety_;
  s.affection = affection_;
  s.strokePx = strokePx_;
  s.hungerMs = hungerMs_;
  return s;
}

void Pet::enter(Action a, uint32_t nowMs) {
  action_ = a;
  sinceMs_ = nowMs;
}

void Pet::rest(uint32_t nowMs) {
  const Action want = night_ ? Action::Sleeping : satiety_ <= kHungryAt ? Action::Hungry : Action::Idle;
  if (action_ != want) enter(want, nowMs);
}

void Pet::update(bool night, uint32_t nowMs) {
  if (!night) getHungrier(nowMs - updatedMs_);
  updatedMs_ = nowMs;
  night_ = night;

  switch (action_) {
    case Action::Idle:
    case Action::Hungry:
    case Action::Sleeping:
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

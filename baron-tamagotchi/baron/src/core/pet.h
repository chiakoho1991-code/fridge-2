// pet.h：男爵的狀態（飽足度、好感度、正在做什麼）。純 C++，可在電腦上測試。
#pragma once

#include <stdint.h>

namespace baron {

// 是否已到 atMs；millis() 約 49.7 天繞回一次也正確。
inline bool reached(uint32_t nowMs, uint32_t atMs) { return static_cast<int32_t>(nowMs - atMs) >= 0; }

enum class Action : uint8_t { Idle, Hungry, Eating, Petting, Happy, Full };

class Pet {
 public:
  static constexpr int kMax = 100;
  static constexpr int kHungryAt = 30;                // 飽足度到這裡以下就喊餓
  static constexpr int kCookie = 20;                  // 一片餅乾
  static constexpr uint32_t kDecayMs = 6 * 60 * 1000;  // 每 6 分鐘餓 1 點，全滿約 10 小時見底
  static constexpr uint32_t kEatMs = 2400;            // 吃的動畫播 3 遍
  static constexpr uint32_t kHappyMs = 1800;
  static constexpr uint32_t kFullMs = 1500;
  static constexpr uint32_t kPetHoldMs = 700;         // 手指離開後，再享受一下
  static constexpr int kStrokePxPerPoint = 60;        // 摸這麼多像素，好感度加 1

  void begin(uint32_t nowMs);
  void update(uint32_t nowMs);
  // 餵一片餅乾，吃完才加飽足度。正在吃或已經全飽時不餵，回傳 false。
  bool feed(uint32_t nowMs);
  // 摸了 px 像素。吃東西時不理人。
  void stroke(int px, uint32_t nowMs);

  int satiety() const { return satiety_; }
  int affection() const { return affection_; }
  Action action() const { return action_; }
  uint32_t actionSinceMs() const { return sinceMs_; }

 private:
  void enter(Action a, uint32_t nowMs);
  void rest(uint32_t nowMs);  // 沒事做：依飽足度待機或喊餓

  int satiety_ = 60;
  int affection_ = 20;
  int strokePx_ = 0;
  Action action_ = Action::Idle;
  uint32_t sinceMs_ = 0;
  uint32_t untilMs_ = 0;
  uint32_t decayedMs_ = 0;
};

}  // namespace baron

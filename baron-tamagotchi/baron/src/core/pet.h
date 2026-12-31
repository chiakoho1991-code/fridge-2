// pet.h：男爵的狀態（飽足度、好感度、正在做什麼）。純 C++，可在電腦上測試。
#pragma once

#include <stdint.h>

#include "save.h"

namespace baron {

// 是否已到 atMs；millis() 約 49.7 天繞回一次也正確。
inline bool reached(uint32_t nowMs, uint32_t atMs) { return static_cast<int32_t>(nowMs - atMs) >= 0; }

enum class Action : uint8_t { Idle, Hungry, Sleeping, Eating, Petting, Happy, Full };

class Pet {
 public:
  static constexpr int kMax = 100;
  static constexpr int kHungryAt = 30;                  // 飽足度到這裡以下就喊餓
  static constexpr int kCookie = 20;                    // 一片餅乾
  static constexpr uint32_t kDecayMs = 10 * 60 * 1000;  // 醒著時每 10 分鐘餓 1 點，全滿約 12 小時後喊餓
  static constexpr uint32_t kDropMs = 500;              // 餅乾從上面掉下來
  static constexpr uint32_t kEatMs = kDropMs + 2400;    // 接著吃的動畫播 3 遍
  static constexpr uint32_t kHappyMs = 1800;
  static constexpr uint32_t kFullMs = 1500;
  static constexpr uint32_t kPetHoldMs = 700;           // 手指離開後，再享受一下
  static constexpr int kStrokePxPerPoint = 60;          // 摸這麼多像素，好感度加 1

  // awaySec：上次存檔到現在，男爵醒著的秒數。
  void begin(const SaveData& saved, uint32_t awaySec, bool night, uint32_t nowMs);
  // night：該睡覺了。睡覺時不會餓；半夜還是可以餵和摸，之後會繼續睡。
  void update(bool night, uint32_t nowMs);
  // 餵一片餅乾，吃完才加飽足度。正在吃或已經全飽時不餵，回傳 false。
  bool feed(uint32_t nowMs);
  // 摸了 px 像素。吃東西時不理人。
  void stroke(int px, uint32_t nowMs);

  // 要存的內容，epoch 由呼叫的人填。
  SaveData save() const;
  int satiety() const { return satiety_; }
  int affection() const { return affection_; }
  Action action() const { return action_; }
  uint32_t actionSinceMs() const { return sinceMs_; }

 private:
  void enter(Action a, uint32_t nowMs);
  void rest(uint32_t nowMs);  // 沒事做：睡覺、喊餓或待機
  void getHungrier(uint64_t ms);

  int satiety_ = 0;
  int affection_ = 0;
  int strokePx_ = 0;
  uint32_t hungerMs_ = 0;
  bool night_ = false;
  Action action_ = Action::Idle;
  uint32_t sinceMs_ = 0;
  uint32_t untilMs_ = 0;
  uint32_t updatedMs_ = 0;
};

}  // namespace baron

// knock.h：從加速度找出「在上面敲兩下」。純 C++，可在電腦上測試。
// 哪邊是上面由重力判斷，所以板子怎麼裝、怎麼放都可以。敲側面、移動、走路、搖晃都不算。
#pragma once

#include <stdint.h>

namespace baron {

class KnockDetector {
 public:
  static constexpr int kHz = 500;  // 每秒取樣數；敲一下只有幾毫秒，太慢會漏掉

  // 門檻是估的，要在實體板子上調整。單位 mg（千分之一重力）。
  static constexpr float kStartMg = 250;  // 超過就當作有動靜
  static constexpr float kQuietMg = 80;   // 低於就當作靜止
  static constexpr float kMinVertical = 0.6f;      // 上下方向至少佔這麼多能量，才算從上面敲
  static constexpr int kEndSamples = 20 * kHz / 1000;       // 靜止這麼久，這一下就結束
  static constexpr int kMaxPulseSamples = 120 * kHz / 1000;  // 比這個久就是移動，不是敲
  static constexpr int kCalmSamples = 200 * kHz / 1000;     // 第一下之前要先靜止這麼久
  static constexpr int kPairSamples = 700 * kHz / 1000;     // 兩下最多隔這麼久

  // 每個取樣呼叫一次。敲完第二下時回傳 true。
  bool add(float x, float y, float z);
  // 忽略到目前為止的動靜，例如手指正在碰螢幕。
  void ignore();

  // 最近一次動靜，印在序列埠上用來調整門檻。
  struct Pulse {
    float peakMg = 0;
    float vertical = 0;  // 0–1
    int lengthMs = 0;
    bool knock = false;
  };
  uint32_t pulses() const { return pulses_; }
  const Pulse& last() const { return last_; }

 private:
  bool finish();

  bool ready_ = false;
  float g_[3] = {};  // 重力方向，慢慢跟著變
  int still_ = 0;    // 已經靜止幾個取樣
  bool inPulse_ = false;
  int length_ = 0, calmBefore_ = 0;
  float peak_ = 0, energy_ = 0, verticalEnergy_ = 0;
  bool first_ = false;  // 已經有第一下
  int sinceFirst_ = 0;
  uint32_t pulses_ = 0;
  Pulse last_;
};

}  // namespace baron

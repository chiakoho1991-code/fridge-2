#include "knock.h"

#include <math.h>

#include <algorithm>

namespace baron {

void KnockDetector::ignore() {
  inPulse_ = false;
  first_ = false;
  still_ = 0;
}

bool KnockDetector::add(float x, float y, float z) {
  const float a[3] = {x, y, z};
  if (!ready_) {
    for (int i = 0; i < 3; i++) g_[i] = a[i];
    ready_ = true;
    return false;
  }

  float squared = 0, along = 0, gg = 0;
  for (int i = 0; i < 3; i++) {
    const float d = a[i] - g_[i];
    squared += d * d;
    along += d * g_[i];
    gg += g_[i] * g_[i];
  }
  const float moved = sqrtf(squared);

  if (first_ && ++sinceFirst_ > kPairSamples) first_ = false;
  if (!inPulse_ && moved >= kStartMg) {
    inPulse_ = true;
    calmBefore_ = still_;
    length_ = 0;
    peak_ = energy_ = verticalEnergy_ = 0;
  }
  still_ = moved < kQuietMg ? still_ + 1 : 0;

  // 敲的瞬間不更新重力方向；拖太久就是換了姿勢，要跟上。
  if (!inPulse_ || length_ > kMaxPulseSamples)
    for (int i = 0; i < 3; i++) g_[i] += (a[i] - g_[i]) / 128;
  if (!inPulse_) return false;

  length_++;
  peak_ = std::max(peak_, moved);
  energy_ += squared;
  if (gg > 0) verticalEnergy_ += along * along / gg;
  return still_ >= kEndSamples && finish();
}

bool KnockDetector::finish() {
  inPulse_ = false;
  const int length = length_ - still_;
  last_.peakMg = peak_;
  last_.vertical = verticalEnergy_ / energy_;
  last_.lengthMs = length * 1000 / kHz;
  last_.knock = length <= kMaxPulseSamples && last_.vertical >= kMinVertical;
  pulses_++;

  const bool second = first_;
  first_ = false;
  if (!last_.knock) return false;
  if (second) return true;
  if (calmBefore_ >= kCalmSamples) {
    first_ = true;
    sinceFirst_ = 0;
  }
  return false;
}

}  // namespace baron

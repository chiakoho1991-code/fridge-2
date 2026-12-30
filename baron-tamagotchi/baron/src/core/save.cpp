#include "save.h"

#include "pet.h"

namespace baron {

// 'B'、版本、飽足度、好感度、滑動距離、保留 ×3、hungerMs（4）、epoch（4），小端序。
static constexpr uint8_t kMagic = 'B', kVersion = 1;

static void put32(uint8_t* p, uint32_t v) {
  for (int i = 0; i < 4; i++) p[i] = static_cast<uint8_t>(v >> (8 * i));
}

static uint32_t get32(const uint8_t* p) {
  uint32_t v = 0;
  for (int i = 0; i < 4; i++) v |= static_cast<uint32_t>(p[i]) << (8 * i);
  return v;
}

void encodeSave(const SaveData& s, uint8_t out[kSaveBytes]) {
  out[0] = kMagic;
  out[1] = kVersion;
  out[2] = static_cast<uint8_t>(s.satiety);
  out[3] = static_cast<uint8_t>(s.affection);
  out[4] = static_cast<uint8_t>(s.strokePx);
  out[5] = out[6] = out[7] = 0;
  put32(out + 8, s.hungerMs);
  put32(out + 12, s.epoch);
}

bool decodeSave(const uint8_t* in, size_t len, SaveData& out) {
  if (len != kSaveBytes || in[0] != kMagic || in[1] != kVersion) return false;
  SaveData s;
  s.satiety = in[2];
  s.affection = in[3];
  s.strokePx = in[4];
  s.hungerMs = get32(in + 8);
  s.epoch = get32(in + 12);
  if (s.satiety > Pet::kMax || s.affection > Pet::kMax || s.strokePx >= Pet::kStrokePxPerPoint ||
      s.hungerMs >= Pet::kDecayMs)
    return false;
  out = s;
  return true;
}

}  // namespace baron

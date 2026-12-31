// 男爵核心邏輯的測試。
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include <string>
#include <vector>

#include "../baron/src/core/autosave.h"
#include "../baron/src/core/canvas.h"
#include "../baron/src/core/clock.h"
#include "../baron/src/core/gesture.h"
#include "../baron/src/core/knock.h"
#include "../baron/src/core/pet.h"
#include "../baron/src/core/power_key.h"
#include "../baron/src/core/save.h"
#include "../baron/src/core/time_setter.h"
#include "../baron/src/core/view.h"

using namespace baron;

static int failures = 0;
#define CHECK(c) \
  do { \
    if (!(c)) { \
      failures++; \
      fprintf(stderr, "%s:%d: CHECK(%s)\n", __FILE__, __LINE__, #c); \
    } \
  } while (0)

static void feedingFillsUp() {
  Pet p;
  p.begin({}, 0, false, 1000);
  const int before = p.satiety();
  CHECK(p.feed(1000));
  CHECK(p.action() == Action::Eating);
  CHECK(!p.feed(1100));  // 還在吃，不能連按
  p.update(false, 1000 + Pet::kEatMs - 1);
  CHECK(p.satiety() == before);
  p.update(false, 1000 + Pet::kEatMs);
  CHECK(p.satiety() == before + Pet::kCookie);
  CHECK(p.action() == Action::Happy);
  p.update(false, 1000 + Pet::kEatMs + Pet::kHappyMs);
  CHECK(p.action() == Action::Idle);
}

static void neverOverfull() {
  Pet p;
  p.begin({}, 0, false, 0);
  uint32_t t = 0;
  while (p.feed(t)) {
    t += Pet::kEatMs;
    p.update(false, t);
    CHECK(p.satiety() <= Pet::kMax);
  }
  CHECK(p.satiety() == Pet::kMax);
  CHECK(p.action() == Action::Full);
  p.update(false, t + Pet::kFullMs);
  CHECK(p.action() == Action::Idle);
}

static void getsHungry() {
  Pet p;
  p.begin({}, 0, false, 0);
  const int before = p.satiety();
  p.update(false, Pet::kDecayMs - 1);
  CHECK(p.satiety() == before);
  p.update(false, Pet::kDecayMs);
  CHECK(p.satiety() == before - 1);
  p.update(false, Pet::kDecayMs * (before - Pet::kHungryAt));
  CHECK(p.satiety() == Pet::kHungryAt);
  CHECK(p.action() == Action::Hungry);
  p.update(false, Pet::kDecayMs * 500u);
  CHECK(p.satiety() == 0);
  CHECK(p.feed(Pet::kDecayMs * 500u));
}

static void clockWraps() {  // millis() 繞回 0 前後，吃東西照常結束
  Pet p;
  const uint32_t start = UINT32_MAX - 1000;
  p.begin({}, 0, false, start);
  p.feed(start);
  p.update(false, start + 500);
  CHECK(p.action() == Action::Eating);
  p.update(false, start + Pet::kEatMs);
  CHECK(p.action() == Action::Happy);
}

static void strokingRaisesAffection() {
  Pet p;
  p.begin({}, 0, false, 0);
  const int before = p.affection();
  p.stroke(Pet::kStrokePxPerPoint - 1, 0);
  CHECK(p.affection() == before);
  CHECK(p.action() == Action::Petting);
  p.stroke(1, 10);
  CHECK(p.affection() == before + 1);
  p.stroke(1000000, 20);
  CHECK(p.affection() == Pet::kMax);
  p.update(false, 20 + Pet::kPetHoldMs);
  CHECK(p.action() == Action::Happy);

  Pet q;
  q.begin({}, 0, false, 0);
  q.feed(0);
  q.stroke(500, 10);
  CHECK(q.action() == Action::Eating);
  CHECK(q.affection() == before);
}

static Gesture release(GestureReader& g, uint32_t t) { return g.update({}, t + Finger::kReleaseMs); }

// 模擬加速度計：up 是朝上的方向，敲擊是會很快衰減的震動。
struct Shaker {
  KnockDetector k;
  float up[3];
  int feeds = 0;
  uint32_t seed = 1;

  void add(float x, float y, float z) {
    auto noise = [this] {
      seed = seed * 1664525u + 1013904223u;
      return static_cast<float>(seed >> 16) / 65535 * 30 - 15;
    };
    feeds += k.add(up[0] * 1000 + x + noise(), up[1] * 1000 + y + noise(), up[2] * 1000 + z + noise());
  }
  void rest(int ms) {
    for (int i = 0; i < ms / 2; i++) add(0, 0, 0);
  }
  // 往 (x, y, z) 方向敲，最強 mg，然後靜止到 ms。
  void knock(float x, float y, float z, float mg, int ms) {
    for (int i = 0; i < ms / 2; i++) {
      const float v = mg * expf(-i / 5.0f) * cosf(i * 1.5f);
      add(x * v, y * v, z * v);
    }
  }
  // 沿 (x, y, z) 來回晃。
  void sway(float x, float y, float z, float mg, float hz, int ms) {
    for (int i = 0; i < ms / 2; i++) {
      const float v = mg * sinf(i * 2 * 3.14159f * hz / KnockDetector::kHz);
      add(x * v, y * v, z * v);
    }
  }
};

static void knockingOnTop() {
  const float ups[][3] = {{0, 1, 0}, {0, -1, 0}, {1, 0, 0}, {0, 0, 1}, {0.6f, 0.8f, 0}};
  for (const auto& u : ups) {
    Shaker s{{}, {u[0], u[1], u[2]}};
    auto top = [&](float mg, int ms) { s.knock(-u[0], -u[1], -u[2], mg, ms); };
    s.rest(1000);
    CHECK(s.feeds == 0);
    for (float mg : {500.0f, 1500.0f, 6000.0f}) {
      s.feeds = 0;
      top(mg, 250);
      CHECK(s.feeds == 0);  // 只敲一下
      top(mg, 250);
      CHECK(s.feeds == 1);
      top(mg, 1500);
      CHECK(s.feeds == 1);  // 多敲一下不會多餵
    }
    s.feeds = 0;
    top(1500, 1000);  // 隔太久
    top(1500, 1000);
    CHECK(s.feeds == 0);
    top(1500, 100);  // 中間碰了螢幕
    s.k.ignore();
    top(1500, 1000);
    CHECK(s.feeds == 0);
    for (int i = 0; i < 2; i++) s.knock(u[2] ? 1 : -u[1], u[0], 0, 1500, 250);  // 敲側面
    s.rest(1000);
    CHECK(s.feeds == 0);
  }
}

static void movingIsNotKnocking() {
  Shaker s{{}, {0, 1, 0}};
  s.rest(1000);
  s.sway(0, 1, 0, 400, 2, 5000);  // 走路
  s.rest(1000);
  s.sway(1, 0.3f, 0, 1800, 5, 3000);  // 搖晃
  s.rest(1000);
  s.sway(0.5f, 1, 0, 300, 1, 1500);  // 拿起來再放到桌上
  s.knock(0, 1, 0, 2000, 1000);
  CHECK(s.feeds == 0);

  s.up[1] = 0;  // 換個姿勢，等一下就能再敲
  s.up[2] = 1;
  s.rest(3000);
  CHECK(s.feeds == 0);
  s.knock(0, 0, -1, 1500, 250);
  s.knock(0, 0, -1, 1500, 250);
  CHECK(s.feeds == 1);
}

static void slidingStrokes() {
  GestureReader g;
  g.update({true, 80, 120}, 0);
  CHECK(g.update({true, 85, 120}, 10).strokePx == 0);  // 手指輕微晃動
  CHECK(g.update({true, 110, 120}, 20).strokePx == 30);
  CHECK(g.update({true, 110, 160}, 30).strokePx == 40);
  CHECK(g.update({true, 5, 160}, 40).strokePx == 0);  // 滑出範圍
  release(g, 40);

  g.update({true, 10, 20}, 1000);  // 從外面開始不算
  CHECK(g.update({true, 120, 120}, 1010).strokePx == 0);
}

static void powerKeyNeedsFreshHold() {
  PowerKey k;
  CHECK(!k.update(true, 0));  // 開機時一直按著
  CHECK(!k.update(true, 60000));
  k.update(false, 60010);
  k.update(false, 60010 + PowerKey::kReleaseMs);
  CHECK(!k.update(true, 61000));
  CHECK(!k.update(true, 61000 + PowerKey::kHoldMs - 1));
  CHECK(k.update(true, 61000 + PowerKey::kHoldMs));
  CHECK(!k.update(true, 90000));  // 一次長按只回報一次
}

static void everyWordHasGlyphs() {
  std::vector<uint16_t> px(kScreenW * kScreenH);
  Canvas c(px.data());
  for (Action a : {Action::Idle, Action::Hungry, Action::Sleeping, Action::Eating, Action::Petting, Action::Happy, Action::Full})
    CHECK(c.text(message(a), 0, 0, 1, 1));
  CHECK(!c.text("龘", 0, 0, 1, 1));
  CHECK(!c.text("\xE7\x94", 0, 0, 1, 1));  // 截斷的 UTF-8 不會讀過頭
  CHECK(Canvas::textWidth("男爵", 2) == 48);
  CHECK(Canvas::textWidth("男爵 07:05", 2) == 132);
  Pet p;
  p.begin({}, 0, false, 0);
  for (int m : {-1, 0, 83, 1439}) CHECK(drawHome(c, p, {false, m, false}, 0));
  p.begin({}, 90000, false, 0);
  CHECK(p.action() == Action::Hungry);
  CHECK(drawHome(c, p, {false, 0, true}, 0));
  for (int m : {0, 754, 1439}) CHECK(drawTimeSetter(c, TimeSetter(m)));
}

static void artIsSound() {
  for (const Sprite* s : {&kIdle, &kEat, &kPet, &kHappy, &kHungry, &kSleep}) {
    CHECK(s->w * kScale == 144 && s->h * kScale == 144);
    CHECK(s->frames > 1 && s->frameMs > 0);
  }
  for (const Sprite* s : {&kBgDay, &kBgNight, &kBgClock}) CHECK(s->w * kScale == kScreenW && s->h * kScale == kScreenH);
  auto fits = [](const Sprite& s, const Rect& r) { return s.frames == 2 && s.w * kScale == r.w && s.h * kScale == r.h; };
  CHECK(fits(kPlus, kHourUp) && fits(kPlus, kMinuteUp));
  CHECK(fits(kMinus, kHourDown) && fits(kMinus, kMinuteDown));
  CHECK(fits(kSmall, kCancel) && fits(kSmall, kDone));
}

static void drawingStaysInside() {  // 四個角落外都放圖，由 sanitizer 抓越界
  std::vector<uint16_t> px(kScreenW * kScreenH);
  Canvas c(px.data());
  for (int x : {-100, kScreenW - 10, kScreenW + 50})
    for (int y : {-100, kScreenH - 10, kScreenH + 50}) c.sprite(kIdle, 0, x, y, 2);
  c.sprite(kIdle, kIdle.frames, 0, 0, 1);
}

static void nightTime() {
  Pet p;
  p.begin({}, 0, true, 0);
  CHECK(p.action() == Action::Sleeping);
  const int before = p.satiety();
  p.update(true, Pet::kDecayMs * 50);  // 睡覺不會餓
  CHECK(p.satiety() == before);
  uint32_t t = Pet::kDecayMs * 50;
  CHECK(p.feed(t));  // 半夜還是可以餵，吃完繼續睡
  p.update(true, t += Pet::kEatMs);
  CHECK(p.satiety() == before + Pet::kCookie);
  p.update(true, t += Pet::kHappyMs);
  CHECK(p.action() == Action::Sleeping);
  p.update(false, t + 1);
  CHECK(p.action() == Action::Idle);
}

static void awayTime() {
  const uint32_t noon = epochFrom(2026, 12, 30, 12, 0, 0);
  CHECK(awakeSeconds(noon, noon + 3600) == 3600);
  CHECK(awakeSeconds(noon, noon + kDaySec) == 15 * 3600);
  CHECK(awakeSeconds(epochFrom(2026, 12, 30, 22, 0, 0), epochFrom(2026, 12, 31, 7, 0, 0)) == 0);
  CHECK(awakeSeconds(epochFrom(2026, 12, 30, 21, 0, 0), epochFrom(2026, 12, 31, 8, 0, 0)) == 7200);
  CHECK(awakeSeconds(noon, noon) == 0);
  CHECK(awakeSeconds(noon, noon - 5) == 0);  // 時鐘被往回調

  SaveData s;
  s.satiety = 80;
  s.hungerMs = Pet::kDecayMs - 1000;
  Pet p;
  p.begin(s, 1, false, 0);  // 前次的零頭接著算
  CHECK(p.satiety() == 79);
  p.begin(s, awakeSeconds(noon, noon + kDaySec), false, 0);
  CHECK(p.action() == Action::Hungry);
  p.begin(s, UINT32_MAX, false, 0);
  CHECK(p.satiety() == 0);
}

static void nightHours() {
  auto at = [](int h, int m, int s) { return isNight(epochFrom(2026, 12, 30, h, m, s)); };
  CHECK(!at(21, 59, 59));
  CHECK(at(22, 0, 0));
  CHECK(at(0, 0, 0));
  CHECK(at(6, 59, 59));
  CHECK(!at(7, 0, 0));
}

static void clockChip() {
  uint32_t e = 0;
  const uint8_t good[kRtcRegs] = {0x56, 0x34, 0x21, 0x29, 2, 0x02, 0x28};  // 2028-02-29 21:34:56
  CHECK(decodeRtc(good, e));
  CHECK(e == epochFrom(2028, 2, 29, 21, 34, 56));
  CHECK(epochFrom(2026, 1, 1, 0, 0, 0) == kEarliestEpoch);
  int y, m, d;
  civilFrom(e, y, m, d);
  CHECK(y == 2028 && m == 2 && d == 29);
  auto bad = [&](int reg, uint8_t v) {
    uint8_t r[kRtcRegs];
    for (size_t i = 0; i < kRtcRegs; i++) r[i] = good[i];
    r[reg] = v;
    return !decodeRtc(r, e);
  };
  CHECK(bad(0, 0xD6));  // 震盪器停過
  CHECK(bad(1, 0x5A));  // 不是 BCD
  CHECK(bad(2, 0x24));
  CHECK(bad(3, 0x30));  // 2 月 30 日
  CHECK(bad(3, 0x00));
  CHECK(bad(5, 0x13));
  CHECK(bad(6, 0x00));  // 2000 年：從沒設定過
  const uint8_t ff[kRtcRegs] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
  CHECK(!decodeRtc(ff, e));
}

static void savesAreChecked() {
  SaveData s;
  s.satiety = 77;
  s.affection = 100;
  s.strokePx = 59;
  s.hungerMs = Pet::kDecayMs - 1;
  s.epoch = 0xFEDCBA98;
  uint8_t b[kSaveBytes];
  encodeSave(s, b);
  SaveData r;
  CHECK(decodeSave(b, sizeof(b), r));
  CHECK(r.satiety == 77 && r.affection == 100 && r.strokePx == 59 && r.hungerMs == s.hungerMs && r.epoch == s.epoch);

  SaveData kept;
  CHECK(!decodeSave(b, sizeof(b) - 1, kept));
  CHECK(!decodeSave(b, 0, kept));
  for (int i : {0, 1, 2, 3, 4, 11}) {  // 標記、版本、三個數值、hungerMs 的最高位元組
    uint8_t broken[kSaveBytes];
    for (size_t k = 0; k < kSaveBytes; k++) broken[k] = b[k];
    broken[i] = 0xFF;
    CHECK(!decodeSave(broken, sizeof(broken), kept));
  }
  CHECK(kept.satiety == SaveData{}.satiety);  // 失敗時不動原本的內容

  Pet p;  // 存檔再讀回來是同一隻貓
  p.begin(s, 0, false, 0);
  const SaveData again = p.save();
  CHECK(again.satiety == 77 && again.affection == 100 && again.strokePx == 59 && again.hungerMs == s.hungerMs);
}

static void autosaveRetries() {
  Autosave a;
  CHECK(!a.due(100000));
  a.changed(1000);
  a.changed(3000);  // 持續變動不會一直往後延
  CHECK(!a.due(1000 + Autosave::kDelayMs - 1));
  CHECK(a.due(1000 + Autosave::kDelayMs));
  a.stored(false, 6000);  // 失敗：之後沒有新變動也要再試
  CHECK(!a.due(6001));
  CHECK(a.due(6000 + Autosave::kDelayMs));
  a.stored(true, 11000);
  CHECK(!a.due(100000));
}

static Touch middle(const Rect& r) { return {true, r.x + r.w / 2, r.y + r.h / 2}; }

static void settingTheTime() {
  using R = TimeSetter::Result;
  TimeSetter t(23 * 60 + 59);
  auto tap = [&t](const Rect& r, uint32_t at) {
    t.update(middle(r), at);
    return t.update({}, at + Finger::kReleaseMs);
  };
  CHECK(tap(kMinuteUp, 0) == R::None);
  CHECK(t.minutes() == 23 * 60);  // 分鐘繞回 0，不進位
  tap(kHourUp, 1000);
  CHECK(t.minutes() == 0);
  tap(kHourDown, 2000);
  tap(kMinuteDown, 3000);
  CHECK(t.minutes() == 23 * 60 + 59);

  TimeSetter h(0);  // 按住連續跳
  h.update(middle(kMinuteUp), 0);
  h.update(middle(kMinuteUp), TimeSetter::kRepeatAfterMs - 1);
  CHECK(h.minutes() == 1);
  h.update(middle(kMinuteUp), TimeSetter::kRepeatAfterMs);
  CHECK(h.minutes() == 2);
  h.update(middle(kMinuteUp), TimeSetter::kRepeatAfterMs + TimeSetter::kRepeatEveryMs);
  CHECK(h.minutes() == 3);

  CHECK(tap(kDone, 9000) == R::Done);
  CHECK(tap(kCancel, 10000) == R::Cancel);
  t.update(middle(kDone), 11000);  // 滑開就不算
  t.update(middle(kCancel), 11010);
  CHECK(t.update({}, 11010 + Finger::kReleaseMs) == R::None);

  GestureReader g;
  g.update(middle(kClockTouch), 0);
  const Gesture end = g.update({}, Finger::kReleaseMs);
  CHECK(end.clock);
}

static void savePpm(const char* name, const std::vector<uint16_t>& px) {
  const char* dir = getenv("SCREENS_DIR");
  if (!dir) return;
  FILE* f = fopen((std::string(dir) + "/" + name + ".ppm").c_str(), "wb");
  if (!f) return;
  fprintf(f, "P6 %d %d 255\n", kScreenW, kScreenH);
  for (uint16_t v : px) {
    const uint8_t rgb[3] = {static_cast<uint8_t>((v >> 11) * 255 / 31), static_cast<uint8_t>((v >> 5 & 63) * 255 / 63),
                            static_cast<uint8_t>((v & 31) * 255 / 31)};
    fwrite(rgb, 1, 3, f);
  }
  fclose(f);
}

static void screens() {
  std::vector<uint16_t> px(kScreenW * kScreenH);
  Canvas c(px.data());
  auto home = [&](const char* name, const Pet& p, const Scene& s, uint32_t t) {
    CHECK(drawHome(c, p, s, t));
    savePpm(name, px);
  };
  Pet p;
  p.begin({}, 0, false, 0);
  home("1_idle", p, {false, 9 * 60 + 5, true}, 0);
  p.stroke(300, 0);
  home("2_petting", p, {false, 545, true}, 300);
  p.update(false, Pet::kPetHoldMs);
  p.feed(5000);
  home("3_drop", p, {false, 545, true}, 5380);
  home("3_eating", p, {false, 545, true}, 5000 + Pet::kDropMs + 200);
  p.begin({}, 0, true, 0);
  home("4_sleeping", p, {true, 22 * 60 + 40, true}, 0);
  p.begin({}, 90000, false, 0);
  home("5_hungry", p, {false, 545, true}, 150);
  p.begin({}, 0, false, 0);
  home("6_noclock", p, {false, -1, false}, 0);
  CHECK(drawTimeSetter(c, TimeSetter(21 * 60 + 5)));
  savePpm("7_setter", px);
}

int main() {
  feedingFillsUp();
  neverOverfull();
  getsHungry();
  clockWraps();
  strokingRaisesAffection();
  knockingOnTop();
  movingIsNotKnocking();
  slidingStrokes();
  powerKeyNeedsFreshHold();
  everyWordHasGlyphs();
  artIsSound();
  drawingStaysInside();
  nightTime();
  awayTime();
  nightHours();
  clockChip();
  savesAreChecked();
  autosaveRetries();
  settingTheTime();
  screens();
  puts(failures ? "測試失敗" : "全部通過");
  return failures ? 1 : 0;
}

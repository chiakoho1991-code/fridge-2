// 男爵核心邏輯的測試。
#include <stdio.h>
#include <stdlib.h>

#include <string>
#include <vector>

#include "../baron/src/core/canvas.h"
#include "../baron/src/core/gesture.h"
#include "../baron/src/core/pet.h"
#include "../baron/src/core/power_key.h"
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
  p.begin(1000);
  const int before = p.satiety();
  CHECK(p.feed(1000));
  CHECK(p.action() == Action::Eating);
  CHECK(!p.feed(1100));  // 還在吃，不能連按
  p.update(1000 + Pet::kEatMs - 1);
  CHECK(p.satiety() == before);
  p.update(1000 + Pet::kEatMs);
  CHECK(p.satiety() == before + Pet::kCookie);
  CHECK(p.action() == Action::Happy);
  p.update(1000 + Pet::kEatMs + Pet::kHappyMs);
  CHECK(p.action() == Action::Idle);
}

static void neverOverfull() {
  Pet p;
  p.begin(0);
  uint32_t t = 0;
  while (p.feed(t)) {
    t += Pet::kEatMs;
    p.update(t);
    CHECK(p.satiety() <= Pet::kMax);
  }
  CHECK(p.satiety() == Pet::kMax);
  CHECK(p.action() == Action::Full);
  p.update(t + Pet::kFullMs);
  CHECK(p.action() == Action::Idle);
}

static void getsHungry() {
  Pet p;
  p.begin(0);
  const int before = p.satiety();
  p.update(Pet::kDecayMs - 1);
  CHECK(p.satiety() == before);
  p.update(Pet::kDecayMs);
  CHECK(p.satiety() == before - 1);
  p.update(Pet::kDecayMs * (before - Pet::kHungryAt));
  CHECK(p.satiety() == Pet::kHungryAt);
  CHECK(p.action() == Action::Hungry);
  p.update(Pet::kDecayMs * 500u);
  CHECK(p.satiety() == 0);
  CHECK(p.feed(Pet::kDecayMs * 500u));
}

static void clockWraps() {  // millis() 繞回 0 前後，吃東西照常結束
  Pet p;
  const uint32_t start = UINT32_MAX - 1000;
  p.begin(start);
  p.feed(start);
  p.update(start + 500);
  CHECK(p.action() == Action::Eating);
  p.update(start + Pet::kEatMs);
  CHECK(p.action() == Action::Happy);
}

static void strokingRaisesAffection() {
  Pet p;
  p.begin(0);
  const int before = p.affection();
  p.stroke(Pet::kStrokePxPerPoint - 1, 0);
  CHECK(p.affection() == before);
  CHECK(p.action() == Action::Petting);
  p.stroke(1, 10);
  CHECK(p.affection() == before + 1);
  p.stroke(1000000, 20);
  CHECK(p.affection() == Pet::kMax);
  p.update(20 + Pet::kPetHoldMs);
  CHECK(p.action() == Action::Happy);

  Pet q;
  q.begin(0);
  q.feed(0);
  q.stroke(500, 10);
  CHECK(q.action() == Action::Eating);
  CHECK(q.affection() == before);
}

static Gesture release(GestureReader& g, uint32_t t) { return g.update({}, t + GestureReader::kReleaseMs); }

static void tapFeeds() {
  GestureReader g;
  const Touch button{true, 120, 245};
  CHECK(!g.update(button, 0).feed);
  CHECK(g.feedPressed());
  CHECK(!g.update({}, 10).feed);  // 漏讀一次不算放開
  CHECK(g.feedPressed());
  g.update(button, 20);
  CHECK(release(g, 20).feed);
  CHECK(!g.feedPressed());
  CHECK(!g.update({}, 500).feed);  // 只算一次

  g.update(button, 1000);  // 滑出按鈕就取消
  g.update({true, 120, 100}, 1010);
  CHECK(!g.feedPressed());
  CHECK(!release(g, 1010).feed);

  g.update({true, 120, 100}, 2000);  // 從男爵身上滑到按鈕也不算
  g.update(button, 2010);
  CHECK(!release(g, 2010).feed);
}

static void slidingStrokes() {
  GestureReader g;
  g.update({true, 80, 120}, 0);
  CHECK(g.update({true, 85, 120}, 10).strokePx == 0);  // 手指輕微晃動
  CHECK(g.update({true, 110, 120}, 20).strokePx == 30);
  CHECK(g.update({true, 110, 160}, 30).strokePx == 40);
  CHECK(g.update({true, 5, 160}, 40).strokePx == 0);  // 滑出範圍
  CHECK(!release(g, 40).feed);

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
  for (Action a : {Action::Idle, Action::Hungry, Action::Eating, Action::Petting, Action::Happy, Action::Full})
    CHECK(c.text(message(a), 0, 0, 1, 1));
  CHECK(c.text("餵餅乾", 0, 0, 1, 1));
  CHECK(!c.text("龘", 0, 0, 1, 1));
  CHECK(!c.text("\xE7\x94", 0, 0, 1, 1));  // 截斷的 UTF-8 不會讀過頭
  CHECK(Canvas::textWidth("男爵", 2) == 48);
}

static void artIsSound() {
  for (const Sprite* s : {&kIdle, &kEat, &kPet, &kHappy, &kHungry, &kSleep}) {
    CHECK(s->w * kCatScale == 144 && s->h * kCatScale == 144);
    CHECK(s->frames > 1 && s->frameMs > 0);
  }
}

static void drawingStaysInside() {  // 四個角落外都放圖，由 sanitizer 抓越界
  std::vector<uint16_t> px(kScreenW * kScreenH);
  Canvas c(px.data());
  for (int x : {-100, kScreenW - 10, kScreenW + 50})
    for (int y : {-100, kScreenH - 10, kScreenH + 50}) c.sprite(kIdle, 0, x, y, 2);
  c.sprite(kIdle, kIdle.frames, 0, 0, 1);
}

static void saveScreen(const char* name, const Pet& p, bool pressed, uint32_t t) {
  std::vector<uint16_t> px(kScreenW * kScreenH);
  Canvas c(px.data());
  draw(c, p, pressed, t);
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
  Pet p;
  p.begin(0);
  saveScreen("1_idle", p, false, 0);
  p.stroke(300, 0);
  saveScreen("2_petting", p, false, 300);
  p.update(Pet::kPetHoldMs);
  p.update(Pet::kPetHoldMs + Pet::kHappyMs);
  p.feed(5000);
  saveScreen("3_eating", p, true, 5200);
  p.update(5000 + Pet::kEatMs);
  saveScreen("4_happy", p, false, 5000 + Pet::kEatMs + 200);
  Pet h;
  h.begin(0);
  h.update(Pet::kDecayMs * 40);
  saveScreen("5_hungry", h, false, Pet::kDecayMs * 40 + 150);
}

int main() {
  feedingFillsUp();
  neverOverfull();
  getsHungry();
  clockWraps();
  strokingRaisesAffection();
  tapFeeds();
  slidingStrokes();
  powerKeyNeedsFreshHold();
  everyWordHasGlyphs();
  artIsSound();
  drawingStaysInside();
  screens();
  puts(failures ? "測試失敗" : "全部通過");
  return failures ? 1 : 0;
}

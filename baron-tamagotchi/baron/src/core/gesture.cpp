#include "gesture.h"

#include <math.h>

#include "layout.h"

namespace baron {

void Finger::update(const Touch& t, uint32_t nowMs) {
  pressed_ = t.down && !down_;
  released_ = !t.down && down_ && nowMs - seenMs_ >= kReleaseMs;
  if (released_) down_ = false;
  if (!t.down) return;
  if (pressed_) {
    startX_ = t.x;
    startY_ = t.y;
  }
  down_ = true;
  seenMs_ = nowMs;
  x_ = t.x;
  y_ = t.y;
}

static int distance(int x0, int y0, int x1, int y1) {
  return static_cast<int>(lroundf(hypotf(static_cast<float>(x1 - x0), static_cast<float>(y1 - y0))));
}

static bool within(const Finger& f, const Rect& r) { return r.has(f.startX(), f.startY()) && r.has(f.x(), f.y()); }

bool GestureReader::feedPressed() const { return finger_.down() && within(finger_, kFeedTouch); }

Gesture GestureReader::update(const Touch& t, uint32_t nowMs) {
  Gesture g;
  finger_.update(t, nowMs);
  if (finger_.released()) {
    g.feed = within(finger_, kFeedTouch);
    g.clock = within(finger_, kClockTouch);
  }
  if (!finger_.down()) return g;

  const int x = finger_.x(), y = finger_.y();
  if (finger_.pressed()) {
    stroking_ = false;
    lastX_ = x;
    lastY_ = y;
  }
  if (!kCatArea.has(finger_.startX(), finger_.startY())) return g;
  if (!stroking_ && distance(finger_.startX(), finger_.startY(), x, y) >= kStrokeStartPx) stroking_ = true;
  if (stroking_) {
    if (kCatArea.has(x, y)) g.strokePx = distance(lastX_, lastY_, x, y);
    lastX_ = x;
    lastY_ = y;
  }
  return g;
}

}  // namespace baron

#include "gesture.h"

#include <math.h>

#include "layout.h"

namespace baron {

static int distance(int x0, int y0, int x1, int y1) {
  return static_cast<int>(lroundf(hypotf(static_cast<float>(x1 - x0), static_cast<float>(y1 - y0))));
}

Gesture GestureReader::update(const Touch& t, uint32_t nowMs) {
  Gesture g;
  if (!t.down) {
    if (down_ && nowMs - lastDownMs_ >= kReleaseMs) {
      g.feed = onButton_;
      down_ = false;
      onButton_ = false;
    }
    return g;
  }

  lastDownMs_ = nowMs;
  if (!down_) {
    down_ = true;
    startedOnButton_ = kFeedTouch.has(t.x, t.y);
    startedOnCat_ = kCatArea.has(t.x, t.y);
    stroking_ = false;
    startX_ = lastX_ = t.x;
    startY_ = lastY_ = t.y;
  }
  onButton_ = startedOnButton_ && kFeedTouch.has(t.x, t.y);

  if (startedOnCat_) {
    if (!stroking_ && distance(startX_, startY_, t.x, t.y) >= kStrokeStartPx) stroking_ = true;
    if (stroking_) {
      if (kCatArea.has(t.x, t.y)) g.strokePx = distance(lastX_, lastY_, t.x, t.y);
      lastX_ = t.x;
      lastY_ = t.y;
    }
  }
  return g;
}

}  // namespace baron

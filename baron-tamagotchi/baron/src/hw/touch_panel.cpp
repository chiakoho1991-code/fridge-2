#include "touch_panel.h"

#include <TouchDrvCST.hpp>

#include "../../config.h"
#include "../core/layout.h"

namespace touch_panel {

static TouchDrvCST816 chip;
static bool ok = false;

bool begin(TwoWire& wire) {
  chip.setPins(PIN_TP_RST, PIN_TP_INT);
  ok = chip.begin(wire, CST816_SLAVE_ADDRESS, PIN_I2C_SDA, PIN_I2C_SCL);
  return ok;
}

baron::Touch read() {
  if (!ok) return {};
  const TouchPoints& pts = chip.getTouchPoints();
  if (!pts.hasPoints()) return {};
  const TouchPoint& p = pts.getPoint(0);
  // 畫面轉了 180°，觸控晶片沒有，兩軸都要反過來。
  const int x = baron::kScreenW - 1 - p.x, y = baron::kScreenH - 1 - p.y;
  if (x < 0 || y < 0) return {};
  return {true, x, y};
}

}  // namespace touch_panel

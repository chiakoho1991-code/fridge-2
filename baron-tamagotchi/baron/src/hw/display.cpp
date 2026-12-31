#include "display.h"

#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#include <esp_heap_caps.h>
#include <string.h>

#include "../../config.h"
#include "../core/layout.h"

namespace display {

using baron::kScreenH;
using baron::kScreenW;

static Arduino_GFX* gfx = nullptr;
static uint16_t* drawn = nullptr;  // 正在畫的
static uint16_t* shown = nullptr;  // 螢幕上現在的
static bool first = true;

bool begin() {
  constexpr size_t kBytes = sizeof(uint16_t) * kScreenW * kScreenH;
  drawn = static_cast<uint16_t*>(heap_caps_calloc(1, kBytes, MALLOC_CAP_SPIRAM));
  shown = static_cast<uint16_t*>(heap_caps_calloc(1, kBytes, MALLOC_CAP_SPIRAM));
  if (!drawn || !shown) return false;
  auto* bus = new Arduino_ESP32SPI(PIN_LCD_DC, PIN_LCD_CS, PIN_LCD_SCK, PIN_LCD_MOSI);
  // 方向 2（天線朝下）；ST7789 有 320 列，上下各藏 20 列。
  gfx = new Arduino_ST7789(bus, PIN_LCD_RST, 2, true, kScreenW, kScreenH, 0, 20, 0, 20);
  return gfx->begin(LCD_SPI_HZ);
}

uint16_t* frame() { return drawn; }

void push() {
  constexpr size_t kRow = sizeof(uint16_t) * kScreenW;
  int top = 0, bottom = kScreenH - 1;
  if (!first) {
    auto same = [](int y) { return memcmp(drawn + y * kScreenW, shown + y * kScreenW, kRow) == 0; };
    while (top <= bottom && same(top)) top++;
    while (bottom > top && same(bottom)) bottom--;
    if (top > bottom) return;
  }
  first = false;
  gfx->draw16bitRGBBitmap(0, top, drawn + top * kScreenW, kScreenW, bottom - top + 1);
  memcpy(shown + top * kScreenW, drawn + top * kScreenW, kRow * (bottom - top + 1));
}

}  // namespace display

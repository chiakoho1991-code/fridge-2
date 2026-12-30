// view.h：把男爵的狀態畫成畫面。
#pragma once

#include <stdint.h>

#include "canvas.h"
#include "pet.h"

namespace baron {

// 目前狀態顯示的字；測試也用它確認每個字都在字型裡。
const char* message(Action a);

void draw(Canvas& c, const Pet& pet, bool feedPressed, uint32_t nowMs);

}  // namespace baron

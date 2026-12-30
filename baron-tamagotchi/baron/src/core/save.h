// save.h：存檔的格式。讀進來的內容全部檢查過才會使用。
#pragma once

#include <stddef.h>
#include <stdint.h>

namespace baron {

struct SaveData {
  int satiety = 60;
  int affection = 20;
  int strokePx = 0;       // 還沒湊滿 1 點好感度的滑動距離
  uint32_t hungerMs = 0;  // 還沒湊滿 1 點的飢餓時間
  uint32_t epoch = 0;     // 存檔時間；0 代表當時時鐘沒設定
};

constexpr size_t kSaveBytes = 16;
void encodeSave(const SaveData& s, uint8_t out[kSaveBytes]);
// 長度、版本或數值不對時回傳 false，out 不變。
bool decodeSave(const uint8_t* in, size_t len, SaveData& out);

}  // namespace baron

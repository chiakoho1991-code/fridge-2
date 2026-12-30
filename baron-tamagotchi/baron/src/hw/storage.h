// storage.h：把存檔放進 ESP32 的 NVS。寫到一半斷電時，舊的存檔還在。
#pragma once

#include "../core/save.h"

namespace storage {

bool begin();
bool load(baron::SaveData& out);  // 沒有存檔或內容不對時回傳 false，out 不變
bool store(const baron::SaveData& s);

}  // namespace storage

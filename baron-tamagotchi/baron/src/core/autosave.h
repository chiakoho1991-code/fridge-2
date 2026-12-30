// autosave.h：決定什麼時候存檔。有變動後等一下再存；存失敗就隔同樣的時間再試，直到成功。
#pragma once

#include <stdint.h>

namespace baron {

class Autosave {
 public:
  static constexpr uint32_t kDelayMs = 5000;  // 連續摸的時候不會一直寫

  void changed(uint32_t nowMs) {
    if (pending_) return;
    pending_ = true;
    sinceMs_ = nowMs;
  }
  bool due(uint32_t nowMs) const { return pending_ && nowMs - sinceMs_ >= kDelayMs; }
  void stored(bool ok, uint32_t nowMs) {  // 每次存檔後回報結果
    pending_ = !ok;
    sinceMs_ = nowMs;
  }

 private:
  bool pending_ = false;
  uint32_t sinceMs_ = 0;
};

}  // namespace baron

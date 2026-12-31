#include "motion.h"

#include <Arduino.h>

namespace motion {

// 暫存器與指令取自 CatWalk 的 imu_steps.cpp。
static constexpr uint8_t kWhoAmI = 0x00, kCtrl1 = 0x02, kCtrl2 = 0x03, kCtrl7 = 0x08, kCtrl8 = 0x09, kCtrl9 = 0x0A;
static constexpr uint8_t kFifoWatermark = 0x13, kFifoCtrl = 0x14, kFifoCount = 0x15, kFifoData = 0x17;
static constexpr uint8_t kStatusInt = 0x2D, kReset = 0x60;
static constexpr uint8_t kCmdAck = 0x00, kCmdResetFifo = 0x04, kCmdReadFifo = 0x05;
static constexpr uint8_t kChipId = 0x05;

static constexpr uint8_t kAccel8g500Hz = 0x24;    // CTRL2：±8 g、500 Hz
static constexpr uint8_t kFifoStream128 = 0x0E;  // 128 個取樣，滿了丟掉最舊的
static constexpr int kFifoBytes = 128 * 6;
static constexpr float kMgPerLsb = 1000.0f / 4096.0f;
static constexpr int kChunk = 126;           // Wire 緩衝區 128 bytes 內的完整取樣
static constexpr uint32_t kReadEveryMs = 30;
static constexpr int kMaxFailures = 30;      // 連續約一秒讀不到，才算沒反應

static TwoWire* bus = nullptr;
static uint8_t address = 0;
static bool found = false;
static int failures = 0;
static uint32_t readMs = 0;

static bool write(uint8_t reg, uint8_t value) {
  bus->beginTransmission(address);
  bus->write(reg);
  bus->write(value);
  return bus->endTransmission() == 0;
}

static bool read(uint8_t reg, uint8_t* out, int n) {
  bus->beginTransmission(address);
  bus->write(reg);
  if (bus->endTransmission(false) != 0 || bus->requestFrom(address, static_cast<uint8_t>(n)) != n) return false;
  for (int i = 0; i < n; i++) out[i] = static_cast<uint8_t>(bus->read());
  return true;
}

static bool waitDone(bool done) {
  const uint32_t start = millis();
  for (;;) {
    uint8_t s;
    if (read(kStatusInt, &s, 1) && static_cast<bool>(s & 0x80) == done) return true;
    if (millis() - start > 20) return false;
    delayMicroseconds(200);
  }
}

static bool command(uint8_t cmd) {
  if (!write(kCtrl9, cmd) || !waitDone(true)) return false;
  return write(kCtrl9, kCmdAck) && waitDone(false);
}

bool begin(TwoWire& wire) {
  bus = &wire;
  for (uint8_t a : {0x6B, 0x6A}) {
    address = a;
    uint8_t id;
    if (read(kWhoAmI, &id, 1) && id == kChipId) {
      found = true;
      break;
    }
  }
  if (!found) return false;
  write(kReset, 0xB0);
  delay(20);
  found = write(kCtrl1, 0x40) &&   // 連續讀取時位址自動加一
          write(kCtrl7, 0x00) &&
          write(kCtrl8, 0x80) &&   // CTRL9 指令的完成狀態放在 STATUSINT
          write(kCtrl2, kAccel8g500Hz) && write(kFifoWatermark, 0) && write(kFifoCtrl, kFifoStream128) &&
          command(kCmdResetFifo) && write(kCtrl7, 0x01);
  return found;
}

// 取樣數和狀態一次讀完，免得中間又多了一筆。
static bool drain(baron::KnockDetector& knocks, bool& knocked) {
  uint8_t cs[2];
  if (!read(kFifoCount, cs, 2)) return false;
  int bytes = 2 * ((cs[1] & 0x03) << 8 | cs[0]);
  bytes = min(bytes, kFifoBytes);
  bytes -= bytes % 6;
  if (bytes == 0) return false;  // 500 Hz 下過了 30 ms 一定有資料

  bool good = command(kCmdReadFifo);
  uint8_t buf[kChunk];
  for (int n; good && bytes > 0; bytes -= n) {
    n = min(bytes, kChunk);
    good = read(kFifoData, buf, n);
    for (int i = 0; good && i < n; i += 6) {
      auto axis = [&](int k) { return static_cast<int16_t>(buf[i + k] | buf[i + k + 1] << 8) * kMgPerLsb; };
      if (knocks.add(axis(0), axis(2), axis(4))) knocked = true;
    }
  }
  return write(kFifoCtrl, kFifoStream128) && good;  // 離開讀取模式，FIFO 才會繼續收
}

bool update(baron::KnockDetector& knocks, uint32_t nowMs) {
  if (!found || nowMs - readMs < kReadEveryMs) return false;
  readMs = nowMs;
  bool knocked = false;
  failures = drain(knocks, knocked) ? 0 : min(failures + 1, kMaxFailures);
  return knocked;
}

bool ok() { return found && failures < kMaxFailures; }

}  // namespace motion

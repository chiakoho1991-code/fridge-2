#include "rtc_clock.h"

#include <Arduino.h>
#include <RtcDrv.hpp>

#include "../../config.h"
#include "../core/clock.h"

namespace rtc_clock {

static constexpr int kTries = 3;  // 重新啟動後第一次偶爾讀不到
static constexpr uint8_t kSecondsReg = 0x04;

static SensorPCF85063 chip;
static bool found = false;
static bool known = false;
static uint32_t epoch = 0;
static uint32_t epochMs = 0;  // epoch 對應的 millis()

static bool readChip(uint32_t& out) {
  uint8_t regs[baron::kRtcRegs];
  return found && chip.readRegBuff(kSecondsReg, regs, sizeof(regs)) == 0 && baron::decodeRtc(regs, out);
}

static uint32_t buildDay() {  // 編譯當天的午夜
  static const char kMonths[] = "JanFebMarAprMayJunJulAugSepOctNovDec";
  const char mon[4] = {__DATE__[0], __DATE__[1], __DATE__[2], 0};
  const int month = static_cast<int>(strstr(kMonths, mon) - kMonths) / 3 + 1;
  return baron::epochFrom(atoi(__DATE__ + 7), month, atoi(__DATE__ + 4), 0, 0, 0);
}

bool begin(TwoWire& wire) {
  for (int i = 0; i < kTries && !found; i++) {
    if (i) delay(10);
    found = chip.begin(wire, PIN_I2C_SDA, PIN_I2C_SCL);
  }
  for (int i = 0; i < kTries && !known; i++) known = readChip(epoch);
  epochMs = millis();
  return found;
}

void update(uint32_t nowMs) {
  if (!known || nowMs - epochMs < 1000) return;
  uint32_t read;
  if (readChip(read)) {
    epoch = read;
    epochMs = nowMs;
  } else {
    const uint32_t s = (nowMs - epochMs) / 1000;
    epoch += s;
    epochMs += s * 1000;
  }
}

bool valid() { return known; }
uint32_t now() { return epoch; }

bool setMinutes(int minuteOfDay) {
  const uint32_t day = known ? epoch - epoch % baron::kDaySec : buildDay();
  epoch = day + static_cast<uint32_t>(minuteOfDay) * 60;
  epochMs = millis();
  known = true;
  int y, m, d;
  baron::civilFrom(epoch, y, m, d);
  for (int i = 0; found && i < kTries; i++) {
    chip.setDateTime(RTC_DateTime(y, m, d, minuteOfDay / 60, minuteOfDay % 60, 0));
    uint32_t back;
    if (readChip(back) && back - epoch <= 1) return true;
  }
  found = false;  // 不再讀晶片，免得舊時間蓋掉剛設定的
  return false;
}

}  // namespace rtc_clock

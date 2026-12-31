#include "clock.h"

#include <algorithm>

namespace baron {

// 公曆日期與天數互換（Howard Hinnant 的演算法，公有領域）。
static int32_t daysFrom(int y, int m, int d) {
  y -= m <= 2;
  const int era = y / 400, yoe = y - era * 400;
  const int doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  return era * 146097 + yoe * 365 + yoe / 4 - yoe / 100 + doy - 719468;
}

uint32_t epochFrom(int year, int month, int day, int hour, int minute, int second) {
  return static_cast<uint32_t>(daysFrom(year, month, day)) * kDaySec + hour * 3600u + minute * 60u + second;
}

void civilFrom(uint32_t epoch, int& year, int& month, int& day) {
  const int z = static_cast<int>(epoch / kDaySec) + 719468;
  const int era = z / 146097, doe = z - era * 146097;
  const int yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  const int doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153;
  day = doy - (153 * mp + 2) / 5 + 1;
  month = mp < 10 ? mp + 3 : mp - 9;
  year = yoe + era * 400 + (month <= 2);
}

bool isNight(uint32_t epoch) {
  const int hour = static_cast<int>(epoch % kDaySec / 3600);
  return hour >= kSleepHour || hour < kWakeHour;
}

uint32_t awakeSeconds(uint32_t from, uint32_t to) {
  if (to <= from) return 0;
  constexpr uint32_t kWake = kWakeHour * 3600, kSleep = kSleepHour * 3600;
  // 從 1970 年起累計醒著的秒數，兩個相減。
  auto total = [&](uint32_t t) { return t / kDaySec * (kSleep - kWake) + std::clamp(t % kDaySec, kWake, kSleep) - kWake; };
  return total(to) - total(from);
}

static bool bcd(uint8_t raw, int lo, int hi, int& out) {
  if ((raw & 0x0F) > 9 || (raw >> 4) > 9) return false;
  out = (raw >> 4) * 10 + (raw & 0x0F);
  return out >= lo && out <= hi;
}

bool decodeRtc(const uint8_t r[kRtcRegs], uint32_t& epoch) {
  if (r[0] & 0x80) return false;  // 震盪器停過，時間不可信
  int s, mi, h, d, mo, y;
  if (!bcd(r[0] & 0x7F, 0, 59, s) || !bcd(r[1] & 0x7F, 0, 59, mi) || !bcd(r[2] & 0x3F, 0, 23, h) ||
      !bcd(r[3] & 0x3F, 1, 31, d) || !bcd(r[5] & 0x1F, 1, 12, mo) || !bcd(r[6], 0, 99, y))
    return false;
  const uint32_t e = epochFrom(2000 + y, mo, d, h, mi, s);
  int y2, mo2, d2;
  civilFrom(e, y2, mo2, d2);
  if (mo2 != mo || d2 != d || e < kEarliestEpoch) return false;  // 例如 2 月 30 日
  epoch = e;
  return true;
}

}  // namespace baron

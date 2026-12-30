// clock.h：時間換算。時鐘存的是當地時間（沒有時區），epoch 是從 1970-01-01 起算的秒數。
#pragma once

#include <stddef.h>
#include <stdint.h>

namespace baron {

constexpr uint32_t kDaySec = 86400;
constexpr int kSleepHour = 22;  // 晚上 10 點睡
constexpr int kWakeHour = 7;    // 早上 7 點起
constexpr uint32_t kEarliestEpoch = 1767225600;  // 2026-01-01；比這更早代表沒設定過
constexpr size_t kRtcRegs = 7;  // PCF85063 的秒、分、時、日、星期、月、年（0x04 起）

uint32_t epochFrom(int year, int month, int day, int hour, int minute, int second);
void civilFrom(uint32_t epoch, int& year, int& month, int& day);

inline int minuteOfDay(uint32_t epoch) { return static_cast<int>(epoch % kDaySec / 60); }
bool isNight(uint32_t epoch);
// 兩個時間之間，男爵醒著的秒數（睡覺時不會餓）。to 比 from 早時為 0。
uint32_t awakeSeconds(uint32_t from, uint32_t to);

// 解讀時鐘晶片的暫存器。晶片說它停過、內容不是真的日期，或早於 2026 年，都回傳 false。
bool decodeRtc(const uint8_t regs[kRtcRegs], uint32_t& epoch);

}  // namespace baron

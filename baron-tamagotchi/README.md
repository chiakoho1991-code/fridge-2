# 男爵電子雞

橘白貓「男爵」的電子雞韌體，給 Waveshare **ESP32-S3-Touch-LCD-1.69（Touch 版 V2.1）**。
個人自用，改自 bryan.thebuilder 的 [CatWalk](https://github.com/bryanlin850/tamagotchi-step-counter) 單機版的硬體設定。

> 目前是 0.2.3。已在電腦上編譯並通過測試，**還沒在實體板子上確認**。
> 男爵和介面的圖由 Codex 繪製。

## 功能

- 待機：呼吸、眨眼、搖尾巴；飽足度 30 以下會喊餓
- 餵餅乾：在頂端輕敲兩下，餅乾會掉下來，吃完飽足度 +20。敲側面、拿起來、走路或搖晃都不算
- 摸摸：手指在男爵身上滑動，好感度上升
- 睡覺：晚上 10 點睡、早上 7 點起。半夜還是可以餵和摸，之後會繼續睡
- 肚子餓：醒著時每 10 分鐘飽足度 -1，睡覺時不會餓。關機期間也照算
- 時間：第一次開機會問現在幾點；之後點畫面上方的時間可以重新設定
- 存檔：飽足度、好感度有變動後約 5 秒存進 NVS，關機時也會存
- 關機：按住 PWR 5 秒。用電池時放開就關；接著 USB 時會熄屏，再按 PWR 重新啟動

作息時間在 `src/core/clock.h` 的 `kSleepHour`、`kWakeHour`，餓的速度在 `src/core/pet.h` 的 `kDecayMs`。

沒裝時鐘電池時，完全斷電後時間會消失，要重新設定，那段離開的時間也不會算進飢餓。

還沒有：計步、自動熄屏、低電量保護。螢幕會一直亮，**測試時只接 USB，先不要接電池**。

## 燒錄

先用[官方燒錄頁](https://techbryan.com/tamagotchi-guide/flash)裝原版單機版，確認螢幕和觸控正常，再換成男爵版。

| 檔案 | 位址 | 用途 |
| --- | --- | --- |
| `baron-full.bin` | `0x0` | 第一次安裝。會清除板子上的存檔，包括原版的貓 |
| `baron.ino.bin` | `0x10000` | 之後更新，保留存檔 |

```bash
esptool --chip esp32s3 write-flash 0x0 build/baron-full.bin
```

找不到板子時：拔掉 USB，按住 BOOT 再插上，然後放開重試。燒完拔掉重插。

開機後，序列埠（115200）每 10 秒會印出螢幕、觸控、六軸、時鐘的狀態，每次觸碰會印出座標，
每次震動會印出強度和方向；敲了沒反應或太敏感，依這些數字調整 `src/core/knock.h` 的門檻。

## 編譯

```bash
arduino-cli config add board_manager.additional_urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core update-index
arduino-cli core install esp32:esp32@3.3.12
arduino-cli lib install "SensorLib@0.5.1" "GFX Library for Arduino@1.6.9"
tools/build.sh
```

## 結構

```
art/        男爵的圖（CODEX_BRIEF.md）和 ui/ 介面圖（UI_BRIEF.md）、檢查程式
baron/      Arduino 專案
  config.h    腳位
  src/core/   狀態、手勢、敲擊、時間、存檔格式、畫面（純 C++，可在電腦上測試）
  src/hw/     電源、螢幕、觸控、六軸、時鐘晶片、NVS
  src/art/    由 tools/ 產生的圖和字
test/       make -C test
tools/      編譯、轉圖、轉字型
```

換圖：更新 `art/` 或 `art/ui/` 裡的 PNG，執行 `python tools/make_art.py`，再編譯。
（`ui_button.png` 目前沒用到，餵食已改成敲擊。）
`view.cpp` 裡的中文有增減時，要重跑 `tools/make_font.py`。

## 接下來

1. 0.1.0：待機、餵食、摸摸
2. 0.2.0：NVS 存檔、RTC 時間、離線多久會餓、晚上睡覺 ← 目前
3. 0.3.0：計步、步數換餅乾、閒置熄屏、觸控或搖晃喚醒、低電量保護

## 接電池前

核對電池紅（+）黑（−）線和板上 BAT 座的標示。有些電池線序相反，插反可能燒板。

## 授權

硬體設定改寫自 CatWalk，適用 PolyForm Noncommercial 1.0.0（見 [LICENSE.md](LICENSE.md)）：
可以自己做、修改、分享，**不可販售或商業使用**。
中文字型是俐方體 11 號（SIL OFL 1.1，見 `licenses/`）。

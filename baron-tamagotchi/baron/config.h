// 男爵電子雞的腳位與版本。
// 腳位取自 CatWalk 原始程式 on-its-own/catwalk_egg/config.h（Copyright 2026 Bryan Lin），
// 適用 Waveshare ESP32-S3-Touch-LCD-1.69 的 V2.1 板。舊版板子的 SYS_EN、SYS_OUT 腳位不同，不能用。
#pragma once

#define BARON_VERSION "0.1.0"

constexpr int PIN_SYS_EN = 41;   // 電源鎖定：開機立刻拉 HIGH，否則用電池時放開 PWR 就斷電
constexpr int PIN_SYS_OUT = 40;  // PWR 鍵，按下為 LOW
constexpr int PIN_LCD_BL = 15;   // 背光 PWM
constexpr int PIN_BAT_ADC = 1;   // 電池電壓的三分之一
constexpr int PIN_I2C_SDA = 11;  // 觸控、QMI8658、PCF85063 共用
constexpr int PIN_I2C_SCL = 10;
constexpr int PIN_LCD_DC = 4;    // ST7789
constexpr int PIN_LCD_CS = 5;
constexpr int PIN_LCD_SCK = 6;
constexpr int PIN_LCD_MOSI = 7;
constexpr int PIN_LCD_RST = 8;
constexpr int PIN_TP_RST = 13;   // CST816T
constexpr int PIN_TP_INT = 14;

constexpr int BACKLIGHT_DUTY = 128;  // 滿格 255
constexpr int LCD_SPI_HZ = 40000000;

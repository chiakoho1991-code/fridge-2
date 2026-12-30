#!/usr/bin/env bash
# 編譯男爵韌體，輸出到 build/：
#   baron.ino.bin   只有韌體，燒在 0x10000，會保留存檔
#   baron-full.bin  整顆映像，燒在 0x0，會清除存檔
# 需要 arduino-cli、esp32:esp32@3.3.12、SensorLib@0.5.1、GFX Library for Arduino@1.6.9（見 README.md）。
set -euo pipefail
cd "$(dirname "$0")/.."

FQBN="${FQBN:-esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=custom}"
arduino-cli compile --fqbn "$FQBN" --warnings default \
  --build-property "tools.ctags.pattern=/usr/bin/true" --output-dir build baron

DATA="$(arduino-cli config get directories.data)"
ESPTOOL="${ESPTOOL:-$(ls -d "$DATA"/packages/esp32/tools/esptool_py/*/esptool 2>/dev/null | sort -V | tail -1)}"
if [ -z "$ESPTOOL" ]; then
  echo "找不到 esptool" >&2
  exit 1
fi
"$ESPTOOL" --chip esp32s3 merge-bin -o build/baron-full.bin --flash-mode keep --flash-freq keep --flash-size 16MB \
  0x0 build/baron.ino.bootloader.bin 0x8000 build/baron.ino.partitions.bin 0x10000 build/baron.ino.bin

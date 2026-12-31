#!/usr/bin/env python3
"""檢查 art/ 和 art/ui/ 的 PNG，轉成韌體用的 baron/src/art/baron_art.cpp。"""
import subprocess
import sys
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
ART = ROOT / "art"
OUT = ROOT / "baron" / "src" / "art" / "baron_art.cpp"
SPRITES = [  # 檔名, C++ 名稱, 影格數, 每格毫秒（0：不是動畫）
    ("baron_idle", "kIdle", 8, 150),
    ("baron_eat", "kEat", 8, 100),
    ("baron_pet", "kPet", 6, 120),
    ("baron_happy", "kHappy", 6, 100),
    ("baron_hungry", "kHungry", 6, 150),
    ("baron_sleep", "kSleep", 6, 250),
    ("item_cookie", "kCookieIcon", 1, 0),
    ("item_heart", "kHeartIcon", 1, 0),
    ("ui/ui_bg_day", "kBgDay", 1, 0),
    ("ui/ui_bg_night", "kBgNight", 1, 0),
    ("ui/ui_bg_clock", "kBgClock", 1, 0),
    ("ui/ui_meter_food", "kMeterFood", 1, 0),
    ("ui/ui_meter_love", "kMeterLove", 1, 0),
    ("ui/ui_plate", "kPlate", 1, 0),
    ("ui/ui_plus", "kPlus", 2, 0),
    ("ui/ui_minus", "kMinus", 2, 0),
    ("ui/ui_small", "kSmall", 2, 0),
]


def rgb565(r, g, b):
    return (r >> 3) << 11 | (g >> 2) << 5 | b >> 3


def emit(name, var, frames, ms):
    im = Image.open(ART / f"{name}.png").convert("RGBA")
    w, h = im.width // frames, im.height
    palette, index, pixels = [0], {}, []
    for f in range(frames):
        for y in range(h):
            for x in range(w):
                r, g, b, a = im.getpixel((f * w + x, y))
                if not a:
                    pixels.append(0)
                    continue
                c = rgb565(r, g, b)
                if c not in index:
                    index[c] = len(palette)
                    palette.append(c)
                pixels.append(index[c])
    rows = "\n".join("    " + "".join(f"{p}," for p in pixels[i : i + w]) for i in range(0, len(pixels), w))
    return (
        f"static const uint16_t {var}Palette[] = {{{', '.join(f'0x{c:04X}' for c in palette)}}};\n"
        f"static const uint8_t {var}Pixels[] = {{\n{rows}\n}};\n"
        f"const Sprite {var} = {{{w}, {h}, {frames}, {ms}, {var}Palette, {var}Pixels}};\n"
    )


def main():
    for check in ("check_art.py", "check_ui.py"):
        if subprocess.run([sys.executable, str(ART / check)]).returncode:
            sys.exit("圖沒有通過檢查，沒有轉檔。")
    body = "\n".join(emit(*s) for s in SPRITES)
    OUT.write_text(
        "// 由 tools/make_art.py 從 art/ 產生，請勿手動修改。\n"
        f'#include "sprites.h"\n\nnamespace baron {{\n\n{body}\n}}  // namespace baron\n',
        encoding="utf-8",
    )
    print(f"已產生 {OUT.relative_to(ROOT)}")


if __name__ == "__main__":
    main()

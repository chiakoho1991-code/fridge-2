#!/usr/bin/env python3
"""把 art/ 的 PNG 轉成韌體用的 baron/src/art/baron_art.cpp。

art/ 裡 8 張正式圖都在就用正式圖；一張都沒有就用 art/placeholder/ 的暫代圖。
只有一部分時停下來，避免混用。"""
import subprocess
import sys
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
ART = ROOT / "art"
OUT = ROOT / "baron" / "src" / "art" / "baron_art.cpp"
SPRITES = [  # 檔名, C++ 名稱, 影格數, 每格毫秒
    ("baron_idle", "kIdle", 8, 150),
    ("baron_eat", "kEat", 8, 100),
    ("baron_pet", "kPet", 6, 120),
    ("baron_happy", "kHappy", 6, 100),
    ("baron_hungry", "kHungry", 6, 150),
    ("baron_sleep", "kSleep", 6, 250),
    ("item_cookie", "kCookieIcon", 1, 0),
    ("item_heart", "kHeartIcon", 1, 0),
]


def rgb565(r, g, b):
    return (r >> 3) << 11 | (g >> 2) << 5 | b >> 3


def emit(src, name, var, frames, ms):
    im = Image.open(src / f"{name}.png").convert("RGBA")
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
    have = [n for n, *_ in SPRITES if (ART / f"{n}.png").exists()]
    if have and len(have) < len(SPRITES):
        missing = [n for n, *_ in SPRITES if n not in have]
        sys.exit("正式圖還沒齊，缺少：" + "、".join(missing))
    src = ART if have else ART / "placeholder"
    if subprocess.run([sys.executable, str(ART / "check_art.py"), str(src)]).returncode:
        sys.exit("圖沒有通過檢查，沒有轉檔。")
    body = "\n".join(emit(src, *s) for s in SPRITES)
    OUT.write_text(
        f"// 由 tools/make_art.py 從 {src.relative_to(ROOT)}/ 產生，請勿手動修改。\n"
        f'#include "sprites.h"\n\nnamespace baron {{\n\n{body}\n}}  // namespace baron\n',
        encoding="utf-8",
    )
    print(f"已用 {src.relative_to(ROOT)}/ 產生 {OUT.relative_to(ROOT)}")


if __name__ == "__main__":
    main()

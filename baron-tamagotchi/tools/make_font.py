#!/usr/bin/env python3
"""把 view.cpp 用到的中文字，加上數字和 : -，從俐方體 11 號（Cubic 11）轉成點陣 baron/src/art/zh_font.cpp。

用法：python tools/make_font.py Cubic_11.ttf
字型下載：https://github.com/ACh-K/Cubic-11（SIL OFL 1.1，見 licenses/OFL-Cubic11.txt）"""
import re
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
VIEW = ROOT / "baron" / "src" / "core" / "view.cpp"
OUT = ROOT / "baron" / "src" / "art" / "zh_font.cpp"
SIZE = 12


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    font = ImageFont.truetype(sys.argv[1], SIZE)
    code = re.sub(r"//.*", "", VIEW.read_text(encoding="utf-8"))
    chars = sorted({c for s in re.findall(r'"([^"]*)"', code) for c in s if ord(c) > 127} | set("0123456789:-"))
    lines = []
    for ch in chars:
        im = Image.new("1", (SIZE, SIZE))
        d = ImageDraw.Draw(im)
        d.fontmode = "1"
        d.text((0, 0), ch, font=font, fill=1)
        rows = [sum(bool(im.getpixel((x, y))) << (SIZE - 1 - x) for x in range(SIZE)) for y in range(SIZE)]
        if not any(rows):
            sys.exit(f"字型裡沒有「{ch}」")
        lines.append(f"    {{0x{ord(ch):04X}, {{{', '.join(f'0x{r:03X}' for r in rows)}}}}},  // {ch}")
    OUT.write_text(
        "// 由 tools/make_font.py 產生，請勿手動修改。\n"
        "// 字型：Cubic 11，SIL Open Font License 1.1，見 licenses/OFL-Cubic11.txt。\n"
        '#include "sprites.h"\n\nnamespace baron {\n\nconst Glyph kGlyphs[] = {\n' + "\n".join(lines) + "\n};\n"
        "const size_t kGlyphCount = sizeof(kGlyphs) / sizeof(kGlyphs[0]);\n\n}  // namespace baron\n",
        encoding="utf-8",
    )
    print(f"{len(chars)} 個字")


if __name__ == "__main__":
    main()

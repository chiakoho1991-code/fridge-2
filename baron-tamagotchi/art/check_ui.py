#!/usr/bin/env python3
"""檢查介面圖是否符合 UI_BRIEF.md，並把男爵和文字放上去，輸出完整畫面到 ui/preview/。"""
import re
import sys
from pathlib import Path

from PIL import Image

ART = Path(__file__).resolve().parent
UI = Path(sys.argv[1]) if len(sys.argv) > 1 else ART / "ui"
FONT = ART.parent / "baron" / "src" / "art" / "zh_font.cpp"
INK, WHITE = (0x4A, 0x2F, 0x23, 255), (255, 255, 255, 255)
SIZES = {
    "ui_bg_day": (120, 140),
    "ui_meter_food": (44, 12),
    "ui_meter_love": (44, 12),
    "ui_plate": (88, 17),
    "ui_button": (152, 21),
    "ui_bg_night": (120, 140),
    "ui_bg_clock": (120, 140),
    "ui_plus": (64, 22),
    "ui_minus": (64, 22),
    "ui_small": (88, 19),
}
HOME = ("ui_meter_food", "ui_meter_love", "ui_plate", "ui_button")
WINDOW = (13, 4, 41, 8)  # 量表填色的範圍，右和下不含


def check(name):
    errors, path, size = [], UI / f"{name}.png", SIZES[name]
    if not path.exists():
        return None, ["找不到檔案"]
    try:
        with Image.open(path) as im:
            if im.format != "PNG" or im.mode != "RGBA":
                errors.append(f"必須是 RGBA 的 PNG，現在是 {im.format} {im.mode}")
            im = im.convert("RGBA")
    except OSError as e:
        return None, [f"無法讀取：{e}"]
    if im.size != size:
        return None, errors + [f"尺寸應為 {size[0]}×{size[1]}，現在是 {im.width}×{im.height}"]
    alphas = {a for a, n in enumerate(im.getchannel("A").histogram()) if n}
    background = name.startswith("ui_bg")
    if background and alphas != {255}:
        errors.append("底圖要完全不透明")
    elif not alphas <= {0, 255}:
        errors.append("有半透明像素（alpha 只能是 0 或 255）")
    if alphas == {0}:
        errors.append("圖是空的")
    used, limit = len({c[:3] for _, c in im.getcolors(im.width * im.height) if c[3]}), 48 if background else 24
    if used > limit:
        errors.append(f"用了 {used} 色，最多 {limit} 色")
    if name.startswith("ui_meter") and im.crop(WINDOW).getchannel("A").getextrema()[1]:
        errors.append("填色範圍 x 13–40、y 4–7 必須完全透明")
    if size[0] in (152, 64, 88) and name != "ui_plate":
        w = size[0] // 2
        if im.crop((0, 0, w, size[1])).tobytes() == im.crop((w, 0, 2 * w, size[1])).tobytes():
            errors.append("一般和按下兩格一樣")
    return im, errors


def load_font():
    glyphs = {}
    for code, rows in re.findall(r"\{0x([0-9A-F]{4}), \{([^}]*)\}\}", FONT.read_text(encoding="utf-8")):
        glyphs[chr(int(code, 16))] = [int(r, 16) for r in rows.split(",")]
    return glyphs


def advance(ch):
    return 7 if ord(ch) < 128 else 12


def text(im, glyphs, s, center, y, color, scale=1):
    x = center - sum(advance(c) for c in s) * scale // 2
    for ch in s:
        for j, row in enumerate(glyphs.get(ch, [])):
            for i in range(12):
                if row >> (11 - i) & 1:
                    im.paste(color, (x + i * scale, y + j * scale, x + (i + 1) * scale, y + (j + 1) * scale))
        x += advance(ch) * scale


def frame(sheet, n):
    w = sheet.width // 2
    return sheet.crop((n * w, 0, (n + 1) * w, sheet.height))


def home(ui, glyphs, bg, cat, line, pressed):
    im = ui[bg].copy()
    for name, x, fill, value in (("ui_meter_food", 12, (0xE0, 0x90, 0x3C, 255), 17), ("ui_meter_love", 64, (0xEC, 0x6A, 0x8B, 255), 10)):
        im.paste((0xE6, 0xCF, 0xA6, 255), (x + 13, 11, x + 41, 15))
        im.paste(fill, (x + 13, 11, x + 13 + value, 15))
        im.alpha_composite(ui[name], (x, 7))
    im.alpha_composite(ui["ui_plate"], (16, 20))
    text(im, glyphs, line, 60, 22, INK)
    im.alpha_composite(Image.open(ART / f"{cat}.png").convert("RGBA").crop((0, 0, 72, 72)), (24, 37))
    im.alpha_composite(frame(ui["ui_button"], pressed), (22, 114))
    text(im, glyphs, "餵餅乾", 22 + 27 + 18, 118 + pressed, WHITE)
    return im


def clock(ui, glyphs):
    im = ui["ui_bg_clock"].copy()
    text(im, glyphs, "現在幾點", 60, 14, INK)
    for name, y in (("ui_plus", 36), ("ui_minus", 86)):
        for x in (22, 66):
            im.alpha_composite(frame(ui[name], 0), (x, y))
    for s, cx in (("21", 38), (":", 62), ("05", 82)):
        text(im, glyphs, s, cx, 60, INK, 2)
    for x, label, pressed in ((12, "取消", 0), (64, "完成", 1)):
        im.alpha_composite(frame(ui["ui_small"], pressed), (x, 114))
        text(im, glyphs, label, x + 22, 117 + pressed, WHITE)
    return im


def main():
    failed, ui = False, {}
    for name in SIZES:
        im, errors = check(name)
        failed |= bool(errors)
        if im:
            ui[name] = im
        print(f"{name}：" + ("通過" if not errors else "不通過"))
        for e in errors:
            print(f"  - {e}")
    glyphs, out = load_font(), UI / "preview"
    screens = {}
    if all(n in ui for n in HOME):
        if "ui_bg_day" in ui:
            screens["home_day"] = home(ui, glyphs, "ui_bg_day", "baron_idle", "男爵 09:05", 0)
            screens["home_eat"] = home(ui, glyphs, "ui_bg_day", "baron_eat", "好吃好吃", 1)
        if "ui_bg_night" in ui:
            screens["home_night"] = home(ui, glyphs, "ui_bg_night", "baron_sleep", "睡著了 22:40", 0)
    if all(n in ui for n in ("ui_bg_clock", "ui_plus", "ui_minus", "ui_small")):
        screens["clock"] = clock(ui, glyphs)
    if screens:
        out.mkdir(exist_ok=True)
    for name, im in screens.items():
        im.convert("RGB").resize((480, 560), Image.NEAREST).save(out / f"{name}.png")
        print(f"預覽：{out / name}.png")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())

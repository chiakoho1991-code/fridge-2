#!/usr/bin/env python3
"""畫暫代用的橘白貓，格式和 art/CODEX_BRIEF.md 一樣。正式圖好了就不再使用。"""
from pathlib import Path

from PIL import Image, ImageDraw

OUT = Path(__file__).resolve().parent.parent / "art" / "placeholder"
INK, ORANGE, WHITE, PINK, GREEN = (60, 38, 30, 255), (232, 142, 62, 255), (252, 246, 234, 255), (238, 140, 156, 255), (96, 168, 92, 255)
COOKIE, CHIP = (214, 160, 92, 255), (140, 88, 48, 255)


def cat(dy=0, dx=0, eyes="open", mouth="smile", tail=0, ears=0, lift=0, cookie=0):
    im = Image.new("RGBA", (72, 72))
    d = ImageDraw.Draw(im)
    f = 67 - lift
    # 尾巴、身體、腳
    d.line([(50, f - 5), (59, f - 8), (62, f - 18), (60 + tail, f - 26)], fill=INK, width=6, joint="curve")
    d.line([(50, f - 5), (59, f - 8), (62, f - 18), (60 + tail, f - 25)], fill=ORANGE, width=4, joint="curve")
    d.ellipse((20, f - 28, 52, f), fill=WHITE, outline=INK)
    d.ellipse((42, f - 20, 50, f - 7), fill=ORANGE)
    d.ellipse((24, f - 6, 35, f), fill=WHITE, outline=INK)
    d.ellipse((37, f - 6, 48, f), fill=WHITE, outline=INK)
    # 頭
    x, y = 36 + dx, f - 40 + dy
    for s in (-1, 1):
        d.polygon([(x + s * 19, y - 6), (x + s * (17 + ears), y - 22 + ears * 2), (x + s * 5, y - 14)], fill=ORANGE, outline=INK)
        d.polygon([(x + s * 16, y - 10), (x + s * (15 + ears), y - 17 + ears * 2), (x + s * 9, y - 13)], fill=PINK)
    d.ellipse((x - 21, y - 17, x + 21, y + 16), fill=ORANGE, outline=INK)
    d.polygon([(x, y - 14), (x - 7, y + 3), (x + 7, y + 3)], fill=WHITE)
    d.ellipse((x - 13, y, x + 13, y + 14), fill=WHITE)
    for s in (-1, 1):
        ex = x + s * 11
        if eyes == "open":
            d.ellipse((ex - 4, y - 6, ex + 4, y + 3), fill=GREEN, outline=INK)
            d.rectangle((ex - 1, y - 4, ex + 1, y + 1), fill=INK)
        elif eyes == "happy":
            d.arc((ex - 4, y - 4, ex + 4, y + 4), 180, 360, fill=INK)
        else:
            d.arc((ex - 4, y - 6, ex + 4, y + 1), 0, 180, fill=INK)
    d.polygon([(x - 2, y + 4), (x + 2, y + 4), (x, y + 6)], fill=PINK)
    if mouth == "open":
        d.ellipse((x - 3, y + 7, x + 3, y + 12), fill=PINK, outline=INK)
    else:
        d.arc((x - 5, y + 4, x, y + 9), 0, 180, fill=INK)
        d.arc((x, y + 4, x + 5, y + 9), 0, 180, fill=INK)
    if cookie:
        d.ellipse((x - cookie, y + 11 - cookie // 2, x + cookie, y + 11 + cookie + cookie // 2), fill=COOKIE, outline=CHIP)
    return im


def asleep(up):
    im = Image.new("RGBA", (72, 72))
    d = ImageDraw.Draw(im)
    d.ellipse((14, 38 - up, 66, 67), fill=WHITE, outline=INK)
    d.ellipse((40, 41 - up, 60, 56), fill=ORANGE)
    for s in (-1, 1):
        d.polygon([(24 + s * 16, 45), (24 + s * 15, 31), (24 + s * 4, 38)], fill=ORANGE, outline=INK)
    d.ellipse((5, 36, 43, 65), fill=ORANGE, outline=INK)
    d.polygon([(24, 39), (18, 54), (30, 54)], fill=WHITE)
    d.ellipse((13, 51, 35, 63), fill=WHITE)
    for s in (-1, 1):
        d.arc((24 + s * 10 - 4, 46, 24 + s * 10 + 4, 52), 0, 180, fill=INK)
    d.polygon([(22, 55), (26, 55), (24, 57)], fill=PINK)
    d.line([(30, 64), (62, 64)], fill=INK, width=5)
    d.line([(31, 64), (61, 64)], fill=ORANGE, width=3)
    return im


CLIPS = {
    "baron_idle": [cat(dy=b, tail=t, eyes="shut" if i == 5 else "open") for i, (b, t) in enumerate(zip([0, 0, 1, 1, 1, 1, 0, 0], [0, 1, 2, 2, 1, 0, -1, -1]))],
    "baron_eat": [cat(dy=b, mouth=m, cookie=c, eyes=e) for b, m, c, e in
                  [(2, "open", 7, "open"), (4, "smile", 6, "open"), (3, "open", 5, "open"), (4, "smile", 4, "happy"),
                   (3, "open", 3, "happy"), (3, "smile", 0, "happy"), (2, "open", 0, "happy"), (1, "smile", 0, "happy")]],
    "baron_pet": [cat(dx=x, dy=1, eyes="happy", tail=x) for x in (0, 1, 2, 0, -2, -1)],
    "baron_happy": [cat(lift=n, eyes="happy", mouth=m, tail=t) for n, m, t in
                    [(0, "smile", 0), (2, "open", 1), (4, "open", 2), (4, "open", 1), (2, "open", 0), (0, "smile", -1)]],
    "baron_hungry": [cat(dy=b, ears=3, mouth=m, tail=t) for b, m, t in
                     [(1, "smile", 0), (0, "open", 0), (0, "open", -1), (0, "open", -1), (1, "smile", 0), (1, "smile", 1)]],
    "baron_sleep": [asleep(u) for u in (0, 1, 2, 2, 1, 0)],
}


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    for name, frames in CLIPS.items():
        sheet = Image.new("RGBA", (72 * len(frames), 72))
        for i, f in enumerate(frames):
            sheet.paste(f, (i * 72, 0))
        sheet.save(OUT / f"{name}.png")
    c = Image.new("RGBA", (16, 16))
    d = ImageDraw.Draw(c)
    d.ellipse((1, 1, 14, 14), fill=COOKIE, outline=CHIP)
    for x, y in ((5, 5), (10, 6), (6, 10), (10, 10)):
        d.point((x, y), fill=CHIP)
    c.save(OUT / "item_cookie.png")
    h = Image.new("RGBA", (12, 12))
    rows = ["..##...##...", ".####.####..", "###########.", "###########.", "###########.", ".#########..", "..#######...", "...#####....", "....###.....", ".....#......"]
    for y, row in enumerate(rows):
        for x, ch in enumerate(row):
            if ch == "#":
                h.putpixel((x, y + 1), PINK)
    h.save(OUT / "item_heart.png")


if __name__ == "__main__":
    main()

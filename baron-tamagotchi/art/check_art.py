#!/usr/bin/env python3
"""檢查男爵的像素圖是否符合 CODEX_BRIEF.md，並輸出放大的預覽 GIF 到 preview/。"""
import sys
from pathlib import Path

from PIL import Image

HERE = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).resolve().parent
CELL, FEET, JUMP_FEET, CAT_COLORS, ITEM_COLORS = 72, 67, 63, 32, 16
CLIPS = {  # 名稱: (影格數, 每格毫秒)
    "baron_idle": (8, 150),
    "baron_eat": (8, 100),
    "baron_pet": (6, 120),
    "baron_happy": (6, 100),
    "baron_hungry": (6, 150),
    "baron_sleep": (6, 250),
}
ITEMS = {"item_cookie": 16, "item_heart": 12}


def load(name, size, errors):
    path = HERE / f"{name}.png"
    if not path.exists():
        errors.append("找不到檔案")
        return None
    try:
        with Image.open(path) as im:
            if im.format != "PNG" or im.mode != "RGBA":
                errors.append(f"必須是 RGBA 的 PNG，現在是 {im.format} {im.mode}")
            im = im.convert("RGBA")
    except OSError as e:
        errors.append(f"無法讀取：{e}")
        return None
    if im.size != size:
        errors.append(f"尺寸應為 {size[0]}×{size[1]}，現在是 {im.width}×{im.height}")
        return None
    if any(n and a not in (0, 255) for a, n in enumerate(im.getchannel("A").histogram())):
        errors.append("有半透明像素（alpha 只能是 0 或 255）")
    return im


def colors(im):
    return {c[:3] for _, c in im.getcolors(im.width * im.height) if c[3]}


def check_clip(name, im, errors):
    count, ms = CLIPS[name]
    frames = [im.crop((i * CELL, 0, (i + 1) * CELL, CELL)) for i in range(count)]
    for n, f in enumerate(frames, 1):
        box = f.getchannel("A").getbbox()
        if box is None:
            errors.append(f"第 {n} 格是空的")
            continue
        if box[0] < 1 or box[1] < 1 or box[2] > CELL - 1 or box[3] > CELL - 1:
            errors.append(f"第 {n} 格碰到邊界，四周要留 1px")
        feet = box[3] - 1
        top = JUMP_FEET if name == "baron_happy" and n > 1 else FEET
        if not top <= feet <= FEET:
            errors.append(f"第 {n} 格腳底在 y={feet}，應為 y={FEET}")
    if len({f.tobytes() for f in frames}) < 2:
        errors.append("每一格都一樣，沒有動畫")
    return frames, ms


def save_preview(name, frames, ms):
    out = HERE / "preview"
    out.mkdir(exist_ok=True)
    big = []
    for f in frames:
        bg = Image.new("RGBA", f.size, (250, 236, 210, 255))
        bg.alpha_composite(f)
        big.append(bg.convert("RGB").resize((CELL * 4, CELL * 4), Image.NEAREST))
    big[0].save(out / f"{name}.gif", save_all=True, append_images=big[1:], duration=ms, loop=0)


def main():
    failed, cat_colors = False, set()

    def report(name, errors):
        nonlocal failed
        failed |= bool(errors)
        print(f"{name}：" + ("通過" if not errors else "不通過"))
        for e in errors:
            print(f"  - {e}")

    for name, (count, _) in CLIPS.items():
        errors = []
        im = load(name, (CELL * count, CELL), errors)
        if im:
            cat_colors |= colors(im)
            save_preview(name, *check_clip(name, im, errors))
        report(name, errors)
    for name, size in ITEMS.items():
        errors = []
        im = load(name, (size, size), errors)
        if im:
            n = len(colors(im))
            if n == 0:
                errors.append("圖是空的")
            elif n > ITEM_COLORS:
                errors.append(f"用了 {n} 色，最多 {ITEM_COLORS} 色")
        report(name, errors)
    report("男爵合計顏色", [f"用了 {len(cat_colors)} 色，最多 {CAT_COLORS} 色"] if len(cat_colors) > CAT_COLORS else [])
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())

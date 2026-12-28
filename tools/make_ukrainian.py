#!/usr/bin/env python3
"""Draws the fonts and the title pictures of the Ukrainian version, which the
original game does not have. No game file is used: the letters come from free
fonts (SIL Open Font License), the rest is drawn here. The results are in
port/assets/, so building does not need this script. To make them again
(pip install numpy pillow fonttools):

    python3 tools/make_ukrainian.py <folder with the fonts> [preview.png]

The folder has Junicode-Regular.ttf (github.com/psb1558/Junicode-font),
EBGaramond.ttf (variable) and YesevaOne-Regular.ttf (github.com/google/fonts).
Textures are at half size (RLT2, see tools/halve_assets.cpp); the .fnt and
.spr files keep full size coordinates, as for the game's own.
"""
import math, os, struct, sys
import numpy as np
from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont

OUT = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "port", "assets")
CYRILLIC = "АБВГҐДЕЄЖЗИІЇЙКЛМНОПРСТУФХЦЧШЩЬЮЯабвгґдеєжзиіїйклмнопрстуфхцчшщьюяЁЪЫЭёъыэ"
LATIN = "".join(map(chr, range(33, 127))) + "¡©«®°±·»¿×" + "ÀÁÂÃÄÅÆÇÈÉÊËÌÍÎÏÑÒÓÔÕÖØÙÚÛÜÝßàáâãäåæçèéêëìíîïñòóôõöøùúûüýÿ" + "ĄąĆćĘęŁłŃńŒœŚśŹźŻż" + "–—‘’“”„…"
SS = 4   # drawn this many times larger, then averaged


def save_tex(path, rgba):
    """Premultiplied B, G, R, A at half size; the header says the full size."""
    a = np.asarray(rgba, np.float32)
    k = a[..., 3:] / 255
    bgra = np.concatenate([a[..., 2::-1] * k, a[..., 3:]], 2)
    with open(path, "wb") as f:
        f.write(b"RLT2" + struct.pack("<II", rgba.width * 2, rgba.height * 2) + (bgra + 0.5).clip(0, 255).astype(np.uint8).tobytes())


def variable(path, size, weight):
    f = ImageFont.truetype(path, size)
    f.set_variation_by_axes([weight])
    return f


def x_height(font, ch="x"):
    l, t, r, b = font.getbbox(ch, anchor="ls")
    return -t


def make_font(fonts, name, em, baseline, line, width, weight):
    """em: size of Junicode in pixels; Garamond's Cyrillic is scaled to its x-height."""
    lat = ImageFont.truetype(fonts + "/Junicode-Regular.ttf", em * SS)
    probe = variable(fonts + "/EBGaramond.ttf", 1000, weight)
    junicode = ImageFont.truetype(fonts + "/Junicode-Regular.ttf", 1000)
    cyr = variable(fonts + "/EBGaramond.ttf", round(em * SS * x_height(junicode) / x_height(probe)), weight)
    sheet, records, x, y, row = [], [], 2, 2, 0
    for ch in sorted(set(CYRILLIC + LATIN)):
        f = cyr if ch in CYRILLIC else lat
        l, t, r, b = f.getbbox(ch, anchor="ls")
        adv = f.getlength(ch) / SS
        # The picture's place in full size pixels, on even coordinates
        px, py = 2 * math.floor(l / SS / 2) - 2, 2 * math.floor((baseline + t / SS) / 2) - 2
        w, h = 2 * math.ceil((r / SS - px) / 2) + 2, 2 * math.ceil((baseline + b / SS - py) / 2) + 2
        big = Image.new("L", (w * SS, h * SS))
        ImageDraw.Draw(big).text((-px * SS, (baseline - py) * SS), ch, font=f, fill=255, anchor="ls")
        if x + w + 2 > width: x, y, row = 2, y + row + 2, 0
        sheet.append((big.resize((w // 2, h // 2), Image.BOX), x // 2, y // 2))
        records.append((ord(ch), x, y, w, h, px, py, adv))
        x, row = x + w + 2, max(row, h)
    height = 64
    while height < y + row + 2: height *= 2
    im = Image.new("L", (width // 2, height // 2))
    for g, gx, gy in sheet: im.paste(g, (gx, gy))
    save_tex(f"{OUT}/fonts/{name}.tex", Image.merge("RGBA", [Image.new("L", im.size, 255)] * 3 + [im]))
    with open(f"{OUT}/fonts/{name}.fnt", "w") as f:
        f.write(f"F {line} 0 0\nG 32 0 0 2 2 0 {baseline} 2 {line} 0 {em * 0.24:.2f} 0\n")
        for code, gx, gy, w, h, px, py, adv in records:   # drawn at the pen + px, then the pen goes adv further
            f.write(f"G {code} {gx} {gy} {w} {h} {px} {py} {w} {line} 0 {adv:.2f} 0\n")
    print(name, len(records), "characters", (width, height))


# ---- Title pictures ----

def spread(mask, r):
    """The mask grown by r pixels, round and smooth."""
    d = mask.filter(ImageFilter.GaussianBlur(r / 2)) if r > 0 else mask
    return d.point(lambda v: min(255, max(0, int((v - 6) * 14))))


def gradient(size, box, colours):
    im = Image.new("RGB", (1, size[1]))
    stops = [(p, tuple(bytes.fromhex(c))) for p, c in colours]
    for y in range(size[1]):
        k = min(1, max(0, (y - box[0]) / max(1, box[1] - box[0])))
        for (p0, a), (p1, b) in zip(stops, stops[1:]):
            if p0 <= k <= p1:
                q = (k - p0) / max(1e-6, p1 - p0)
                im.putpixel((0, y), tuple(int(a[i] + (b[i] - a[i]) * q) for i in range(3)))
                break
    return im.resize(size)


def arched(text, font, width, height, rise, ends):
    """The word fitted in width x height; its middle is lifted by rise, its ends are taller."""
    l, t, r, b = font.getbbox(text, anchor="ls")
    flat = Image.new("L", (r - l + 8, b - t + 8))
    ImageDraw.Draw(flat).text((4 - l, 4 - t), text, font=font, fill=255, anchor="ls")
    flat = np.asarray(flat.resize((width, height), Image.LANCZOS), np.float32)
    grown = int(height * (1 + ends)) + rise + 2
    out = np.zeros((grown, width), np.float32)
    ys = np.arange(grown, dtype=np.float32)
    for x in range(width):
        u = 2 * x / width - 1
        h = height * (1 + ends * u * u)
        top = rise * u * u
        src = (ys - top) * height / h
        out[:, x] = np.interp(src, np.arange(height), flat[:, x], left=0, right=0)
    return Image.fromarray(out.clip(0, 255).astype(np.uint8))


def layered(size, words, edge, glow, glow_size, edge_size):
    """words: [(mask, x, y, colours)] in final pixels times SS."""
    big = (size[0] * SS, size[1] * SS)
    whole = Image.new("L", big)
    for m, x, y, _ in words: whole.paste(ImageChops.lighter(m, whole.crop((x, y, x + m.width, y + m.height))), (x, y))
    im = Image.new("RGBA", big)
    halo = spread(whole, glow_size * SS).filter(ImageFilter.GaussianBlur(glow_size * SS * 0.55)).point(lambda v: int(v * 0.8))
    for mask, colour in ((halo, glow), (spread(whole, edge_size * SS), edge)):
        layer = Image.new("RGBA", big, tuple(bytes.fromhex(colour)) + (0,))
        layer.putalpha(mask)
        im = Image.alpha_composite(im, layer)
    for m, x, y, colours in words:
        full = Image.new("L", big)
        full.paste(m, (x, y))
        layer = gradient(big, (y, y + m.height), colours).convert("RGBA")
        layer.putalpha(full)
        im = Image.alpha_composite(im, layer)
    return im


def two_lines(fonts, size, top, bottom, top_colours, bottom_colours, edge, glow, edge_size=5):
    f = ImageFont.truetype(fonts + "/YesevaOne-Regular.ttf", 90 * SS)
    s, (w, h) = SS, size
    def natural(text, height):
        l, t, r, b = f.getbbox(text, anchor="ls")
        return int((r - l) * height / (b - t))
    tw, bw = min(natural(top, 40), int(w * 0.62)), min(natural(bottom, 62), int(w * 0.84))
    a = arched(top, f, tw * s, 40 * s, 12 * s, 0.12)
    b = arched(bottom, f, bw * s, 58 * s, 16 * s, 0.22)
    y = (h - 40 - 58 - 22) // 2
    return layered(size, [(a, (w - tw) // 2 * s, y * s, top_colours), (b, (w - bw) // 2 * s, (y + 45) * s, bottom_colours)], edge, glow, 13, edge_size)


def plaque(fonts, size, text):
    """A torn piece of dark wood with silver capitals."""
    rng = np.random.default_rng(len(text) * 7 + size[0])
    w, h = size[0] * SS, size[1] * SS
    def torn(n, rough):   # an edge: slow waves, nicks and splinters
        x = np.arange(n) / SS
        v = sum(a * np.sin(x / p + rng.uniform(0, 7)) for a, p in ((1.2, 37), (0.9, 13), (0.6, 5)))
        for _ in range(rough):
            c, wd = rng.uniform(0, n / SS), rng.uniform(3, 9)
            v += rng.uniform(1.5, 4.5) * np.maximum(0, 1 - np.abs(x - c) / wd)
        return v * SS
    m = 9 * SS
    top, bot, left, right = torn(w, 9), torn(w, 9), torn(h, 4), torn(h, 4)
    yy, xx = np.mgrid[0:h, 0:w]
    inside = np.minimum.reduce([yy - (m + top[None, :]), (h - m - bot[None, :]) - yy, xx - (m + left[:, None]), (w - m - right[:, None]) - xx]) / SS
    grain = np.zeros((h, w))
    for sy, sx, k in ((3, 60, 5), (1.5, 25, 4), (12, 140, 7)):
        n = rng.normal(size=(max(2, int(h / SS / sy) + 2), max(2, int(w / SS / sx) + 2)))
        grain += k * np.asarray(Image.fromarray(n.astype(np.float32)).resize((w, h), Image.BICUBIC))
    base = np.array([58, 40, 48], np.float32) + grain[..., None] * np.array([1, .8, .85])
    rim = np.clip(1 - inside / 5, 0, 1)[..., None]
    base = base * (1 - rim * 0.55) + np.array([176, 88, 46], np.float32) * rim * 0.55
    base *= (0.82 + 0.18 * np.clip(inside / 16, 0, 1))[..., None]
    im = Image.fromarray(np.dstack([base.clip(0, 255), (inside * SS).clip(0, 1) * 255]).astype(np.uint8), "RGBA")
    shadow = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    shadow.putalpha(ImageChops.offset(im.getchannel("A"), 2 * SS, 3 * SS).filter(ImageFilter.GaussianBlur(2.5 * SS)).point(lambda v: int(v * 0.7)))
    im = Image.alpha_composite(shadow, im)
    fs = 36 * SS
    while True:
        f = variable(fonts + "/EBGaramond.ttf", fs, 600)
        l, t, r, b = f.getbbox(text, anchor="ls")
        if r - l <= w - 44 * SS: break
        fs -= SS
    x, y = (w - (r - l)) // 2 - l, h // 2 + (-f.getbbox("Н", anchor="ls")[1]) // 2
    letters = Image.new("L", (w, h))
    ImageDraw.Draw(letters).text((x, y), text, font=f, fill=255, anchor="ls")
    dark = Image.new("RGBA", (w, h), (18, 8, 12, 0))
    dark.putalpha(spread(ImageChops.offset(letters, 0, SS), 2 * SS))
    im = Image.alpha_composite(im, dark)
    face = gradient((w, h), (y - fs * 0.68, y), [(0, "8d7a5a"), (.45, "cfc4ae"), (1, "ffffff")]).convert("RGBA")
    face.putalpha(letters)
    return Image.alpha_composite(im, face)


def one_line(fonts, size, text, colours, edge, rise, px, glow=1.5, outline=2.5):
    f = ImageFont.truetype(fonts + "/YesevaOne-Regular.ttf", px * SS)
    l, t, r, b = f.getbbox(text, anchor="ls")
    w, h = min(r - l, (size[0] - 6) * SS), b - t
    m = arched(text, f, w, h, rise * SS, 0.1 if rise else 0)
    return layered(size, [(m, (size[0] * SS - w) // 2, (size[1] * SS - m.height) // 2, colours)], edge, edge, glow, outline)


def badge():
    """The shops' small "new" mark: too small for a font, so dot by dot."""
    rows = ["#..#..##..###..####", "#..#.#..#.#..#.#...", "####.#..#.###..###.", "#..#.#..#.#..#.#...", "#..#..##..###..####"]
    colours = ["ffee6a", "ffdc4a", "ffc434", "ffa826", "f88c1c"]
    im = Image.new("RGBA", (22, 8))
    dots = [(x + 1, y + 1) for y, r in enumerate(rows) for x, c in enumerate(r) if c == "#"]
    for x, y in dots:
        for dx in (-1, 0, 1):
            for dy in (-1, 0, 1): im.putpixel((x + dx, y + dy), (58, 12, 4, 255))
    for x, y in dots: im.putpixel((x, y), tuple(bytes.fromhex(colours[y - 1])) + (255,))
    return im.resize((22 * 2 * SS, 8 * 2 * SS), Image.NEAREST)


def titles(fonts):
    def found(kind, top, bottom, edge, glow): return two_lines(fonts, (450, 193), "ЗНАЙДЕНО", kind, top, bottom, edge, glow)
    return [   # name, picture, full size, anchor
        ("DeathDefyText_Sprite_UK", two_lines(fonts, (424, 194), "ВИКЛИК", "СМЕРТІ", [(0, "050a38"), (1, "1c2f8c")], [(0, "0a0630"), (.45, "3a0f86"), (1, "7418b4")], "8feaff", "0b0a20", 3)),
        ("BlueprintFoundText_Sprite_UK", found("КРЕСЛЕННЯ", [(0, "f2f6ff"), (1, "8f9cc4")], [(0, "46508c"), (.45, "5f86b8"), (.6, "78e6ff"), (1, "8ff4ff")], "0c0c44", "3f8cff")),
        ("RuneFoundText_Sprite_UK", found("РУНУ", [(0, "fff04a"), (1, "e88a1c")], [(0, "8c1420"), (.5, "c23a2a"), (.62, "e07a30"), (1, "f0963c")], "3a0610", "ff8c1e")),
        ("SpellFoundText_Sprite_UK", found("ЗАКЛЯТТЯ", [(0, "ffe6ff"), (1, "c48ccc")], [(0, "5a3c78"), (.5, "8c5a9c"), (.62, "b46ab4"), (1, "c878c4")], "26042e", "c88cc8")),
        ("ItemFoundText_Sprite_UK", found("ПРЕДМЕТ", [(0, "fff6c8"), (1, "c8a050")], [(0, "7a4a14"), (.5, "a87828"), (.62, "ccaa3c"), (1, "dcc050")], "301404", "ffc88c")),
        ("StatFoundText_Sprite_UK", found("БОНУС", [(0, "f0fff8"), (1, "8cb4a4")], [(0, "2c5a50"), (.5, "4c8c74"), (.62, "5cbc84"), (1, "70d094")], "04201c", "14dcc8")),
        # SkillUnlockScreen: what the manor opens
        *((f"{name}Text_Sprite_UK", two_lines(fonts, (450, 180), top, bottom, [(0, "ffe45a"), (1, "e8a01e")], [(0, "fff27a"), (.4, "ffc62e"), (.55, "c8641a"), (1, "8c3a10")], "1c0c04", "ffb428"))
          for name, top, bottom in (("SmithyUnlocked", "КУЗНЮ", "ВІДКРИТО"), ("EnchantressUnlocked", "ЧАРІВНИЦЮ", "ВІДКРИТО"),
              ("ArchitectUnlocked", "АРХІТЕКТОРА", "ВІДКРИТО"), ("ClassUnlocked", "КЛАС", "ВІДКРИТО"), ("ClassUpgraded", "КЛАС", "ПОКРАЩЕНО"))),
        ("LineageTitleText_Sprite_UK", plaque(fonts, (456, 88), "ОБЕРІТЬ СПАДКОЄМЦЯ")),
        ("TeleporterTitleText_Sprite_UK", plaque(fonts, (476, 88), "ОБЕРІТЬ ТЕЛЕПОРТ")),
        ("DiaryEntryTitleText_Sprite_UK", plaque(fonts, (342, 88), "ЗАПИС У ЩОДЕННИКУ")),
        ("ManorTitleText_Sprite_UK", plaque(fonts, (430, 88), "РОЗБУДУЙТЕ МАЄТОК")),
        ("BlacksmithUI_NewIcon_Sprite_UK", badge()),
        ("GamePausedTitleText_Sprite_UK", plaque(fonts, (342, 88), "ПАУЗА")),
        # twice the size, drawn at half (OptionsScreen::LoadTitle): sharp on the 3DS
        ("OptionsScreenTitle_Sprite_UK", one_line(fonts, (424, 80), "Налаштування", [(0, "ffe85a"), (1, "e0902c")], "140a04", 0, 54, 3, 5)),
        ("CriticalText_Sprite_UK", one_line(fonts, (150, 46), "Критично!", [(0, "ff3a2c"), (1, "e01010")], "140000", 7, 27)),
    ]


def main():
    fonts = sys.argv[1]
    os.makedirs(OUT + "/fonts", exist_ok=True)
    make_font(fonts, "JunicodeUk", 57, 49, 70, 512, 480)
    make_font(fonts, "JunicodeLargeUk", 114, 99, 139, 1024, 480)
    W, x, y, row, placed = 1024, 0, 0, 0, []
    for name, big in titles(fonts):
        im = big.resize((big.width // SS // 2, big.height // SS // 2), Image.BOX)
        if x + im.width * 2 > W: x, y, row = 0, y + row + 4, 0
        placed.append((name, im, x, y))
        x, row = x + im.width * 2 + 4, max(row, im.height * 2)
    H = 64
    while H < y + row: H *= 2
    sheet = Image.new("RGBA", (W // 2, H // 2))
    with open(OUT + "/ukrainianSpritesheet.spr", "w") as f:
        for name, im, x, y in placed:
            sheet.paste(im, (x // 2, y // 2))
            f.write(f"I\t{name}\t0\t{x}\t{y}\t{im.width * 2}\t{im.height * 2}\t{im.width}\t{im.height}\n")
        for name, *_ in placed: f.write(f"A\t{name}\t1\t0\t1\t\n")
    save_tex(OUT + "/ukrainianSpritesheet.tex", sheet)
    if len(sys.argv) > 2:
        back = Image.new("RGBA", sheet.size, (90, 90, 110, 255))
        back.alpha_composite(sheet)
        back.save(sys.argv[2])


if __name__ == "__main__":
    main()

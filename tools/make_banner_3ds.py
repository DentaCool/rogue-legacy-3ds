#!/usr/bin/env python3
"""Draws the HOME menu banner, its sound and the icon of the 3DS build.

Everything is made here from boxes and numbers: nothing comes from the game.
The results are committed in meta/, so building the .cia does not need this
script. meta/banner-logo.bnr is the banner of the converter's .cia: its picture
is empty, and web/banner.js draws the logo of the player's own copy of the game
into it. The banners are flat pictures in bannertool's usual model: one made of
several layers showed double when the HOME menu turned it, and the menu crashed.
To change these files (pip install numpy pillow):

    python3 tools/make_banner_3ds.py <bannertool> [preview folder]

bannertool: https://github.com/carstene1ns/3ds-bannertool
"""
import json, math, os, struct, subprocess, sys, tempfile, wave
import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FONT = {
    "R": "11110 10001 10001 11110 10100 10010 10001", "O": "01110 10001 10001 10001 10001 10001 01110",
    "G": "01111 10000 10000 10011 10001 10001 01111", "U": "10001 10001 10001 10001 10001 10001 01110",
    "E": "11111 10000 10000 11110 10000 10000 11111", "L": "10000 10000 10000 10000 10000 10000 11111",
    "A": "01110 10001 10001 11111 10001 10001 10001", "C": "01111 10000 10000 10000 10000 10000 01111",
    "Y": "10001 10001 01010 00100 00100 00100 00100",
}
PALETTE = [  # 0..: one 8x8 block of the texture each
    "fff3b0", "ffe27a", "ffd052", "fbb93a", "ee9a2c", "d97a24", "b95a1f", "7a3416",   # letters, top row to bottom, side
    "2a1636", "1b0e26", "8d97b8", "6f789c", "555d80", "3d4365", "c23a3f", "8f2734",   # plate, stone, roof
    "ffd25e", "f4f0dc", "d8d2ba", "4d7a4a", "355a3c", "5a4a4e", "40343c", "e8e2ff",   # window, moon, grass, rock
]


class Mesh:
    def __init__(self):
        self.pos, self.nor, self.col, self.idx = [], [], [], []

    def poly(self, pts, colour):
        """A flat convex polygon, counter-clockwise seen from outside."""
        p = np.array(pts, float)
        n = np.cross(p[1] - p[0], p[2] - p[0])
        n /= np.linalg.norm(n)
        b = len(self.pos)
        self.pos += p.tolist()
        self.nor += [n.tolist()] * len(p)
        self.col += [colour] * len(p)
        for i in range(1, len(p) - 1):
            self.idx += [b, b + i, b + i + 1]

    def box(self, x0, y0, z0, x1, y1, z1, front, side, top=None):
        top = side if top is None else top
        self.poly([(x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1)], front)
        self.poly([(x1, y0, z0), (x0, y0, z0), (x0, y1, z0), (x1, y1, z0)], side)
        self.poly([(x1, y0, z1), (x1, y0, z0), (x1, y1, z0), (x1, y1, z1)], side)
        self.poly([(x0, y0, z0), (x0, y0, z1), (x0, y1, z1), (x0, y1, z0)], side)
        self.poly([(x0, y1, z1), (x1, y1, z1), (x1, y1, z0), (x0, y1, z0)], top)
        self.poly([(x0, y0, z0), (x1, y0, z0), (x1, y0, z1), (x0, y0, z1)], side)

    def ring(self, cx, cz, y0, r0, y1, r1, n, colours):
        """The side of a cylinder or cone."""
        def at(i, r, y):
            a = 2 * math.pi * (i + 0.5) / n
            return (cx + r * math.sin(a), y, cz + r * math.cos(a))
        for i in range(n):
            q = [at(i, r0, y0), at(i + 1, r0, y0), at(i + 1, r1, y1), at(i, r1, y1)]
            if r1 == 0: q = q[:3]
            if r0 == 0: q = [q[0], q[2], q[3]]
            self.poly(q, colours[i % len(colours)])


def pixels(word):
    rows = [FONT[c].split() for c in word]
    return {(x + 6 * k, y) for k, r in enumerate(rows) for y in range(7) for x in range(5) if r[y][x] == "1"}


def extrude(m, cells, ox, oy, s, z0, z1, front, side):
    """The cells as one solid: only the faces that show."""
    def X(x): return ox + x * s
    def Y(y): return oy - y * s
    for y in sorted({c[1] for c in cells}):
        row = sorted(c[0] for c in cells if c[1] == y)
        while row:   # front and back, in runs
            a = b = row.pop(0)
            while row and row[0] == b + 1: b = row.pop(0)
            m.poly([(X(a), Y(y + 1), z1), (X(b + 1), Y(y + 1), z1), (X(b + 1), Y(y), z1), (X(a), Y(y), z1)], front(y))
            m.poly([(X(b + 1), Y(y + 1), z0), (X(a), Y(y + 1), z0), (X(a), Y(y), z0), (X(b + 1), Y(y), z0)], side)
    for x, y in cells:
        if (x + 1, y) not in cells: m.poly([(X(x + 1), Y(y + 1), z1), (X(x + 1), Y(y + 1), z0), (X(x + 1), Y(y), z0), (X(x + 1), Y(y), z1)], side)
        if (x - 1, y) not in cells: m.poly([(X(x), Y(y + 1), z0), (X(x), Y(y + 1), z1), (X(x), Y(y), z1), (X(x), Y(y), z0)], side)
        if (x, y - 1) not in cells: m.poly([(X(x), Y(y), z1), (X(x + 1), Y(y), z1), (X(x + 1), Y(y), z0), (X(x), Y(y), z0)], side)
        if (x, y + 1) not in cells: m.poly([(X(x), Y(y + 1), z0), (X(x + 1), Y(y + 1), z0), (X(x + 1), Y(y + 1), z1), (X(x), Y(y + 1), z1)], side)


def holes(cells):
    """The empty cells that the cells close in."""
    xs, ys = [c[0] for c in cells], [c[1] for c in cells]
    free = {(x, y) for x in range(min(xs) - 1, max(xs) + 2) for y in range(min(ys) - 1, max(ys) + 2)} - cells
    todo = [(min(xs) - 1, min(ys) - 1)]
    while todo:
        x, y = todo.pop()
        if (x, y) in free:
            free.remove((x, y))
            todo += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
    return free


def letters():
    m = Mesh()
    s = 0.78
    for word, top in (("ROGUE", 1.6), ("LEGACY", -4.7)):
        c = pixels(word)
        ox = -(6 * len(word) - 1) * s / 2
        extrude(m, c, ox, top, s, 0, 1.7, lambda y: y, 7)
        plate = {(x + dx, y + dy) for x, y in c for dx in (-1, 0, 1) for dy in (-1, 0, 1)}
        plate |= holes(plate)
        extrude(m, plate, ox, top, s, -0.9, 0, lambda y: 8, 9)
    return m


def tower(m, cx, cz, r, y0, y1, roof, windows):
    stone = [10, 11, 12, 13, 13, 12, 11, 10]
    m.ring(cx, cz, y0, r, y1, r, 8, stone)
    m.ring(cx, cz, y1, r, y1 + 0.5, r * 1.25, 8, stone)
    m.ring(cx, cz, y1 + 0.5, r * 1.25, y1 + 1.3, r * 1.25, 8, stone)
    m.ring(cx, cz, y1 + 1.3, r * 1.35, y1 + 1.3 + roof, 0, 8, [14, 14, 15, 15, 15, 15, 14, 14])
    face = cz + r * math.cos(math.pi / 8)
    for y in windows:
        m.box(cx - 0.3, y, face - 0.2, cx + 0.3, y + 1.1, face + 0.12, 16, 6)


def castle():
    m = Mesh()
    m.ring(0, 0, -9.5, 0, -4.2, 11, 10, [21, 22])                 # the floating rock
    m.ring(0, 0, -4.2, 11, -3.4, 11.3, 10, [19, 20])
    m.poly([(11.3 * math.sin(2 * math.pi * (i + 0.5) / 10), -3.4, 11.3 * math.cos(2 * math.pi * (i + 0.5) / 10)) for i in range(10)], 19)
    m.box(-7.5, -3.4, -2, 7.5, 2.2, 2, 11, 13, 12)                 # the wall and its teeth
    for i in range(8): m.box(-7.5 + i * 2, 2.2, 1.2, -6.5 + i * 2, 3.2, 2, 10, 12, 11)
    tower(m, 0, -0.5, 2.7, -3.4, 7.6, 4.6, (3.4, 5.6))
    tower(m, -7.4, 0.8, 1.8, -3.4, 4.4, 3.4, (2.6,))
    tower(m, 7.4, 0.8, 1.8, -3.4, 5.4, 3.4, (3.4,))
    tower(m, -3.9, -1.5, 1.3, -3.4, 6.0, 2.8, (4.2,))
    m.box(-0.08, 13.4, -0.58, 0.08, 15.2, -0.42, 13, 13)           # the flag
    m.box(0.08, 14.2, -0.55, 1.7, 15.2, -0.45, 14, 15)
    return m


def moon():
    m = Mesh()
    pts = [(6.6 * math.cos(2 * math.pi * i / 28), 6.6 * math.sin(2 * math.pi * i / 28), 0) for i in range(28)]
    m.poly(pts, 17)
    for x, y, r in ((2.6, 2.2, 1.3), (-1.6, 3.6, 0.8), (3.9, -1.2, 0.8), (0.6, -3.0, 1.0)):
        m.poly([(x + r * math.cos(2 * math.pi * i / 12), y + r * math.sin(2 * math.pi * i / 12), 0.06) for i in range(12)], 18)
    return m


# name, mesh, place, scale, sway (degrees), bob (units)
SCENE = [
    ("moon", moon(), (5.6, 5.2, -14), 1.0, 0, 0),
    ("castle", castle(), (0, 1.0, -6), 0.84, 0, 0.2),
    ("letters", letters(), (0, 0.7, 4), 0.76, 0, 0.35),
]
SECONDS, KEYS = 6.0, 24


def pose(node, t):
    _, _, p, s, sway, bob = node
    a = math.radians(sway) * math.sin(2 * math.pi * t / SECONDS)
    return a, (p[0], p[1] + bob * math.sin(4 * math.pi * t / SECONDS), p[2]), s


PICTURE_AT, WIDTH, HEIGHT = 0x1580, 256, 128   # in the model of bannertool, RGBA4 in the console's order
MARK = (0x11, 0x22, 0x33, 0x44)   # what the empty picture holds until it is found


def unpacked(d):
    """LZ11"""
    size, out, p = int.from_bytes(d[1:4], "little"), bytearray(), 4
    while len(out) < size:
        flags = d[p]
        p += 1
        for bit in range(7, -1, -1):
            if len(out) >= size: break
            if not flags >> bit & 1:
                out.append(d[p]); p += 1
                continue
            kind = d[p] >> 4
            if kind == 0: n, p = ((d[p] & 15) << 4 | d[p + 1] >> 4) + 0x11, p + 1
            elif kind == 1: n, p = ((d[p] & 15) << 12 | d[p + 1] << 4 | d[p + 2] >> 4) + 0x111, p + 2
            else: n = kind + 1
            back = ((d[p] & 15) << 8 | d[p + 1]) + 1
            p += 2
            for _ in range(n): out.append(out[-back])
    return out


def open_banner(packed):
    """The banner with its model stored rather than squeezed (LZ11 with literals
    only), so that the picture can be written in place; and where it is."""
    start, sound = struct.unpack("<I", packed[8:12])[0], struct.unpack("<I", packed[0x84:0x88])[0]
    data = unpacked(packed[start:sound])
    r, g, b, a = MARK
    mark = bytes([a >> 4 | b & 0xF0, g >> 4 | r & 0xF0]) * (WIDTH * HEIGHT)
    assert data.find(mark) == PICTURE_AT
    data[PICTURE_AT:PICTURE_AT + len(mark)] = bytes(len(mark))
    lz = bytearray(b"\x11" + len(data).to_bytes(3, "little"))
    for i in range(0, len(data), 8): lz += b"\0" + data[i:i + 8]
    while (start + len(lz)) % 16: lz.append(0)
    out = bytearray(packed[:start]) + lz + packed[sound:]
    out[0x84:0x88] = struct.pack("<I", start + len(lz))
    return bytes(out), {"model": start + 4, "picture": PICTURE_AT, "width": WIDTH, "height": HEIGHT}


def render(t, w, h, nodes=SCENE, eye=(0, 1, 44.786), fov=30, back=None, ss=3):
    """What the HOME menu's camera and its light (behind the camera) should give."""
    W, H = w * ss, h * ss
    img = np.zeros((H, W, 3))
    img[:] = back if back is not None else (0.86, 0.86, 0.88)
    zb = np.full((H, W), 1e9)
    f = H / 2 / math.tan(math.radians(fov) / 2)
    pal = np.array([list(bytes.fromhex(c)) for c in PALETTE]) / 255
    for node in nodes:
        m = node[1]
        a, p, s = pose(node, t)
        R = np.array([[math.cos(a), 0, math.sin(a)], [0, 1, 0], [-math.sin(a), 0, math.cos(a)]])
        v = (np.array(m.pos) * s) @ R.T + p - np.array(eye)
        n = np.array(m.nor) @ R.T
        d = -v[:, 2]
        sx, sy = W / 2 + f * v[:, 0] / d, H / 2 - f * v[:, 1] / d
        for i in range(0, len(m.idx), 3):
            q = m.idx[i:i + 3]
            x, y = sx[q], sy[q]
            area = (x[1] - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (y[1] - y[0])
            if area >= 0: continue   # seen from behind
            x0, x1 = max(int(x.min()), 0), min(int(x.max()) + 2, W)
            y0, y1 = max(int(y.min()), 0), min(int(y.max()) + 2, H)
            if x0 >= x1 or y0 >= y1: continue
            gx, gy = np.meshgrid(np.arange(x0, x1) + 0.5, np.arange(y0, y1) + 0.5)
            w1 = ((gx - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (gy - y[0])) / area
            w2 = ((x[1] - x[0]) * (gy - y[0]) - (gx - x[0]) * (y[1] - y[0])) / area
            z = 1 / ((1 - w1 - w2) / d[q[0]] + w1 / d[q[1]] + w2 / d[q[2]])
            ok = (w1 >= 0) & (w2 >= 0) & (w1 + w2 <= 1) & (z < zb[y0:y1, x0:x1])
            zb[y0:y1, x0:x1][ok] = z[ok]
            img[y0:y1, x0:x1][ok] = pal[m.col[q[0]]] * (0.45 + 0.55 * max(n[q[0]][2], 0))
    im = Image.fromarray((np.clip(img, 0, 1) * 255).astype(np.uint8))
    return im.resize((w, h), Image.BOX)


def icon():
    sky = np.zeros((48 * 4, 48 * 4, 3))
    for y in range(48 * 4):
        k = y / (48 * 4)
        sky[y] = (0.07 + 0.20 * k, 0.08 + 0.10 * k, 0.24 + 0.20 * k)
    nodes = [("moon", SCENE[0][1], (4.6, 9.5, -14), 1.05, 0, 0), ("castle", SCENE[1][1], (0, 1.2, -6), 0.95, 0, 0)]
    return render(0, 48, 48, nodes, eye=(0, 4.3, 44.786), fov=27, back=sky, ss=4)


def jingle(path):
    """Two and a half seconds of small bells."""
    rate = 22050
    out = np.zeros(int(rate * 2.5))
    for start, note, gain in ((0, 62, .5), (.16, 65, .5), (.32, 69, .5), (.48, 74, .7), (.48, 50, .5), (.86, 72, .4), (1.02, 74, .7), (1.02, 57, .4)):
        t = np.arange(len(out) - int(start * rate)) / rate
        f = 440 * 2 ** ((note - 69) / 12)
        out[int(start * rate):] += gain * np.exp(-t * 3.2) * (np.sin(2 * np.pi * f * t) + .35 * np.sin(4 * np.pi * f * t) * np.exp(-t * 4) + .15 * np.sin(6 * np.pi * f * t) * np.exp(-t * 7)) * np.minimum(t * 200, 1)
    out *= np.minimum((len(out) - np.arange(len(out))) / (rate * 0.3), 1)
    with wave.open(path, "wb") as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(rate)
        w.writeframes((out / np.abs(out).max() * 0.6 * 32767).astype("<i2").tobytes())


def banner():
    """The castle and the letters, cut out: from the same view on black and on white."""
    black, white = (np.asarray(render(0, 1600, 960, back=(c, c, c), ss=1), float) for c in (0, 1))
    alpha = 255 - (white - black).mean(2)
    colour = black * 255 / np.maximum(alpha, 1)[..., None]
    im = Image.fromarray(np.dstack([colour, alpha]).clip(0, 255).astype(np.uint8), "RGBA")
    im = im.crop(im.getchannel("A").getbbox())
    im.thumbnail((WIDTH - 4, HEIGHT - 4), Image.LANCZOS)
    out = Image.new("RGBA", (WIDTH, HEIGHT))
    out.alpha_composite(im, ((WIDTH - im.width) // 2, (HEIGHT - im.height) // 2))
    return out


def main():
    bannertool = sys.argv[1]
    meta = os.path.join(HERE, "meta")
    os.makedirs(meta, exist_ok=True)
    icon().save(os.path.join(meta, "icon.png"))
    with tempfile.TemporaryDirectory() as tmp:
        png, wav, bnr = (os.path.join(tmp, n) for n in ("b.png", "b.wav", "b.bnr"))
        jingle(wav)
        im = banner()
        if len(sys.argv) > 2:
            view = Image.new("RGBA", (400, 240), (219, 219, 224, 255))
            view.alpha_composite(im, (72, 56))
            view.convert("RGB").save(os.path.join(sys.argv[2], "banner.png"))
        im.save(png)
        subprocess.run([bannertool, "makebanner", "-i", png, "-a", wav, "-o", os.path.join(meta, "banner.bnr")], check=True)
        Image.new("RGBA", (WIDTH, HEIGHT), MARK).save(png)
        subprocess.run([bannertool, "makebanner", "-i", png, "-a", wav, "-o", bnr], check=True)
        empty, place = open_banner(open(bnr, "rb").read())
        open(os.path.join(meta, "banner-logo.bnr"), "wb").write(empty)
        json.dump(place, open(os.path.join(meta, "banner-logo.json"), "w"))


if __name__ == "__main__":
    main()

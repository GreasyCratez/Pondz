"""panel_paint.py - the print on Pondz's river stone panel (3x screen pixels).

    python tools/panel_paint.py     writes tools/chassis/print_<page>.png

Dark ink on pale stone; one colour of water per page. Uses gc_mark.stamp for
the Greasy.wtf logo (never text).
"""
import math
import os
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import gc_mark  # noqa: E402
import panel  # noqa: E402
import panel_geom as G  # noqa: E402

S = 3
STONE = (232, 238, 234)
INK = (24, 34, 42)
SOFT = (72, 84, 92)
RULE = (136, 147, 150)
OUT = os.path.join(HERE, "chassis")


def deep(c, f=0.72):
    """a layer's colour as an ink on the pale panel"""
    return tuple(int(v * f) for v in c)


def font(size, kind="semi"):
    name = {"semi": "BarlowSemiCondensed-SemiBold.ttf", "medium": "BarlowSemiCondensed-Medium.ttf",
            "black": "TitilliumWeb-Black.ttf", "bold": "TitilliumWeb-Bold.ttf"}[kind]
    return ImageFont.truetype(os.path.join(HERE, "fonts", name), int(round(size * S)))


def text(d, x, y, s, size, fill=INK, anchor="lm", track=0.0, kind="semi"):
    f = font(size, kind)
    if not track:
        d.text((x * S, y * S), s, font=f, fill=fill, anchor=anchor)
        return f.getlength(s) / S
    w = sum(f.getlength(c) for c in s) / S + track * (len(s) - 1)
    cx = x - w / 2.0 if anchor[0] == "m" else x - w if anchor[0] == "r" else x
    for c in s:
        d.text((cx * S, y * S), c, font=f, fill=fill, anchor="l" + anchor[1])
        cx += f.getlength(c) / S + track
    return w


def frame(d, box, title, tab=INK):
    x0, y0, x1, y1 = box
    d.rounded_rectangle([x0 * S, y0 * S, x1 * S, y1 * S], radius=9 * S, outline=SOFT, width=int(1.4 * S))
    f = font(19)
    w = sum(f.getlength(c) for c in title) / S + 1.8 * (len(title) - 1)
    d.rounded_rectangle([x0 * S, y0 * S, (x0 + w + 30) * S, (y0 + G.TAB_H) * S], radius=9 * S, fill=tab)
    d.rectangle([x0 * S, (y0 + 12) * S, (x0 + 12) * S, (y0 + G.TAB_H) * S], fill=tab)
    d.rectangle([(x0 + w + 18) * S, y0 * S, (x0 + w + 30) * S, (y0 + 12) * S], fill=tab)
    text(d, x0 + 15, y0 + G.TAB_H / 2.0 - 0.5, title, 19, (238, 246, 246), "lm", 1.8)


def scale(d, x, y, bipolar, steps=0):
    r = G.KNOB[0] * G.PPU
    n = steps if 2 <= steps <= 12 else 11
    for i in range(n):
        a = math.radians(-G.SWEEP / 2.0 + G.SWEEP * i / (n - 1))
        major = i in (0, n - 1) or (n % 2 == 1 and i == n // 2) or 2 <= steps <= 12
        centre = bipolar and n % 2 == 1 and i == n // 2
        p = [(x + q * math.sin(a), y - q * math.cos(a)) for q in (r + 5, r + (13 if centre else 12 if major else 9.5))]
        d.line([(p[0][0] * S, p[0][1] * S), (p[1][0] * S, p[1][1] * S)], fill=INK if major else SOFT,
               width=int((3.2 if centre else 2.2 if major else 1.5) * S))


def stone():
    """river stone, worn smooth: a cool fine grain, two pale quartz veins, and rings in the water it lay in"""
    rng = np.random.default_rng(12)
    h, w = G.H * S, G.W * S
    y, x = np.arange(h)[:, None] / S, np.arange(w)[None, :] / S
    def soft(n, blur):
        return np.asarray(Image.fromarray((rng.random((max(2, h // n), max(2, w // n))) * 255).astype(np.uint8)).resize((w, h), Image.BICUBIC).filter(ImageFilter.GaussianBlur(blur)), np.float32) - 127
    v = soft(420, 60) * .055 + soft(2, 1.2) * .05
    for c, slope, width, a in ((180, .22, 5, 5), (196, .23, 1.5, 5), (520, -.10, 7, 4)):
        v += a * np.exp(-((y - c - slope * x + 9 * np.sin(x / 130.0)) / width) ** 2)
    for cx, cy, reach in ((1218, 640, 430), (40, 10, 300)):              # engraved rings running out from two corners
        r = np.hypot(x - cx, y - cy)
        v += -9.0 * np.exp(-((r % 38 - 19) / 1.1) ** 2) * np.clip(1 - r / reach, 0, 1) + 6 * np.exp(-((r % 38 - 21) / 1.1) ** 2) * np.clip(1 - r / reach, 0, 1)
    im = np.array(STONE, np.float32)[None, None] + v[..., None] * np.array([1, .98, .95], np.float32)
    return Image.fromarray(np.clip(im, 0, 255).astype(np.uint8))


def header(im, d, page):
    gc_mark.stamp(im, 64 * S, int((G.HEADER_Y - 100 / gc_mark.ASPECT / 2) * S), 100 * S, INK)
    x = 182 + text(d, 182, G.HEADER_Y - 1, "PONDZ", 31, INK, "lm", 6.5, "black") + 20
    d.line([x * S, (G.HEADER_Y - 14) * S, x * S, (G.HEADER_Y + 14) * S], fill=SOFT, width=int(1.4 * S))
    text(d, x + 20, G.HEADER_Y, G.SUBTITLE[page], 22, SOFT, "lm", 0.4, "medium")
    w = text(d, G.W - 74, G.HEADER_Y, page, 22, INK, "rm", 3.2)
    cx = G.W - 74 - w - 34
    for r, wd in ((3, 0), (8, 1.8), (13.5, 1.4)):                         # a drop and its rings
        q = [(cx - r) * S, (G.HEADER_Y - r) * S, (cx + r) * S, (G.HEADER_Y + r) * S]
        d.ellipse(q, fill=G.ACCENT[page]) if not wd else d.ellipse(q, outline=G.ACCENT[page], width=int(wd * S))
    d.line([44 * S, 57 * S, (G.W - 44) * S, 57 * S], fill=RULE, width=int(1.2 * S))


def paint(page, ground):
    im = ground.copy()
    d = ImageDraw.Draw(im)
    header(im, d, page)
    for caption, box, _ in G.columns(page):
        frame(d, box, caption, deep(G.ACCENT[page], .72))
    for i, cell in G.cells(page):
        p = G.parts(cell)
        par = panel.params[i]
        scale(d, p["knob"][0], p["knob"][1], par[3] < 0 and i != 0, len(par[7]) if par[6] == "choice" else 0)
        text(d, p["name"][0], p["name"][1], G.short(i), 22, INK, "lm", 1.4)
    im.save(os.path.join(OUT, "print_%s.png" % page.lower()))


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    ground = stone()
    for page in G.PAGES:
        paint(page, ground)
    print("print: %d pages" % len(G.PAGES))

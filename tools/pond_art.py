"""The pictures the pond needs: what the water reflects and the leaves' print (for render_pond.py), the rings and sparks that
light up when it is played, and the lettering.   python tools/pond_art.py   writes tools/chassis/sky.png and pad_*.png
"""
import math
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

HERE = Path(__file__).resolve().parent
OUT = HERE / "chassis"
W, H = 1280, 628
# the eight chords from left to right, and what their rings look like
HUES = [(86, 226, 206), (92, 200, 246), (118, 160, 255), (160, 140, 255), (212, 134, 250), (255, 136, 196), (255, 152, 128), (255, 200, 108)]
RING, SPARK = 216, 96


def noise(w, h, base, octaves, seed):
    r = np.random.default_rng(seed)
    out, amp = np.zeros((h, w), np.float32), 1.0
    for o in range(octaves):
        g = r.random((base * 2 ** o * h // w + 3, base * 2 ** o + 3)).astype(np.float32)
        out += amp * np.asarray(Image.fromarray(g).resize((w, h), Image.BICUBIC))
        amp *= .5
    lo, hi = np.percentile(out, 1), np.percentile(out, 99)
    return np.clip((out - lo) / (hi - lo), 0, 1)


def sky():
    """soft lights over the water: one hue drifting into the next, a moon and a few stars"""
    w, h = 1536, 1024
    x, y = np.meshgrid(np.linspace(0, 1, w), np.linspace(0, 1, h))
    im = np.zeros((h, w, 3), np.float32) + np.array([7, 13, 27], np.float32)
    clouds, wisps = noise(w, h, 3, 5, 5), noise(w, h, 5, 6, 9)
    for k, c in enumerate(HUES):
        cx, cy = .13 + .105 * k, .5 + .17 * math.sin(1.9 * k + .6)
        d = ((x - cx) / .12) ** 2 + ((y - cy) / .26) ** 2
        im += np.exp(-d)[..., None] * np.array(c, np.float32) * ((.11 + .40 * clouds * wisps) * (1 + .09 * max(0, k - 3)))[..., None]
    mx, my = .70, .27
    r = np.hypot((x - mx) * w, (y - my) * h)
    im += (np.exp(-(r / 170) ** 2) * 46 + np.exp(-(r / 60) ** 2) * 60)[..., None] * np.array([1, .95, .84])
    im += np.clip((44 - r) / 3, 0, 1)[..., None] * np.array([170, 160, 138]) * (.86 + .14 * noise(w, h, 24, 3, 3))[..., None]
    g = np.random.default_rng(4)
    for _ in range(120):
        sx, sy, b = int(g.integers(2, w - 3)), int(g.integers(2, h - 3)), g.random() ** 3 * 190 + 30
        im[sy:sy + 2, sx:sx + 2] += b
    Image.fromarray(np.clip(im * .84, 0, 255).astype(np.uint8)).save(OUT / "sky.png")


def pads():
    """three lily leaves, seen from above: veins, a lighter heart, a purple rim"""
    s = 768
    x, y = np.meshgrid(np.linspace(-1, 1, s), np.linspace(-1, 1, s))
    r, a = np.hypot(x, y), np.arctan2(y, x)
    for k, (dark, light, rim) in enumerate([((20, 62, 48), (62, 122, 78), (92, 52, 74)), ((16, 54, 54), (48, 108, 92), (70, 60, 90)), ((44, 60, 34), (112, 128, 62), (126, 66, 56))]):
        n = 19 + 2 * k
        vein = np.abs(np.sin(a * n / 2 + .22 * np.sin(5 * r + k)))
        v = np.exp(-(vein * (r + .1) / .045) ** 2) * np.clip(1.15 - r, 0, 1)
        cell = noise(s, s, 14, 4, 30 + k)
        t = np.clip(.62 - .55 * r + .42 * cell, 0, 1)[..., None]
        im = np.array(dark) * (1 - t) + np.array(light) * t + v[..., None] * np.array([46, 60, 34])
        e = (np.clip((r - .80) / .18, 0, 1) ** 2)[..., None]
        im = im * (1 - .75 * e) + np.array(rim) * .75 * e
        Image.fromarray(np.clip(im, 0, 255).astype(np.uint8)).save(OUT / ("pad_%d.png" % k))


def ring_strip(col, frames=22):
    """frame 0 nothing; 1-14 a chord: a bright drop that opens into three rings; 15-21 a small one"""
    s = RING
    x, y = np.meshgrid(np.arange(s) - (s - 1) / 2, np.arange(s) - (s - 1) / 2)
    r = np.hypot(x, y)
    out = np.zeros((s * frames, s, 4), np.uint8)
    white, c = np.array([255, 252, 244], np.float32), np.array(col, np.float32)
    for f in range(1, frames):
        big = f <= 14
        t = (f - 1) / 13.0 if big else (f - 15) / 6.0
        reach, power = (102, 1.0) if big else (52, .62)
        ease = 1 - (1 - t) ** 1.9
        fade = (1 - t) ** 1.05 * power
        a = np.zeros((s, s), np.float32); hot = np.zeros((s, s), np.float32)
        for j, (lag, g) in enumerate(((0, 1.0), (.22, .62), (.44, .36))):
            q = ease - lag * (.4 + .6 * t)
            if q <= 0:
                continue
            R, w = 7 + (reach - 12) * q, 1.5 + 1.6 * t
            line = np.exp(-((r - R) / w) ** 2) * g
            a += line * .95 + np.exp(-((r - R) / (w * 6)) ** 2) * g * .46
            hot += line * (.65 - .4 * t)
        glow = np.exp(-(r / (13 + 34 * ease)) ** 2)
        a = a * fade + glow * fade * (.95 * (1 - t) + .24)
        hot = hot + np.exp(-(r / 9) ** 2) * (1 - t) ** 2
        a *= np.clip((s / 2 - 1 - r) / 8, 0, 1)
        h = np.clip(hot, 0, 1)[..., None]
        out[f * s:(f + 1) * s, :, :3] = np.clip(c * (1 - h) + white * h, 0, 255)
        out[f * s:(f + 1) * s, :, 3] = np.clip(a * 235, 0, 235)
    return Image.fromarray(out)


def spark_strip(frames=9):
    s = SPARK
    x, y = np.meshgrid(np.arange(s) - (s - 1) / 2, np.arange(s) - (s - 1) / 2)
    r = np.hypot(x, y)
    out = np.zeros((s * frames, s, 4), np.uint8)
    for f in range(1, frames):
        t = (f - 1) / (frames - 2.0)
        fade = (1 - t) ** 1.4 * .97 + .02
        star = np.exp(-(np.abs(x) / 1.7)) * np.exp(-(np.abs(y) / 11)) + np.exp(-(np.abs(y) / 1.7)) * np.exp(-(np.abs(x) / 11))
        a = np.exp(-(r / (4.5 + 2 * t)) ** 2) + .55 * star * (1 - t) + .42 * np.exp(-(r / (15 + 12 * t)) ** 2)
        a *= fade * np.clip((s / 2 - 1 - r) / 8, 0, 1)
        out[f * s:(f + 1) * s, :, :3] = (255, 246, 214)
        out[f * s:(f + 1) * s, :, 3] = np.clip(a * 250, 0, 250)
    return Image.fromarray(out)


def font(size, name="BarlowSemiCondensed-Medium.ttf"):
    return ImageFont.truetype(str(HERE / "fonts" / name), int(size))


def lettering(im, gc_mark):
    """the name in the middle at the top, the Greasy.wtf mark at the bottom left: pale, with a soft shadow so they read on anything"""
    s = 3
    top = Image.new("RGBA", (W * s, H * s))
    d = ImageDraw.Draw(top)
    f, track, word = font(54 * s), 24 * s, "PONDZ"
    w = sum(f.getlength(c) for c in word) + track * (len(word) - 1)
    x = (W * s - w) / 2
    for c in word:
        d.text((x, 48 * s), c, font=f, fill=(238, 244, 246, 232), anchor="lm")
        x += f.getlength(c) + track
    gc_mark.stamp(top, 26 * s, int((H - 26 - 118 / gc_mark.ASPECT) * s), 118 * s, (232, 240, 242, 216))
    top = top.resize((W, H), Image.LANCZOS)
    shade = Image.new("RGBA", (W, H), (2, 6, 14, 0))
    shade.putalpha(top.getchannel("A").filter(ImageFilter.GaussianBlur(9)).point(lambda v: min(170, int(v * 1.5))))
    im.alpha_composite(shade)
    im.alpha_composite(top)


def calm_button(w, h, pressed=False):
    """a glass pebble: three lines of water, the lowest one still, and the word"""
    s = 4
    im = Image.new("RGBA", (w * s, h * s))
    d = ImageDraw.Draw(im)
    d.rounded_rectangle([2 * s, 2 * s, (w - 2) * s, (h - 2) * s], radius=(h // 2 - 2) * s, fill=(12, 24, 36, 176 if not pressed else 230), outline=(214, 232, 236, 150), width=int(1.6 * s))
    ink = (236, 244, 244, 240)
    for k, amp in enumerate((4.2, 2.1, 0)):
        y = h / 2 - 10 + 10 * k
        d.line([((26 + i) * s, (y + amp * math.sin(i * math.tau / 17)) * s) for i in np.linspace(0, 34, 60)], fill=ink, width=int(2.6 * s), joint="curve")
    d.text((74 * s, h / 2 * s), "CALM", font=font(27 * s, "BarlowSemiCondensed-SemiBold.ttf"), fill=ink, anchor="lm")
    return im.resize((w, h), Image.LANCZOS)


def tile_art():
    """the Sounds mode tile: the pond with a chord opening on it"""
    im = Image.open(OUT / "plate_pond.png").convert("RGBA")
    for k, f, x, y in ((1, 8, 250, 330), (4, 6, 640, 300), (6, 10, 960, 380), (2, 11, 470, 180)):
        s = ring_strip(HUES[k]).crop((0, f * RING, RING, (f + 1) * RING)).resize((330, 330), Image.LANCZOS)
        im.alpha_composite(s, (x - 165, y - 165))
    return im.crop((0, 54, 1280, 54 + 521)).convert("RGB")


if __name__ == "__main__":
    OUT.mkdir(exist_ok=True)
    sky()
    pads()
    print("pond art: sky and three leaves")

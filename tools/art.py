"""Small pictures for Pondz's knob pages: the five engines as icons."""
import math
from functools import lru_cache
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

HERE = Path(__file__).resolve().parent


@lru_cache(None)
def font(size, kind="semi"):
    name = {"semi": "BarlowSemiCondensed-SemiBold.ttf", "medium": "BarlowSemiCondensed-Medium.ttf",
            "black": "TitilliumWeb-Black.ttf", "bold": "TitilliumWeb-Bold.ttf"}[kind]
    return ImageFont.truetype(str(HERE / "fonts" / name), size)


def engine_icons(size, colour):
    """Glass: a bowl. Felt: a hammer on a string. Silk: a bow on strings. Breath: an open mouth. Mist: a cloud of dots."""
    s, out = 4, []
    ink = colour + (255,)
    for k in range(5):
        im = Image.new("RGBA", (size * s, size * s))
        d = ImageDraw.Draw(im)
        u = size * s / 38.0
        p = lambda *v: [q * u for q in v]                      # noqa: E731
        w = int(2.5 * u)
        if k == 0:
            d.chord(p(6, 2, 32, 32), 0, 180, outline=ink, width=w)
            d.line(p(14, 34, 24, 34), fill=ink, width=w)
            d.arc(p(12, 6, 26, 14), 200, 340, fill=ink, width=int(1.8 * u))
        elif k == 1:
            d.line(p(5, 9, 33, 9), fill=ink, width=int(1.8 * u))
            d.rounded_rectangle(p(12, 13, 26, 24), radius=5 * u, fill=ink)
            d.line(p(19, 24, 19, 35), fill=ink, width=int(3 * u))
        elif k == 2:
            for x in (13, 19, 25):
                d.line(p(x, 5, x, 33), fill=ink, width=int(1.7 * u))
            d.line(p(5, 27, 33, 12), fill=ink, width=int(3.2 * u))
        elif k == 3:
            d.ellipse(p(8, 6, 30, 32), outline=ink, width=int(3.2 * u))
            d.ellipse(p(14, 13, 24, 26), fill=ink)
        else:
            for j in range(16):
                a, r = j * 2.39996, 3.7 * math.sqrt(j + .3)
                q = 2.3 - .06 * j
                x, y = 19 + r * math.cos(a), 19 + r * math.sin(a)
                d.ellipse(p(x - q, y - q, x + q, y + q), fill=ink)
        out.append(im.resize((size, size), Image.LANCZOS))
    strip = Image.new("RGBA", (size, size * 5))
    for k, im in enumerate(out):
        strip.paste(im, (0, k * size))
    return strip

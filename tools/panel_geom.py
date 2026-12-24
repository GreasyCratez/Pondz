"""panel_geom.py - where everything sits on Pondz's four knob pages, in final screen pixels (1280 x 628).

The print painter (panel_paint.py), the Blender bake (render_plates.py) and the skin (make_skin.py) all read this one
file, so the art, the hardware and the touch areas cannot drift apart. It needs only panel.py.

Camera is orthographic, tilted TILT degrees: panel rectangles stay rectangles, raised knob caps shift up by
height * sin(TILT) * PPU pixels.
"""
import math

import panel

W, H = 1280, 628
PPU = 100.0
TILT = 15.0
CT = math.cos(math.radians(TILT))
PANEL_Z = 0.42
CHEEK = 36
KNOB = (0.33, 0.37)
CAP = 0.56
SWEEP = 270.0

HEADER_Y = 32
COL_TOP, COL_BOT = 64, 620
TAB_H = 26
ROW0, PITCH, CELL_H = 98, 129, 124
WIN_H = 42

# one ink per page, and the four columns' own shades: water by night, on a pale river stone panel
ACCENT = {"CHORDS": (38, 122, 134), "FLOW": (58, 98, 168), "MELODY": (150, 88, 44), "SPACE": (112, 78, 150)}


def columns_x(page):
    """(x of the first column, column width, gap)."""
    return (44, 292, 8)


def cell_rect(page, c, r):
    x0, w, gap = columns_x(page)
    x = x0 + (w + gap) * c
    return (x + 5, ROW0 + PITCH * r, x + w - 5, ROW0 + PITCH * r + CELL_H)


def parts(cell):
    x0, y0, x1, y1 = cell
    return dict(knob=(x0 + 50, y0 + 66), name=(x0 + 104, y0 + 36), window=(x0 + 100, y0 + 56, x1 - 9, y0 + 56 + WIN_H))


PAGES = [t[0] for t in panel.TABS if t[0] != "POND"]
SUBTITLE = {"CHORDS": "what a touch on the water sounds like", "FLOW": "which chords, how often, and how they come back",
            "MELODY": "what the keys play over it", "SPACE": "warmth, echo and air"}
PREFIX = ("Chord ", "Melody ", "Echo ", "Reverb ")
NAMES = {"notes": "NOTES", "rtime": "TIME", "mtouch": "TOUCH", "mreturns": "RETURNS", "echo": "ECHO", "reverb": "REVERB", "bend": "BEND"}
ICONS = {"engine": "engine", "mengine": "engine"}


def short(i):
    pid, name = panel.params[i][:2]
    if pid in NAMES:
        return NAMES[pid]
    for pre in PREFIX:
        if name.startswith(pre) and len(name) > len(pre):
            name = name[len(pre):]
            break
    return name.upper()


def columns(page):
    """[(caption, frame, [(parameter, cell)])]"""
    x0, w, gap = columns_x(page)
    return [(caption, (x0 + (w + gap) * c, COL_TOP, x0 + (w + gap) * c + w, COL_BOT), [(i, cell_rect(page, c, r)) for r, i in enumerate(ids)])
            for c, (caption, ids) in enumerate(panel.pages[page])]


def cells(page):
    return [q for _, _, col in columns(page) for q in col]

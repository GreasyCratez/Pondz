"""The 100 programs of Pondz. Writes src/pz_bank.h.

    python tools/bank.py            writes the bank with the levels in tools/bank_levels.json
    python tools/bank.py --level    first reads build/levels*.txt (from build/probe bank) and evens the loudness out

Each line: name, what a touch plays, what the keys play, mood, key, then only what differs from the starting point of that
engine. The order is permanent once released: append, never insert.
"""
import json
import math
import sys
from pathlib import Path

import panel

root = Path(__file__).resolve().parents[1]
TARGET_DB, PEAK_MAX = -18.5, 0.62

# where a chord engine and a melody engine start from
CHORD = {
    "Glass": dict(shape=45, color=35, bright=58, motion=30, attack=.003, length=3.5, release=4.0, strum=70, spread=45),
    "Felt": dict(shape=15, color=30, bright=52, motion=35, attack=.003, length=3.5, release=3.0, strum=45, spread=40),
    "Silk": dict(shape=30, color=30, bright=46, motion=45, attack=1.1, length=5.0, release=4.5, strum=120, spread=45),
    "Breath": dict(shape=30, color=35, bright=55, motion=40, attack=.9, length=5.0, release=4.0, strum=90, spread=35),
    "Mist": dict(shape=55, color=30, bright=45, motion=45, attack=1.4, length=5.5, release=5.5, strum=150, spread=50),
}
MELODY = {
    "Glass": dict(mshape=35, mcolor=40, mbright=65, mmotion=25, mattack=.003, msustain=60, mrelease=2.0),
    "Felt": dict(mshape=15, mcolor=42, mbright=64, mmotion=25, mattack=.003, msustain=65, mrelease=1.1),
    "Silk": dict(mshape=25, mcolor=15, mbright=52, mmotion=35, mattack=.12, msustain=80, mrelease=1.3),
    "Breath": dict(mshape=45, mcolor=28, mbright=62, mmotion=40, mattack=.09, msustain=85, mrelease=1.0),
    "Mist": dict(mshape=35, mcolor=25, mbright=52, mmotion=30, mattack=.06, msustain=80, mrelease=1.8),
}
PROGRAMS = []


def prog(name, chord, melody, mood, key, **kw):
    v = dict(CHORD[chord], **MELODY[melody])
    v.update(engine=chord, mengine=melody, mood=mood, key=key)
    v.update(kw)
    out = {}
    for k, x in v.items():
        p = panel.params[panel.ID[k]]
        out[k] = p[7].index(x) if isinstance(x, str) else x
    PROGRAMS.append((name, out))


# ---- first: what Pondz is ---------------------------------------------------------------------------------------------
prog("First Touch", "Glass", "Felt", "Dawn", "D", bass=40, drone=20, reverb=52, shimmer=25, echo=22, chorus=25)
prog("Felt Lake", "Felt", "Glass", "Open Sky", "G", bass=45, drone=25, reverb=48, echo=28, wow=22, glow=25)
prog("Silk Morning", "Silk", "Felt", "Homecoming", "F", bass=50, drone=20, reverb=50, chorus=35)
prog("Choir Under Water", "Breath", "Glass", "Dusk", "A", bass=45, drone=30, reverb=62, size=78, damp=55, wow=25)
prog("Slow Fog", "Mist", "Felt", "Lantern", "Eb", bass=50, drone=35, air=25, reverb=58, size=75, rtime="4 Bars")
prog("Moon Rings", "Glass", "Breath", "Moonrise", "C", shape=75, bass=35, reverb=60, size=80, shimmer=35, path="Story A")
prog("Night Swim", "Silk", "Mist", "Deep Water", "D", bright=34, bass=62, drone=40, reverb=60, size=82, tone=-20)
prog("Paper Boats", "Felt", "Felt", "Homecoming", "C", shape=0, pace="1 Bar", path="Story C", returns=40, reverb=32, echo=20, wow=35, glow=30)
prog("Northern Pond", "Breath", "Silk", "Northern", "E", shape=50, bass=48, reverb=66, size=85, shimmer=30, mattack=.3)
prog("Rain Settles", "Mist", "Glass", "Velvet", "Bb", shape=10, color=55, bright=60, strum=260, bass=40, reverb=50, echo=35, repeats=55)
# ---- glass ------------------------------------------------------------------------------------------------------------
prog("Singing Bowls", "Glass", "Breath", "Temple", "D", shape=100, color=25, bright=50, notes=3, length=9, release=8, strum=400, pace="4 Bars", drone=50, bass=20, reverb=58, size=85, echo=0)
prog("Ice On The Reeds", "Glass", "Glass", "Glacier", "B", shape=20, color=70, bright=78, octave=1, strum=180, bass=30, reverb=62, size=80, shimmer=40, lowcut=70)
prog("Window Drops", "Glass", "Felt", "Dawn", "A", shape=0, color=55, bright=70, octave=1, length=1.2, release=1.5, strum=320, notes=5, echo=45, etime="1/8 D", repeats=55, reverb=38, bass=20, drone=15)
prog("Lighthouse Bell", "Glass", "Silk", "Low Tide", "G", shape=80, color=45, octave=-1, notes=3, pace="3 Bars", rtime="5 Bars", bass=45, reverb=66, size=88, echo=30, etime="1/2")
prog("Fireflies", "Glass", "Mist", "Weightless", "F", shape=25, color=50, bright=72, octave=1, notes=3, strum=420, wander=90, human=70, echo=40, etime="1/8", reverb=52, shimmer=45, bass=15)
prog("Harbour Lights", "Glass", "Felt", "Blue Hour", "Bb", shape=55, motion=55, bass=50, reverb=46, chorus=50, path="Tide", drone=20)
prog("Crystal Cove", "Glass", "Glass", "Open Sky", "E", shape=40, color=60, bright=80, spread=70, reverb=50, shimmer=50, bass=35, width=130)
prog("Tea Ceremony", "Glass", "Breath", "Temple", "G", shape=30, notes=2, strum=500, pace="3 Bars", rest=25, bass=0, drone=35, reverb=40, size=55, mshape=10, mcolor=65)
prog("Frozen Carousel", "Glass", "Glass", "Moonrise", "F#", shape=35, color=65, bright=70, wow=70, chorus=40, reverb=45, path="Story B", pace="1 Bar", length=2, glow=25)
prog("Star Chart", "Glass", "Silk", "Glacier", "C", shape=60, octave=1, path="Leap", pace="4 Bars", returns=80, rtime="7 Bars", evolve=50, reverb=68, size=92, shimmer=35, bass=40)
# ---- felt -----------------------------------------------------------------------------------------------------------------
prog("Attic Piano", "Felt", "Felt", "Dusk", "C", shape=0, color=22, bright=44, wow=45, glow=35, tone=-25, reverb=28, size=45, echo=15, bass=30, drone=10)
prog("Sunday Kitchen", "Felt", "Breath", "Homecoming", "G", shape=10, pace="1 Bar", path="Story A", strum=25, reverb=26, size=40, bass=50, returns=30, drone=0)
prog("Tines And Tide", "Felt", "Felt", "Velvet", "C#", shape=85, color=45, chorus=60, motion=60, bass=55, reverb=36, echo=25, mshape=80, drone=10)
prog("Letter Never Sent", "Felt", "Silk", "Blue Hour", "D", shape=5, color=20, pace="2 Bars", path="Story D", reverb=44, bass=40, mattack=.35, mbright=44, wow=25)
prog("Snow Day", "Felt", "Glass", "Dawn", "Eb", shape=20, color=18, bright=40, octave=1, reverb=54, shimmer=30, air=35, strum=90, bass=35)
prog("Ink And Water", "Felt", "Felt", "Northern", "A", shape=0, color=35, notes=5, spread=80, strum=200, reverb=50, echo=30, etime="1/4 D", bass=45)
prog("Last Train Home", "Felt", "Breath", "Low Tide", "Bb", shape=30, pace="1 Bar", path="Story E", wow=30, bass=60, reverb=34, echo=32, etime="1/8 D", glow=30, drone=10)
prog("Sleeping Cat", "Felt", "Mist", "Lantern", "F", shape=45, color=10, bright=34, notes=3, spread=15, pace="4 Bars", rest=20, reverb=40, bass=35, tone=-30, drone=30)
prog("Cloud Recital", "Felt", "Felt", "Moonrise", "Ab", shape=0, color=50, bright=62, notes=6, spread=60, strum=300, human=50, reverb=56, size=78, bass=50)
prog("Amber Tines", "Felt", "Glass", "Velvet", "E", shape=100, color=60, bright=58, chorus=45, glow=45, bass=55, path="Tide", pace="1 Bar", reverb=30, echo=18, drone=0)
# ---- silk ------------------------------------------------------------------------------------------------------------------
prog("Long Horizon", "Silk", "Felt", "Open Sky", "D", bright=50, attack=2.2, length=8, release=7, pace="4 Bars", spread=75, notes=5, bass=55, drone=35, reverb=58, size=82, shimmer=20)
prog("Velvet Rope", "Silk", "Glass", "Velvet", "Bb", shape=10, bright=40, chorus=50, bass=60, reverb=42, path="Tide", drone=15)
prog("Hollow Moon", "Silk", "Breath", "Moonrise", "B", shape=95, color=20, bright=42, motion=60, bass=50, drone=30, reverb=60, size=78)
prog("Cinema Dust", "Silk", "Felt", "Dusk", "E", shape=20, bright=44, wow=50, glow=45, tone=-20, bass=55, reverb=44, air=30, path="Story D")
prog("Glacier Strings", "Silk", "Glass", "Glacier", "C#", color=70, bright=56, octave=0, attack=2.5, length=7, release=7, reverb=68, size=92, shimmer=45, bass=55, drone=40, lowcut=45)
prog("Harbour Fog Horns", "Silk", "Silk", "Low Tide", "F", shape=60, bright=32, octave=-1, notes=3, attack=1.6, bass=70, drone=45, reverb=58, size=85, pace="3 Bars", tone=-15, moctave=-1)
prog("Golden Hour", "Silk", "Breath", "Dawn", "G", color=45, bright=58, chorus=45, bass=50, reverb=48, shimmer=25, path="Story A", lush=65)
prog("Tape Orchestra", "Silk", "Silk", "Homecoming", "Eb", shape=15, bright=48, wow=75, glow=55, chorus=30, bass=50, reverb=36, tone=-15, drone=10)
prog("Aurora", "Silk", "Glass", "Northern", "A", shape=55, color=60, motion=90, attack=3, length=9, release=8, pace="4 Bars", reverb=66, size=90, shimmer=50, bass=45, drone=35, width=135)
prog("Quiet Cathedral", "Silk", "Breath", "Lantern", "D", shape=40, bright=38, notes=5, attack=2, reverb=74, size=95, damp=50, bass=60, drone=50, pace="4 Bars", echo=0)
# ---- breath --------------------------------------------------------------------------------------------------------------------
prog("Oo", "Breath", "Felt", "Dawn", "F", shape=0, color=30, bass=40, reverb=46, chorus=30, path="Story B")
prog("Ah", "Breath", "Glass", "Open Sky", "C", shape=50, color=20, bright=62, notes=5, spread=55, bass=50, reverb=58, size=75, shimmer=20)
prog("Monks Of The Marsh", "Breath", "Breath", "Temple", "C", shape=22, color=25, octave=-1, notes=3, attack=1.5, length=9, bass=55, drone=65, reverb=66, size=88, pace="4 Bars", moctave=-1, echo=0)
prog("Whispering Reeds", "Breath", "Mist", "Weightless", "G", shape=70, color=100, bright=70, air=45, bass=25, reverb=50, echo=30, notes=3, lowcut=80)
prog("Choir Of Snow", "Breath", "Glass", "Glacier", "Eb", shape=60, color=50, octave=1, attack=1.8, reverb=70, size=90, shimmer=45, bass=45, drone=30, lowcut=60)
prog("Lullaby Engine", "Breath", "Felt", "Homecoming", "Bb", shape=8, color=22, pace="1 Bar", path="Story C", attack=.35, length=2, release=2, reverb=40, wow=30, bass=45, drone=0, mshape=60)
prog("Mermaid Lounge", "Breath", "Silk", "Velvet", "Ab", shape=38, motion=70, chorus=65, bass=55, reverb=50, echo=26, path="Tide", tone=-10)
prog("Held Breath", "Breath", "Breath", "Blue Hour", "E", shape=15, bright=45, attack=2.5, length=10, release=9, pace="6 Bars", rtime="8 Bars", returns=75, reverb=62, size=85, bass=45, drone=35)
prog("Vowels At Sea", "Breath", "Felt", "Low Tide", "D", shape=85, color=30, motion=55, strum=260, bass=48, reverb=48, echo=38, etime="1/4", path="Any")
prog("Angels On Tape", "Breath", "Glass", "Moonrise", "G", shape=45, wow=80, glow=50, tone=-20, reverb=52, shimmer=30, bass=45, air=25)
# ---- mist ---------------------------------------------------------------------------------------------------------------------------
prog("Grain Of Sand", "Mist", "Felt", "Dawn", "E", shape=0, color=60, bright=65, bass=35, reverb=44, echo=36, etime="1/16", repeats=60, attack=.4)
prog("Dust In The Light", "Mist", "Glass", "Open Sky", "A", shape=18, color=45, bright=55, octave=1, bass=30, reverb=52, shimmer=40, air=20)
prog("Marsh Gas", "Mist", "Breath", "Deep Water", "F", shape=65, color=15, bright=30, octave=-1, notes=3, bass=60, drone=55, reverb=56, size=80, tone=-25, wow=40)
prog("Whole Sky", "Mist", "Silk", "Open Sky", "C", shape=90, color=50, bright=50, notes=6, spread=100, attack=3, length=10, release=10, pace="4 Bars", reverb=68, size=94, shimmer=45, bass=55, width=140)
prog("Pollen", "Mist", "Mist", "Weightless", "D", shape=8, color=85, bright=62, octave=1, motion=80, bass=20, reverb=48, echo=30, lowcut=90)
prog("Breathing Walls", "Mist", "Felt", "Dusk", "B", shape=75, color=20, bright=36, attack=2.4, bass=58, drone=45, reverb=60, size=84, pace="3 Bars", glow=40)
prog("Milk Glass", "Mist", "Glass", "Homecoming", "F#", shape=50, color=35, bright=48, chorus=40, bass=42, reverb=50, path="Story C")
prog("Radio Snowfall", "Mist", "Silk", "Northern", "C", shape=5, color=30, bright=70, motion=100, wow=55, glow=60, air=55, tone=-15, reverb=40, bass=38)
prog("Tidal Memory", "Mist", "Felt", "Low Tide", "Ab", shape=60, color=40, path="Tide", returns=85, rtime="5 Bars", evolve=45, bass=50, reverb=58, size=80)
prog("Nebula Nap", "Mist", "Breath", "Lantern", "Bb", shape=85, color=65, bright=42, attack=2.8, length=9, release=9, pace="5 Bars", drone=40, reverb=66, size=92, shimmer=55, bass=45)
# ---- movement: Flow does the walking --------------------------------------------------------------------------------------------------
prog("Self Playing Pond", "Glass", "Felt", "Dawn", "C", flow="Always", pace="1 Bar", wander=70, returns=45, bass=45, reverb=50, echo=24, human=45)
prog("Clockwork Lilies", "Felt", "Glass", "Velvet", "D", shape=70, flow="With Play", pace="1 Bar", path="Story A", human=0, strum=0, snap="1/4", returns=0, bass=60, reverb=28, echo=30, etime="1/8 D", drone=0)
prog("Half Bar Hopscotch", "Glass", "Felt", "Homecoming", "A", shape=15, flow="With Play", pace="1/2 Bar", path="Drift", human=0, snap="1/8", length=.8, release=.9, strum=20, returns=0, bass=55, reverb=30, echo=34, etime="1/8", drone=0)
prog("Eight Bar Weather", "Silk", "Glass", "Northern", "F", flow="Always", pace="8 Bars", attack=5, length=14, release=12, notes=5, spread=80, bass=55, drone=45, reverb=66, size=92, air=25)
prog("Slow Tide Table", "Breath", "Felt", "Low Tide", "C", flow="Always", path="Tide", pace="2 Bars", wander=60, bass=50, reverb=52, chorus=35)
prog("Wandering Lantern", "Felt", "Breath", "Lantern", "G", flow="Always", path="Leap", pace="2 Bars", wander=100, evolve=60, strum=160, reverb=52, echo=28, bass=42)
prog("Loop Of Leaves", "Felt", "Silk", "Dusk", "F#", shape=40, flow="With Play", pace="1 Bar", path="Story F", snap="1/8", human=15, reverb=34, bass=55, returns=25, rtime="2 Bars", glow=30, drone=0)
prog("Everything Returns", "Glass", "Mist", "Weightless", "E", flow="Off", returns=95, rtime="4 Bars", evolve=70, soften=20, reverb=56, shimmer=30, bass=30, drone=25)
prog("Seven Against Three", "Felt", "Felt", "Open Sky", "B", flow="Always", pace="3 Bars", returns=85, rtime="7 Bars", mreturns=70, evolve=25, reverb=46, echo=20, bass=40)
prog("Skipping Stones", "Glass", "Glass", "Blue Hour", "G", shape=10, drag="Notes", flow="Off", length=1, release=1.4, strum=140, echo=60, etime="1/8 D", repeats=70, returns=35, rtime="1 Bar", reverb=36, bass=25, drone=10)
# ---- keys first: chords stay behind ------------------------------------------------------------------------------------------------------
prog("Soloist", "Silk", "Breath", "Dusk", "D", level=62, mlevel=92, duck=60, mshape=55, mreturns=20, bass=45, reverb=46, echo=30, mvoice="Mono", glide=70)
prog("Night Cello", "Mist", "Silk", "Northern", "C", level=60, mlevel=92, moctave=-1, mshape=10, mbright=46, mattack=.2, mvoice="Mono", glide=110, duck=50, bass=30, drone=40, reverb=50)
prog("Music Box Pond", "Mist", "Glass", "Homecoming", "F", level=62, mlevel=90, mshape=10, mcolor=70, mbright=80, moctave=1, mreturns=45, rtime="2 Bars", echo=30, reverb=44, bass=35)
prog("Piano Over Water", "Breath", "Felt", "Open Sky", "A", level=58, mlevel=95, mshape=0, mcolor=58, mbright=74, duck=45, keys="Free", bass=40, reverb=46, echo=14)
prog("Any Key Is Right", "Glass", "Felt", "Dawn", "Bb", keys="Chord", mlevel=88, mshape=40, mreturns=35, echo=34, reverb=48, bass=42, shimmer=20)
prog("Two Handed Pond", "Felt", "Felt", "Velvet", "C", low="Chords", flow="Off", returns=0, shape=25, strum=20, bass=55, reverb=34, chorus=30, mlevel=88, drone=0, duck=15)
prog("Flute By The Lock", "Silk", "Breath", "Blue Hour", "F", level=62, mlevel=92, mshape=2, mcolor=70, mbright=58, moctave=1, mvoice="Mono", glide=30, duck=35, bass=48, reverb=48, echo=28)
prog("Bell Tower Keys", "Breath", "Glass", "Temple", "A", level=64, mlevel=90, mshape=75, mcolor=55, moctave=0, mrelease=6, mreturns=60, rtime="5 Bars", drone=50, bass=25, reverb=62, size=85, pace="4 Bars")
prog("Theremin Weather", "Mist", "Silk", "Moonrise", "E", level=60, mlevel=88, mshape=80, mbright=40, mmotion=60, mvoice="Mono", glide=420, keys="Free", bend=12, bass=42, drone=30, reverb=58, echo=26)
prog("Echo Fisher", "Glass", "Felt", "Weightless", "G", level=66, mlevel=88, mshape=65, echo=62, etime="1/4 D", repeats=72, etone=40, flow="Off", returns=50, bass=30, reverb=36, mrelease=.4)
# ---- dark and deep ------------------------------------------------------------------------------------------------------------------------------
prog("Below The Lilies", "Mist", "Breath", "Deep Water", "C", bright=22, octave=-1, bass=75, drone=60, reverb=58, size=86, damp=70, tone=-35, mshape=15)
prog("Black Swan", "Silk", "Felt", "Moonrise", "D", shape=70, bright=34, bass=70, drone=40, path="Story D", reverb=54, size=78, glow=40, tone=-15)
prog("Submarine Garden", "Glass", "Mist", "Deep Water", "E", shape=90, color=15, bright=30, octave=-1, wow=60, chorus=55, bass=65, drone=50, reverb=60, damp=65, tone=-30)
prog("Cold Lantern", "Felt", "Glass", "Glacier", "D", shape=0, color=30, bright=40, bass=60, drone=45, reverb=58, size=80, path="Story F", pace="3 Bars")
prog("Undertow", "Breath", "Silk", "Glacier", "F", shape=12, bright=36, octave=-1, notes=3, bass=80, drone=60, attack=1.8, reverb=62, size=88, tone=-20, mbright=40)
prog("Old Well", "Glass", "Felt", "Temple", "F", shape=85, color=20, bright=35, octave=-1, notes=2, strum=300, rest=30, echo=48, etime="1/2", etone=20, reverb=64, size=90, bass=50, drone=35)
prog("Thunder Far Away", "Mist", "Silk", "Dusk", "Bb", shape=100, bright=24, notes=4, octave=-1, attack=3, bass=85, drone=50, air=45, reverb=62, size=90, pace="4 Bars", glow=35)
prog("Ember Pool", "Silk", "Glass", "Velvet", "G", shape=5, bright=38, glow=80, chorus=30, bass=68, reverb=44, tone=-20, drone=30, path="Stay", evolve=50)
# ---- bright and wide ----------------------------------------------------------------------------------------------------------------------------------
prog("Ten Thousand Suns", "Silk", "Glass", "Dawn", "E", color=90, bright=74, notes=6, spread=90, attack=1.6, bass=50, reverb=60, size=84, shimmer=70, width=140, lush=80)
prog("Kite Weather", "Glass", "Breath", "Open Sky", "F#", color=60, bright=78, spread=85, strum=160, path="Leap", reverb=52, shimmer=55, bass=40, chorus=40)
prog("Champagne Pond", "Glass", "Glass", "Velvet", "F", shape=5, color=75, bright=82, octave=1, notes=6, strum=600, human=80, echo=40, etime="1/16", repeats=50, reverb=44, bass=40, lush=85)
prog("Paper Lanterns", "Breath", "Glass", "Weightless", "Bb", shape=55, bright=70, octave=1, reverb=58, shimmer=50, bass=40, chorus=35, path="Tide")
prog("Summer Overhead", "Mist", "Felt", "Homecoming", "D", color=70, bright=64, spread=80, bass=48, reverb=54, shimmer=45, chorus=45, path="Story A", pace="1 Bar", attack=.8)
prog("Halo", "Breath", "Breath", "Dawn", "B", shape=65, bright=68, octave=1, notes=5, attack=1.4, reverb=70, size=92, shimmer=75, bass=35, lowcut=70)
prog("Sea Of Glass", "Glass", "Silk", "Weightless", "A", shape=70, color=40, bright=66, notes=6, spread=100, strum=500, length=7, release=8, reverb=64, size=90, shimmer=40, bass=48, width=140)
prog("Dragonfly", "Mist", "Glass", "Dawn", "Ab", shape=0, color=75, bright=74, octave=1, attack=.25, length=2.5, release=3, strum=350, echo=44, etime="1/8 D", reverb=48, shimmer=35, bass=30, drag="Chords")
# ---- endings -------------------------------------------------------------------------------------------------------------------------------------------
prog("Credits Roll", "Silk", "Felt", "Moonrise", "F", bright=50, notes=5, path="Story E", bass=60, reverb=52, chorus=35, mreturns=25, lush=70)
prog("Leave The Light On", "Felt", "Breath", "Dawn", "C#", shape=12, wow=35, glow=30, tone=-12, path="Stay", pace="2 Bars", evolve=60, reverb=46, bass=45, air=15)
prog("Everyone Went Home", "Felt", "Silk", "Deep Water", "A", shape=8, color=15, bright=36, pace="3 Bars", rest=30, notes=3, reverb=60, size=86, bass=48, drone=30, air=20, wow=30, mbright=42)
prog("Still Water", "Mist", "Glass", "Open Sky", "D", shape=70, bright=36, notes=3, attack=4, length=14, release=12, pace="8 Bars", rtime="12 Bars", rest=20, bass=35, drone=45, reverb=68, size=96, echo=0)


def main():
    levels_file = root / "tools/bank_levels.json"
    levels = json.loads(levels_file.read_text()) if levels_file.exists() else {}
    if "--level" in sys.argv:
        for line in "\n".join(f.read_text() for f in sorted((root / "build").glob("levels?.txt"))).splitlines():
            parts = line.split("\t")
            if len(parts) < 4 or parts[0] != "LEVEL":
                continue
            name, rms, peak = parts[1], float(parts[2]), float(parts[3])
            now = levels.get(name, panel.params[0][2])
            step = min(TARGET_DB - rms, 20 * math.log10(PEAK_MAX / max(peak, 1e-6)))
            levels[name] = round(max(-30.0, min(5.0, now + step)), 1)
        levels_file.write_text(json.dumps(levels, indent=1) + "\n")
    names = [n for n, _ in PROGRAMS]
    assert len(set(names)) == len(names) == 100, len(names)
    out = ["// Written by tools/bank.py: do not edit.", "#pragma once", '#include "pz_params.h"', "namespace pz {",
           "struct BankValue { int id; float value; };", "struct BankProgram { const char* name; int count; BankValue values[64]; };",
           "static const BankProgram factoryBank[] = {"]
    for name, v in PROGRAMS:
        v = dict(v)
        if name in levels:
            v["volume"] = levels[name]
        for k, x in v.items():
            lo, hi = panel.params[panel.ID[k]][3:5]
            assert lo <= x <= hi, (name, k, x)
        assert len(v) <= 64 and len(name) <= 24, name
        items = ", ".join("{k%s, %gf}" % (k, x) if isinstance(x, float) and x != int(x) else "{k%s, %d}" % (k, x) for k, x in v.items())
        out.append('    {"%s", %d, {%s}},' % (name, len(v), items))
    out += ["};", "}"]
    (root / "src/pz_bank.h").write_text("\n".join(out) + "\n")
    print("bank: %d programs%s" % (len(PROGRAMS), "" if levels else " (not levelled yet)"))


if __name__ == "__main__":
    main()

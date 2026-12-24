"""One ordered contract for Pondz: the parameter list (order and ids are permanent once released), which page and Q-Link
column each parameter is on, and src/pz_params.h for the engine. tools/make_skin.py imports it to draw the skin.

    python tools/panel.py        writes src/pz_params.h and refreshes plugin.json
"""
import json
import pathlib

VERSION = "0.1.0"
UID = "Pndz"
DESCRIPTION = (
    "Ambient chord pond. Touch the full-screen water and a chord spreads out from your finger, comes back and fades, while "
    "Pondz drifts through chords of its own. Every chord is voiced around the ones still ringing, so they never clash, and "
    "the keys play melodies that fit on top. Five engines (Glass, Felt, Silk, Breath, Mist), 14 moods, 100 programs, "
    "chorus, echo and a long shimmering reverb."
)
root = pathlib.Path(__file__).resolve().parents[1]

ENGINES = ["Glass", "Felt", "Silk", "Breath", "Mist"]
NOTES = ["C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"]
MOODS = ["Dawn", "Dusk", "Open Sky", "Low Tide", "Lantern", "Blue Hour", "Velvet", "Northern", "Deep Water", "Temple",
         "Weightless", "Homecoming", "Moonrise", "Glacier"]
PATHS = ["Drift", "Tide", "Leap", "Stay", "Any", "Story A", "Story B", "Story C", "Story D", "Story E", "Story F"]
FLOWS = ["Off", "Touch", "With Play", "Always"]
BARS = ["1/2 Bar", "1 Bar", "2 Bars", "3 Bars", "4 Bars", "5 Bars", "6 Bars", "7 Bars", "8 Bars", "12 Bars", "16 Bars"]
SNAPS = ["Off", "1/16", "1/8", "1/4", "1/2", "1 Bar"]
DRAGS = ["Off", "Notes", "Chords"]
KEYS = ["Free", "Scale", "Chord"]
LOWS = ["Melody", "Chords"]
VOICES = ["Poly", "Mono"]
ETIMES = ["1/16", "1/8 T", "1/8", "1/8 D", "1/4", "1/4 D", "1/2", "1/2 D"]

GRID_C, GRID_R = 16, 8     # the pond's cells: 8 chords x (plain, rich) across, 8 heights
RINGS = 22                 # frames of a ring: 0 nothing, 1-14 a chord's ring, 15-21 a small one
SPARKS, SPARK_F = 31, 9    # lights for the melody, one for every two keys

pages = {}      # page -> list of columns, each (caption, [parameter indices])
params = []     # (id, name, default, lo, hi, unit, kind, choices, decimals)
refs = []


def page(label):
    global cols
    cols = pages.setdefault(label, [])


def col(caption):
    global slots
    slots = []
    cols.append((caption, slots))


def ref(id):
    refs.append((slots, len(slots), id))
    slots.append(None)


def add(id, name, val, lo=0, hi=100, unit="%", kind="float", choices=None, dec=0):
    slots.append(len(params))
    params.append((id, name, val, lo, hi, unit, kind, choices, dec))


def choice(id, name, opts, index=0):
    add(id, name, opts.index(index) if isinstance(index, str) else index, 0, len(opts) - 1, "", "choice", opts, 0)


page("FIRST")
col("")
add("volume", "Volume", -8.0, -40.0, 6.0, "dB", dec=1)     # parameter 0: the MPC nudges it on every load

page("CHORDS")
col("ENGINE")
choice("engine", "Chord Engine", ENGINES)
add("shape", "Chord Shape", 40)
add("color", "Chord Color", 40)
add("level", "Chord Level", 80)
col("TONE")
add("bright", "Chord Bright", 60)
add("motion", "Chord Motion", 30)
add("octave", "Chord Octave", 0, -2, 2, "", "int")
add("spread", "Chord Spread", 40)
col("TIME")
add("attack", "Chord Attack", 0.02, 0.003, 8.0, "s", "log", dec=2)
add("length", "Chord Length", 3.0, 0.1, 20.0, "s", "log", dec=1)
add("release", "Chord Release", 4.0, 0.05, 15.0, "s", "log", dec=1)
add("strum", "Strum", 40, 0, 600, "ms")
col("BED")
add("bass", "Bass", 45)
add("drone", "Drone", 25)
add("air", "Air", 10)
add("duck", "Duck", 25)

page("FLOW")
col("MOOD")
choice("key", "Key", NOTES)
choice("mood", "Mood", MOODS)
add("lush", "Lush", 50)
add("notes", "Chord Notes", 4, 2, 6, "", "int")
col("FLOW")
choice("flow", "Flow", FLOWS, "Touch")
choice("pace", "Pace", BARS, "2 Bars")
choice("path", "Path", PATHS)
add("wander", "Wander", 40)
col("RETURN")
add("returns", "Returns", 60)
choice("rtime", "Return Time", BARS, "3 Bars")
add("evolve", "Evolve", 20)
add("soften", "Soften", 40)
col("TOUCH")
choice("snap", "Snap", SNAPS)
choice("drag", "Drag", DRAGS, "Notes")
add("rest", "Rest", 0)
add("human", "Loose", 25)

page("MELODY")
col("ENGINE")
choice("mengine", "Melody Engine", ENGINES, "Felt")
add("mshape", "Melody Shape", 20)
add("mcolor", "Melody Color", 40)
add("mlevel", "Melody Level", 80)
col("TONE")
add("mbright", "Melody Bright", 65)
add("mmotion", "Melody Motion", 25)
add("moctave", "Melody Octave", 0, -2, 2, "", "int")
add("mtouch", "Touch Sense", 60)
col("TIME")
add("mattack", "Melody Attack", 0.003, 0.003, 4.0, "s", "log", dec=2)
add("msustain", "Melody Sustain", 60)
add("mrelease", "Melody Release", 1.2, 0.03, 12.0, "s", "log", dec=2)
add("glide", "Glide", 0, 0, 1000, "ms")
col("KEYS")
choice("keys", "Keys", KEYS, "Scale")
choice("low", "Low Keys", LOWS)
choice("mvoice", "Melody Voice", VOICES)
add("mreturns", "Key Returns", 0)

page("SPACE")
col("WARMTH")
add("chorus", "Chorus", 25)
add("wow", "Wow", 10)
add("glow", "Glow", 15)
add("tone", "Tone", 0, -100, 100, "")
col("ECHO")
add("echo", "Echo", 25)
choice("etime", "Echo Time", ETIMES, "1/4 D")
add("repeats", "Echo Repeats", 45, 0, 95)
add("etone", "Echo Tone", 50)
col("REVERB")
add("reverb", "Reverb", 45)
add("size", "Reverb Size", 65)
add("damp", "Reverb Damp", 40)
add("shimmer", "Shimmer", 15)
col("OUT")
ref("volume")
add("width", "Width", 100, 0, 150)
add("lowcut", "Low Cut", 30, 20, 400, "Hz", "log")
add("bend", "Bend Range", 2, 0, 12, "st", "int")

# ---- touch only -----------------------------------------------------------------------------------------------------
page("TOUCH")
col("POND")
add("px", "Pond X", 50, dec=1)
add("py", "Pond Y", 50, dec=1)
add("calm", "Calm", 0, 0, 1, "", "bool")

# ---- written by the plugin, shown by the skin -------------------------------------------------------------------------
add("chord", "Chord Name", 0, 0, 12 * len(MOODS) * 16, "", "int")
for r in range(GRID_R):
    for c in range(GRID_C):
        add("w%d_%02d" % (r + 1, c + 1), "Water %d %02d" % (r + 1, c + 1), 0, 0, RINGS - 1, "", "int")
for n in range(SPARKS):
    add("s%02d" % (n + 1), "Spark %02d" % (n + 1), 0, 0, SPARK_F - 1, "", "int")

ID = {p[0]: i for i, p in enumerate(params)}
assert len(ID) == len(params), "duplicate id"
assert len({p[1] for p in params}) == len(params), "duplicate name"
for lst, pos, pid in refs:
    lst[pos] = ID[pid]
SOUND = ID["px"]             # below this: sound parameters, all on the knob pages
LIVE0 = ID["chord"]          # from here: displays the plugin writes
assert params[0][0] == "volume"
TABS = [("POND", 0, 0), ("CHORDS", 1, 0), ("FLOW", 2, 0), ("MELODY", 3, 0), ("SPACE", 4, 0)]


def generate():
    p = json.loads((root / "plugin.json").read_text(encoding="utf-8"))
    p.update(name="Pondz", manufacturer="GreasyCratez", kind="instrument", version=VERSION, uid=UID,
             file32="VST/pondz-arm32.so", file64="VST/pondz-arm64.so", url="https://greasy.wtf", description=DESCRIPTION)
    (root / "plugin.json").write_text(json.dumps(p, indent=2) + "\n", encoding="utf-8")
    consts = dict(kSound="k" + params[SOUND][0], kLive0="k" + params[LIVE0][0], kGridC=GRID_C, kGridR=GRID_R, kRings=RINGS,
                  kSparks=SPARKS, kSparkF=SPARK_F, kMoods=len(MOODS), kPaths=len(PATHS), kEngines=len(ENGINES))
    src = ["// Written by tools/panel.py: do not edit. The order and the ids are permanent.", "#pragma once",
           '#include "mpc_plugin.h"', "namespace pz {",
           "enum Param { " + ", ".join("k" + a[0] for a in params) + ", Count };",
           "constexpr int " + ", ".join("%s = %s" % kv for kv in consts.items()) + ";",
           "static const char* const kUnit[] = { " + ", ".join(json.dumps(a[5]) for a in params) + " };",
           "inline mpc::Param descriptor(int i) {", "    switch (i) {"]
    for i, (pid, name, v, lo, hi, u, k, c, dec) in enumerate(params):
        if k == "choice":
            src.append('    case %d: return mpc::choiceParam("%s","%s",{%s},%d);' % (i, pid, name, ",".join(json.dumps(t) for t in c), v))
        elif k == "bool":
            src.append('    case %d: return mpc::boolParam("%s","%s",false);' % (i, pid, name))
        elif k == "int":
            src.append('    case %d: return mpc::intParam("%s","%s",%d,%d,%d,"");' % (i, pid, name, lo, hi, v))
        else:       # the unit is written by formatValue, or desktop hosts show it twice
            src.append('    case %d: return mpc::%sParam("%s","%s",%.6ff,%.6ff,%.6ff,"",%d);' % (i, k, pid, name, lo, hi, v, dec))
    src += ["    default: return {};", "    }", "}", "}"]
    (root / "src/pz_params.h").write_text("\n".join(src) + "\n", encoding="utf-8")
    print("panel: %d parameters (%d sound, %d touch, %d display), %d tabs"
          % (len(params), SOUND, LIVE0 - SOUND, len(params) - LIVE0, len(TABS)))


if __name__ == "__main__":
    generate()

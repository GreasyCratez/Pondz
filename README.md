# GreasyCratez Pondz 0.1.0

![Pondz](docs/screenshots/pondz.png)

Standalone instrument • own skin • standard MIDI

An ambient chord pond for Akai MPC standalones. Touch the water and a chord spreads out from your finger, comes back, and fades.
Pondz drifts through chords of its own underneath, and every new chord is voiced round the ones that still ring, so nothing you
touch clashes. The keys play the melody on top.

Our own design and our own code. No samples: all sound is worked out while you play.

## Status (honest)

- **Tested on an MPC Key 61 (MPC OS 3.11.0.12).** The figures below were measured on a PC (2026-12-23).
- 387,072 pairs of chords (every mood and key) checked: no two notes a semitone or a minor ninth apart. In 0.05 % of them the
  second chord comes out with fewer than three notes, because the others would have clashed. 900 quick random touches over ringing chords: no clash.
- Every knob changes the sound; five engines in tune (within 8 cents, Mist within 14); a random stress run at 44.1, 48 and 96 kHz; four minutes
  with everything at its longest does not run away.
- 100 programs levelled by measurement (most at -18.5 dB RMS, the sharpest glass ones a few dB lower, peaks at most 0.62).
- SDK validator without errors, host simulator 18 passed / 0 failed / 1 warning (it keeps ringing after all notes are off, on purpose), preset report and
  logo check PASS, arm32 + arm64 + Windows desktop builds, all five pages looked at in the plugin's own window.
- CPU on the PC: about 0.5 % of one core with nothing played, 1 to 4 % for the programs. The MPC's processor is several times slower; no hardware figure is claimed.
- Does not run on the MPC Sample (that one takes effects only).

## How to play it

1. **Touch the water.** Left to right are the eight chords of the mood, each in a plain and a richer version. Higher up sounds higher.
2. **Slide** and single notes of the chord follow your finger (Drag on FLOW: Off, Notes or Chords).
3. **Wait.** What you touched comes back every few bars, softer and darker each time. Flow adds chords of its own after your first touch.
4. **Play the keys.** Out of the box they are moved to the nearest note of the scale, so any key fits (Keys on MELODY: Free, Scale, Chord).
5. **CALM** clears the water: everything fades and Flow waits for the next touch.

## Pages

| Key | Page | What is on it |
|---|---|---|
| 1 | **POND** | The water, edge to edge, the name of the chord, CALM. The Q-Links stay useful here: chord engine, bright, length, spread / mood, lush, pace, returns / melody engine, bright, release, level / echo, reverb, shimmer, volume |
| 2 | **CHORDS** | ENGINE: Engine, Shape, Color, Level. TONE: Bright, Motion, Octave, Spread. TIME: Attack, Length, Release, Strum. BED: Bass, Drone, Air, Duck |
| 3 | **FLOW** | MOOD: Key, Mood (14), Lush, Notes. FLOW: Flow (Off, Touch, With Play, Always), Pace, Path, Wander. RETURN: Returns, Time, Evolve, Soften. TOUCH: Snap, Drag, Rest, Loose |
| 4 | **MELODY** | ENGINE and TONE as above. TIME: Attack, Sustain, Release, Glide. KEYS: Keys, Low Keys (chords on the white keys up to C2), Voice, Returns |
| 5 | **SPACE** | Chorus, Wow, Glow, Tone. Echo in time. Reverb with Shimmer. Volume, Width, Low Cut, Bend |

### The engines (chords and melody each pick their own)

| Engine | Shape | Color |
|---|---|---|
| **Glass** | Drop, Glass, Bowl | soft to bright strike |
| **Felt** | Piano to Tines | hammer |
| **Silk** | Saw to Hollow | an octave on top |
| **Breath** | Oo, Oh, Ah, Eh, Ee | breath |
| **Mist** | Dust, Fog, Cloud (size of the grains) | how many jump to the octave and the fifth |

Returns at 100 keeps a chord for ever. With Return Time and Pace set to different odd lengths the pattern takes very long to repeat.

## Not in this version

No MPE, no user samples, no MIDI out (an MPC plugin cannot send any). It sends the MPC one finger, not several at once. No layout of
its own for the MPC desktop software (it shows the touch pages).

## Install

Copy `GreasyCratez - VST - Pondz` into a folder called `VST2 Plugins` on a drive of the MPC. Needs MPC OS 3.10.1 or later, with Preferences →
Enhancements (Beta) → Enable Enhancements and External Plugin Support on.

## Build

`python tools/build_all.py` (parameters, programs, tests, skin, all targets). The plates come from Blender: `tools/pond_art.py` + `tools/render_pond.py`
and `tools/panel_paint.py` + `tools/render_plates.py`.

## Changes

- **0.1.0** (2026-12-23): first public release.

## Contact

Found a bug? Open an issue here with the plugin version, your MPC model and MPC OS version.
Anything else: [support@greasy.wtf](mailto:support@greasy.wtf). New releases and announcements:
[Discord](https://greasy.wtf/discord). Made something with it? We love being tagged:
[X @GreasyCratez](https://x.com/GreasyCratez) · [Instagram @greasy.wtf](https://instagram.com/greasy.wtf) ·
[Reddit u/GreasyCratez](https://www.reddit.com/user/GreasyCratez/),
or post it in #show-and-tell on [Discord](https://greasy.wtf/discord).
All GreasyCratez plugins: [greasy.wtf/cratez](https://greasy.wtf/cratez) and [mpcplug.com](https://mpcplug.com).
The plugins are free. [Leave a tip](https://ko-fi.com/greazy).

## Licence

MIT, Copyright (c) 2026 GreasyCratez. Fonts: Barlow Semi Condensed and Titillium Web (SIL Open Font License, see
`tools/fonts/`).

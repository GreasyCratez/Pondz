// pz_harmony.h - which notes Pondz plays. Moods (a scale and eight chords that belong together), the voicer that builds a
// chord around whatever is still ringing, the paths Flow walks along, and chord names. Pure functions, no audio.
//
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 GreasyCratez
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace pz {

struct Rng {
    uint32_t s = 0x9E3779B9u;
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float uni() { return float(next() >> 8) * (1.0f / 16777216.0f); }        // 0 .. <1
    float bi() { return uni() * 2.0f - 1.0f; }
    int below(int n) { return std::min(n - 1, int(uni() * float(n))); }
};

constexpr int kChords = 8, kMaxNotes = 8;
constexpr int mod12(int x) { return ((x % 12) + 12) % 12; }

// Semitones above the key. plain = the chord itself, most important note first; rich = colours that Lush adds. -1 = none.
struct ChordDef { int bass; int plain[5]; int rich[3]; };
struct Mood { int scale[8]; ChordDef chord[kChords]; };        // scale ends with -1

inline const Mood& moodDef(int m) {
    static const Mood all[] = {
        // Dawn: major, open and hopeful
        { {0,2,4,5,7,9,11,-1}, { {0,{0,4,7,2,-1},{11,9,-1}}, {9,{9,0,4,7,-1},{2,11,-1}}, {5,{5,9,0,7,-1},{4,2,-1}}, {7,{7,0,2,9,-1},{4,-1,-1}},
            {4,{4,0,7,2,-1},{9,-1,-1}}, {2,{2,5,9,0,-1},{4,7,-1}}, {4,{4,7,11,2,-1},{9,-1,-1}}, {5,{9,0,4,7,-1},{2,-1,-1}} } },
        // Dusk: natural minor, warm and a little sad
        { {0,2,3,5,7,8,10,-1}, { {0,{0,3,7,10,-1},{2,5,-1}}, {8,{8,0,3,7,-1},{10,-1,-1}}, {3,{3,7,10,5,-1},{2,0,-1}}, {10,{10,2,5,0,-1},{7,-1,-1}},
            {5,{5,8,0,3,-1},{7,10,-1}}, {7,{7,10,2,5,-1},{0,-1,-1}}, {3,{3,0,7,2,-1},{10,-1,-1}}, {8,{8,0,3,10,-1},{7,-1,-1}} } },
        // Open Sky: lydian, wide and bright
        { {0,2,4,6,7,9,11,-1}, { {0,{0,7,2,4,-1},{11,6,-1}}, {2,{2,6,9,4,-1},{11,-1,-1}}, {9,{9,0,4,7,-1},{11,2,-1}}, {7,{7,11,2,9,-1},{6,4,-1}},
            {4,{4,7,11,2,-1},{6,9,-1}}, {11,{11,2,6,9,-1},{4,-1,-1}}, {4,{4,0,7,9,-1},{2,-1,-1}}, {0,{2,6,9,0,-1},{4,-1,-1}} } },
        // Low Tide: dorian, cool, unhurried
        { {0,2,3,5,7,9,10,-1}, { {0,{0,3,7,10,-1},{2,5,-1}}, {5,{5,9,0,7,-1},{3,2,-1}}, {2,{2,5,9,0,-1},{7,-1,-1}}, {10,{10,2,5,9,-1},{0,7,-1}},
            {3,{3,7,10,2,-1},{5,9,-1}}, {7,{7,10,2,5,-1},{9,0,-1}}, {7,{0,3,10,2,-1},{5,-1,-1}}, {10,{10,0,5,7,-1},{2,-1,-1}} } },
        // Lantern: major pentatonic; everything goes with everything
        { {0,2,4,7,9,-1,-1,-1}, { {0,{0,4,7,2,-1},{9,-1,-1}}, {9,{9,0,4,7,-1},{2,-1,-1}}, {7,{7,2,9,0,-1},{4,-1,-1}}, {2,{2,7,9,4,-1},{0,-1,-1}},
            {4,{4,7,9,2,-1},{0,-1,-1}}, {0,{0,7,9,2,-1},{4,-1,-1}}, {9,{9,2,4,7,-1},{0,-1,-1}}, {7,{7,0,4,2,-1},{9,-1,-1}} } },
        // Blue Hour: minor pentatonic, soulful
        { {0,3,5,7,10,-1,-1,-1}, { {0,{0,3,7,10,-1},{5,-1,-1}}, {3,{3,7,10,5,-1},{0,-1,-1}}, {5,{5,10,0,3,-1},{7,-1,-1}}, {10,{10,3,5,0,-1},{7,-1,-1}},
            {7,{7,10,0,5,-1},{3,-1,-1}}, {0,{0,5,10,3,-1},{7,-1,-1}}, {3,{3,0,7,10,-1},{5,-1,-1}}, {10,{10,5,7,3,-1},{0,-1,-1}} } },
        // Velvet: major with ninths, late evening
        { {0,2,4,5,7,9,11,-1}, { {0,{4,7,11,2,-1},{9,-1,-1}}, {9,{0,4,7,11,-1},{2,-1,-1}}, {2,{5,9,0,4,-1},{7,-1,-1}}, {7,{5,9,0,2,-1},{4,-1,-1}},
            {5,{9,0,4,7,-1},{2,-1,-1}}, {4,{7,11,2,4,-1},{9,-1,-1}}, {7,{0,4,9,2,-1},{11,-1,-1}}, {9,{0,2,7,4,-1},{11,-1,-1}} } },
        // Northern: mixolydian, folk song under a big sky
        { {0,2,4,5,7,9,10,-1}, { {0,{0,4,7,2,-1},{9,10,-1}}, {10,{10,2,5,0,-1},{9,7,-1}}, {5,{5,9,0,7,-1},{2,4,-1}}, {7,{7,10,2,5,-1},{0,-1,-1}},
            {9,{9,0,4,7,-1},{2,-1,-1}}, {2,{2,5,9,0,-1},{7,4,-1}}, {0,{0,5,7,2,-1},{10,-1,-1}}, {10,{2,5,9,7,-1},{0,-1,-1}} } },
        // Deep Water: minor over a pedal, slow and dark
        { {0,2,3,5,7,8,10,-1}, { {0,{0,7,2,3,-1},{10,-1,-1}}, {8,{0,3,7,10,-1},{8,-1,-1}}, {5,{0,8,3,7,-1},{5,-1,-1}}, {0,{0,5,7,10,-1},{3,-1,-1}},
            {10,{0,2,5,7,-1},{10,-1,-1}}, {3,{2,7,10,3,-1},{0,-1,-1}}, {8,{3,8,0,2,-1},{7,-1,-1}}, {7,{0,2,7,10,-1},{5,-1,-1}} } },
        // Temple: five old notes, still air
        { {0,2,3,7,8,-1,-1,-1}, { {0,{0,7,2,3,-1},{8,-1,-1}}, {8,{8,0,3,7,-1},{2,-1,-1}}, {3,{3,7,2,0,-1},{8,-1,-1}}, {7,{7,0,2,3,-1},{-1,-1,-1}},
            {2,{2,7,0,3,-1},{-1,-1,-1}}, {0,{0,7,8,3,-1},{2,-1,-1}}, {8,{3,7,0,2,-1},{8,-1,-1}}, {7,{2,7,0,3,-1},{8,-1,-1}} } },
        // Weightless: fourths and fifths, neither major nor minor
        { {0,2,5,7,10,-1,-1,-1}, { {0,{0,5,7,2,-1},{10,-1,-1}}, {5,{5,10,0,7,-1},{2,-1,-1}}, {10,{10,0,5,2,-1},{7,-1,-1}}, {7,{7,0,2,10,-1},{5,-1,-1}},
            {2,{2,7,10,0,-1},{5,-1,-1}}, {0,{0,7,10,2,-1},{5,-1,-1}}, {5,{5,0,2,7,-1},{10,-1,-1}}, {10,{10,5,7,0,-1},{2,-1,-1}} } },
        // Homecoming: plain hymn chords
        { {0,2,4,5,7,9,11,-1}, { {0,{0,4,7,-1,-1},{2,9,-1}}, {11,{11,7,2,-1,-1},{9,-1,-1}}, {9,{9,0,4,-1,-1},{7,-1,-1}}, {5,{5,9,0,-1,-1},{7,-1,-1}},
            {7,{0,4,7,-1,-1},{9,-1,-1}}, {2,{2,5,9,-1,-1},{0,-1,-1}}, {9,{5,9,0,-1,-1},{7,-1,-1}}, {7,{7,0,2,-1,-1},{4,-1,-1}} } },
        // Moonrise: major with a minor fourth chord, an old film
        { {0,2,4,5,7,8,11,-1}, { {0,{0,4,7,2,-1},{11,-1,-1}}, {5,{5,8,0,7,-1},{2,-1,-1}}, {4,{4,7,0,2,-1},{11,-1,-1}}, {8,{8,0,5,7,-1},{-1,-1,-1}},
            {7,{7,0,2,5,-1},{-1,-1,-1}}, {0,{0,5,8,7,-1},{-1,-1,-1}}, {2,{2,5,8,0,-1},{7,-1,-1}}, {7,{7,11,2,4,-1},{0,-1,-1}} } },
        // Glacier: phrygian, cold and huge
        { {0,1,3,5,7,8,10,-1}, { {0,{0,7,10,3,-1},{5,-1,-1}}, {1,{1,5,8,0,-1},{3,-1,-1}}, {10,{10,1,5,8,-1},{3,-1,-1}}, {8,{8,0,3,7,-1},{10,-1,-1}},
            {3,{3,7,10,1,-1},{5,-1,-1}}, {5,{5,8,0,3,-1},{7,-1,-1}}, {0,{0,5,7,10,-1},{3,-1,-1}}, {1,{1,8,3,5,-1},{0,-1,-1}} } },
    };
    constexpr int n = int(sizeof all / sizeof all[0]);
    return all[std::min(n - 1, std::max(0, m))];
}

inline bool inScale(const Mood& m, int pc) { for (int v : m.scale) { if (v < 0) break; if (v == pc) return true; } return false; }

// a played key moved to the nearest note of the scale; the lower one when both are as near
inline int snapToScale(int note, const Mood& m, int key) {
    for (int d = 0; d < 7; d++) { if (inScale(m, mod12(note - d - key))) return note - d; if (inScale(m, mod12(note + d - key))) return note + d; }
    return note;
}
inline int snapToChord(int note, const ChordDef& c, int key) {
    auto in = [&](int n) { for (int v : c.plain) { if (v < 0) break; if (v == mod12(n - key)) return true; } return false; };
    for (int d = 0; d < 7; d++) { if (in(note - d)) return note - d; if (in(note + d)) return note + d; }
    return note;
}

// Do two notes grind against each other? A semitone or a minor ninth does; a major seventh does not.
inline bool clash(int a, int b) { const int d = std::abs(a - b); return d == 1 || d == 13 || d == 25; }

struct Notes { int n = 0; int v[kMaxNotes] = {}; };

// Build one chord. centre = where it should sit (MIDI note), want = 2..6 notes, spread 0..1 close to wide, rich = how many
// colours, ringing = notes that are still sounding. Notes that would clash with them are never chosen, so any chord can be
// laid over any other; when that leaves a gap the chord is one note thinner.
inline Notes voiceChord(const ChordDef& c, int key, float centre, int want, float spread, int rich, const int* ringing, int nRinging) {
    int pcs[8], np = 0;
    for (int v : c.plain) { if (v < 0) break; pcs[np++] = mod12(v + key); }
    const int plainN = np;
    for (int k = 0; k < rich && k < 3 && c.rich[k] >= 0; k++) pcs[np++] = mod12(c.rich[k] + key);
    want = std::min(kMaxNotes, std::max(2, want));
    const float gapWant = 3.4f + 4.2f * spread;
    Notes out;
    float at = centre - 0.5f * gapWant * float(want - 1);
    at = std::max(38.0f, at);
    unsigned used = 0;
    for (int k = 0; k < want; k++) {
        float best = -1e9f; int pick = -1, pickPc = 0;
        const int prev = out.n ? out.v[out.n - 1] : -99;
        const int lo = out.n ? prev + (prev < 50 ? 7 : prev < 57 ? 4 : prev < 64 ? 3 : 2) : int(at) - 5;     // low notes need room
        const int hi = std::min(103, out.n ? prev + 12 : int(at) + 7);
        for (int n = lo; n <= hi; n++) {
            int idx = -1;
            for (int j = 0; j < np; j++) if (pcs[j] == mod12(n)) { idx = j; break; }
            if (idx < 0) continue;
            float s = -0.55f * std::fabs(float(n) - at);
            if (!(used >> idx & 1)) s += 5.0f - 0.45f * float(idx) + (idx >= plainN ? 0.9f : 0.0f);
            if (n < 50 && idx > 1 && mod12(n - pcs[0]) != 7) s -= 5.0f;                // down low only the root and its fifth
            bool bad = false;
            for (int j = 0; j < out.n && !bad; j++) {
                bad = clash(n, out.v[j]);
                if (n - out.v[j] == 6) s -= 1.2f;
            }
            for (int j = 0; j < nRinging && !bad; j++) {
                bad = clash(n, ringing[j]);
                if (std::abs(n - ringing[j]) == 2 && n < 60) s -= 3.0f;                // no mud
            }
            if (!bad && s > best) { best = s; pick = n; pickPc = idx; }
        }
        if (pick < 0) { at += gapWant; continue; }
        out.v[out.n++] = pick;
        used |= 1u << pickPc;
        at = std::max(at + gapWant, float(pick) + 0.6f * gapWant);
    }
    return out;
}

inline int bassNote(const ChordDef& c, int key) {               // E1 .. Eb2
    int n = 36 + mod12(c.bass + key);
    if (n > 43) n -= 12;
    return n < 28 ? n + 12 : n;
}

// ---- Flow: which chord comes next ----------------------------------------------------------------------------------
enum Path { DRIFT, TIDE, LEAP, STAY, ANY, STORY };

inline int shared(const ChordDef& a, const ChordDef& b) {
    int n = 0;
    for (int x : a.plain) { if (x < 0) break; for (int y : b.plain) { if (y < 0) break; n += x == y; } }
    return n;
}
struct Walker {
    int at = 0, dir = 1, step = 0, sinceHome = 0;
    void home() { at = 0; dir = 1; step = 0; sinceHome = 0; }
    int next(const Mood& m, int path, Rng& rng) {
        static const int story[6][8] = { {0,1,2,3,0,1,2,3}, {0,4,2,3,0,4,2,3}, {0,2,1,5,0,2,1,5}, {0,6,2,7,0,6,2,7}, {1,2,0,3,1,2,0,3}, {0,3,1,4,2,0,5,3} };
        const int was = at;
        if (path >= STORY) { at = story[std::min(5, path - STORY)][step & 7]; }
        else if (path == TIDE) { if (step > 0) { if (at + dir > kChords - 1 || at + dir < 0) dir = -dir; at += dir; } }
        else if (path == ANY) { at = rng.below(kChords); }
        else if (path == STAY) { at = was != 0 ? 0 : (rng.uni() < 0.35f ? 1 + rng.below(kChords - 1) : 0); }
        else if (step > 0) {
            float w[kChords], sum = 0;
            for (int k = 0; k < kChords; k++) {
                const int c = shared(m.chord[was], m.chord[k]);
                w[k] = k == was ? 0.0f : path == LEAP ? std::pow(0.4f, float(c)) : 0.12f + std::pow(1.9f, float(c));
                if (k == 0) w[k] *= 0.6f + 0.35f * float(sinceHome);                    // the longer away, the stronger the pull home
                sum += w[k];
            }
            float x = rng.uni() * sum;
            int k = 0;
            while (k < kChords - 1 && (x -= w[k]) > 0) k++;
            at = k == was ? (k + 1) % kChords : k;
        }
        step++;
        sinceHome = at == 0 ? 0 : sinceHome + 1;
        return at;
    }
};

// ---- names --------------------------------------------------------------------------------------------------------------
inline std::string chordName(int mood, int chord, int key, bool rich) {
    static const char* pc[] = {"C","C#","D","Eb","E","F","F#","G","Ab","A","Bb","B"};
    const ChordDef& c = moodDef(mood).chord[std::min(kChords - 1, std::max(0, chord))];
    unsigned set = 0;
    for (int v : c.plain) { if (v < 0) break; set |= 1u << v; }
    if (rich && c.rich[0] >= 0) set |= 1u << c.rich[0];
    set |= 1u << c.bass;
    // the root that explains the most: a third and a fifth above it, the bass if there is a tie
    int root = c.bass, best = -99;
    for (int r = 0; r < 12; r++) {
        if (!(set >> r & 1)) continue;
        auto has = [&](int i) { return bool(set >> mod12(r + i) & 1); };
        int s = (has(3) || has(4) ? 4 : 0) + (has(7) ? 3 : 0) - (has(6) ? 2 : 0) - (has(1) ? 3 : 0) - (has(8) ? 2 : 0) + (r == c.bass ? 4 : 0) + (has(3) && has(4) ? -3 : 0);
        if (s > best) { best = s; root = r; }
    }
    auto has = [&](int i) { return bool(set >> mod12(root + i) & 1); };
    std::string n = pc[mod12(root + key)];
    const bool third = has(3) || has(4), minor = has(3) && !has(4), dim = minor && has(6) && !has(7);
    if (minor) n += "m";
    if (has(11)) n += has(2) && third ? "maj9" : "maj7";
    else if (has(10)) n += has(2) && third ? "9" : has(5) && third && !has(2) ? "11" : "7";
    else if (has(9) && third) n += has(2) ? "6/9" : "6";
    else if (has(2) && third) n += "add9";
    if (dim) n += "b5";
    if (!third) n += has(5) && has(2) ? "sus2/4" : has(5) ? "sus4" : has(2) ? "sus2" : "5";
    if (root != c.bass) { n += "/"; n += pc[mod12(c.bass + key)]; }
    return n;
}

}  // namespace pz

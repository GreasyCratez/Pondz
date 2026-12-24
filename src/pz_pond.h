// pz_pond.h - what happens on the water. Touches, chords that Flow plays by itself, keys, and how all of them come back
// and fade. It decides when and where; pz_harmony.h decides which notes; pz_voice.h makes the sound.
//
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 GreasyCratez
#pragma once
#include "pz_params.h"
#include "pz_voice.h"

namespace pz {

constexpr float kBarBeats[] = { 2, 4, 8, 12, 16, 20, 24, 28, 32, 48, 64 };
constexpr float kSnapBeats[] = { 0, 0.25f, 0.5f, 1, 2, 4 };
enum Flow { FLOW_OFF, FLOW_TOUCH, FLOW_PLAY, FLOW_ALWAYS };
enum Keys { FREE, SCALE, CHORD };

struct PondSet {
    Tone chord, melody;
    int key = 0, mood = 0, notes = 4, octave = 0, moctave = 0, flow = 1, pace = 2, path = 0, rtime = 3, snap = 0, drag = 1, keys = 1;
    bool low = false, mono = false;
    float spread = 0.4f, length = 3, strum = 0.04f, bass = 0.4f, drone = 0.2f, air = 0.1f, duck = 0.2f, lush = 0.5f, wander = 0.4f, returns = 0.6f,
          evolve = 0.2f, soften = 0.4f, rest = 0, human = 0.2f, mtouch = 0.6f, mreturns = 0, bend = 2;
};
struct Clock { bool playing = false, ppq = false; double beat = 0; float bpm = 120; };

class Pond {
public:
    static constexpr int kEvents = 18, kPending = 64;
    PondSet s;
    Part<26> chords;
    Part<10> melody;
    Bed bed;
    int shownChord = 0;                              // for the screen: 1 + ((key * moods + mood) * 8 + chord) * 2 + rich, 0 = nothing yet
    struct Light { float t = -1; bool small = false; };
    Light water[kGridC * kGridR], spark[kSparks];

    void clear(float fs) {
        fs_ = fs;
        chords.clear(); melody.clear(); bed.clear();
        for (auto& e : ev_) e.on = false;
        for (auto& p : pend_) p.on = false;
        for (auto& x : water) x.t = -1;
        for (auto& x : spark) x.t = -1;
        flowing_ = calm_ = wasPlaying_ = false; lastStep_ = -1; free_ = 0; walk_.home(); row_ = 3.2f; held_ = 0; pedal_ = false; awake_ = 0;
        bendNow = wheel = press = 0; duck_ = 1; lastKey_ = -1; shownChord = 0;
        for (auto& h : down_) h = 0;
    }

    // ---- the finger: x and y 0..1 ----
    void touch(float x, float y) {
        const int c = cell(x, kGridC), r = cell(y, kGridR);
        wake();
        schedule(Ev{true, 0, c, r, 0, 0.95f, 0, 0, 0}, snapDelay());
        sinceTouch_ = 0;
    }
    void drag(float x, float y) {
        if (s.drag == 0) return;
        const int c = cell(x, kGridC), r = cell(y, kGridR);
        wake();
        schedule(Ev{true, s.drag == 2 ? 0 : 2, c, r, 0, s.drag == 2 ? 0.7f : 0.62f, 0, 0, 0}, snapDelay());
        sinceTouch_ = 0;
    }
    void calm() {                                    // the glass hand on the water: everything fades, Flow waits for the next touch
        for (auto& e : ev_) e.on = false;
        for (auto& p : pend_) p.on = false;
        chords.releaseAll(2.2f, fs_); melody.releaseAll(1.2f, fs_);
        flowing_ = false; calm_ = true; awake_ = 0;
        bed.bass(36, 0, 0.1f, 0, 1.5f, fs_);
    }

    // ---- the keys ----
    void noteOn(int n, float v) {
        if (s.low && n <= 48) {
            static const int white[12] = {0,0,1,1,2,3,3,4,4,5,5,6}; static const bool black[12] = {0,1,0,1,0,0,1,0,1,0,1,0};
            const int oct = n >= 36 ? 0 : 1, idx = n == 48 ? 7 : white[n % 12];
            wake();
            schedule(Ev{true, 0, idx * 2 + (n != 48 && black[n % 12]), oct ? 1 : 3, 0, 0.45f + 0.5f * v, 0, 0, 0}, 0);
            sinceTouch_ = 0;
            return;
        }
        calm_ = false;
        int note = std::min(120, std::max(12, n + 12 * s.moctave));
        if (s.keys == SCALE) note = snapToScale(note, moodDef(s.mood), s.key);
        else if (s.keys == CHORD) note = snapToChord(note, moodDef(s.mood).chord[now_], s.key);
        const float vel = (1.0f - s.mtouch) * 0.8f + s.mtouch * v * std::sqrt(v) * 1.05f;
        const float from = s.melody.glide > 0.002f && lastKey_ >= 0 && (held_ > 0 || !s.mono) ? float(lastKey_ - note) : 0.0f;
        if (s.mono) for (auto& x : melody.v) if (x.on && !x.released) melody.let(x, 0.09f, fs_);
        if (!down_[n]) { down_[n] = 1; held_++; }
        order_ = std::min(order_ + 1, 1 << 28); when_[n] = order_; sounds_[n] = note;
        melody.start(note, vel, (float(note) - 66.0f) * 0.012f, 0, -1, s.melody, fs_, n, std::min(24.0f, std::max(-24.0f, from)));
        lastKey_ = note;
        light(note);
        if (s.mreturns > 0.01f) keep(Ev{true, 1, note, 0, 0, vel, 0, 0, 0});
    }
    void noteOff(int n) {
        if (down_[n]) { down_[n] = 0; held_--; }
        if (pedal_) { sus_[n] = 1; return; }
        lift(n);
    }
    void pedal(bool on) { pedal_ = on; if (!on) for (int n = 0; n < 128; n++) if (sus_[n]) { sus_[n] = 0; if (!down_[n]) lift(n); } }
    void keysOff(float seconds) { melody.releaseAll(seconds, fs_); for (int n = 0; n < 128; n++) down_[n] = sus_[n] = 0; held_ = 0; pedal_ = false; }
    float bendNow = 0, wheel = 0, press = 0;

    // ---- one slice of sound, at most TICK samples ----
    void render(const Waves& w, float* l, float* r, int n, const Clock& c) {
        const double spb = 60.0 / double(c.bpm) * double(fs_);
        spb_ = spb;
        if (c.playing && c.ppq) free_ = c.beat; else free_ += double(n) / spb;
        beat_ = free_;
        sinceTouch_ += float(n / spb);
        flow(c);
        for (auto& e : ev_) if (e.on && (e.left -= n / spb) <= 0) comeBack(e);
        for (auto& p : pend_) if (p.on && (p.in -= n) <= 0) { p.on = false; fire(p); }

        float cl[TICK] = {}, cr[TICK] = {};
        chords.render(w, s.chord, bendNow * 0, 0, cl, cr, n, fs_);
        melody.render(w, s.melody, bendNow * s.bend, sat(wheel + 0.6f * press), l, r, n, fs_);
        for (int i = 0; i < n; i++) { mel_ += 0.002f * (s.melody.level - mel_); l[i] *= mel_; r[i] *= mel_; }
        const float want = 1.0f - 0.80f * s.duck * sat(melody.level * 3.0f);
        const float k = 1.0f - std::exp(-float(n) / ((want < duck_ ? 0.06f : 0.7f) * fs_)), d0 = duck_;
        duck_ += k * (want - duck_);
        bed.render(w, s.bass, s.drone, s.air, s.key, awake_ > 0, cl, cr, n, fs_);
        for (int i = 0; i < n; i++) {
            lev_ += 0.002f * (s.chord.level - lev_);
            const float g = (d0 + (duck_ - d0) * float(i) / float(n)) * lev_;
            l[i] += cl[i] * g; r[i] += cr[i] * g;
        }
        bool busy = flowing_ || held_ > 0;
        for (auto& e : ev_) busy |= e.on;
        if (!calm_ && (busy || chords.level > 0.03f || melody.level > 0.03f)) awake_ = 2.5f; else awake_ = std::max(0.0f, awake_ - float(n) / fs_);
        const float dt = float(n) / fs_;
        for (auto& x : water) if (x.t >= 0) x.t += dt;
        for (auto& x : spark) if (x.t >= 0) x.t += dt;
    }
    bool flowing() const { return flowing_; }
    int returning() const { int n = 0; for (auto& e : ev_) n += e.on; return n; }
    int chordNow() const { return now_; }

    // the notes that still ring, for the voicer
    int ringing(int* out, int max) const {
        int n = 0;
        for (auto& x : chords.v) if (x.on && n < max && (x.loud > 0.010f || x.t < 0.3f) && !(x.released && x.env < 0.06f)) out[n++] = x.note;
        for (auto& p : pend_) if (p.on && p.kind == 0 && p.note >= 0 && n < max) out[n++] = p.note;
        return n;
    }

private:
    // kind 0 a chord (a = column, b = row), 1 a key (a = note), 2 one note of a chord
    struct Ev { bool on = false; int kind = 0, a = 0, b = 0, times = 0; float str = 0, soft = 0; double left = 0; int own = 0; };
    // kind 0 a note of a chord (note), 1 an event that waits for Snap
    struct Pend { bool on = false; int kind = 0, note = 0; float vel = 0, pan = 0, soft = 0; double in = 0; Ev ev; };
    Ev ev_[kEvents];
    Pend pend_[kPending];
    Walker walk_;
    Rng rng_;
    float fs_ = 44100, row_ = 3.2f, sinceTouch_ = 99, awake_ = 0, duck_ = 1, lev_ = 0.8f, mel_ = 0.8f;
    double free_ = 0, beat_ = 0, spb_ = 22050;
    long long lastStep_ = -1;
    bool flowing_ = false, calm_ = false, wasPlaying_ = false, pedal_ = false, up_ = true;
    int now_ = 0, held_ = 0, lastKey_ = -1, order_ = 0, lastDrag_ = -1;
    unsigned char down_[128] = {}, sus_[128] = {};
    int when_[128] = {}, sounds_[128] = {};

    static int cell(float v, int n) { return std::min(n - 1, std::max(0, int(sat(v) * float(n)))); }
    void wake() {
        calm_ = false;
        if (s.flow == FLOW_TOUCH && !flowing_) { flowing_ = true; walk_.home(); if (!wasPlaying_) free_ = 0; lastStep_ = step(); }
        else if (s.flow == FLOW_ALWAYS) flowing_ = true;
    }
    long long step() const { return (long long)std::floor(free_ / double(kBarBeats[s.pace]) + 1e-6); }
    double snapDelay() const {
        const double g = double(kSnapBeats[s.snap]);
        if (g <= 0) return 0;
        const double x = free_ / g, d = (std::ceil(x - 0.06) - x) * g;               // a little late still counts as on time
        return std::max(0.0, d) * spb_;
    }
    void schedule(const Ev& e, double delay) {
        if (delay < 1) { play(e); keep(e); return; }
        for (auto& p : pend_) if (!p.on) { p = Pend{}; p.on = true; p.kind = 1; p.in = delay; p.ev = e; return; }
        play(e); keep(e);
    }
    static float fade(float knob) { return knob > 0.995f ? 1.0f : 0.20f + 0.77f * knob; }
    double period() { return double(kBarBeats[s.rtime]) * (1.0 + 0.06 * double(s.human) * double(rng_.bi())); }
    void keep(Ev e) {                                 // remember it, so that it comes back
        const float knob = e.kind == 1 ? s.mreturns : s.returns;
        if (knob < 0.01f) return;
        e.on = true; e.times = 0; e.left = period(); e.str *= 0.5f + 0.5f * fade(knob);
        Ev* x = &ev_[0];
        for (auto& c : ev_) { if (!c.on) { x = &c; break; } if (c.str < x->str || (c.str == x->str && c.times > x->times)) x = &c; }
        *x = e;
    }
    void comeBack(Ev& e) {
        const float f = fade(e.kind == 1 ? s.mreturns : s.returns);
        e.left += period(); if (e.left <= 0) e.left = period();
        if ((e.kind == 1 ? s.mreturns : s.returns) < 0.01f) { e.on = false; return; }
        e.times++;
        e.soft = std::min(1.0f, e.soft + 0.30f * s.soften);
        if (e.kind != 1 && rng_.uni() < s.evolve) {
            const float u = rng_.uni();
            if (u < 0.35f) e.b = std::min(kGridR - 1, std::max(0, e.b + (rng_.uni() < 0.5f ? 1 : -1)));
            else if (u < 0.65f) e.a ^= 1;
            else {                                    // on to a chord that shares notes with this one
                const Mood& m = moodDef(s.mood);
                int best = e.a / 2; float w = 0;
                for (int k = 0; k < kChords; k++) { if (k == e.a / 2) continue; const float q = float(shared(m.chord[e.a / 2], m.chord[k])) + rng_.uni(); if (q > w) { w = q; best = k; } }
                e.a = best * 2 + (e.a & 1);
            }
        }
        if (rng_.uni() >= 0.5f * s.rest) play(e);
        e.str *= f;
        if (e.str < 0.05f) e.on = false;
    }

    void flow(const Clock& c) {
        if (s.flow == FLOW_PLAY) { if (c.playing != wasPlaying_) { flowing_ = c.playing; calm_ = false; lastStep_ = -1; if (c.playing) walk_.home(); } }
        else if (s.flow == FLOW_ALWAYS) { if (!calm_ && !flowing_) { flowing_ = true; lastStep_ = -1; } }
        else if (s.flow == FLOW_OFF) flowing_ = false;
        wasPlaying_ = c.playing;
        if (!flowing_) return;
        const long long k = step();
        if (k == lastStep_) return;
        lastStep_ = k;
        if (sinceTouch_ < 0.45f * kBarBeats[s.pace]) return;                   // you just played something: let it speak
        if (rng_.uni() < s.rest) return;
        const Mood& m = moodDef(s.mood);
        const int chord = walk_.next(m, s.path, rng_);
        row_ += 2.6f * s.wander * rng_.bi() + 0.25f * (3.2f - row_);
        row_ = clampf(row_, 3.2f - 0.5f - 3.0f * s.wander, 3.2f + 0.5f + 4.0f * s.wander);
        Ev e; e.on = true; e.a = chord * 2 + (rng_.uni() < 0.15f + 0.6f * s.lush); e.b = std::min(kGridR - 1, std::max(0, int(row_ + 0.5f))); e.str = 0.80f;
        const double late = double(0.30f * s.human * rng_.uni()) * spb_;
        if (late < 1) { play(e); return; }
        for (auto& p : pend_) if (!p.on) { p = Pend{}; p.on = true; p.kind = 1; p.in = late; p.ev = e; p.ev.own = 1; return; }
        play(e);
    }

    void fire(const Pend& p) {
        if (p.kind == 1) { play(p.ev); if (!p.ev.own) keep(p.ev); return; }
        chords.start(p.note, p.vel, p.pan, p.soft, hold(), s.chord, fs_);
    }
    float hold() const { return std::max(s.length, s.chord.attack * 1.05f); }

    void play(const Ev& e) {
        if (e.kind == 1) {
            melody.start(e.a, e.str, (float(e.a) - 66.0f) * 0.012f, e.soft, 0.25f + 0.8f * s.melody.sustain, s.melody, fs_, 1000 + e.a);
            light(e.a);
            return;
        }
        const Mood& m = moodDef(s.mood);
        const int k = e.a / 2;
        const ChordDef& c = m.chord[k];
        int ring[96]; const int nr = ringing(ring, 96);
        const float side = (float(e.a) / float(kGridC - 1) - 0.5f) * 0.7f;
        water[e.b * kGridC + e.a] = Light{ 0, e.kind == 2 || e.str < 0.42f };
        now_ = k;
        if (e.kind == 2) {                            // one note of the chord, near the finger's height
            const float at = 56.0f + 4.6f * float(e.b) + 12.0f * float(s.octave);
            int best = -1; float score = 1e9f;
            for (int n = int(at) - 9; n <= int(at) + 9; n++) {
                bool in = false;
                for (int v : c.plain) { if (v < 0) break; in |= mod12(v + s.key) == mod12(n); }
                if (!in || n < 40 || n > 103) continue;
                float q = std::fabs(float(n) - at) + (n == lastDrag_ ? 4.0f : 0.0f);
                for (int j = 0; j < nr; j++) if (clash(n, ring[j])) q += 100;
                if (q < score) { score = q; best = n; }
            }
            if (best < 0 || score > 50) return;
            lastDrag_ = best;
            chords.start(best, e.str * (0.9f + 0.1f * rng_.uni()), side + 0.3f * rng_.bi(), e.soft, std::min(hold(), 0.4f + s.chord.attack * 1.05f + 0.4f * s.length), s.chord, fs_);
            return;
        }
        const bool half = e.a & 1;
        const int rich = half ? int(s.lush * 2.3f + 0.5f) : (s.lush > 0.75f ? 1 : 0);
        shownChord = 1 + ((s.key * kMoods + s.mood) * kChords + k) * 2 + (rich > 0);
        const Notes v = voiceChord(c, s.key, 53.0f + 4.1f * float(e.b) + 12.0f * float(s.octave), s.notes, s.spread, rich, ring, nr);
        const float thin = std::sqrt(4.0f / float(std::max(3, v.n)));
        up_ = !up_ || s.human < 0.3f;
        for (int i = 0; i < v.n; i++) {
            const int j = up_ ? i : v.n - 1 - i;
            const float vel = e.str * thin * (0.86f + 0.14f * rng_.uni()) * (1.0f - 0.10f * float(j) / float(v.n));
            const float pan = side + (v.n > 1 ? (float(j) / float(v.n - 1) - 0.5f) * ((j & 1) ? 1.1f : -1.1f) : 0.0f);
            double late = double(s.strum) * double(i) / double(std::max(1, v.n - 1)) * (1.0 + 0.5 * double(s.human) * double(rng_.bi())) + 0.012 * double(s.human) * double(rng_.uni());
            Pend* p = nullptr;
            if (late * double(fs_) >= double(TICK)) for (auto& q : pend_) if (!q.on) { p = &q; break; }
            if (!p) { chords.start(v.v[j], vel, pan, e.soft, hold(), s.chord, fs_); continue; }
            *p = Pend{}; p->on = true; p->note = v.v[j]; p->vel = vel; p->pan = pan; p->soft = e.soft; p->in = late * double(fs_);
        }
        if (s.bass > 0.005f && e.str > 0.22f) bed.bass(bassNote(c, s.key), e.str, s.chord.attack, hold(), s.chord.release, fs_);
    }
    void lift(int n) {
        melody.release(n, s.melody, fs_);
        if (!s.mono || held_ == 0) return;
        int k = -1;                                   // mono: back to the key that is still down
        for (int j = 0; j < 128; j++) if (down_[j] && (k < 0 || when_[j] > when_[k])) k = j;
        if (k < 0 || when_[k] > when_[n]) return;
        const float from = s.melody.glide > 0.002f ? float(lastKey_ - sounds_[k]) : 0.0f;
        melody.start(sounds_[k], 0.7f, 0, 0, -1, s.melody, fs_, k, clampf(from, -24, 24));
        lastKey_ = sounds_[k]; light(sounds_[k]);
    }
    void light(int note) { const int i = (note - 36) / 2; if (note >= 36 && i < kSparks) spark[i] = Light{ 0, false }; }
};

}  // namespace pz

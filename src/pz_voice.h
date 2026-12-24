// pz_voice.h - the five engines of Pondz, and the bed under them.
//   Glass   struck glass and bowls: tuned partials that ring for a long time. Shape: drop -> glass -> singing bowl
//   Felt    a soft piano: fifteen partials on two slightly different strings. Shape: piano -> tines
//   Silk    slow strings: three saws, their moving twins make them hollow. Shape: saw -> hollow, Color: octave on top
//   Breath  a choir: warm waves of all the voices through one mouth. Shape: oo oh ah eh ee, Color: breath
//   Mist    a cloud of short grains around the note. Shape: grain size, Color: how many jump to the octave and the fifth
// One Part holds the voices of the chords, another those of the melody; each has its own engine and knobs.
//
// Realtime: no allocation after the constructor; pow, sin and exp only when a note starts, or once per slice of 32 samples.
//
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 GreasyCratez
#pragma once
#include "pz_harmony.h"

#include <cstring>
#include <vector>

namespace pz {

constexpr int TICK = 32;
constexpr float kTau = 6.28318530717958647692f;
typedef float    v4 __attribute__((vector_size(16)));
typedef uint32_t u4 __attribute__((vector_size(16)));
typedef int32_t  i4 __attribute__((vector_size(16)));

inline float clampf(float v, float lo, float hi) { return v > lo ? (v < hi ? v : hi) : lo; }      // NaN gives lo
inline float sat(float v) { return clampf(v, 0.0f, 1.0f); }
inline float midiHz(float m) { return 440.0f * std::exp2((m - 69.0f) * (1.0f / 12.0f)); }
inline float smooth01(float x) { x = sat(x); return x * x * (3.0f - 2.0f * x); }

enum Engine { GLASS, FELT, SILK, BREATH, MIST };

// ---- waves shared by all voices -------------------------------------------------------------------------------------
class Waves {
public:
    static constexpr int kBits = 10, kSize = 1 << kBits, kOct = 9;
    Waves() {
        auto fill = [](std::vector<float>& t, int harmonics, float slope, float tilt) {
            t.assign(size_t(kSize + 1), 0.0f);
            float power = 0;
            for (int h = 1; h <= harmonics; h++) {
                const float a = std::pow(float(h), -slope) * (h & 1 ? 1.0f : tilt);
                power += 0.5f * a * a;
                for (int i = 0; i < kSize; i++) t[size_t(i)] += a * std::sin(kTau * float((h * i) & (kSize - 1)) / float(kSize) + 0.9f * float(h * h));
            }
            const float g = 0.5f / std::sqrt(power);
            for (float& x : t) x *= g;
            t[size_t(kSize)] = t[0];
        };
        for (int o = 0; o < kOct; o++) fill(voice_[o], std::max(1, 256 >> o), 1.25f, 0.85f);      // table o: notes up to 40 Hz * 2^o
        fill(sine, 1, 1, 1);
        fill(warm, 6, 1.6f, 0.7f); fill(round, 5, 2.0f, 0.5f);
    }
    static float read(const std::vector<float>& t, uint32_t ph) {
        const uint32_t i = ph >> (32 - kBits);
        const float f = float(ph & ((1u << (32 - kBits)) - 1)) * (1.0f / float(1u << (32 - kBits)));
        const float* p = t.data() + i;
        return p[0] + f * (p[1] - p[0]);
    }
    const std::vector<float>& voice(float hz) const {
        int o = 0;
        while (o < kOct - 1 && hz > 40.0f * float(1 << o)) o++;
        return voice_[o];
    }
    std::vector<float> sine, warm, round;
private:
    std::vector<float> voice_[kOct];
};

// ---- the knobs of one part ----------------------------------------------------------------------------------------------
struct Tone {
    int engine = 0;
    float shape = 0, color = 0, bright = 0.6f, motion = 0, level = 1;
    float attack = 0.01f, release = 1, sustain = 0.6f;      // seconds, seconds, 0..1
    float ring = 1;                                          // how long struck notes last, 1 = as they are
    float glide = 0;
};

struct Voice {
    bool on = false, gate = false, held = false;
    int engine = 0, note = 0, id = 0;
    float hz = 440, vel = 1, pan = 0, soft = 0;
    float bend = 0, glideFrom = 0;                           // semitones
    // envelope
    float t = 0, env = 0, rel = 0; bool released = false; long left = -1;
    float loud = 0, lastL = 0, lastR = 0;
    // struck notes: sixteen partials, four at a time
    v4 re[4], im[4], c[4], s[4], gl[4], gr[4];
    float ratio[16] = {}, decay[16] = {}, tuned = 0; int groups = 0;
    float knock = 0, knockLp = 0, knockK = 0;
    // running waves
    u4 ph{}, ph2{}; v4 y1{}, y2{};
    float lpL[2] = {}, lpR[2] = {}, vib = 0, vibAmt = 0, lfo = 0, lfo2 = 0;
    // four grains side by side: phase, place in the window, its speed, left, right, warmth
    u4 gph{}; v4 gw{}, gdw{}, gl4{}, gr4{}, gk{}; float mult[4] = {1, 1, 1, 1};
};

// a mouth: four band-pass filters a side, set by the vowel
class Mouth {
public:
    void clear() { std::memset(z_, 0, sizeof z_); lowL_ = lowR_ = 0; hot_ = 0; }
    void set(float vowel, float bright, float fs) {
        static const float F[5][4] = { {330, 760, 2450, 3300}, {470, 900, 2600, 3300}, {740, 1180, 2700, 3500}, {520, 1720, 2550, 3500}, {310, 2150, 2900, 3600} };
        static const float A[5][4] = { {1.0f, .34f, .05f, .03f}, {1.0f, .50f, .08f, .04f}, {.95f, .70f, .18f, .09f}, {.95f, .48f, .24f, .10f}, {1.0f, .30f, .28f, .14f} };
        const float x = sat(vowel) * 3.999f; const int k = int(x); const float f = x - float(k);
        for (int j = 0; j < 4; j++) {
            const float hz = F[k][j] + f * (F[k + 1][j] - F[k][j]), g = std::tan(3.14159265f * std::min(0.42f, hz / fs)), q = 1.0f / (3.0f + 1.6f * float(j));
            g_[j] = g; k_[j] = q; a1_[j] = 1.0f / (1.0f + g * (g + q));
            amp_[j] = (A[k][j] + f * (A[k + 1][j] - A[k][j])) * q * (j < 2 ? 0.75f + 0.25f * bright : 0.25f + 1.5f * bright) * 1.7f;
        }
        lowK_ = 1.0f - std::exp(-kTau * 420.0f / fs);
    }
    void render(const float* il, const float* ir, float* l, float* r, int n) {
        float in = 0;
        for (int i = 0; i < n; i++) in += std::fabs(il[i]) + std::fabs(ir[i]);
        if (in > 1e-6f) hot_ = 200;
        if (hot_ == 0) return;
        if (--hot_ == 0) { clear(); return; }
        v4 a = z_[0], b = z_[1], c = z_[2], d = z_[3];
        for (int i = 0; i < n; i++) {
            const v4 xl = v4{} + il[i], xr = v4{} + ir[i];
            const v4 el = xl - b, bl = a1_ * (a + g_ * el), ql = b + g_ * bl; a = 2.0f * bl - a; b = 2.0f * ql - b;
            const v4 er = xr - d, br = a1_ * (c + g_ * er), qr = d + g_ * br; c = 2.0f * br - c; d = 2.0f * qr - d;
            const v4 ol = bl * amp_, orr = br * amp_;
            lowL_ += lowK_ * (il[i] - lowL_); lowR_ += lowK_ * (ir[i] - lowR_);
            l[i] += ol[0] + ol[1] + ol[2] + ol[3] + 0.30f * lowL_;
            r[i] += orr[0] + orr[1] + orr[2] + orr[3] + 0.30f * lowR_;
        }
        z_[0] = a; z_[1] = b; z_[2] = c; z_[3] = d;
    }
private:
    v4 z_[4] = {}, g_{}, k_{}, a1_{}, amp_{};
    float lowL_ = 0, lowR_ = 0, lowK_ = 0.05f;
    int hot_ = 0;
};

template <int N>
class Part {
public:
    Voice v[N];
    Rng rng;
    float level = 0;                 // smoothed loudness of the part, for Duck and the lights

    void clear() { for (auto& x : v) x = Voice{}; dl_ = dr_ = 0; mouth_.clear(); level = 0; breath_ = 0; bl_ = br_ = 0; }

    // hold: seconds until the note lets go by itself, below 0 = until release()
    void start(int note, float vel, float pan, float soft, float hold, const Tone& t, float fs, int id = 0, float glideFrom = 0) {
        Voice* x = nullptr;
        for (auto& c : v) if (c.on && c.note == note && !c.released) let(c, std::min(t.release, 0.9f), fs);     // the same note again: the old one steps back
        for (auto& c : v) if (!c.on) { x = &c; break; }
        if (!x) {
            float q = 1e9f;
            for (auto& c : v) { const float w = c.loud * (c.released ? 0.4f : 1.0f) + (c.t < 0.5f ? 0.5f : 0.0f); if (w < q) { q = w; x = &c; } }
            dl_ += x->lastL; dr_ += x->lastR;                                            // the stolen note slides to zero
        }
        *x = Voice{};
        x->on = true; x->gate = true; x->engine = t.engine; x->note = note; x->id = id;
        x->hz = midiHz(float(note)); x->vel = vel; x->pan = clampf(pan, -1, 1); x->soft = soft; x->glideFrom = glideFrom;
        x->left = hold >= 0 ? long(hold * fs) : -1;
        x->loud = vel;
        const float a = x->hz * (4294967296.0f / fs);
        switch (t.engine) {
            case GLASS: strikeGlass(*x, t, fs); break;
            case FELT: strikeFelt(*x, t, fs); break;
            case MIST:
                for (int g = 0; g < 4; g++) { born(*x, g, t, fs); x->gw[g] = float(g) * 0.25f; x->gph[g] = rng.next(); }
                break;
            default:
                for (int j = 0; j < 4; j++) { x->ph[j] = rng.next(); x->ph2[j] = x->ph[j] + 0x80000000u; }
                (void)a;
        }
        x->lfo = rng.uni(); x->lfo2 = rng.uni(); x->vib = rng.uni();
    }
    void let(Voice& x, float release, float fs) {
        if (!x.on || x.released) return;
        x.released = true; x.gate = false;
        x.rel = std::exp(-6.9f * float(TICK) / (std::max(0.02f, release) * fs));
    }
    void release(int id, const Tone& t, float fs) { for (auto& x : v) if (x.on && x.id == id && x.left < 0) let(x, t.release, fs); }
    void releaseAll(float seconds, float fs) { for (auto& x : v) let(x, seconds, fs); }
    int sounding() const { int n = 0; for (auto& x : v) n += x.on; return n; }

    void render(const Waves& w, const Tone& t, float bend, float vibrato, float* l, float* r, int n, float fs) {
        float ml[TICK] = {}, mr[TICK] = {}, breath = 0, sum = 0;
        bool mouth = false;
        for (auto& x : v) {
            if (!x.on) continue;
            // envelope: a rise with round corners, a level that sinks towards Sustain (melody), a release
            const float e0 = x.env;
            const float up = t.attack * (1.0f + 1.5f * x.soft);
            x.t += float(n) / fs;
            const bool struck = x.engine <= FELT;
            float e = smooth01(x.t / std::max(0.002f, up));
            if (!struck && t.sustain < 1.0f && x.left < 0) e *= t.sustain + (1.0f - t.sustain) * std::exp(-std::max(0.0f, x.t - up) * 1.6f);
            if (x.left >= 0 && !x.released && (x.left -= n) <= 0) { x.left = 0; let(x, t.release, fs); }
            if (x.released) { x.env *= x.rel; } else x.env = e;
            if (x.glideFrom != 0.0f) {
                const float k = std::exp(-float(n) / (std::max(0.004f, t.glide * 0.35f) * fs));
                x.glideFrom *= k; if (std::fabs(x.glideFrom) < 0.004f) x.glideFrom = 0;
            }
            const float de = (x.env - e0) / float(n);
            float bl[TICK] = {}, br[TICK] = {};
            const float st = bend + x.glideFrom;
            switch (x.engine) {
                case GLASS: case FELT: struckRender(x, t, st, vibrato, bl, br, n, fs); break;
                case SILK: silk(x, t, st, vibrato, bl, br, n, fs); break;
                case BREATH: choir(x, w, t, st, vibrato, bl, br, n, fs); break;
                default: mist(x, t, st, bl, br, n, fs); break;
            }
            float en = e0, pk = 0;
            float* dl = x.engine == BREATH ? ml : l; float* dr = x.engine == BREATH ? mr : r;
            for (int i = 0; i < n; i++) {
                en += de;
                const float a = bl[i] * en, b = br[i] * en;
                dl[i] += a; dr[i] += b;
                pk = std::max(pk, std::fabs(a) + std::fabs(b));
            }
            x.lastL = bl[n - 1] * en; x.lastR = br[n - 1] * en;
            if (x.engine == BREATH) { mouth = true; breath += x.env * x.vel; x.lastL *= 0.6f; x.lastR *= 0.6f; }
            x.loud += (pk > x.loud ? 0.5f : 0.02f) * (pk - x.loud);
            sum += x.loud;
            if ((x.released && x.env < 2e-4f) || (struck && x.t > 0.3f && x.loud < 1.2e-5f)) x.on = false;
        }
        breath_ += 0.05f * (breath - breath_);
        if (mouth || breath_ > 1e-5f) {
            const float g = 0.16f * t.color * t.color * std::sqrt(breath_);
            for (int i = 0; i < n; i++) {
                bl_ += 0.55f * (rng.bi() - bl_); br_ += 0.55f * (rng.bi() - br_);
                ml[i] += bl_ * g; mr[i] += br_ * g;
            }
        }
        if ((clock_ += n) > 256 || vowel_ != t.shape) { clock_ = 0; vowel_ += clampf(t.shape - vowel_, -0.04f, 0.04f); mouth_.set(vowel_, t.bright, fs); }
        mouth_.render(ml, mr, l, r, n);
        if (std::fabs(dl_) + std::fabs(dr_) > 1e-6f) for (int i = 0; i < n; i++) { l[i] += dl_; r[i] += dr_; dl_ *= 0.985f; dr_ *= 0.985f; }
        level += (sum > level ? 0.25f : 0.01f) * (sum - level);
    }

private:
    Mouth mouth_;
    float dl_ = 0, dr_ = 0, breath_ = 0, bl_ = 0, br_ = 0, vowel_ = -1;
    int clock_ = 0;

    // ---- struck notes ---------------------------------------------------------------------------------------------------
    void partials(Voice& x, const float* amp, const float* t60, const float* side, int count, float gain, float fs) {
        const float pl = std::sqrt(0.5f * (1.0f - 0.8f * x.pan)), pr = std::sqrt(0.5f * (1.0f + 0.8f * x.pan));
        int k = 0;
        x.groups = 0;
        for (int j = 0; j < count; j++) {
            const float f = x.hz * x.ratio[j];
            if (f > 0.42f * fs || f > 15000.0f || amp[j] < 1e-5f) continue;
            x.ratio[k] = x.ratio[j];
            x.decay[k] = std::exp(-6.9078f / (std::max(0.05f, t60[j]) * fs));
            const int a = k >> 2, b = k & 3;
            // a fast attack starts at zero so it does not click; a slow one may start anywhere
            const float ph = 0.0f;
            x.re[a][b] = std::cos(ph); x.im[a][b] = std::sin(ph);
            x.gl[a][b] = amp[j] * gain * pl * (1.0f - side[j]); x.gr[a][b] = amp[j] * gain * pr * (1.0f + side[j]);
            k++;
        }
        const int filled = k;
        for (; k & 3; k++) { const int a = k >> 2, b = k & 3; x.ratio[k] = 0; x.decay[k] = 0; x.re[a][b] = x.im[a][b] = x.gl[a][b] = x.gr[a][b] = 0; }
        x.groups = (filled + 3) >> 2;
        x.tuned = 1e9f;
    }
    void strikeGlass(Voice& x, const Tone& t, float fs) {
        static const float R[3][8] = { {1, 2.0f, 3.01f, 4.1f, 5.3f, 6.9f, 9.2f, 1.002f}, {1, 2.0f, 3.0f, 4.2f, 5.4f, 6.8f, 9.6f, 1.0022f}, {1, 2.002f, 3.0f, 3.008f, 5.02f, 7.1f, 9.9f, 1.0026f} };
        static const float A[3][8] = { {1, .25f, .12f, .10f, .05f, .04f, .02f, .10f}, {1, .10f, .30f, .13f, .10f, .07f, .035f, .30f}, {.8f, .42f, .28f, .20f, .16f, .08f, .03f, .55f} };
        static const float D[3][8] = { {2.6f, 1.6f, 1.0f, .6f, .4f, .25f, .15f, 2.2f}, {5.0f, 3.2f, 2.5f, 1.5f, 1.1f, .7f, .35f, 4.6f}, {11, 8, 6, 5.5f, 3.4f, 1.8f, 1.0f, 10} };
        const float p = sat(t.shape) * 1.999f; const int k = int(p); const float f = p - float(k);
        const float reg = std::pow(261.6f / x.hz, 0.42f), fc = 500.0f * std::exp2(5.2f * t.bright * (0.7f + 0.3f * x.vel) - 1.2f * x.soft), tilt = 1.5f * (t.color - 0.45f);
        float amp[8], t60[8], side[8], pw = 0;
        for (int j = 0; j < 8; j++) {
            x.ratio[j] = R[k][j] * std::pow(R[k + 1][j] / R[k][j], f);
            if (j == 7) x.ratio[j] = 1.0f + (x.ratio[j] - 1.0f) * (0.3f + 2.4f * t.motion);
            const float hz = x.hz * x.ratio[j];
            amp[j] = (A[k][j] + f * (A[k + 1][j] - A[k][j])) * std::pow(x.ratio[j], tilt) / std::sqrt(1.0f + (hz / fc) * (hz / fc));
            t60[j] = std::min(24.0f, (D[k][j] + f * (D[k + 1][j] - D[k][j])) * reg * t.ring);
            side[j] = (j & 1 ? 0.45f : -0.35f) * (j ? 1.0f : 0.25f);
            pw += amp[j] * amp[j];
        }
        partials(x, amp, t60, side, 8, (0.52f - 0.13f * t.shape) * x.vel * std::pow(330.0f / std::max(110.0f, x.hz), 0.30f) / std::sqrt(pw), fs);
        x.knock = 0.05f * t.color * x.vel * (1.0f - x.soft); x.knockK = std::exp(-1.0f / (0.003f * fs));
    }
    void strikeFelt(Voice& x, const Tone& t, float fs) {
        float amp[16], t60[16], side[16], pw = 0;
        const float hard = 0.25f + 0.75f * t.color * (0.55f + 0.45f * x.vel), reg = std::pow(261.6f / x.hz, 0.50f), tine = sat(t.shape);
        const float fc = 420.0f * std::exp2(4.6f * t.bright * (0.65f + 0.35f * x.vel) - 1.3f * x.soft);
        for (int j = 0; j < 12; j++) {
            const float k = float(j + 1), h = k * std::sqrt((1.0f + 0.00038f * k * k) / 1.00038f), hz = x.hz * h;
            float a = std::pow(k, -(2.5f - 1.5f * hard)) * (0.25f + 0.75f * std::fabs(std::sin(3.14159f * k / 7.4f)) / 0.41f);
            if (j) a *= 1.0f - 0.82f * tine;
            if (j == 1) a += 0.30f * tine * hard;
            x.ratio[j] = h; amp[j] = a / std::sqrt(1.0f + (hz / fc) * (hz / fc));
            t60[j] = std::min(20.0f, (8.5f / (1.0f + 0.30f * float(j))) * reg * t.ring * (1.0f + 0.3f * tine));
            side[j] = (j & 1 ? 0.30f : -0.22f) * (j ? 1.0f : 0.4f);
        }
        const float off = 0.00035f + 0.0013f * t.motion;                 // the second string
        for (int j = 0; j < 3; j++) { x.ratio[12 + j] = x.ratio[j] * (1.0f + off * (j == 1 ? -1.0f : 1.0f)); amp[12 + j] = 0.55f * amp[j]; t60[12 + j] = t60[j] * 1.5f; side[12 + j] = -side[j] * 1.6f; }
        x.ratio[15] = 7.03f; amp[15] = 0.55f * tine * hard * hard; t60[15] = 0.7f * t.ring; side[15] = 0;
        for (int j = 0; j < 16; j++) pw += amp[j] * amp[j];
        partials(x, amp, t60, side, 16, 0.31f * x.vel * std::pow(330.0f / std::max(110.0f, x.hz), 0.25f) / std::sqrt(pw), fs);
        x.knock = 0.16f * hard * x.vel * (1.0f - 0.7f * tine) * (1.0f - x.soft); x.knockK = std::exp(-1.0f / (0.009f * fs));
    }
    void struckRender(Voice& x, const Tone& t, float st, float vibrato, float* l, float* r, int n, float fs) {
        x.vib += 5.1f * float(n) / fs; x.vib -= std::floor(x.vib);
        if (vibrato > 0.01f) st += vibrato * 0.35f * std::sin(kTau * x.vib);
        if (std::fabs(st - x.tuned) > 0.002f) {
            x.tuned = st;
            const float m = std::exp2(st * (1.0f / 12.0f)) * x.hz * kTau / fs;
            for (int k = 0; k < x.groups * 4; k++) {
                const float w = std::min(2.9f, x.ratio[k] * m), d = x.decay[k];
                x.c[k >> 2][k & 3] = std::cos(w) * d; x.s[k >> 2][k & 3] = std::sin(w) * d;
            }
        }
        v4 L[TICK] = {}, R[TICK] = {};
        for (int g = 0; g < x.groups; g++) {
            v4 a = x.re[g], b = x.im[g]; const v4 c = x.c[g], s = x.s[g], gl = x.gl[g], gr = x.gr[g];
            for (int i = 0; i < n; i++) { const v4 m = a * c - b * s; b = a * s + b * c; a = m; L[i] += b * gl; R[i] += b * gr; }
            x.re[g] = a; x.im[g] = b;
        }
        // a slow lean from side to side
        x.lfo += 0.13f * float(n) / fs; x.lfo -= std::floor(x.lfo);
        const float lean = 0.28f * t.motion * std::sin(kTau * x.lfo), a = 1.0f - lean, b = 1.0f + lean;
        for (int i = 0; i < n; i++) { l[i] = (L[i][0] + L[i][1] + L[i][2] + L[i][3]) * a; r[i] = (R[i][0] + R[i][1] + R[i][2] + R[i][3]) * b; }
        if (x.knock > 1e-5f)
            for (int i = 0; i < n; i++) { x.knockLp += 0.12f * (rng.bi() * x.knock - x.knockLp); l[i] += x.knockLp; r[i] += x.knockLp; x.knock *= x.knockK; }
    }

    // ---- Silk -------------------------------------------------------------------------------------------------------------
    void silk(Voice& x, const Tone& t, float st, float vibrato, float* l, float* r, int n, float fs) {
        const float dt = float(n) / fs;
        x.lfo += 0.31f * dt; x.lfo -= std::floor(x.lfo); x.lfo2 += 0.19f * dt; x.lfo2 -= std::floor(x.lfo2); x.vib += 5.2f * dt; x.vib -= std::floor(x.vib);
        const float s1 = std::sin(kTau * x.lfo), s2 = std::sin(kTau * x.lfo2), vb = (0.05f * t.motion + 0.35f * vibrato) * std::sin(kTau * x.vib) * sat(x.t * 1.5f);
        const float base = x.hz * std::exp2((st + vb) * (1.0f / 12.0f)), cents = 0.0022f + 0.0075f * t.motion;
        const float f[4] = { base * (1.0f - cents + 0.0012f * s1), base * (1.0f + cents - 0.0012f * s2), base * 2.0f * (1.0f + 0.0011f * s2), base * 0.5f };
        u4 inc; v4 scale; const float k32 = 4294967296.0f / fs;
        for (int j = 0; j < 4; j++) { const float g = std::min(f[j], 0.40f * fs); inc[j] = uint32_t(g * k32); scale[j] = fs / (4.0f * g); }
        const float hollow = 0.92f * t.shape, w0 = 0.5f - 0.22f * t.motion * s1, w1 = 0.5f + 0.22f * t.motion * s2;
        const u4 off = { uint32_t(w0 * 4294967295.0f), uint32_t(w1 * 4294967295.0f), 0x80000000u, 0x80000000u };
        const v4 mixL = { 0.62f, 0.26f, 0.34f * t.color, 0.16f * (1.0f - t.color) }, mixR = { 0.26f, 0.62f, 0.34f * t.color, 0.16f * (1.0f - t.color) };
        const float hz = std::min(0.40f * fs, clampf(120.0f * std::exp2(6.3f * t.bright - 1.6f * x.soft + 0.35f * t.motion * s2 + 0.5f * (x.vel - 0.7f)) * std::pow(x.hz / 261.6f, 0.45f) * (0.45f + 0.55f * std::min(1.0f, x.env)), 60.0f, 16000.0f));
        const float g = 1.0f - std::exp(-kTau * hz / fs), pl = 1.0f - 0.55f * std::max(0.0f, x.pan), pr = 1.0f + 0.55f * std::min(0.0f, x.pan);
        const float lev = 0.17f * x.vel * (1.75f - 0.60f * t.shape) * std::pow(330.0f / std::max(110.0f, x.hz), 0.12f);
        u4 ph = x.ph; v4 y1 = x.y1, y2 = x.y2;
        const bool first = x.t <= dt * 1.5f;
        if (first) {                                                     // so the first difference is not a spike
            const v4 a = __builtin_convertvector((i4)ph, v4) * (1.0f / 2147483648.0f), b = __builtin_convertvector((i4)(ph + off), v4) * (1.0f / 2147483648.0f);
            y1 = a * a; y2 = b * b;
        }
        x.ph2 = off;
        for (int i = 0; i < n; i++) {
            ph += inc;
            const v4 a = __builtin_convertvector((i4)ph, v4) * (1.0f / 2147483648.0f), b = __builtin_convertvector((i4)(ph + off), v4) * (1.0f / 2147483648.0f);
            const v4 qa = a * a, qb = b * b, o = ((qa - y1) - hollow * (qb - y2)) * scale;
            y1 = qa; y2 = qb;
            const v4 ol = o * mixL, orr = o * mixR;
            const float il = ol[0] + ol[1] + ol[2] + ol[3], ir = orr[0] + orr[1] + orr[2] + orr[3];
            x.lpL[0] += g * (il - x.lpL[0]); x.lpL[1] += g * (x.lpL[0] - x.lpL[1]);
            x.lpR[0] += g * (ir - x.lpR[0]); x.lpR[1] += g * (x.lpR[0] - x.lpR[1]);
            l[i] = x.lpL[1] * lev * pl; r[i] = x.lpR[1] * lev * pr;
        }
        x.ph = ph; x.y1 = y1; x.y2 = y2;
    }

    // ---- Breath: only the voices; the mouth is shared -------------------------------------------------------------------------
    void choir(Voice& x, const Waves& w, const Tone& t, float st, float vibrato, float* l, float* r, int n, float fs) {
        const float dt = float(n) / fs;
        x.vib += (4.7f + 0.9f * x.lfo2) * dt; x.vib -= std::floor(x.vib); x.lfo += 0.41f * dt; x.lfo -= std::floor(x.lfo);
        const float late = sat((x.t - 0.25f) * 0.9f), wob = 0.04f * std::sin(kTau * x.lfo), vb = (0.05f + 0.20f * t.motion + 0.3f * vibrato) * late;
        const float a = std::sin(kTau * x.vib), b = std::sin(kTau * (x.vib + 0.31f)), k32 = 4294967296.0f / fs, m = 1.0f / 12.0f;
        const float base = x.hz * std::exp2(st * m);
        const uint32_t i0 = uint32_t(std::min(0.4f * fs, base * std::exp2((vb * a + wob - 0.05f) * m)) * k32), i1 = uint32_t(std::min(0.4f * fs, base * std::exp2((vb * b - wob + 0.05f) * m)) * k32);
        const std::vector<float>& tab = w.voice(base);
        const float lev = 0.29f * x.vel * (1.0f + 0.50f * std::sin(3.14159f * sat(t.shape))) * std::pow(330.0f / std::max(110.0f, x.hz), 0.15f), pl = 1.0f - 0.5f * std::max(0.0f, x.pan), pr = 1.0f + 0.5f * std::min(0.0f, x.pan);
        const float hz = 500.0f * std::exp2(5.0f * t.bright - 1.6f * x.soft + (x.vel - 0.7f)), g = 1.0f - std::exp(-kTau * std::min(hz, 0.4f * fs) / fs);
        uint32_t p0 = x.ph[0], p1 = x.ph[1];
        for (int i = 0; i < n; i++) {
            const float u = Waves::read(tab, p0), v2 = Waves::read(tab, p1); p0 += i0; p1 += i1;
            x.lpL[0] += g * (u * 0.8f + v2 * 0.3f - x.lpL[0]); x.lpR[0] += g * (v2 * 0.8f + u * 0.3f - x.lpR[0]);
            l[i] = x.lpL[0] * lev * pl; r[i] = x.lpR[0] * lev * pr;
        }
        x.ph[0] = p0; x.ph[1] = p1;
    }

    // ---- Mist -------------------------------------------------------------------------------------------------------------------
    void born(Voice& x, int j, const Tone& t, float fs) {
        const float len = 0.035f * std::pow(16.0f, sat(t.shape)) * (0.7f + 0.6f * rng.uni());        // 35 ms .. 0.56 s
        const float u = rng.uni();
        float m = u < 0.42f * t.color ? 2.0f : u < 0.55f * t.color ? 3.0f : u < 0.68f * t.color ? 4.0f : u > 0.93f ? 0.5f : 1.0f;
        const float p = clampf(x.pan * 0.5f + 0.9f * rng.bi(), -1, 1), a = (m > 2.5f ? 0.45f : m > 1.5f ? 0.7f : 1.0f) * (0.7f + 0.3f * rng.uni());
        x.gk[j] = x.hz * m * 4.0f < 0.42f * fs ? sat(1.25f * t.bright - 0.35f * x.soft) : 0.0f;
        x.mult[j] = m * (1.0f + 0.007f * t.motion * rng.bi());
        x.gw[j] = 0; x.gdw[j] = 1.0f / (len * fs); x.gph[j] = 0;
        x.gl4[j] = a * std::sqrt(0.5f * (1 - p)); x.gr4[j] = a * std::sqrt(0.5f * (1 + p));
    }
    void mist(Voice& x, const Tone& t, float st, float* l, float* r, int n, float fs) {
        const float base = x.hz * std::exp2(st * (1.0f / 12.0f)) * (4294967296.0f / fs), lev = 0.23f * x.vel * std::pow(330.0f / std::max(110.0f, x.hz), 0.25f);
        u4 inc;
        for (int j = 0; j < 4; j++) { if (x.gw[j] >= 1.0f) born(x, j, t, fs); inc[j] = uint32_t(std::min(base * x.mult[j], 0.42f * 4294967296.0f)); }
        const v4 one = v4{} + 1.0f, dw = x.gdw, gl = x.gl4 * lev, gr = x.gr4 * lev, k2 = x.gk * 0.30f, k3 = x.gk * -0.18f;
        const u4 pos = u4{} + 0x7fffffffu;
        v4 w = x.gw; u4 ph = x.gph;
        for (int i = 0; i < n; i++) {
            const v4 u = __builtin_convertvector((i4)ph, v4) * (1.0f / 2147483648.0f), p = 4.0f * u * (one - (v4)((u4)u & pos));
            const v4 s = p * (0.775f + 0.225f * (v4)((u4)p & pos)), s2 = s * s;                      // a sine, and its 2nd and 3rd harmonic
            const v4 rest = one - w, live = (v4)((u4)rest & (u4)(rest > 0.0f)), q = 4.0f * w * live;
            const v4 o = (s + k2 * (2.0f * s2 - one) + k3 * s * (4.0f * s2 - 3.0f)) * q * q, a = o * gl, b = o * gr;
            ph += inc; w += dw;
            l[i] = a[0] + a[1] + a[2] + a[3]; r[i] = b[0] + b[1] + b[2] + b[3];
        }
        x.gw = w; x.gph = ph;
    }
};

// ---- the bed: one bass note under every chord, a drone on the key note, moving air ------------------------------------------------
class Bed {
public:
    void clear() { for (auto& b : b_) b = Low{}; drone_ = air_ = 0; for (float& z : z_) z = 0; }
    void bass(int note, float vel, float attack, float hold, float release, float fs) {
        for (auto& b : b_) b.held = false;
        Low* x = &b_[0];
        for (auto& b : b_) if (b.env < x->env) x = &b;
        if (x->env < 1e-3f) x->ph = 0;
        x->inc = uint32_t(midiHz(float(note)) * 4294967296.0f / fs); x->vel = vel; x->held = true; x->left = long(hold * fs);
        up_ = std::max(0.03f, attack * 0.7f); down_ = std::max(0.35f, release * 0.4f);
    }
    void render(const Waves& w, float bass, float drone, float air, int key, bool awake, float* l, float* r, int n, float fs) {
        for (auto& b : b_) {
            if (!b.held && b.env < 1e-5f) continue;
            if (b.held && (b.left -= n) <= 0) b.held = false;
            const float e0 = b.env, target = b.held ? b.vel : 0.0f;
            b.env += (target - b.env) * (1.0f - std::exp(-2.2f * float(n) / ((b.held ? up_ : down_) * fs)));
            const float de = (b.env - e0) / float(n); float e = e0;
            for (int i = 0; i < n; i++) { e += de; gBass_ += 0.0008f * (bass - gBass_); const float v = Waves::read(w.round, b.ph) * e * gBass_ * 0.42f; b.ph += b.inc; l[i] += v; r[i] += v; }
        }
        // the drone: key note, its fifth and its octave, each breathing at its own speed
        const float want = awake ? 1.0f : 0.0f, d0 = drone_;
        drone_ += (want * drone - drone_) * (float(n) / ((awake ? 2.5f : 1.8f) * fs));
        if (drone_ > 1e-5f || d0 > 1e-5f) {
            static const float st[4] = {0, 7, 12, 12.06f};
            const float root = float(key > 6 ? key - 12 : key) + 48.0f;
            pitch_ += (root - pitch_) * std::min(1.0f, float(n) / (0.6f * fs)); if (drone_ < 1e-3f) pitch_ = root;
            for (int j = 0; j < 4; j++) {
                lfo_[j] += (0.043f + 0.017f * float(j)) * float(n) / fs; lfo_[j] -= std::floor(lfo_[j]);
                const float a1 = drone_ * 0.105f * (0.55f + 0.45f * std::sin(kTau * lfo_[j])) * (j ? 0.7f : 1.0f), pl = j == 1 ? 1.2f : j == 2 ? 0.7f : 1.0f, pr = 2.0f - pl;
                const uint32_t inc = uint32_t(midiHz(pitch_ + st[j]) * 4294967296.0f / fs);
                const float da = (a1 - amp_[j]) / float(n); float a = amp_[j];
                for (int i = 0; i < n; i++) { a += da; const float v = Waves::read(w.warm, ph_[j]) * a; ph_[j] += inc; l[i] += v * pl; r[i] += v * pr; }
                amp_[j] = a1;
            }
        } else for (float& a : amp_) a = 0;
        // air: wind over the water, two slow waves of it
        air_ += (want * air * air - air_) * (float(n) / (2.0f * fs));
        if (air_ > 1e-5f) {
            for (int j = 0; j < 2; j++) {
                wind_[j] += (0.057f + 0.024f * float(j)) * float(n) / fs; wind_[j] -= std::floor(wind_[j]);
                const float s = 0.5f + 0.5f * std::sin(kTau * wind_[j]), g = std::tan(3.14159f * (380.0f + 1100.0f * s * s) / fs), k = 1.1f, a1 = 1.0f / (1.0f + g * (g + k));
                float* o = j ? r : l; float* q = j ? l : r; float& a = z_[2 * j]; float& b = z_[2 * j + 1];
                const float lev = 0.42f * air_ * (0.25f + 0.75f * s);
                for (int i = 0; i < n; i++) { const float x = rng_.bi(), v3 = x - b, bp = a1 * (a + g * v3), lp = b + g * bp; a = 2 * bp - a; b = 2 * lp - b; const float v = bp * lev; o[i] += v; q[i] += 0.35f * v; }
            }
        }
    }
private:
    struct Low { uint32_t ph = 0, inc = 0; float env = 0, vel = 0; bool held = false; long left = 0; } b_[3];
    float up_ = 0.05f, down_ = 1, gBass_ = 0, drone_ = 0, air_ = 0, pitch_ = 48, lfo_[4] = {0.1f, 0.4f, 0.7f, 0.9f}, amp_[4] = {}, wind_[2] = {0.2f, 0.7f}, z_[4] = {};
    uint32_t ph_[4] = {0, 0x40000000u, 0x90000000u, 0xC0000000u};
    Rng rng_;
};

}  // namespace pz

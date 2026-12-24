// GreasyCratez Pondz: an ambient chord pond. SPDX-License-Identifier: MIT
// Copyright (c) 2026 GreasyCratez
//
// Signal flow:
//   finger on the water (Pond X / Pond Y) -> src/pz_pond.h: a chord, which comes back every Return Time and fades; Flow adds
//   chords of its own; keys play the melody -> src/pz_harmony.h: the notes, voiced round what still rings
//   -> src/pz_voice.h: two parts of voices (Glass, Felt, Silk, Breath or Mist) and the bed (bass, drone, air)
//   -> src/pz_space.h: glow -> wow and chorus -> tone -> echo -> reverb with shimmer -> low cut -> width -> volume -> out
//
// Parameters (list, order and ids live in tools/panel.py, which writes src/pz_params.h; never reorder them):
//   0 Volume (the MPC nudges parameter 0 on every load, so it is the harmless one), CHORDS, FLOW, MELODY, SPACE, then the finger
//   (Pond X, Pond Y, Calm) and last what the screen shows: the chord's name, 128 places on the water, 31 lights for the melody.
//   Those are worked out thirty times a second on the audio thread and reported only when they change, never in the two seconds
//   after a load. Nothing in the sound reads them.
//
// The finger: the MPC writes X and Y one after the other and never says "lifted". The entry point below notes every write in a
// small ring; the audio thread waits 9 ms so both are in, then calls it a touch, or a drag if the finger was already moving.
//
// Realtime: no allocation, locks, files or logging in process(). Everything is built in the constructor.
#include "pz_params.h"
#include "pz_pond.h"
#include "pz_space.h"
#include "pz_bank.h"
#include "gc_preset_report.h"

#include <atomic>
#include <chrono>
#include <memory>

using namespace pz;

class Pondz : public mpc::Plugin {
    std::unique_ptr<Waves> waves;
    std::unique_ptr<Pond> pond;
    std::unique_ptr<Space> space;
    std::atomic<bool> hard{true}, soft{false};                 // start from silence / a program was picked: keep ringing
    std::atomic<uint32_t> loads{0};                            // odd while a program or a project is being written
    std::atomic<int64_t> deafUntil{0};
    struct Pen { int axis; float value; };
    static constexpr int kPens = 64;
    Pen pens[kPens] = {};
    std::atomic<uint32_t> penIn{0}, penOut{0};
    std::atomic_flag penBusy = ATOMIC_FLAG_INIT;
    float sr = 44100;
    // the finger, audio thread only
    float fx = 0.5f, fy = 0.5f; long still = 1 << 28, settle = -1, sinceNote = 0; bool fresh = false; int lastCell = -1;
    int calmKey = 0;
    SpaceSet set_;
    int liveClock = 0, quiet = 88200, nextShow = 0;
    int want[Count - kLive0] = {}, shown[Count - kLive0] = {};

    static mpc::PluginInfo infoForHost() {
        mpc::PluginInfo i;
        i.name = "Pondz";
        i.vendor = "GreasyCratez";
        i.isInstrument = true;
        i.uniqueId = MPC_FOURCC('P', 'n', 'd', 'z');     // == "uid" in plugin.json
        i.version = 1000;                               // 0.1.0 = X*10000 + Y*1000 + Z*10
        i.numInputs = 0;
        i.numOutputs = 2;
        i.tailSamples = 882000;
        return i;
    }
    static int pick(float x, int n) { return std::min(n - 1, std::max(0, int(x + 0.5f))); }
    static int whole(float x) { return int(std::floor(x + 0.5f)); }
    static int64_t nowMs() { return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

    // ---- parameters -> settings, once a block -----------------------------------------------------------------------
    void derive(const float* p, float bpm) {
        auto pc = [&](int k) { return p[k] * 0.01f; };
        PondSet& s = pond->s;
        Tone& c = s.chord;
        c.engine = pick(p[kengine], kEngines); c.shape = pc(kshape); c.color = pc(kcolor); c.level = pc(klevel) * pc(klevel) * 1.25f;
        c.bright = pc(kbright); c.motion = pc(kmotion); c.attack = p[kattack]; c.release = p[krelease]; c.sustain = 1;
        s.length = p[klength]; c.ring = std::min(2.6f, 0.30f + 0.28f * s.length); c.glide = 0;
        s.octave = whole(p[koctave]); s.spread = pc(kspread); s.strum = p[kstrum] * 0.001f;
        s.bass = pc(kbass); s.drone = pc(kdrone); s.air = pc(kair); s.duck = pc(kduck);
        s.key = pick(p[kkey], 12); s.mood = pick(p[kmood], kMoods); s.lush = pc(klush); s.notes = whole(p[knotes]);
        s.flow = pick(p[kflow], 4); s.pace = pick(p[kpace], 11); s.path = pick(p[kpath], kPaths); s.wander = pc(kwander);
        s.returns = pc(kreturns); s.rtime = pick(p[krtime], 11); s.evolve = pc(kevolve); s.soften = pc(ksoften);
        s.snap = pick(p[ksnap], 6); s.drag = pick(p[kdrag], 3); s.rest = pc(krest) * 0.9f; s.human = pc(khuman);
        Tone& m = s.melody;
        m.engine = pick(p[kmengine], kEngines); m.shape = pc(kmshape); m.color = pc(kmcolor); m.level = pc(kmlevel) * pc(kmlevel) * 1.6f;
        m.bright = pc(kmbright); m.motion = pc(kmmotion); m.attack = p[kmattack]; m.release = p[kmrelease]; m.sustain = pc(kmsustain);
        m.ring = 0.18f + 1.5f * m.sustain; m.glide = p[kglide] * 0.001f;
        s.moctave = whole(p[kmoctave]); s.mtouch = pc(kmtouch); s.keys = pick(p[kkeys], 3); s.low = p[klow] > 0.5f; s.mono = p[kmvoice] > 0.5f; s.mreturns = pc(kmreturns);
        s.bend = float(whole(p[kbend]));

        SpaceSet& f = set_;
        static const float eb[] = { 0.25f, 1.0f / 3, 0.5f, 0.75f, 1.0f, 1.5f, 2.0f, 3.0f };
        f.chorus = pc(kchorus); f.wow = pc(kwow); f.glow = pc(kglow); f.tone = pc(ktone);
        f.echo = pc(kecho); f.echoSamples = eb[pick(p[ketime], 8)] * 60.0f / bpm * sr; f.repeats = pc(krepeats); f.echoTone = pc(ketone);
        f.reverb = pc(kreverb); f.size = pc(ksize); f.damp = pc(kdamp); f.shimmer = pc(kshimmer);
        f.width = pc(kwidth); f.lowcut = p[klowcut]; f.volume = p[kvolume] <= -39.9f ? 0.0f : std::pow(10.0f, p[kvolume] * 0.05f) * 1.9f;
    }

    void midi(const mpc::MidiEvent& e) {
        Pond& g = *pond;
        if (e.isNoteOn()) { g.noteOn(e.note() & 127, float(e.velocity()) / 127.0f); return; }
        if (e.isNoteOff()) { g.noteOff(e.note() & 127); return; }
        if (e.isPitchBend()) { g.bendNow = float(e.pitchBend()) / 8192.0f; return; }
        if (e.isAftertouch()) { g.press = float(e.data[1] & 127) / 127.0f; return; }
        if (!e.isController()) return;
        const int cc = e.controller(), v = e.controllerValue();
        if (cc == 1) g.wheel = float(v) / 127.0f;
        else if (cc == 64) g.pedal(v >= 64);
        else if (cc == 121) { g.bendNow = g.wheel = g.press = 0; g.pedal(false); }
        else if (cc == 123) g.keysOff(0.6f);
        else if (cc == 120) { g.keysOff(0.1f); g.calm(); }
    }

    // ---- the finger ----------------------------------------------------------------------------------------------------
    void finger(int frames) {
        bool moved = false;
        uint32_t o = penOut.load(std::memory_order_relaxed);
        const uint32_t in = penIn.load(std::memory_order_acquire);
        for (; o != in; o++) {
            const Pen p = pens[o % kPens];
            if (settle < 0) {
                const float d = std::max(std::fabs(p.axis ? 0.0f : p.value - fx), std::fabs(p.axis ? p.value - fy : 0.0f));
                fresh = still > long(0.28f * sr) || (d > 0.22f && still > long(0.035f * sr));       // a new touch, or the same finger moving on
                settle = long(0.009f * sr);
            }
            (p.axis ? fy : fx) = p.value;
            moved = true;
        }
        penOut.store(o, std::memory_order_release);
        still = moved ? 0 : std::min(still + frames, 1L << 28);
        sinceNote = std::min(sinceNote + frames, 1L << 28);
        if (moved) quiet = 0;
        if (settle < 0 || (settle -= frames) > 0) return;
        settle = -1;
        const int cell = std::min(kGridC - 1, int(fx * kGridC)) + kGridC * std::min(kGridR - 1, int(fy * kGridR));
        if (fresh) { pond->touch(fx, fy); lastCell = cell; sinceNote = 0; }
        else if (cell != lastCell && sinceNote > long((pond->s.drag == 2 ? 0.30f : 0.085f) * sr)) { pond->drag(fx, fy); lastCell = cell; sinceNote = 0; }
    }

    // ---- the screen ----------------------------------------------------------------------------------------------------------
    void show(int frames) {
        if (quiet > 0) { quiet -= frames; return; }
        if ((liveClock -= frames) > 0) return;
        liveClock = std::max(1, int(sr / 30));
        Pond& g = *pond;
        want[kchord - kLive0] = g.shownChord;
        for (int i = 0; i < kGridC * kGridR; i++) {
            Pond::Light& x = g.water[i];
            int f = 0;
            if (x.t >= 0) { f = 1 + int(x.t * (x.small ? 11.0f : 10.0f)); if (f > (x.small ? 7 : 14)) { f = 0; x.t = -1; } else if (x.small) f += 14; }
            want[kw1_01 - kLive0 + i] = f;
        }
        for (int i = 0; i < kSparks; i++) {
            Pond::Light& x = g.spark[i];
            int f = 0;
            if (x.t >= 0) { f = 1 + int(x.t * 12.0f); if (f >= kSparkF) { f = 0; x.t = -1; } }
            want[ks01 - kLive0 + i] = f;
        }
        int sent = 0;
        for (int i = 0; i < Count - kLive0 && sent < 10; i++) {                  // at most ten reports a look, 300 a second
            const int j = (nextShow + i) % (Count - kLive0);
            if (want[j] == shown[j]) continue;
            shown[j] = want[j];
            set(kLive0 + j, float(want[j]));
            notifyHostParameterChanged(kLive0 + j);
            if (++sent == 10) nextShow = (j + 1) % (Count - kLive0);
        }
    }

  public:
    Pondz() : mpc::Plugin(infoForHost()), waves(std::make_unique<Waves>()), pond(std::make_unique<Pond>()), space(std::make_unique<Space>()) {
        std::vector<float> seed(Count);
        for (int j = 0; j < Count; j++) {
            auto d = descriptor(j);
            if (j >= kcalm) d.automatable = false;
            addParam(d);
            seed[size_t(j)] = d.def;
        }
        for (const auto& program : factoryBank) {
            std::vector<float> v = seed;
            for (int j = 0; j < program.count; j++) v[size_t(program.values[j].id)] = program.values[j].value;
            addProgram(program.name, v);
        }
        pond->clear(sr); space->prepare(sr);
    }

    bool formatValue(int index, float value, std::string& out) override {
        char b[48];
        const int n = whole(value);
        auto two = [&](const char* lo, const char* hi, const char* mid) {
            if (n == 0) out = mid; else { std::snprintf(b, sizeof b, "%s %d", n < 0 ? lo : hi, std::abs(n)); out = b; }
            return true;
        };
        switch (index) {
            case ktone: return two("Dark", "Clear", "Even");
            case koctave: case kmoctave: std::snprintf(b, sizeof b, n ? "%+d" : "0", n); out = b; return true;
            case kbend: if (n == 0) { out = "Off"; return true; } break;
            case kglide: case kstrum: case krest: case kreturns: case kmreturns: case kduck: if (n == 0) { out = "Off"; return true; } if ((index == kreturns || index == kmreturns) && n >= 100) { out = "For Ever"; return true; } break;
            case kattack: case kmattack: if (value < 0.0995f) { std::snprintf(b, sizeof b, "%d ms", int(value * 1000 + 0.5f)); out = b; return true; } break;
            case kshape: case kmshape: {                                         // the named places along the knob, a number between them
                static const char* names[kEngines][5] = { {"Drop", "Glass", "Bowl", nullptr, nullptr}, {"Piano", "Tines", nullptr, nullptr, nullptr}, {"Saw", "Hollow", nullptr, nullptr, nullptr}, {"Oo", "Oh", "Ah", "Eh", "Ee"}, {"Dust", "Fog", "Cloud", nullptr, nullptr} };
                const int e = pick(get(index == kshape ? kengine : kmengine), kEngines);
                int count = 0; while (count < 5 && names[e][count]) count++;
                const float at = value * 0.01f * float(count - 1); const int k = whole(at);
                if (std::fabs(at - float(k)) < 0.13f) { out = names[e][std::min(count - 1, std::max(0, k))]; return true; }
                break;
            }
            case kchord:
                if (n <= 0) out = "Touch the water";
                else { const int v = n - 1, k = v / 16; out = chordName(k % kMoods, (v / 2) % kChords, k / kMoods, v & 1); }
                return true;
            default: break;
        }
        if (index > kchord || index == kcalm) { out.clear(); return true; }       // the lights: no text
        const char* u = kUnit[index];
        if (!*u) return false;
        out = param(index).display(value) + " " + u;                             // the MPC shows only this text, so the unit goes in it
        return true;
    }

    // The MPC may call these while process() runs: they only leave a note.
    void prepare(double, int) override { hard.store(true, std::memory_order_release); }
    void reset() override { (loads.load(std::memory_order_acquire) & 1u ? soft : hard).store(true, std::memory_order_release); }

    void process(mpc::ProcessContext& ctx) override {
        if (ctx.numOutputs < 1) return;
        float p[kLive0];
        for (int j = 0; j < kLive0; j++) { const float x = get(j); p[j] = std::isfinite(x) ? x : param(j).def; }
        const float rate = ctx.sampleRate >= 16000 && ctx.sampleRate <= 192000 ? float(ctx.sampleRate) : 44100.0f;
        const bool h = hard.exchange(false, std::memory_order_acq_rel) || sr != rate;
        if (h) { sr = rate; pond->clear(sr); space->prepare(sr); settle = -1; still = 1 << 28; }
        if (soft.exchange(false, std::memory_order_acq_rel) || h) {              // the screen and the Calm key start from what was loaded
            quiet = int(2 * sr); for (int& x : shown) x = -1;
            calmKey = pick(p[kcalm], 2);
        }
        const mpc::Transport& t = ctx.transport;
        float bpm = float(t.bpm);
        if (!t.tempoValid || !(bpm >= 20 && bpm <= 400)) bpm = 100;
        Clock c;
        c.playing = t.valid && t.playing; c.ppq = t.ppqValid && std::isfinite(t.ppqPos); c.bpm = bpm;
        if ((loads.load(std::memory_order_acquire) & 1u) == 0) {
            derive(p, bpm);
            if (pick(p[kcalm], 2) != calmKey) { calmKey = pick(p[kcalm], 2); quiet = 0; pond->calm(); }
        }
        finger(ctx.numFrames);
        int event = 0, done = 0;
        while (done < ctx.numFrames) {
            while (event < ctx.numMidiEvents && ctx.midi[event].sampleOffset <= done) midi(ctx.midi[event++]);
            int n = std::min(TICK, ctx.numFrames - done);
            if (event < ctx.numMidiEvents) n = std::min(n, std::max(1, ctx.midi[event].sampleOffset - done));
            float l[TICK] = {}, r[TICK] = {};
            c.beat = c.ppq ? t.ppqPos + double(done) * double(bpm) / (60.0 * double(sr)) : 0;
            pond->render(*waves, l, r, n, c);
            space->process(set_, l, r, n);
            for (int i = 0; i < n; i++) {
                ctx.outputs[0][done + i] = guard(l[i]);
                if (ctx.numOutputs > 1) ctx.outputs[1][done + i] = guard(r[i]);
            }
            done += n;
        }
        while (event < ctx.numMidiEvents) midi(ctx.midi[event++]);
        show(ctx.numFrames);
    }
    static float guard(float v) {                                                // untouched up to -2.5 dB, never over 1
        const float a = std::fabs(v);
        if (!(a > 0.75f)) return a == a ? v : 0.0f;
        const float x = (std::min(a, 3.0f) - 0.75f) * 4.0f, o = 0.75f + 0.25f * (x / (1.0f + x));
        return v < 0 ? -o : o;
    }

    // host threads: called by the entry point below
    void loading(bool project) { if ((loads.fetch_add(1, std::memory_order_acq_rel) & 1u) == 0) deafUntil.store(nowMs() + (project ? 1500 : 2500), std::memory_order_relaxed); }
    void projectLoaded() { hard.store(true, std::memory_order_release); }
    void penMoved(int index, float normalised, bool changed) {
        if (loads.load(std::memory_order_acquire) & 1u) return;
        if (!changed && nowMs() < deafUntil.load(std::memory_order_relaxed)) return;      // the MPC writes our own reports back after a pick
        if (penBusy.test_and_set(std::memory_order_acquire)) return;                      // two threads at once: one of them is enough
        const uint32_t i = penIn.load(std::memory_order_relaxed);
        if (i - penOut.load(std::memory_order_acquire) < uint32_t(kPens)) {
            pens[i % kPens] = Pen{ index == kpy ? 1 : 0, clampf(normalised, 0, 1) };
            penIn.store(i + 1, std::memory_order_release);
        }
        penBusy.clear(std::memory_order_release);
    }

    Pond& engine() { return *pond; }                                             // for the probe
};

// The entry point: GC_PLUGIN_ENTRY's (gc_preset_report.h), with two small additions in front of it.
namespace {
Pondz* self(AEffect* e) { return e != nullptr && e->object != nullptr ? static_cast<Pondz*>(static_cast<mpc::Plugin*>(e->object)) : nullptr; }
AEffectSetParameterProc frameworkSet = nullptr;
VstIntPtr pondzDispatcher(AEffect* e, VstInt32 opcode, VstInt32 index, VstIntPtr value, void* ptr, float opt) {
    Pondz* p = self(e);
    const bool load = p != nullptr && (opcode == effSetProgram || opcode == effSetChunk);
    if (load) p->loading(opcode == effSetChunk);
    const VstIntPtr r = gc::PresetReporting<Pondz>::dispatcher(e, opcode, index, value, ptr, opt);
    if (load) { if (opcode == effSetChunk) p->projectLoaded(); p->loading(opcode == effSetChunk); }
    return r;
}
void pondzSet(AEffect* e, VstInt32 index, float value) {
    Pondz* p = self(e);
    const bool pen = p != nullptr && (index == kpx || index == kpy);
    const bool changed = pen && std::fabs(p->getNormalised(index) - value) > 1e-6f;
    frameworkSet(e, index, value);
    if (pen) p->penMoved(index, value, changed);
}
}  // namespace
namespace gc {
template <> AEffect* PresetReporting<Pondz>::create(audioMasterCallback host) {
    if (host != nullptr && host(nullptr, audioMasterVersion, 0, 0, nullptr, 0.0f) == 0) return nullptr;
    AEffect* e = mpc::detail::createEffect(new PresetReporting(), host);
    if (e != nullptr) { frameworkSet = &mpc::detail::setParameter; e->dispatcher = &pondzDispatcher; e->setParameter = &pondzSet; }
    return e;
}
}  // namespace gc
GC_PLUGIN_ENTRY(Pondz)

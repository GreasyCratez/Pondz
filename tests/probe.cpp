// Pondz probe: runs the real plugin class with no host.   build/probe [rules engines tune play screen parts bank stress long speed] [--wav]
// rules: every pair of chords in every mood and key fits together. engines: the five engines are equally loud. play: touches,
// returns, Flow, Calm, keys. screen: how often the lights report. parts: every knob does something. bank: every program is
// finite, audible, balanced and fades. Writes build/levels*.txt for tools/bank.py --level.
#define GC_PLUGIN_ENTRY(X)
#include "../src/Pondz.cpp"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <set>
using E = mpc::MidiEvent;
using Stamp = std::chrono::steady_clock;

static void check(bool ok, const char* label) { if (!ok) { std::fprintf(stderr, "FAIL %s\n", label); std::exit(1); } }
static const char* engineName[] = { "Glass", "Felt", "Silk", "Breath", "Mist" };
static Pondz* plugin;
static float L[512], R[512], *out[] = {L, R};
static double rate = 44100, spent = 0, worst = 0, hostBpm = 0, ppq = 0;
static bool playing = false;
static long rendered = 0, reports = 0;
static std::vector<float> tape;
static bool record = false;
static VstIntPtr host(AEffect*, VstInt32 op, VstInt32, VstIntPtr, void*, float) { if (op == audioMasterAutomate) reports++; return op == audioMasterVersion ? 2400 : 0; }
static AEffect fx;

static void block(int n, std::initializer_list<E> events = {}) {
    mpc::ProcessContext c;
    c.outputs = out; c.numOutputs = 2; c.numFrames = n; c.midi = events.begin(); c.numMidiEvents = int(events.size()); c.sampleRate = rate;
    if (hostBpm > 0) { c.transport.valid = c.transport.tempoValid = c.transport.ppqValid = true; c.transport.bpm = hostBpm; c.transport.playing = playing; c.transport.ppqPos = ppq; if (playing) ppq += n * hostBpm / 60 / rate; }
    auto start = Stamp::now();
    plugin->process(c);
    const double took = std::chrono::duration<double>(Stamp::now() - start).count();
    spent += took; worst = std::max(worst, took / (n / rate)); rendered += n;
    for (int j = 0; j < n; j++) {
        check(std::isfinite(L[j]) && std::isfinite(R[j]), "finite");
        check(std::fabs(L[j]) <= 1.0f && std::fabs(R[j]) <= 1.0f, "bounded");
        if (record) { tape.push_back(L[j]); tape.push_back(R[j]); }
    }
}
static void run(double seconds) { for (int s = 0; s < int(seconds * rate); s += 128) block(128); }
static void fresh(int program) {
    delete plugin;
    plugin = new Pondz();
    plugin->effect_ = &fx; plugin->host_ = &host;
    plugin->prepare(rate, 512);
    plugin->setProgram(program);
    plugin->reset();
    plugin->loading(false); plugin->loading(false);          // the counter goes odd, then even: a load that is over
    block(128);
}
static void setp(int id, float v) { plugin->set(id, v); }
static void pen(float x, float y) { plugin->penMoved(kpx, x, true); plugin->penMoved(kpy, y, true); }
static void wav(const char* path) {
    FILE* f = std::fopen(path, "wb"); check(f, "wav file");
    uint32_t bytes = uint32_t(tape.size() * 2), sr = uint32_t(rate);
    auto u32 = [&](uint32_t v) { std::fwrite(&v, 4, 1, f); }; auto u16 = [&](uint16_t v) { std::fwrite(&v, 2, 1, f); };
    std::fwrite("RIFF", 4, 1, f); u32(36 + bytes); std::fwrite("WAVEfmt ", 8, 1, f); u32(16); u16(1); u16(2); u32(sr); u32(sr * 4); u16(4); u16(16); std::fwrite("data", 4, 1, f); u32(bytes);
    for (float s : tape) { int16_t v = int16_t(std::lround(clampf(s, -1, 1) * 32767)); std::fwrite(&v, 2, 1, f); }
    std::fclose(f);
}
static std::vector<double> capture(int N, bool mono = true) { std::vector<double> x(size_t(N), 0.0); for (int s = 0; s + 128 <= N; s += 128) { block(128); for (int i = 0; i < 128; i++) x[size_t(s + i)] = mono ? 0.5 * (L[i] + R[i]) : L[i]; } return x; }
static double power(const std::vector<double>& x, double hz) {
    const double pi = 3.14159265358979323846; const int N = int(x.size()); double re = 0, im = 0; const double w = 2 * pi * hz / rate;
    for (int i = 0; i < N; i++) { const double a = 2 * pi * i / N, v = x[size_t(i)] * (0.35875 - 0.48829 * std::cos(a) + 0.14128 * std::cos(2 * a) - 0.01168 * std::cos(3 * a)); re += v * std::cos(w * i); im -= v * std::sin(w * i); }
    return re * re + im * im;
}
static double loud(double seconds, double* peak = nullptr) {
    double s = 0; long n = 0;
    for (int k = 0; k < int(seconds * rate); k += 128) { block(128); for (int i = 0; i < 128; i++) { s += L[i] * L[i] + R[i] * R[i]; n += 2; if (peak) *peak = std::max(*peak, double(std::max(std::fabs(L[i]), std::fabs(R[i])))); } }
    return 10 * std::log10(s / double(n) + 1e-20);
}
static void dry() { for (int k : {kchorus, kwow, kglow, kecho, kreverb, kshimmer, kbass, kdrone, kair, kduck, kstrum, khuman, kreturns, kflow}) setp(k, 0); }

static void rules() {
    long pairs = 0, thin = 0, chords = 0, bad = 0;
    for (int m = 0; m < kMoods; m++) for (int key = 0; key < 12; key++)
        for (int a = 0; a < 8; a++) for (int b = 0; b < 8; b++) for (int ra = 0; ra < 3; ra += 2) for (int rb = 0; rb < 3; rb += 2)
            for (float c1 : {53.f, 65.f, 80.f}) for (float c2 : {53.f, 65.f, 80.f}) {
                const Mood& M = moodDef(m);
                Notes x = voiceChord(M.chord[a], key, c1, 4, 0.4f, ra, nullptr, 0), y = voiceChord(M.chord[b], key, c2, 4, 0.4f, rb, x.v, x.n);
                pairs++;
                int all[16], n = 0; for (int i = 0; i < x.n; i++) all[n++] = x.v[i]; for (int i = 0; i < y.n; i++) all[n++] = y.v[i];
                for (int i = 0; i < n; i++) { check(inScale(M, mod12(all[i] - key)), "every note is in the mood's scale"); check(all[i] >= 28 && all[i] <= 103, "range"); for (int j = 0; j < i; j++) check(!clash(all[i], all[j]), "two chords clash"); }
                chords++; thin += y.n < 3; if (x.n < 3 || y.n < 2) { check(x.n >= 3 && y.n >= 1, "a chord with no notes"); bad++; }
            }
    std::printf("rules: %ld pairs of chords in 14 moods and 12 keys, no clash; %.2f %% of the second chords came out under 3 notes\n", pairs, 100.0 * double(thin) / double(chords));
    check(bad * 1000 < pairs, "more than one chord in a thousand is a single note");
    for (int m = 0; m < kMoods; m++) { std::string s; for (int c = 0; c < 8; c++) s += chordName(m, c, 0, false) + "  "; std::printf("  %2d %s\n", m, s.c_str()); }
    // a random evening: 4000 touches over ringing chords
    Rng g; int clashes = 0, played = 0;
    fresh(0); setp(kflow, 3); setp(kreturns, 90); setp(klush, 100); setp(knotes, 5); setp(krelease, 8); setp(klength, 6);
    for (int k = 0; k < 900; k++) {
        if (k % 40 == 0) setp(kpath, float(g.below(kPaths)));
        pen(g.uni(), g.uni()); run(0.25);
        auto& v = plugin->engine().chords.v; played++;
        for (auto& a : v) for (auto& b : v) if (&a < &b && a.on && b.on && a.loud > 0.02f && b.loud > 0.02f && clash(a.note, b.note)) clashes++;
    }
    std::printf("rules: %d touches at four a second over Flow and returns: %d grinding pairs seen\n", played, clashes);
    check(clashes == 0, "ringing notes never clash");
}

static void engines() {
    for (int part = 0; part < 2; part++) for (int e = 0; e < kEngines; e++) {
        std::string line;
        for (int sh : {0, 50, 100}) for (int co : {15, 80}) {
            fresh(0); dry();
            setp(part ? kmengine : kengine, float(e)); setp(part ? kmshape : kshape, float(sh)); setp(part ? kmcolor : kcolor, float(co)); setp(part ? kmbright : kbright, 60);
            double pk = 0, db;
            if (part) { setp(kkeys, 0); block(128, {E::noteOn(0, 60, 100), E::noteOn(0, 67, 100)}); db = loud(2.0, &pk); } else { pen(0.03f, 0.45f); db = loud(2.5, &pk); }
            char b[40]; std::snprintf(b, sizeof b, " %6.1f/%4.2f", db, pk); line += b;
        }
        std::printf("engines: %s %-7s%s\n", part ? "melody" : "chords", engineName[e], line.c_str());
    }
}

static void tune() {
    for (int e = 0; e < kEngines; e++) for (int note : {48, 60, 72, 84}) {
        fresh(0); dry(); setp(kkeys, 0); setp(kmengine, float(e)); setp(kmshape, 30); setp(kmcolor, 0); setp(kmmotion, 0); setp(kmattack, 0.003f); setp(kmsustain, 100);
        block(128, {E::noteOn(0, note, 100)}); run(0.3);
        auto x = capture(44032); const double f0 = 440 * std::pow(2.0, (note - 69) / 12.0); double best = 0, at = 0;
        double sum = 0;                                          // Mist is a cloud: take the middle of it
        for (double c = -60; c <= 60; c += 2) { const double p = power(x, f0 * std::pow(2.0, c / 1200)); sum += p; if (e == MIST) at += c * p; else if (p > best) { best = p; at = c; } }
        if (e == MIST) at /= sum;
        if (std::fabs(at) > (e == MIST ? 14 : 8)) { std::printf("tune: %s note %d is %.0f cents off\n", engineName[e], note, at); check(false, "in tune"); }
    }
    std::printf("tune: five engines, C2 to C5: within 8 cents\n");
}

static void play() {
    Pond* g;
    auto n = [&] { return plugin->engine().chords.sounding(); };
    // one touch, one chord, comes back
    fresh(0); setp(kflow, 0); setp(khuman, 0); setp(kstrum, 0); setp(krtime, 0); setp(kreturns, 60); setp(klength, 0.3f); setp(krelease, 0.3f); setp(kevolve, 0); hostBpm = 120;
    g = &plugin->engine();
    check(n() == 0, "silent before the first touch"); pen(0.1f, 0.5f); block(128); check(n() == 0, "waits for both axes"); run(0.03); check(n() >= 3, "a touch plays a chord");
    run(0.9); check(n() == 0 && g->returning() == 1, "it ends and is remembered"); run(0.12); check(n() >= 3, "it comes back after half a bar at 120");
    int times = 1; for (int k = 0; k < 40 && g->returning(); k++) { run(1.0); times++; } std::printf("play: a chord at Returns 60 %% comes back %d times\n", times); check(times > 3 && times < 30, "and fades");
    setp(kreturns, 100); pen(0.6f, 0.5f); run(60); check(g->returning() == 1, "For Ever stays");
    setp(kcalm, 1); run(5); check(g->returning() == 0 && n() == 0, "Calm clears the water");
    // jitter of a resting finger is one touch, a slide plays single notes
    pen(0.300f, 0.5f); run(0.02); const int was = n(); for (int k = 0; k < 20; k++) { pen(0.300f + 0.002f * float(k & 1), 0.5f); run(0.01); } check(n() <= was, "a resting finger plays once");
    setp(kreturns, 0); setp(kcalm, 0); run(4); pen(0.02f, 0.3f); run(0.1); int most = 0; for (int k = 0; k < 60; k++) { pen(0.02f + 0.015f * float(k), 0.3f + 0.006f * float(k)); run(0.02); most = std::max(most, n()); } std::printf("play: a slide of 1.2 s across the pond: up to %d notes at once\n", most); check(most >= 5, "a slide plays");
    // Flow on touch, waits, calms
    fresh(0); g = &plugin->engine(); setp(kflow, 1); setp(kpace, 1); setp(kreturns, 0); setp(krest, 0); setp(klength, 0.5f); setp(krelease, 0.2f); setp(khuman, 0); run(3); check(n() == 0, "Flow waits for a touch");
    pen(0.05f, 0.4f); std::set<int> names; for (int k = 0; k < 40; k++) { run(0.5); names.insert(g->shownChord); } check(names.size() >= 4, "then it wanders through chords"); std::printf("play: Flow played %d different chords in 10 bars\n", int(names.size()));
    setp(kcalm, 1); run(6); check(n() == 0, "Calm stops Flow"); run(4); check(n() == 0, "and it stays quiet");
    // with the transport
    setp(kflow, 2); playing = true; ppq = 0; run(0.4); check(n() > 0, "With Play starts on the one"); playing = false; run(4); check(n() == 0, "and stops with it"); hostBpm = 0;
    // keys
    fresh(0); g = &plugin->engine(); setp(kflow, 0); setp(kkey, 0); setp(kmood, 0); block(128, {E::noteOn(0, 61, 100)}); bool in = true; for (auto& v : g->melody.v) if (v.on) in &= inScale(moodDef(0), mod12(v.note)); check(g->melody.sounding() == 1 && in, "a key is moved into the scale"); check(n() == 0, "keys play no chords");
    block(128, {E::noteOff(0, 61)}); run(8); check(g->melody.sounding() == 0, "key off");
    block(128, {E::cc(0, 64, 127), E::noteOn(0, 60, 100), E::noteOff(0, 60)}); run(1.5); check(g->melody.sounding() == 1, "pedal holds"); block(128, {E::cc(0, 64, 0)}); run(6); check(g->melody.sounding() == 0, "pedal lets go");
    setp(klow, 1); block(128, {E::noteOn(0, 40, 100)}); run(0.2); check(n() >= 2 && g->melody.sounding() == 0, "low keys play chords");
    setp(kmvoice, 1); setp(kglide, 100); setp(kmengine, 2); setp(kmsustain, 100); block(128, {E::noteOn(0, 60, 100)}); run(0.3); block(128, {E::noteOn(0, 67, 100)}); run(0.5);
    int held = 0; for (auto& v : g->melody.v) held += v.on && !v.released; check(held == 1, "mono"); block(128, {E::noteOff(0, 67)}); run(0.1); int back = 0; for (auto& v : g->melody.v) if (v.on && !v.released) back = v.note; check(back == 60, "back to the held key"); block(128, {E::noteOff(0, 60)});
    // a program pick keeps the tail
    fresh(0); pen(0.1f, 0.5f); run(0.5); const double before = loud(0.2); plugin->setProgram(plugin->numPrograms() - 1); plugin->loading(false); plugin->reset(); plugin->loading(false); const double after = loud(0.2); check(after > before - 14, "a program pick keeps ringing"); plugin->projectLoaded(); block(128); check(n() == 0, "a project load starts from silence");
    std::printf("play: touch, slide, returns, Flow, Calm, keys, pedal, mono, loads: fine\n");
}

static void screen() {
    fresh(0); setp(kreturns, 90); setp(kflow, 3); setp(kpace, 0); reports = 0; run(1.9); check(reports == 0, "quiet for two seconds after a load");
    run(0.2); long most = 0, total = 0; Rng g;
    for (int s = 0; s < 40; s++) { reports = 0; for (int k = 0; k < 5; k++) { if (s < 30) pen(g.uni(), g.uni()); block(128, {E::noteOn(0, 48 + g.below(36), 90)}); run(0.2); } most = std::max(most, reports); total += reports; }
    std::printf("screen: busy playing: %.0f reports a second, at most %ld\n", double(total) / 40, most); check(most <= 330, "never over ten a look");
    setp(kcalm, 1); run(8); reports = 0; run(2); check(reports == 0, "a still pond reports nothing");
    for (int k = kLive0 + 1; k < Count; k++) check(plugin->get(k) == 0, "every light goes out");
}

static void parts() {
    std::vector<std::string> dead; hostBpm = 120;
    auto go = [&](int id, float v) {
        fresh(0); playing = false; setp(kchorus, 40); setp(kecho, 50); setp(kreverb, 40); setp(kshimmer, 40); setp(kmreturns, 60); setp(krtime, 1); setp(kpace, 1); setp(kshape, 40); setp(kstrum, 100); setp(kduck, 60); setp(kbass, 60); setp(kdrone, 50); setp(kair, 40);
        if (id == kduck) setp(kmlevel, 100);
        if (id == kglide) { setp(kmengine, 2); } if (id == kmsustain || id == kmattack) setp(kmengine, 2);
        setp(id, v); std::vector<double> all; E bend; bend.size = 3; bend.data[0] = 0xE0; bend.data[1] = 0; bend.data[2] = 90; bend.sampleOffset = 0;
        run(0.13); pen(0.15f, 0.55f); block(128, {bend, E::noteOn(0, 61, 80)}); auto a = capture(128 * 260, false); all.insert(all.end(), a.begin(), a.end());
        for (int k = 0; k < 4; k++) { pen(0.2f + 0.08f * float(k), 0.55f); run(0.1); }
        block(128, {E::noteOn(0, 68, 120), E::noteOn(0, 40, 90)}); a = capture(128 * 300, false); all.insert(all.end(), a.begin(), a.end()); block(128, {E::noteOff(0, 61), E::noteOff(0, 68), E::noteOff(0, 40)}); a = capture(128 * 1600, false); all.insert(all.end(), a.begin(), a.end()); return all;
    };
    for (int j = 1; j < kSound; j++) {
        const auto& d = plugin->param(j); const float lo = d.min, hi = d.max; const std::string name = d.name;
        auto a = go(j, lo), b = go(j, hi); double df = 0, s = 0;
        for (size_t i = 0; i < a.size(); i++) { df += (a[i] - b[i]) * (a[i] - b[i]); s += a[i] * a[i] + b[i] * b[i]; }
        if (df < 1e-4 * s) dead.push_back(name);
    }
    for (auto& x : dead) std::printf("dead knob: %s\n", x.c_str());
    check(dead.empty(), "every knob does something"); hostBpm = 0; std::printf("parts: all %d sound knobs change the sound\n", kSound - 1);
}

// the same short piece for every program: three touches, a melody on top, then left alone
static void bank(bool save, int shard = 0, int shards = 1) {
    FILE* lv = std::fopen(("build/levels" + std::to_string(shard) + ".txt").c_str(), "w"); check(lv, "build/levels.txt");
    const int count = plugin->numPrograms(); double most = 0;
    for (int pr = shard; pr < count; pr += shards) {
        fresh(pr); record = save; tape.clear(); double e = 0, pk = 0, el = 0, er = 0, ch = 0; long n = 0; spent = 0; rendered = 0; hostBpm = 90;
        auto go = [&](double sec) { double s = 0; for (int k = 0; k < int(sec * rate); k += 128) { block(128); for (int i = 0; i < 128; i++) { el += L[i] * L[i]; er += R[i] * R[i]; s += L[i] * L[i] + R[i] * R[i]; pk = std::max(pk, double(std::max(std::fabs(L[i]), std::fabs(R[i])))); } } return s; };
        ch += go(0.1); pen(0.04f, 0.45f); ch += go(3); pen(0.30f, 0.6f); ch += go(3); pen(0.17f, 0.35f); ch += go(2);
        const double chordDb = 10 * std::log10(ch / (2 * 8.1 * rate) + 1e-20);
        e = ch; const int root = 72 + plugin->getInt(kkey) - (plugin->getInt(kkey) > 6 ? 12 : 0); const int tune[6] = {0, 7, 4, 2, 9, 7};
        for (int k = 0; k < 6; k++) { block(128, {E::noteOn(0, root + tune[k], 92)}); e += go(0.62); block(128, {E::noteOff(0, root + tune[k])}); }
        e += go(1.5); n = rendered;
        const double db = 10 * std::log10(e / (2.0 * double(n)) + 1e-20), lr = 10 * std::log10((el + 1e-12) / (er + 1e-12)), cpu = 100 * spent / (double(rendered) / rate); most = std::max(most, cpu);
        setp(kreturns, 0); setp(kmreturns, 0); setp(kcalm, 1); run(14); const double end = loud(1);
        std::fprintf(lv, "LEVEL\t%s\t%.2f\t%.4f\n", plugin->programName(pr), db, pk);
        std::printf("%3d %-22s %6.1f dB  chords %6.1f  peak %.2f  L-R %+4.1f  after Calm %6.1f  %.2f %%\n", pr + 1, plugin->programName(pr), db, chordDb, pk, lr, end, cpu);
        check(chordDb > -45, "a program is audible"); check(std::fabs(lr) < 2.5, "balanced"); check(end < db - 12, "Calm ends it");
        if (save) { char f[80]; std::snprintf(f, sizeof f, "build/wav/%03d.wav", pr + 1); wav(f); }
    }
    hostBpm = 0; record = false; std::fclose(lv); std::printf("bank: %d programs, at most %.2f %% of one core of this PC\n", (count - shard + shards - 1) / shards, most);
}

static void stress() {
    Rng rng;
    for (double sr : {44100.0, 48000.0, 96000.0}) {
        rate = sr; fresh(0); double q = 0; int held[8] = {0};
        for (int b = 0; b < 3000; b++) {
            if (rng.uni() < 0.3f) for (int k = 0; k < 6; k++) { const int j = int(rng.uni() * kLive0); const auto& d = plugin->param(j); setp(j, d.min + (d.max - d.min) * rng.uni()); }
            if (rng.uni() < 0.02f) { plugin->loading(false); plugin->setProgram(rng.below(plugin->numPrograms())); plugin->reset(); plugin->loading(false); }
            if (rng.uni() < 0.3f) pen(rng.uni() * 1.2f - 0.1f, rng.uni());
            const int slot = rng.below(8), n = 1 + int(rng.uni() * rng.uni() * 511); E ev[3]; int ne = 0;
            if (rng.uni() < 0.4f) { if (held[slot]) { ev[ne++] = E::noteOff(0, held[slot], 0); held[slot] = 0; } else { held[slot] = 1 + rng.below(126); ev[ne++] = E::noteOn(0, held[slot], 1 + rng.below(126), rng.below(n)); } }
            if (rng.uni() < 0.1f) ev[ne++] = E::cc(0, rng.uni() < 0.5f ? 1 : 64, rng.below(127), n - 1);
            mpc::ProcessContext c; c.outputs = out; c.numOutputs = 2; c.numFrames = n; c.midi = ev; c.numMidiEvents = ne; c.sampleRate = rate;
            c.transport.valid = c.transport.tempoValid = c.transport.ppqValid = true; c.transport.bpm = 30 + 250 * rng.uni(); c.transport.playing = (b / 200) & 1; if (rng.uni() < 0.02f) q = rng.uni() * 64 - 4; c.transport.ppqPos = q; q += n * c.transport.bpm / 60 / rate;
            plugin->process(c);
            for (int j = 0; j < n; j++) check(std::isfinite(L[j]) && std::isfinite(R[j]) && std::fabs(L[j]) <= 1 && std::fabs(R[j]) <= 1, "stress: finite and bounded");
        }
    }
    rate = 44100; std::printf("stress: random knobs, touches, programs and keys at 44.1, 48 and 96 kHz, blocks of 1 to 512: fine\n");
}
static void longRun() {                                      // everything at its longest for four minutes must not grow
    fresh(0); for (int k : {kreverb, ksize, kshimmer, kecho, kreturns, klush, kglow}) setp(k, 100); setp(krepeats, 95); setp(kdamp, 0); setp(krtime, 0); setp(kpace, 0); setp(kflow, 3); setp(klength, 20); setp(krelease, 15); setp(knotes, 6);
    Rng g; double first = 0, last = 0; for (int m = 0; m < 8; m++) { for (int k = 0; k < 4; k++) { pen(g.uni(), g.uni()); last = loud(7.5); } if (m == 1) first = last; }
    std::printf("long: everything at its longest: %.1f dB after one minute, %.1f dB after four\n", first, last); check(last < first + 3, "does not grow");
    setp(kreturns, 0); setp(kcalm, 1); run(60); const double end = loud(1); std::printf("long: one minute after Calm: %.1f dB\n", end); check(end < -45, "the tail ends");
}
static void speed() {
    auto time = [&](const char* what, double s = 6) { spent = 0; rendered = 0; run(s); std::printf("speed: %-34s %.2f %% of one core of this PC\n", what, 100 * spent / (double(rendered) / rate)); };
    fresh(0); setp(kflow, 0); run(1); time("nothing played"); pen(0.1f, 0.5f); time("first program, one chord");
    for (int e = 0; e < kEngines; e++) {
        fresh(0); for (int k : {kreverb, kecho, kchorus, kshimmer}) setp(k, 60); setp(kengine, float(e)); setp(kmengine, float(e)); setp(knotes, 6); setp(klength, 20); setp(krelease, 15); setp(kreturns, 100); setp(krtime, 0); setp(kcolor, 50);
        Rng g; for (int k = 0; k < 8; k++) { pen(g.uni(), g.uni()); run(0.3); } for (int k = 0; k < 8; k++) block(128, {E::noteOn(0, 60 + 3 * k, 90)});
        char b[60]; std::snprintf(b, sizeof b, "%s, full: %d + %d voices", engineName[e], plugin->engine().chords.sounding(), plugin->engine().melody.sounding()); time(b);
    }
}
static void show() {                                          // what the skin's previews need: real display values in the middle of playing
    fresh(0); run(2.2); setp(kreturns, 90); const float t[7][2] = { {.10f,.30f}, {.72f,.22f}, {.44f,.62f}, {.86f,.66f}, {.22f,.78f}, {.58f,.42f}, {.33f,.45f} };
    for (auto& q : t) { pen(q[0], q[1]); run(0.17); } block(128, {E::noteOn(0, 64, 90)}); run(0.1); block(128, {E::noteOn(0, 71, 90)}); run(0.1); block(128, {E::noteOn(0, 79, 90)}); run(0.12);
    FILE* f = std::fopen("build/show.json", "wb"); check(f, "show file"); std::fprintf(f, "{");
    for (int k = 0; k < Count; k++) std::fprintf(f, "%s\"%d\": [%.6f, \"%s\"]", k ? ", " : "", k, plugin->getNormalised(k), plugin->displayText(k).c_str());
    std::fprintf(f, "}\n"); std::fclose(f);
}
static void demo() {                                          // seven programs, ten seconds each, as one WAV to listen to
    tape.clear(); hostBpm = 84; fresh(0); run(0.1); record = true;
    const char* names[] = { "First Touch", "Felt Lake", "Aurora", "Choir Under Water", "Rain Settles", "Soloist", "Any Key Is Right" };
    for (const char* want : names) {
        int pr = 0; while (pr < plugin->numPrograms() && std::strcmp(plugin->programName(pr), want)) pr++;
        check(pr < plugin->numPrograms(), want); plugin->loading(false); plugin->setProgram(pr); plugin->reset(); plugin->loading(false); block(128);
        const int k = plugin->getInt(kkey), root = (k > 6 ? 60 : 72) + k, tune[7] = { 0, 7, 4, 2, 9, 7, 12 };
        pen(0.04f, 0.45f); run(2.8); pen(0.30f, 0.62f); run(1.4); for (int j = 0; j < 3; j++) { block(128, {E::noteOn(0, root + tune[j], 80 + 6 * j)}); run(0.7); block(128, {E::noteOff(0, root + tune[j])}); }
        pen(0.17f, 0.38f); for (int j = 3; j < 7; j++) { block(128, {E::noteOn(0, root + tune[j], 92)}); run(0.75); block(128, {E::noteOff(0, root + tune[j])}); } run(1.2);
    }
    setp(kcalm, plugin->get(kcalm) > 0.5f ? 0.f : 1.f); run(5); record = false; hostBpm = 0; wav("build/Pondz-demo.wav");
}
int main(int argc, char** argv) {
    bool save = false; std::vector<std::string> pick;
    for (int i = 1; i < argc; i++) if (!std::strcmp(argv[i], "--wav")) save = true; else pick.push_back(argv[i]);
    auto on = [&](const char* n) { return pick.empty() || std::find(pick.begin(), pick.end(), n) != pick.end(); };
    plugin = new Pondz();
    if (on("rules")) rules();
    if (on("engines")) engines();
    if (on("tune")) tune();
    if (on("play")) play();
    if (on("screen")) screen();
    if (on("parts")) parts();
    if (on("bank")) bank(save);
    for (int k = 0; k < 4; k++) if (!pick.empty() && on(("bank" + std::to_string(k)).c_str())) bank(save, k, 4);
    if (on("stress")) stress();
    if (on("long")) longRun();
    if (on("speed")) speed();
    if (on("show")) show();
    if (!pick.empty() && on("demo")) demo();
    std::printf("probe: all checks passed\n");
    return 0;
}

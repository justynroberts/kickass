// MIT License - Copyright (c) fintonlabs.com
// Measures the sound itself. No JUCE:  clang++ -std=c++17 -O2 -Icore tests/engine_tests.cpp -o /tmp/et && /tmp/et
// The real samples need JUCE to decode, so here a made-up thump stands in for them; the plug-in tests use the real ones.
#include "Engine.h"
#include "Presets.h"
#include <chrono>
#include <cstdio>
#include <random>
#include <vector>
using namespace kickass;

static int checks = 0, failures = 0;
static void check(bool ok, const char* what, double got) { ++checks; if (!ok) ++failures; std::printf("%s %s (%.4f)\n", ok ? "ok:  " : "FAIL:", what, got); }

static Sample thump() {
    Sample s; s.rate = 44100; s.data.resize(30000); std::mt19937 rng(5); std::uniform_real_distribution<float> u(-1, 1);
    for (size_t i = 0; i < s.data.size(); ++i) { const float t = (float) i / 44100.0f; s.data[i] = 0.8f * std::exp(-t * 9) * std::sin(kTwoPi * 70 * t) + 0.3f * std::exp(-t * 200) * u(rng); }
    return s;
}
static const Sample kThump = thump();

using Sound = std::vector<float>;
static void play(Engine& e, Sound& out, int count, const Patch& p, int block = 256) {
    for (int done = 0; done < count; done += block) {
        const int n = std::min(block, count - done); std::vector<float> l((size_t) n), r((size_t) n);
        e.set(p, &kThump, &kThump); e.process(l.data(), r.data(), n); out.insert(out.end(), l.begin(), l.end());
    }
}
static Sound hit(const Patch& p, int count = 96000, double rate = 48000, int note = 36, float vel = 1, int block = 256) {
    Engine e; e.prepare(rate); e.set(p, &kThump, &kThump); e.noteOn(note, vel); Sound s; play(e, s, count, p, block); return s;
}
static double peak(const Sound& s) { double p = 0; for (float x : s) { if (!std::isfinite(x)) return 1e9; p = std::max(p, (double) std::abs(x)); } return p; }
static double loudest50ms(const Sound& s, int rate = 48000) {      // the loudest 50 ms, in dB: how loud a drum hit seems
    const size_t w = (size_t) rate / 20; double a = 0, best = 0;
    for (size_t i = 0; i < s.size(); ++i) { a += (double) s[i] * s[i]; if (i >= w) a -= (double) s[i - w] * s[i - w]; best = std::max(best, a); }
    return 10 * std::log10(best / (double) w + 1e-12);
}
static double hertz(const Sound& s, size_t from, size_t to, double rate = 48000) {   // from upward zero crossings
    int n = 0; size_t first = 0, last = 0;
    for (size_t i = from + 1; i < to; ++i) if (s[i - 1] <= 0 && s[i] > 0) { if (n == 0) first = i; last = i; ++n; }
    return n > 1 ? (n - 1) * rate / (double) (last - first) : 0;
}
static const Patch& named(const char* name) { for (const auto& p : presets()) if (std::string(p.name) == name) return p.patch; std::printf("FAIL: no preset called %s\n", name); ++failures; return presets()[0].patch; }
static double peakIn(const Sound& s, int fromMs, int toMs) { double p = 0; for (size_t i = (size_t) fromMs * 48; i < (size_t) toMs * 48 && i < s.size(); ++i) p = std::max(p, (double) std::abs(s[i])); return p; }
static Patch plainSine() { Patch p; p.clickOn = 0; p.drive = 0; p.bodyPitch = 0; p.bodyHold = 300; p.bodyDecay = 2000; p.bodyTune = 50; p.velocity = 0; return p; }

int main() {
    const auto& list = presets();
    double quiet = 1e9, loud = 0; int worstAt = 0;
    for (size_t i = 0; i < list.size(); ++i) {
        Patch q = list[i].patch; q.output = std::min(q.output, 0.0f);     // trims are measured with the real samples: see the plug-in tests
        const auto s = hit(q, 192000); const double db = loudest50ms(s), pk = peak(s);
        if (db < quiet) { quiet = db; worstAt = (int) i; } loud = std::max(loud, pk);
    }
    std::printf("      %d presets\n", (int) list.size());
    check(quiet > -30, "every preset can be heard", quiet); if (quiet <= -30) std::printf("      quietest: %s\n", list[(size_t) worstAt].name);
    check(loud < 1, "none reaches clipping", loud);
    { bool unique = true; for (size_t i = 0; i < list.size(); ++i) for (size_t j = i + 1; j < list.size(); ++j) unique = unique && std::string(list[i].name) != list[j].name;
      check(unique, "no two presets share a name", (double) list.size()); }

    { const auto& p = named("Floor Punch"); const auto a = hit(p, 9600, 48000, 36, 1, 64), b = hit(p, 9600, 48000, 36, 1, 480);
      double d = 0; for (size_t i = 0; i < a.size(); ++i) d = std::max(d, (double) std::abs(a[i] - b[i])); check(d < 1e-5, "the host's block size makes no difference", d); }

    { Engine e; e.prepare(48000); const auto& p = named("Floor Punch"); e.set(p, &kThump, &kThump); e.noteOn(36, 1); Sound a; play(e, a, 96000, p); e.noteOn(36, 1); Sound b; play(e, b, 96000, p);
      double d = 0; for (size_t i = 0; i < a.size(); ++i) d = std::max(d, (double) std::abs(a[i] - b[i])); check(d < 1e-3, "two hits of the same kick are the same, noise and all", d); }

    { const auto s = hit(plainSine()); check(std::abs(hertz(s, 24000, 72000) - 50) < 0.3, "the body sits at its tuned pitch", hertz(s, 24000, 72000));
      Patch p = plainSine(); p.bodyPitch = 24; p.bodyPitchTime = 60; const auto t = hit(p);
      check(hertz(t, 31, 2400) > 70 && std::abs(hertz(t, 48000, 90000) - 50) < 0.5, "and falls to it from above", hertz(t, 31, 2400));
      p = plainSine(); check(std::abs(hertz(hit(p, 96000, 48000, 48), 24000, 72000) - 50) < 0.3, "any key plays the same kick", hertz(hit(p, 96000, 48000, 48), 24000, 72000));
      p.keytrack = 1; check(std::abs(hertz(hit(p, 96000, 48000, 48), 24000, 72000) - 100) < 0.5, "unless Key track is on", hertz(hit(p, 96000, 48000, 48), 24000, 72000));
      p = plainSine(); p.limit = 0; p.bodyLevel = -6; const double alone = peak(hit(p)); p.bodySub = 1; const auto u = hit(p); check(peak(u) > alone * 1.4, "the sub octave adds weight underneath", peak(u) / alone); }

    // What makes a club kick: the pitch hangs up high before it falls, the attack can be lifted without touching the tail,
    // and drive colours the body without making it louder. The numbers for the first come from measuring records.
    { Patch p = plainSine(); p.bodyPitch = 24; p.bodyPitchTime = 100; p.bodyPitchHang = 0; const double plain = hertz(hit(p), 480, 2880); p.bodyPitchHang = 0.5f; const auto h = hit(p); const double hung = hertz(h, 480, 2880);
      check(plain > 50 && hung > plain * 1.15 && std::abs(hertz(h, 24000, 72000) - 50) < 0.5, "Hang keeps the pitch up for longer and it still lands on the tune", hung / plain);
      Patch k = named("Kick Ass"); k.clickOn = 0; k.drive = 0; k.punch = 0; const auto c = hit(k); const double early = hertz(c, 480, 1440), late = hertz(c, 5280, 8160);
      check(early > 140 && early < 220 && late > 46 && late < 56, "the first preset knocks at about 170 Hz for 30 ms and lands near 48 Hz", early);
      p = plainSine(); p.limit = 0; const auto dry = hit(p, 24000); p.punch = 1; const auto hard = hit(p, 24000); p.punch = -1; const auto soft = hit(p, 24000);
      check(peakIn(hard, 0, 12) > 1.8 * peakIn(dry, 0, 12) && peakIn(soft, 0, 6) < 0.6 * peakIn(dry, 0, 6), "Punch lifts the attack, or softens it", peakIn(hard, 0, 12) / peakIn(dry, 0, 12));
      double tail = 0; for (size_t i = 9600; i < dry.size(); ++i) tail = std::max(tail, (double) std::abs(hard[i] - dry[i])); check(tail < 1e-3, "and leaves the rest of the kick exactly as it was", tail);
      double far = 0; for (int t = 0; t < 8; ++t) { if (t == 4) continue; Patch q = plainSine(); q.limit = 0; q.driveType = (float) t; q.drive = 0.7f; far = std::max(far, std::abs(20 * std::log10(peakIn(hit(q, 24000), 150, 300) / peakIn(dry, 150, 300)))); }
      check(far < 2.0, "drive changes the colour of the body, not its level", far); }

    // Drawn envelopes, and each layer's own drive and EQ.
    { Patch k = named("Kick Ass"); const Curve pc = curveFromKnobs(k, true), ac = curveFromKnobs(k, false); Patch d = k; d.pitchCurve = pc; d.ampCurve = ac; d.bodyPitchDraw = d.bodyAmpDraw = 1;
      double semis = 0, level = 0; for (int i = 0; i < 220; ++i) { const float t = (float) i * 0.001f; semis = std::max(semis, (double) std::abs(pitchSemis(d, t) - pitchSemis(k, t))); level = std::max(level, (double) std::abs(bodyAmp(d, t) - bodyAmp(k, t))); }
      check(pc.count > 4 && ac.count > 4 && semis < 2.0 && level < 0.05, "switching Draw on starts from the envelope the knobs made", semis);
      Patch p = plainSine(); p.bodyPitch = 24; p.bodyPitchDraw = 1; p.pitchCurve.count = 2; p.pitchCurve.x[1] = 1; p.pitchCurve.y[0] = p.pitchCurve.y[1] = 0.5f;
      check(std::abs(hertz(hit(p), 4800, 52800) - 50 * std::pow(2.0, 1.0)) < 1.0, "a drawn pitch is the pitch played: a flat line halfway up a 24 semitone sweep is one octave up", hertz(hit(p), 4800, 52800));
      p = plainSine(); p.limit = 0; p.bodyAmpDraw = 1; p.ampCurve.count = 3; p.ampCurve.x[1] = 0.25f; p.ampCurve.y[1] = 1; p.ampCurve.x[2] = 1; const auto s = hit(p, 144000);   // the body is 2.3 s long: up over the first quarter, down over the rest
      check(peakIn(s, 0, 60) < 0.2 && peakIn(s, 520, 640) > 0.75 && peakIn(s, 1700, 1800) < 0.35 && peakIn(s, 2400, 2900) < 1e-3, "a drawn level is the level played", peakIn(s, 520, 640));
      p.ampCurve.bend[1] = 1; check(peakIn(hit(p, 144000), 900, 1000) < 0.5 * peakIn(s, 900, 1000), "bending a line changes how soon it gets there", peakIn(hit(p, 144000), 900, 1000) / peakIn(s, 900, 1000));
      Patch c; c.bodyOn = 0; c.drive = 0; c.punch = 0; const auto click = hit(c, 4800); c.bodyDrive = 1; c.bodyEqLow = 12; c.noiseDrive = 1; const auto same = hit(c, 4800);
      double d1 = 0; for (size_t i = 0; i < click.size(); ++i) d1 = std::max(d1, (double) std::abs(click[i] - same[i])); check(d1 == 0, "one layer's drive and EQ leave the other layers alone", d1);
      p = plainSine(); p.limit = 0; p.bodyDecay = 600; p.bodyHold = 0; p.bodyCurve = 0.5f; const auto plain = hit(p, 48000); p.bodyDrive = 0.8f; const auto driven = hit(p, 48000);
      check(peakIn(driven, 300, 400) > 1.5 * peakIn(plain, 300, 400) && std::abs(peak(driven) - peak(plain)) < 0.03, "a layer's drive thickens its tail and leaves its peak where it was", peakIn(driven, 300, 400) / peakIn(plain, 300, 400));
      p = plainSine(); p.limit = 0; const double flat = peakIn(hit(p, 24000), 150, 300); p.bodyEqLow = 6; const double up = peakIn(hit(p, 24000), 150, 300); p.bodyEqLow = 0; p.bodyEqHigh = 12; const double top = peakIn(hit(p, 24000), 150, 300);
      check(up > flat * 1.5 && std::abs(top - flat) < 0.03 * flat, "a layer's low EQ lifts a 50 Hz body and its high EQ does not", up / flat); }

    { Patch p; p.bodyOn = 0; p.clickType = 0; p.clickDecay = 1; p.clickLevel = 0; p.clickSweep = 0; p.drive = 0; const auto s = hit(p, 4800);
      size_t at = 0; for (size_t i = 0; i < s.size(); ++i) if (std::abs(s[i]) > std::abs(s[at])) at = i;
      check(std::abs((int) at - kLatency) <= 1, "the delay through the drive stage is the one reported", (double) at); }

    { Patch p = plainSine(); p.gate = 1; Engine e; e.prepare(48000); e.set(p, nullptr, nullptr); e.noteOn(36, 1); Sound s; play(e, s, 9600, p); e.noteOff(36); play(e, s, 9600, p);
      double tail = 0; for (size_t i = 14400; i < s.size(); ++i) tail = std::max(tail, (double) std::abs(s[i])); check(tail < 1e-3, "Gate ends the kick when the key comes up", tail);
      p.gate = 0; Engine f; f.prepare(48000); f.set(p, nullptr, nullptr); f.noteOn(36, 1); Sound t; play(f, t, 9600, p); f.noteOff(36); play(f, t, 9600, p);
      tail = 0; for (size_t i = 14400; i < t.size(); ++i) tail = std::max(tail, (double) std::abs(t[i])); check(tail > 0.3, "and without it the kick plays out", tail); }

    { Patch p = plainSine(); Engine e; e.prepare(48000); e.set(p, nullptr, nullptr); e.noteOn(36, 1); Sound s; play(e, s, 5000, p, 5000); e.noteOn(36, 1); play(e, s, 5000, p, 5000);
      double jump = 0; for (size_t i = 5000; i < s.size(); ++i) jump = std::max(jump, (double) std::abs(s[i] - s[i - 1])); check(jump < 0.08, "a new hit takes over from the last without a click", jump); }

    { Patch soft = plainSine(), hard = soft; soft.velocity = hard.velocity = 1; const double a = peak(hit(soft, 9600, 48000, 36, 0.3f)), b = peak(hit(hard, 9600, 48000, 36, 1));
      check(a < b * 0.3, "a soft key plays a quieter kick", a / b); soft.velocity = 0; check(std::abs(peak(hit(soft, 9600, 48000, 36, 0.3f)) - b) < 0.01, "unless Velocity is at nothing", peak(hit(soft, 9600, 48000, 36, 0.3f))); }

    { Patch p = plainSine(); p.bodyLevel = 6; p.eqLow = 12; p.punch = 1; p.output = 0; check(peak(hit(p)) <= 0.971, "Limit holds the peak under full scale", peak(hit(p)));
      bool changes = true; double least = 1e9; const Sound dry = hit(list[0].patch, 24000);
      for (int t = 0; t < 8; ++t) { Patch q = list[0].patch; q.driveType = (float) t; q.drive = 0.7f; const Sound w = hit(q, 24000); double d = 0; for (size_t i = 0; i < w.size(); ++i) d = std::max(d, (double) std::abs(w[i] - dry[i])); least = std::min(least, d); changes = changes && d > 0.02 && peak(w) < 1; }
      check(changes, "all eight drive shapes change the sound and stay in range", least);
      least = 1e9; for (int t = 1; t < 6; ++t) { Patch q = list[0].patch; q.filterType = (float) t; q.filterCutoff = 400; q.filterEnv = 24; const Sound w = hit(q, 24000); double d = 0; for (size_t i = 0; i < w.size(); ++i) d = std::max(d, (double) std::abs(w[i] - dry[i])); least = std::min(least, d); }
      check(least > 0.02, "and so do all five filters", least);
      least = 1e9; Sound last; for (int t = 0; t < 8; ++t) { Patch q; q.bodyOn = 0; q.clickLevel = 0; q.clickType = (float) t; q.clickDecay = 30; const Sound w = hit(q, 4800); double d = 1e9; if (!last.empty()) { d = 0; for (size_t i = 0; i < w.size(); ++i) d = std::max(d, (double) std::abs(w[i] - last[i])); } least = std::min({ least, d, peak(w) }); last = w; }
      check(least > 0.05, "and the eight clicks are eight different sounds", least); }

    { std::mt19937 rng(7); std::uniform_real_distribution<float> u(0, 1); double worst = 0; const double rates[] = { 192000, 44100, 96000, 22050, 48000 }; Engine e; Patch p;
      for (int i = 0; i < 400; ++i) {
          if (i % 6 == 0) e.prepare(rates[(i / 6) % 5]);
          for (const auto& k : kParams) { float v = k.lo + (k.hi - k.lo) * u(rng); if (k.kind == Kind::Toggle || k.kind == Kind::Choice) v = std::round(v); p.*k.field = v; }
          p.limit = 1; e.set(p, &kThump, i % 4 ? &kThump : nullptr); e.noteOn(24 + (int) (u(rng) * 60), u(rng)); if (i % 3 == 0) e.allNotesOff();
          Sound s; play(e, s, 1500, p, 1 + (int) (u(rng) * 512)); worst = std::max(worst, peak(s)); }
      check(worst < 2.0, "random settings, notes and falling sample rates stay sane", worst); }

    // The limit: 35% of one core at 48 kHz with everything on, and about 10% for an ordinary preset. Best of three, as other work slows a run.
    auto cost = [](const Patch& p) { double best = 1e9; for (int k = 0; k < 3; ++k) { Engine e; e.prepare(48000); Sound s; s.reserve(240000); const auto t0 = std::chrono::steady_clock::now();
        for (int h = 0; h < 20; ++h) { e.set(p, &kThump, &kThump); e.noteOn(36 + h, 1); play(e, s, 12000, p); }
        best = std::min(best, std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() / 5 * 100); } return best; };
    Patch heavy = list.back().patch; heavy.bodyWave = 3; heavy.bodySub = 1; heavy.bodyShape = 1; heavy.bodyTone = 5000; heavy.filterType = 2; heavy.glue = 1; heavy.punch = 1; heavy.noiseDecay = 1500; heavy.bodyDecay = 5000; heavy.clickDecay = 250; heavy.clickType = 7;
    check(cost(list[0].patch) < 10, "an ordinary preset uses under 10% of one core", cost(list[0].patch));
    check(cost(heavy) < 35, "the heaviest case uses under 35% of one core", cost(heavy));
    std::printf("%d checks, %d failed\n", checks, failures); return failures != 0;
}

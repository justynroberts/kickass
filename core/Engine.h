// MIT License - Copyright (c) fintonlabs.com
// All of the sound. No JUCE, so it compiles and tests in seconds.
//
// One hit is five layers (body, click, noise, two samples) summed, then one chain: filter, drive at twice the sample
// rate, punch, glue, three-band EQ, soft limit, output. A new hit chokes the last one over 4 ms.
// Nothing here allocates once prepare() has run. Settings are smoothed, and control work runs every 16 samples
// whatever the host's block size, so the result does not depend on it.
#pragma once
#include "Params.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace kickass {

constexpr bool kSynth = true;
constexpr float kPi = 3.14159265358979f, kTwoPi = 6.28318530717959f;
constexpr float kNominal = 0.84f;             // -1.5 dB: where a body at its usual level peaks, just under the bend of the limiter
constexpr int kLatency = 31;                  // samples, from the two half-band filters round the drive stage

struct Sample { std::vector<float> data; double rate = 48000; };   // mono

// --- The two curves the window draws. The voice calls the same functions, so the picture cannot disagree. ---

// How far above its tuned pitch the body is, in semitones, this long after the hit. Two falls added together: the main one,
// done by the sweep time, and a snap on top that is over in a millisecond or two. Hang keeps the main fall up high for a
// while before it drops, which is where the knock of a club kick comes from; at nothing it is a plain exponential fall.
inline float bodyLength(const Patch& p) { return std::max(0.01f, (p.bodyAttack + p.bodyHold + p.bodyDecay) * 0.001f); }
inline float pitchSemis(const Patch& p, float seconds) {
    if (p.bodyPitchDraw > 0.5f && p.pitchCurve.count > 1) return p.bodyPitch * p.pitchCurve.at(seconds / bodyLength(p));    // drawn: the Sweep knob is the top of the graph
    const float time = std::max(0.0015f, p.bodyPitchTime * 0.001f), fast = 0.0006f + time / 150.0f;
    float x = seconds / time; if (p.bodyPitchHang > 0.001f) x = std::pow(x, 1.0f + 1.5f * p.bodyPitchHang);
    return p.bodyPitch * ((1.0f - p.bodySnap) * std::exp(-3.0f * x) + p.bodySnap * std::exp(-seconds / fast));
}
inline float pitchHz(const Patch& p, float seconds, float ratio = 1.0f) {
    return p.bodyTune * ratio * std::exp2(pitchSemis(p, seconds) / 12.0f);
}
inline float bodyAmp(const Patch& p, float seconds) {
    if (p.bodyAmpDraw > 0.5f && p.ampCurve.count > 1) { const float u = seconds / bodyLength(p); return u >= 1 ? 0.0f : p.ampCurve.at(u); }
    const float a = p.bodyAttack * 0.001f, h = p.bodyHold * 0.001f, d = p.bodyDecay * 0.001f;
    if (seconds < a) return seconds / a;
    const float x = 1.0f - (seconds - a - h) / d;
    if (x >= 1) return 1; if (x <= 0) return 0;
    return std::pow(x, 1.0f + p.bodyCurve * 5.0f);
}
// The knobs' envelope as a drawn one, so that switching Draw on starts from the kick already there.
inline Curve curveFromKnobs(Patch p, bool pitch) {
    p.bodyPitchDraw = p.bodyAmpDraw = 0; Curve c; const float length = bodyLength(p);
    auto add = [&](float u, float v) { if (c.count < Curve::kMax && (c.count == 0 || u > c.x[c.count - 1] + 1e-4f)) { c.x[c.count] = u; c.y[c.count] = std::min(1.0f, std::max(0.0f, v)); ++c.count; } };
    if (pitch) {        // close together over the first hundredth of a second, where the snap is, then spread out
        auto at = [&](float u) { add(u, p.bodyPitch > 0.01f ? pitchSemis(p, u * length) / p.bodyPitch : 0.0f); };
        const float early = std::min(0.3f, 0.009f / length);
        for (float ms : { 0.0f, 0.6f, 1.3f, 2.2f, 3.5f, 5.5f, 9.0f }) at(early * ms / 9.0f);
        for (int k = 1; k <= 8; ++k) at(early + (1.0f - early) * std::pow((float) k / 8.0f, 1.6f));
        c.x[c.count - 1] = 1; c.y[c.count - 1] = 0;
    }
    else {
        const float a = p.bodyAttack * 0.001f / length, h = (p.bodyAttack + p.bodyHold) * 0.001f / length;
        if (a > 0.002f) add(0, 0); add(a, 1); add(h, 1);
        for (int k = 1; k <= 8; ++k) { const float u = h + (1.0f - h) * (float) k / 8.0f; add(u, k == 8 ? 0.0f : bodyAmp(p, u * length)); }
        c.x[c.count - 1] = 1; c.y[c.count - 1] = 0;
    }
    c.x[0] = 0; return c;
}
// How long a hit lasts, for the window's time axis.
inline float hitSeconds(const Patch& p, const Sample* a, const Sample* b) {
    float t = 0.05f;
    if (p.bodyOn > 0.5f) t = std::max(t, (p.bodyAttack + p.bodyHold + p.bodyDecay) * 0.001f);
    if (p.clickOn > 0.5f) t = std::max(t, p.clickDecay * 0.001f);
    if (p.noiseOn > 0.5f) t = std::max(t, (p.noiseAttack + p.noiseDecay) * 0.001f);
    const Sample* s[2] = { a, b }; const float on[2] = { p.sampAOn, p.sampBOn }, len[2] = { p.sampALength, p.sampBLength }, tune[2] = { p.sampATune, p.sampBTune };
    for (int k = 0; k < 2; ++k)
        if (on[k] > 0.5f && s[k] != nullptr && !s[k]->data.empty())
            t = std::max(t, std::min(len[k] * 0.001f, (float) ((double) s[k]->data.size() / s[k]->rate) / std::exp2(tune[k] / 12.0f)));
    return t;
}

class Engine {
public:
    // Can be called again with a lower rate: everything holding a position or a tail starts afresh.
    void prepare(double sampleRate) {
        rate = (float) std::max(8000.0, sampleRate); inv = 1.0f / rate;
        // Half-band low-pass for the 2x drive stage: Kaiser-windowed sinc, 63 taps. Every other tap is zero but the middle one.
        double sum = 0; std::array<double, kTaps> h {};
        for (int n = 0; n < kTaps; ++n) {
            const double m = n - kMid, x = m / kMid;
            const double sinc = m == 0 ? 1.0 : std::sin(0.5 * 3.141592653589793 * m) / (0.5 * 3.141592653589793 * m);
            h[(size_t) n] = 0.5 * sinc * bessel(9.0 * std::sqrt(std::max(0.0, 1.0 - x * x))) / bessel(9.0); sum += h[(size_t) n];
        }
        for (int k = 0; k < kHalf; ++k) even[(size_t) k] = (float) (h[(size_t) (2 * k)] / sum);
        centre = (float) (h[(size_t) kMid] / sum);
        reset();
    }
    void reset() {
        for (auto& v : voices) v = {};
        up = {}; down = {}; upAt = downAt = 0; flt[0] = flt[1] = {}; for (auto& b : eq) b = {};
        dcX = dcY = toneLow = tapeLow = 0; crushHeld = 0; crushCount = 0;
        glueDb = 0; tick = 0; sinceHit = 1e9f; settled = false; age = 0;
    }

    // Call at the start of every block, before any note. The samples must stay alive until the next call.
    void set(const Patch& p, const Sample* a, const Sample* b) {
        target = p; samples[0] = a; samples[1] = b;
        for (auto& v : voices) for (int k = 0; k < 2; ++k) if (v.smp[k].src != samples[k]) { v.smp[k].src = nullptr; v.smp[k].done = true; }
        if (!settled) { now = p; for (int k = 0; k < 6; ++k) gain[k] = gainGoal(k); settled = true; control(); }
    }

    void noteOn(int note, float velocity) {
        Voice* v = nullptr;
        for (auto& c : voices) { if (c.active) c.fadeStep = -1.0f / (0.004f * rate); else if (v == nullptr) v = &c; }
        if (v == nullptr) { v = &voices[0]; for (auto& c : voices) if (c.started < v->started) v = &c; }
        *v = {}; v->active = true; v->note = note; v->started = ++age;
        const float vel = std::min(1.0f, std::max(0.0f, velocity));
        v->level = 1.0f - target.velocity * (1.0f - vel * vel);
        v->ratio = target.keytrack > 0.5f ? std::exp2((float) (note - 36) / 12.0f) : 1.0f;
        const float start[2] = { target.sampAStart, target.sampBStart };
        for (int k = 0; k < 2; ++k) {
            auto& s = v->smp[k]; s.src = samples[k];
            if (s.src == nullptr || s.src->data.empty()) { s.done = true; continue; }
            s.pos = start[k] * 0.001 * s.src->rate; s.step = s.src->rate / rate; s.fadeIn = start[k] > 0.5f;
            s.done = s.pos >= (double) s.src->data.size() - 1;
        }
        sinceHit = 0;
    }
    void noteOff(int note) { if (target.gate > 0.5f) for (auto& v : voices) if (v.active && v.note == note) v.fadeStep = std::min(v.fadeStep, -1.0f / (0.03f * rate)); }
    void allNotesOff() { for (auto& v : voices) if (v.active) v.fadeStep = std::min(v.fadeStep, -1.0f / (0.03f * rate)); }
    std::array<float, 5> layers {};             // what each layer put in on the last sample, before the chain: the window draws these
    bool sounding() const { for (auto& v : voices) if (v.active) return true; return false; }

    // Replaces what is in the buffers. The same signal goes to both sides: a kick belongs in the middle.
    void process(float* left, float* right, int count) {
        for (int i = 0; i < count; ++i) {
            if ((tick++ & 15) == 0) control();
            for (int k = 0; k < 6; ++k) gain[k] += gainStep[k];
            float x = 0; layers = {};
            for (auto& v : voices) if (v.active) x += voice(v);
            x = filter(x); x = driveStage(x); x = dynamics(x);
            for (auto& b : eq) x = b.next(x);
            if (now.limit > 0.5f) x = ceiling(x);
            left[i] = right[i] = x * gain[5];
            sinceHit += inv;
        }
    }

private:
    static constexpr int kTaps = 63, kMid = 31, kHalf = 32;

    struct Svf {    // state-variable filter, stable when its frequency moves
        float a = 0, b = 0;
        void next(float x, float g, float k, float& low, float& band, float& high) {
            const float h = 1.0f / (1.0f + g * (g + k)), v1 = h * (a + g * (x - b)), v2 = b + g * v1;
            a = 2 * v1 - a; b = 2 * v2 - b; low = v2; band = v1; high = x - k * v1 - v2;
        }
        float lowPass(float x, float g) { float l, bnd, h; next(x, g, 1.4142f, l, bnd, h); return l; }
        float highPass(float x, float g) { float l, bnd, h; next(x, g, 1.4142f, l, bnd, h); return h; }
    };
    struct Biquad {
        float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
        float next(float x) { const float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
        void set(float c0, float c1, float c2, float d0, float d1, float d2) { b0 = c0 / d0; b1 = c1 / d0; b2 = c2 / d0; a1 = d1 / d0; a2 = d2 / d0; }
    };
    struct Voice {
        bool active = false; int note = 36; uint64_t started = 0;
        float level = 1, ratio = 1, fade = 1, fadeStep = 0; double t = 0;
        double phase = 0, subPhase = 0, clickPhase = 0; uint32_t rng = 0x9E3779B9u;
        Svf bodyLow, clickBand, clickLow, noiseHigh, noiseLow; float eqState[5][2][2] = {};
        struct Layer { const Sample* src = nullptr; double pos = 0, step = 1; bool done = true, fadeIn = false; Svf high, low; } smp[2];
    };

    static double bessel(double x) { double sum = 1, term = 1; for (int k = 1; k < 30; ++k) { term *= (x / (2.0 * k)) * (x / (2.0 * k)); sum += term; } return sum; }
    static float fromDb(float db) { return std::pow(10.0f, db / 20.0f); }
    float warp(float hz) const { return std::tan(kPi * std::min(std::max(hz, 10.0f), rate * 0.45f) * inv); }
    static float white(uint32_t& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (int32_t) s * (1.0f / 2147483648.0f); }

    float gainGoal(int k) const {
        switch (k) {
            case 0: return now.bodyOn > 0.5f ? fromDb(now.bodyLevel) : 0;
            case 1: return now.clickOn > 0.5f ? fromDb(now.clickLevel) : 0;
            case 2: return now.noiseOn > 0.5f ? fromDb(now.noiseLevel) : 0;
            case 3: return now.sampAOn > 0.5f ? fromDb(now.sampALevel) * (now.sampAInvert > 0.5f ? -1.0f : 1.0f) : 0;
            case 4: return now.sampBOn > 0.5f ? fromDb(now.sampBLevel) * (now.sampBInvert > 0.5f ? -1.0f : 1.0f) : 0;
            default: return fromDb(now.output);
        }
    }

    // Every 16 samples: ease the settings towards where the knobs are, and work out everything that costs a tan() or a pow().
    void control() {
        const float ease = 1.0f - std::exp(-16.0f / (0.008f * rate));
        for (const auto& p : kParams) {
            float& v = now.*p.field; const float goal = target.*p.field;
            if (p.kind == Kind::Toggle || p.kind == Kind::Choice) v = goal; else v += (goal - v) * ease;
        }
        now.pitchCurve = target.pitchCurve; now.ampCurve = target.ampCurve;

        // Each layer's own drive and two-band EQ, before its level.
        const float ld[5] = { now.bodyDrive, now.clickDrive, now.noiseDrive, now.sampADrive, now.sampBDrive };
        const float lo[5] = { now.bodyEqLow, now.clickEqLow, now.noiseEqLow, now.sampAEqLow, now.sampBEqLow }, hi[5] = { now.bodyEqHigh, now.clickEqHigh, now.noiseEqHigh, now.sampAEqHigh, now.sampBEqHigh };
        for (int k = 0; k < 5; ++k) {
            layerGain[k] = 1.0f + 24.0f * ld[k] * ld[k]; layerNorm[k] = 1.0f / std::tanh(layerGain[k]); layerWet[k] = std::min(1.0f, ld[k] * 20.0f);
            layerEqOn[k][0] = std::abs(lo[k]) > 0.05f; layerEqOn[k][1] = std::abs(hi[k]) > 0.05f;
            if (layerEqOn[k][0]) shelf(layerEq[k][0], 120.0f, lo[k], false); if (layerEqOn[k][1]) shelf(layerEq[k][1], 3000.0f, hi[k], true);
        }
        for (int k = 0; k < 6; ++k) { const float next = gain[k] + (gainGoal(k) - gain[k]) * ease; gainStep[k] = (next - gain[k]) / 16.0f; }

        bodyStart = now.bodyPhase * kPi / 180.0f; bodyLowG = warp(now.bodyTone);
        const float d = 1.0f + 10.0f * now.bodyShape * now.bodyShape; shapeGain = d; shapeNorm = 1.0f / std::tanh(d); shapeMix = std::min(1.0f, now.bodyShape * 5.0f);
        clickTau = now.clickDecay * 0.001f / 6.9f; clickLowG = warp(now.clickCut);
        noiseHighG = warp(now.noiseLow); noiseLowG = warp(now.noiseHigh);
        sampTune[0] = std::exp2(now.sampATune / 12.0f); sampTune[1] = std::exp2(now.sampBTune / 12.0f);
        sampHighG[0] = warp(now.sampALow); sampHighG[1] = warp(now.sampBLow); sampLowG[0] = warp(now.sampAHigh); sampLowG[1] = warp(now.sampBHigh);
        sampCut[0] = now.sampAHigh < 19000.0f; sampCut[1] = now.sampBHigh < 19000.0f;
        sampLen[0] = now.sampALength * 0.001f; sampLen[1] = now.sampBLength * 0.001f;

        const float sweep = now.filterEnv * std::exp(-sinceHit / std::max(0.001f, now.filterDecay * 0.001f / 4.0f));
        filterG = warp(now.filterCutoff * std::exp2(sweep / 12.0f)); filterK = 2.0f - 1.9f * now.filterReso;

        const float dr = now.drive;
        switch ((int) now.driveType) {
            case 1: driveGain = 1 + dr * dr * 16; driveNorm = 1.0f / (std::tanh(driveGain + 0.35f) - std::tanh(0.35f)); break;
            case 2: driveGain = 1 + dr * dr * 15; driveNorm = 1; break;
            case 3: driveGain = 1 + dr * 5; driveNorm = 1; break;
            case 4: driveGain = 1; driveNorm = 1; break;
            case 5: driveGain = 1 + dr * dr * 20; driveNorm = 1.0f / std::tanh(driveGain); break;
            case 6: driveGain = 1 + dr * dr * 60; driveNorm = 1.0f / (1.0f - std::exp(-driveGain)); break;
            case 7: driveGain = 1 + dr * dr * 8; driveNorm = 1.0f / std::tanh(driveGain); break;
            default: driveGain = 1 + dr * dr * 24; driveNorm = 1.0f / std::tanh(driveGain); break;
        }
        driveWet = now.driveMix * std::min(1.0f, dr * 20.0f);
        // Drive is for colour, not level: a body that goes in at its usual peak comes out at the same peak, however hard it is driven.
        driveLevel = 1;
        if ((int) now.driveType != 4) { float top = 1e-3f; for (int k = 1; k <= 8; ++k) { const float x = kNominal * (float) k / 8.0f; top = std::max({ top, std::abs(curve(x)), std::abs(curve(-x)) }); } driveLevel = kNominal / top; }
        crushSteps = std::exp2(8.0f - 6.0f * dr); crushHold = 1 + (int) (dr * dr * 48.0f * rate / 48000.0f);
        const float two = 2.0f * rate;
        toneCoef = 1.0f - std::exp(-kTwoPi * 700.0f / two); tapeCoef = 1.0f - std::exp(-kTwoPi * std::min(0.45f * two, 18000.0f * (1.0f - 0.75f * dr)) / two);
        toneLowGain = fromDb(-6.0f * now.driveTone); toneHighGain = fromDb(6.0f * now.driveTone); dcCoef = 1.0f - kTwoPi * 8.0f / two;

        punchAmount = fromDb(now.punch * (now.punch > 0 ? 9.0f : 12.0f)) - 1.0f;
        glueThreshold = -30.0f * now.glue; glueMakeUp = fromDb(-glueThreshold * 0.75f * 0.5f);
        glueUp = 1.0f - std::exp(-1.0f / (0.008f * rate)); glueDown = 1.0f - std::exp(-1.0f / (0.15f * rate));
        shelf(eq[0], 80.0f, now.eqLow, false); bell(eq[1], now.eqMidFreq, now.eqMid, 1.0f); shelf(eq[2], 5000.0f, now.eqHigh, true);
    }

    void shelf(Biquad& b, float hz, float db, bool high) const {
        const float A = std::pow(10.0f, db / 40.0f), w = kTwoPi * std::min(hz, rate * 0.4f) * inv, c = std::cos(w), s = std::sin(w);
        const float al = s / 2.0f * 1.41421356f, r = 2.0f * std::sqrt(A) * al, sg = high ? -1.0f : 1.0f;
        b.set(A * ((A + 1) - sg * (A - 1) * c + r), sg * 2 * A * ((A - 1) - sg * (A + 1) * c), A * ((A + 1) - sg * (A - 1) * c - r),
              (A + 1) + sg * (A - 1) * c + r, -sg * 2 * ((A - 1) + sg * (A + 1) * c), (A + 1) + sg * (A - 1) * c - r);
    }
    void bell(Biquad& b, float hz, float db, float q) const {
        const float A = std::pow(10.0f, db / 40.0f), w = kTwoPi * std::min(hz, rate * 0.4f) * inv, c = std::cos(w), al = std::sin(w) / (2.0f * q);
        b.set(1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A);
    }

    float voice(Voice& v) {
        const float sec = (float) v.t * inv; float part[5] = {}; bool alive = false;

        if (gain[0] != 0 || gainStep[0] != 0) {
            const float amp = bodyAmp(now, sec);
            if (amp > 0 || sec < (now.bodyAmpDraw > 0.5f ? bodyLength(now) : (now.bodyAttack + now.bodyHold) * 0.001f) + 0.001f) {
                alive = true;
                const float hz = std::min(pitchHz(now, sec, v.ratio), rate * 0.45f);
                const float ph = (float) v.phase * kTwoPi + bodyStart; float s;
                switch ((int) now.bodyWave) {
                    case 1: s = 0.63661977f * std::asin(std::sin(ph)); break;
                    case 2: s = std::tanh(4.0f * std::sin(ph)) * 1.0007f; break;
                    case 3: { s = 0; const int top = std::max(1, std::min(10, (int) (rate * 0.45f / hz))); for (int n = 1; n <= top; ++n) s += std::sin(ph * (float) n) / (float) n; s *= 0.62f; break; }
                    default: s = std::sin(ph); break;
                }
                if (shapeMix > 0) s += (std::tanh(s * shapeGain) * shapeNorm - s) * shapeMix;
                if (now.bodySub > 0.001f) s += now.bodySub * std::sin((float) v.subPhase * kTwoPi + bodyStart * 0.5f);
                if (now.bodyTone < 19000.0f) s = v.bodyLow.lowPass(s, bodyLowG);
                part[0] = layerFx(v, 0, s * amp) * gain[0];
                v.phase += hz * inv; v.phase -= std::floor(v.phase); v.subPhase += 0.5 * hz * inv; v.subPhase -= std::floor(v.subPhase);
            }
        }

        if ((gain[1] != 0 || gainStep[1] != 0) && sec < clickTau * 10.0f) {
            alive = true;
            const float e = std::exp(-sec / clickTau), f = now.clickTone, sw = now.clickSweep; const int type = (int) now.clickType;
            const float ph = (float) v.clickPhase * kTwoPi; float hz = f, s = 0;
            switch (type) {
                case 1: hz = f * (1 + 8 * sw * std::exp(-sec / (clickTau * 0.5f))); s = std::sin(ph); break;
                case 2: { float l, b, h; v.clickBand.next(white(v.rng), warp(f * (1 + 3 * sw * e)), 1.4142f, l, b, h); s = h; break; }
                case 3: hz = f * (1 + sw * e); s = 0.65f * (std::sin(ph) + 0.6f * std::sin(ph * 1.59f)); break;
                case 4: hz = f * (1 + 15 * sw * e); s = std::sin(ph); break;
                case 5: hz = f * (1 + 3 * sw * e); s = std::sin(ph) >= 0 ? 0.8f : -0.8f; break;
                case 6: hz = f * (1 + 2 * sw * e); s = std::sin(ph + 2.5f * std::sin(ph * 2.76f)); break;
                case 7: { float l, b, h; v.clickBand.next(white(v.rng), warp(f), 0.25f, l, b, h); hz = f * 0.5f * (1 + sw * e); s = 0.4f * b + 0.5f * std::sin(ph); break; }
                default: hz = f * (1 + 3 * sw * std::exp(-sec / (clickTau * 0.4f))); s = std::cos(ph); break;
            }
            v.clickPhase += std::min(hz, rate * 0.45f) * inv; v.clickPhase -= std::floor(v.clickPhase);
            s *= e; if (now.clickCut < 19000.0f) s = v.clickLow.lowPass(s, clickLowG);
            part[1] = layerFx(v, 1, s) * gain[1];
        }

        if (gain[2] != 0 || gainStep[2] != 0) {
            const float a = now.noiseAttack * 0.001f, x = 1.0f - (sec - a) / (now.noiseDecay * 0.001f);
            if (x > 0) {
                alive = true;
                const float e = sec < a ? sec / a : x * x * x;
                part[2] = layerFx(v, 2, v.noiseLow.lowPass(v.noiseHigh.highPass(white(v.rng), noiseHighG), noiseLowG) * 0.7f * e) * gain[2];
            }
        }

        for (int k = 0; k < 2; ++k) {
            auto& s = v.smp[k];
            if (s.done || (gain[3 + k] == 0 && gainStep[3 + k] == 0)) continue;
            const auto& d = s.src->data; const float u = sec / sampLen[k]; const auto i = (size_t) s.pos;
            if (u >= 1 || i + 1 >= d.size()) { s.done = true; continue; }
            alive = true;
            const float fr = (float) (s.pos - (double) i), y0 = d[i > 0 ? i - 1 : 0], y1 = d[i], y2 = d[i + 1], y3 = d[std::min(i + 2, d.size() - 1)];
            const float c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2 * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
            float x = ((c3 * fr + c2) * fr + c1) * fr + y1;
            x = s.high.highPass(x, sampHighG[k]); if (sampCut[k]) x = s.low.lowPass(x, sampLowG[k]);
            float e = 1.0f - u * u * (3.0f - 2.0f * u); if (s.fadeIn) e *= std::min(1.0f, sec * 1000.0f);
            part[3 + k] = layerFx(v, 3 + k, x * e) * gain[3 + k];
            s.pos += s.step * sampTune[k];
        }

        v.t += 1; v.fade += v.fadeStep;
        if (!alive || v.fade <= 0) { v.active = false; return 0; }
        float sum = 0; const float g = v.level * v.fade;
        for (int k = 0; k < 5; ++k) { layers[(size_t) k] += part[k] * g; sum += part[k]; }
        return sum * g;
    }

    // One layer's drive (a warm shape that leaves a full-level peak where it was, so it thickens the quiet parts) and EQ.
    float layerFx(Voice& v, int k, float x) {
        if (layerWet[k] > 0) x += (std::tanh(x * layerGain[k]) * layerNorm[k] - x) * layerWet[k];
        for (int b = 0; b < 2; ++b) if (layerEqOn[k][b]) { const auto& c = layerEq[k][b]; float* z = v.eqState[k][b]; const float y = c.b0 * x + z[0]; z[0] = c.b1 * x - c.a1 * y + z[1]; z[1] = c.b2 * x - c.a2 * y; x = y; }
        return x;
    }

    float filter(float x) {
        const int type = (int) now.filterType; if (type == 0) return x;
        float l, b, h; flt[0].next(x, filterG, filterK, l, b, h);
        switch (type) {
            case 2: { float l2, b2, h2; flt[1].next(l, filterG, filterK, l2, b2, h2); return l2; }
            case 3: return h;
            case 4: return b * filterK;
            case 5: return x - b * filterK;
            default: return l;
        }
    }

    float curve(float x) const {      // each shape without its memory
        const float g = driveGain;
        switch ((int) now.driveType) {
            case 1: return (std::tanh(g * x - 0.35f) + std::tanh(0.35f)) * driveNorm;      // lopsided, and the first push of a kick gets the big side
            case 2: return std::min(1.0f, std::max(-1.0f, g * x));
            case 3: return std::sin(g * x * kPi * 0.5f);
            case 5: return x > 0 ? std::tanh(g * x) * driveNorm : std::tanh(0.3f * g * x) / std::tanh(0.3f * g);
            case 6: return (x < 0 ? -1.0f : 1.0f) * (1.0f - std::exp(-std::abs(g * x))) * driveNorm;
            default: return std::tanh(g * x) * driveNorm;
        }
    }
    float shape(float x) {
        switch ((int) now.driveType) {
            case 4: if (++crushCount >= crushHold) { crushCount = 0; crushHeld = std::round(x * crushSteps) / crushSteps; } return crushHeld;
            case 7: tapeLow += (curve(x) - tapeLow) * tapeCoef; return tapeLow;
            default: return curve(x);
        }
    }
    float colour(float x) {    // one sample at twice the rate
        float w = shape(x) * driveLevel;
        const float y = w - dcX + dcCoef * dcY; dcX = w; dcY = y; w = y;        // some shapes are lopsided: take the offset out
        toneLow += (w - toneLow) * toneCoef; w = toneLow * toneLowGain + (w - toneLow) * toneHighGain;
        return x + (w - x) * driveWet;
    }
    // Up to twice the rate, shape, and back down, so the new harmonics do not fold back as much. Always runs, so the delay is constant.
    float driveStage(float x) {
        up[(size_t) upAt] = x;
        float a = 0; for (int k = 0; k < kHalf; ++k) a += even[(size_t) k] * up[(size_t) ((upAt - k) & 31)];
        const float y0 = colour(2.0f * a), y1 = colour(2.0f * centre * up[(size_t) ((upAt - 15) & 31)]);
        upAt = (upAt + 1) & 31;
        down[(size_t) downAt] = y0; downAt = (downAt + 1) & 63; down[(size_t) downAt] = y1;
        float out = centre * down[(size_t) ((downAt - kMid) & 63)];
        for (int k = 0; k < kHalf; ++k) out += even[(size_t) k] * down[(size_t) ((downAt - 2 * k) & 63)];
        downAt = (downAt + 1) & 63;
        return out;
    }

    // Punch lifts (or, turned down, softens) the first few hundredths of a second and nothing else. It is timed from the
    // hit, not found by listening for one, so a long low note is not mistaken for an attack and the tail is left alone.
    float dynamics(float x) {
        if (now.punch != 0) { const float t = sinceHit - (float) kLatency * inv; if (t >= 0 && t < 0.12f) x *= 1.0f + punchAmount * std::exp(-t / 0.012f); }
        if (now.glue > 0.0005f) {
            const float over = 20.0f * std::log10(std::abs(x) + 1e-6f) - glueThreshold, goal = over > 0 ? over * 0.75f : 0;
            glueDb += (goal - glueDb) * (goal > glueDb ? glueUp : glueDown);
            x *= fromDb(-glueDb) * glueMakeUp;
        }
        return x;
    }
    static float ceiling(float x) {     // clean up to 0.8, then bends towards 0.97 and never passes it
        const float a = std::abs(x); if (a <= 0.8f) return x;
        return (x < 0 ? -1.0f : 1.0f) * (0.8f + 0.17f * std::tanh((a - 0.8f) / 0.17f));
    }

    std::array<Voice, 4> voices {}; Patch target, now; const Sample* samples[2] = { nullptr, nullptr };
    float rate = 48000, inv = 1.0f / 48000, sinceHit = 1e9f; uint32_t tick = 0; uint64_t age = 0; bool settled = false;
    float gain[6] = {}, gainStep[6] = {};
    float bodyStart = 0, bodyLowG = 1, shapeGain = 1, shapeNorm = 1, shapeMix = 0, clickTau = 0.001f, clickLowG = 1, noiseHighG = 0.1f, noiseLowG = 1;
    float sampTune[2] = { 1, 1 }, sampHighG[2] = {}, sampLowG[2] = {}, sampLen[2] = { 1, 1 }; bool sampCut[2] = {};
    Svf flt[2]; float filterG = 1, filterK = 1.4f;
    std::array<float, kHalf> even {}; float centre = 0.5f; std::array<float, 32> up {}; std::array<float, 64> down {}; int upAt = 0, downAt = 0;
    float driveGain = 1, driveNorm = 1, driveLevel = 1, driveWet = 0, crushSteps = 256, crushHeld = 0, toneCoef = 0, tapeCoef = 1, toneLowGain = 1, toneHighGain = 1, toneLow = 0, tapeLow = 0, dcCoef = 0.999f, dcX = 0, dcY = 0;
    int crushHold = 1, crushCount = 0;
    float punchAmount = 0, glueDb = 0, glueThreshold = 0, glueMakeUp = 1, glueUp = 0, glueDown = 0;
    std::array<Biquad, 3> eq {};
    Biquad layerEq[5][2]; bool layerEqOn[5][2] = {}; float layerGain[5] = { 1, 1, 1, 1, 1 }, layerNorm[5] = { 1, 1, 1, 1, 1 }, layerWet[5] = {};
};

} // namespace kickass

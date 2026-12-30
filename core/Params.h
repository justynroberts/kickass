// MIT License - Copyright (c) fintonlabs.com
// Every setting, once. The patch, the host parameters, the presets and the window are all made from this table.
// The names in the first column are the parameter IDs saved in sessions: add rows at the end of a group, never rename one,
// and only ever add to the end of a choice list.
#pragma once
#include <cmath>
#include <cstddef>

namespace kickass {

enum class Kind { Toggle, Choice, Percent, Bipolar, Db, Semi, Hz, Ms, MsLin, Deg };

//      id            name                 min     max     default  kind
#define KICKASS_PARAMS(X) \
    X(bodyOn,        "Body",               0,      1,      1,       Toggle)  \
    X(bodyLevel,     "Body level",        -24,     6,     -1.5f,     Db)      \
    X(bodyWave,      "Body wave",          0,      3,      0,       Choice)  \
    X(bodyTune,      "Body tune",          20,     160,    48,      Hz)      \
    X(bodyPitch,     "Body sweep",         0,      72,     48,      Semi)    \
    X(bodyPitchTime, "Body sweep time",    2,      600,    100,     Ms)      \
    X(bodySnap,      "Body sweep snap",    0,      1,      0.44f,   Percent) \
    X(bodyAttack,    "Body attack",        0,      30,     0,       MsLin)   \
    X(bodyHold,      "Body hold",          0,      300,    55,      MsLin)   \
    X(bodyDecay,     "Body decay",         30,     5000,   170,     Ms)      \
    X(bodyCurve,     "Body curve",         0,      1,      0.15f,   Percent) \
    X(bodyShape,     "Body shape",         0,      1,      0,       Percent) \
    X(bodySub,       "Body sub octave",    0,      1,      0,       Percent) \
    X(bodyTone,      "Body tone",          40,     20000,  20000,   Hz)      \
    X(bodyPhase,     "Body start phase",   0,      180,    0,       Deg)     \
    X(bodyPitchHang, "Body sweep hang",    0,      1,      0.3f,    Percent) \
    X(bodyDrive,     "Body drive",         0,      1,      0,       Percent) \
    X(bodyEqLow,     "Body EQ low",       -12,     12,     0,       Db)      \
    X(bodyEqHigh,    "Body EQ high",      -12,     12,     0,       Db)      \
    X(bodyPitchDraw, "Body draw pitch",    0,      1,      0,       Toggle)  \
    X(bodyAmpDraw,   "Body draw level",    0,      1,      0,       Toggle)  \
    X(clickOn,       "Click",              0,      1,      1,       Toggle)  \
    X(clickLevel,    "Click level",       -36,     6,     -13,      Db)      \
    X(clickType,     "Click type",         0,      7,      0,       Choice)  \
    X(clickTone,     "Click tone",         150,    12000,  3200,    Hz)      \
    X(clickDecay,    "Click decay",        1,      250,    2.5f,     Ms)      \
    X(clickSweep,    "Click sweep",        0,      1,      0.3f,    Percent) \
    X(clickCut,      "Click high cut",     500,    20000,  20000,   Hz)      \
    X(clickDrive,    "Click drive",        0,      1,      0,       Percent) \
    X(clickEqLow,    "Click EQ low",      -12,     12,     0,       Db)      \
    X(clickEqHigh,   "Click EQ high",     -12,     12,     0,       Db)      \
    X(noiseOn,       "Noise",              0,      1,      0,       Toggle)  \
    X(noiseLevel,    "Noise level",       -36,     6,     -18,      Db)      \
    X(noiseLow,      "Noise low cut",      20,     8000,   600,     Hz)      \
    X(noiseHigh,     "Noise high cut",     200,    18000,  7000,    Hz)      \
    X(noiseAttack,   "Noise attack",       0,      80,     0,       MsLin)   \
    X(noiseDecay,    "Noise decay",        5,      1500,   40,      Ms)      \
    X(noiseDrive,    "Noise drive",        0,      1,      0,       Percent) \
    X(noiseEqLow,    "Noise EQ low",      -12,     12,     0,       Db)      \
    X(noiseEqHigh,   "Noise EQ high",     -12,     12,     0,       Db)      \
    X(sampAOn,       "Sample A",           0,      1,      0,       Toggle)  \
    X(sampALevel,    "Sample A level",    -36,     6,     -6,       Db)      \
    X(sampATune,     "Sample A tune",     -24,     24,     0,       Semi)    \
    X(sampAStart,    "Sample A start",     0,      200,    0,       MsLin)   \
    X(sampALength,   "Sample A length",    10,     3000,   800,     Ms)      \
    X(sampALow,      "Sample A low cut",   20,     4000,   20,      Hz)      \
    X(sampAHigh,     "Sample A high cut",  200,    20000,  20000,   Hz)      \
    X(sampAInvert,   "Sample A invert",    0,      1,      0,       Toggle)  \
    X(sampADrive,    "Sample A drive",     0,      1,      0,       Percent) \
    X(sampAEqLow,    "Sample A EQ low",   -12,     12,     0,       Db)      \
    X(sampAEqHigh,   "Sample A EQ high",  -12,     12,     0,       Db)      \
    X(sampBOn,       "Sample B",           0,      1,      0,       Toggle)  \
    X(sampBLevel,    "Sample B level",    -36,     6,     -6,       Db)      \
    X(sampBTune,     "Sample B tune",     -24,     24,     0,       Semi)    \
    X(sampBStart,    "Sample B start",     0,      200,    0,       MsLin)   \
    X(sampBLength,   "Sample B length",    10,     3000,   800,     Ms)      \
    X(sampBLow,      "Sample B low cut",   20,     4000,   20,      Hz)      \
    X(sampBHigh,     "Sample B high cut",  200,    20000,  20000,   Hz)      \
    X(sampBInvert,   "Sample B invert",    0,      1,      0,       Toggle)  \
    X(sampBDrive,    "Sample B drive",     0,      1,      0,       Percent) \
    X(sampBEqLow,    "Sample B EQ low",   -12,     12,     0,       Db)      \
    X(sampBEqHigh,   "Sample B EQ high",  -12,     12,     0,       Db)      \
    X(filterType,    "Filter type",        0,      5,      0,       Choice)  \
    X(filterCutoff,  "Filter cutoff",      20,     20000,  2000,    Hz)      \
    X(filterReso,    "Filter resonance",   0,      1,      0.2f,    Percent) \
    X(filterEnv,     "Filter sweep",      -60,     60,     0,       Semi)    \
    X(filterDecay,   "Filter sweep time",  5,      2000,   120,     Ms)      \
    X(driveType,     "Drive type",         0,      7,      0,       Choice)  \
    X(drive,         "Drive",              0,      1,      0.15f,   Percent) \
    X(driveTone,     "Drive tone",        -1,      1,      0,       Bipolar) \
    X(driveMix,      "Drive mix",          0,      1,      1,       Percent) \
    X(punch,         "Punch",             -1,      1,      0,       Bipolar) \
    X(glue,          "Glue",               0,      1,      0,       Percent) \
    X(eqLow,         "EQ low",            -12,     12,     0,       Db)      \
    X(eqMid,         "EQ mid",            -12,     12,     0,       Db)      \
    X(eqMidFreq,     "EQ mid frequency",   100,    3000,   350,     Hz)      \
    X(eqHigh,        "EQ high",           -12,     12,     0,       Db)      \
    X(velocity,      "Velocity",           0,      1,      0.5f,    Percent) \
    X(keytrack,      "Key track",          0,      1,      0,       Toggle)  \
    X(gate,          "Gate",               0,      1,      0,       Toggle)  \
    X(limit,         "Limit",              0,      1,      1,       Toggle)  \
    X(output,        "Output",            -24,     6,      0,       Db)

// A drawn envelope: up to sixteen points from left (the hit) to right (the end of the body), heights from 0 to 1. Each
// point has a bend for the line that leaves it: above nothing the line gets to the next point sooner, below it later.
// Not a host parameter, as it has no fixed size: it travels in the patch and is saved with the session.
struct Curve {
    static constexpr int kMax = 16;
    int count = 0; float x[kMax] = {}, y[kMax] = {}, bend[kMax] = {};
    float at(float u) const {
        if (count < 2) return count == 1 ? y[0] : 0.0f;
        if (u <= x[0]) return y[0];
        if (u >= x[count - 1]) return y[count - 1];
        int i = 0; while (i < count - 2 && u >= x[i + 1]) ++i;
        const float width = x[i + 1] - x[i]; float w = width > 1e-6f ? (u - x[i]) / width : 1.0f;
        if (bend[i] > 0.001f) w = 1.0f - std::pow(1.0f - w, std::exp2(3.0f * bend[i])); else if (bend[i] < -0.001f) w = std::pow(w, std::exp2(-3.0f * bend[i]));
        return y[i] + (y[i + 1] - y[i]) * w;
    }
    bool operator==(const Curve& o) const { if (count != o.count) return false; for (int i = 0; i < count; ++i) if (x[i] != o.x[i] || y[i] != o.y[i] || bend[i] != o.bend[i]) return false; return true; }
    bool operator!=(const Curve& o) const { return !(*this == o); }
};

struct Patch {
#define X(id, name, lo, hi, def, kind) float id = (float) (def);
    KICKASS_PARAMS(X)
#undef X
    Curve pitchCurve, ampCurve;       // used when Draw pitch and Draw level are on
};

struct ParamInfo { const char* id; const char* name; float lo, hi, def; Kind kind; float Patch::* field; };
inline constexpr ParamInfo kParams[] = {
#define X(id, name, lo, hi, def, kind) { #id, name, (float) (lo), (float) (hi), (float) (def), Kind::kind, &Patch::id },
    KICKASS_PARAMS(X)
#undef X
};
inline constexpr int kNumParams = (int) (sizeof kParams / sizeof kParams[0]);

// Choice lists. Sessions save the position, so only ever add to the end.
inline constexpr const char* kBodyWaves[]   = { "Sine", "Triangle", "Square", "Saw" };
inline constexpr const char* kClickTypes[]  = { "Tick", "Blip", "Snap", "Knock", "Zap", "Pulse", "Metal", "Rim" };
inline constexpr const char* kFilterTypes[] = { "Off", "Low 12", "Low 24", "High 12", "Band", "Notch" };
inline constexpr const char* kDriveTypes[]  = { "Warm", "Tube", "Clip", "Fold", "Crush", "Diode", "Fuzz", "Tape" };

inline const char* const* choices(const ParamInfo& p, int& count) {
    if (p.field == &Patch::bodyWave)   { count = 4; return kBodyWaves; }
    if (p.field == &Patch::clickType)  { count = 8; return kClickTypes; }
    if (p.field == &Patch::filterType) { count = 6; return kFilterTypes; }
    if (p.field == &Patch::driveType)  { count = 8; return kDriveTypes; }
    count = 0; return nullptr;
}

} // namespace kickass

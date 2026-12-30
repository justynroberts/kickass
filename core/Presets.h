// MIT License - Copyright (c) fintonlabs.com
// The built-in samples and the presets. A preset is the default patch with some settings changed, and up to two samples.
// Add presets at the end of the list: hosts save the position. Output trims are measured, not guessed: see PresetTrims.h.
#pragma once
#include "Params.h"
#include "PresetTrims.h"
#include <vector>

namespace kickass {

// File names in assets/samples (without .flac) and the names shown. All CC0: see assets/samples/SOURCES.md.
struct SampleName { const char* id; const char* name; };
inline constexpr SampleName kSamples[] = {
    { "rusty-close", "Rusty close" }, { "rusty-overhead", "Rusty overhead" }, { "rusty-open", "Rusty open" }, { "rusty-open-room", "Rusty open room" },
    { "studio-mid", "Studio" }, { "studio-room", "Studio room" }, { "studio-lofi", "Studio lo-fi" },
    { "cajon", "Cajon" }, { "marching-beater", "Marching beater" }, { "marching-reso", "Marching skin" }, { "marching-hall", "Marching hall" },
    { "buzz", "Snare buzz" }, { "pedal", "Pedal" }, { "concert-hit", "Concert hit" }, { "concert-boom", "Concert boom" },
};
inline constexpr int kNumSamples = (int) (sizeof kSamples / sizeof kSamples[0]);

struct Preset { const char* group; const char* name; Patch patch; const char* sampleA = ""; const char* sampleB = ""; };

namespace make {
enum { Sine, Triangle, Square, Saw };
enum { Tick, Blip, Snap, Knock, Zap, Pulse, Metal, Rim };
enum { Off, Low12, Low24, High12, Band, Notch };
enum { Warm, Tube, Clip, Fold, Crush, Diode, Fuzz, Tape };

struct P {
    Preset r;
    P(const char* group, const char* name) { r.group = group; r.name = name; r.patch.drive = 0; r.patch.bodyPitchHang = 0; }
    // tune Hz, sweep semitones, sweep ms, snap, hold ms, decay ms, curve
    P& body(float tune, float sweep, float ms, float snap, float hold, float decay, float curve = 0.5f) { auto& p = r.patch; p.bodyOn = 1; p.bodyTune = tune; p.bodyPitch = sweep; p.bodyPitchTime = ms; p.bodySnap = snap; p.bodyHold = hold; p.bodyDecay = decay; p.bodyCurve = curve; return *this; }
    P& wave(int w, float shape = 0, float sub = 0, float tone = 20000) { auto& p = r.patch; p.bodyWave = (float) w; p.bodyShape = shape; p.bodySub = sub; p.bodyTone = tone; return *this; }
    P& hang(float h) { r.patch.bodyPitchHang = h; return *this; }
    P& bodyMore(float level, float attack = 0, float phase = 0) { auto& p = r.patch; p.bodyLevel = level; p.bodyAttack = attack; p.bodyPhase = phase; return *this; }
    P& noBody() { r.patch.bodyOn = 0; return *this; }
    P& click(int type, float tone, float decay, float level, float sweep = 0.3f, float cut = 20000) { auto& p = r.patch; p.clickOn = 1; p.clickType = (float) type; p.clickTone = tone; p.clickDecay = decay; p.clickLevel = level; p.clickSweep = sweep; p.clickCut = cut; return *this; }
    P& noClick() { r.patch.clickOn = 0; return *this; }
    P& noise(float low, float high, float decay, float level, float attack = 0) { auto& p = r.patch; p.noiseOn = 1; p.noiseLow = low; p.noiseHigh = high; p.noiseDecay = decay; p.noiseLevel = level; p.noiseAttack = attack; return *this; }
    P& a(const char* id, float level, float tune = 0, float length = 800, float low = 20, float high = 20000, float start = 0, bool invert = false) { auto& p = r.patch; r.sampleA = id; p.sampAOn = 1; p.sampALevel = level; p.sampATune = tune; p.sampALength = length; p.sampALow = low; p.sampAHigh = high; p.sampAStart = start; p.sampAInvert = invert; return *this; }
    P& b(const char* id, float level, float tune = 0, float length = 800, float low = 20, float high = 20000, float start = 0, bool invert = false) { auto& p = r.patch; r.sampleB = id; p.sampBOn = 1; p.sampBLevel = level; p.sampBTune = tune; p.sampBLength = length; p.sampBLow = low; p.sampBHigh = high; p.sampBStart = start; p.sampBInvert = invert; return *this; }
    P& filter(int type, float cutoff, float reso = 0.2f, float sweep = 0, float ms = 120) { auto& p = r.patch; p.filterType = (float) type; p.filterCutoff = cutoff; p.filterReso = reso; p.filterEnv = sweep; p.filterDecay = ms; return *this; }
    P& drive(int type, float amount, float tone = 0, float mix = 1) { auto& p = r.patch; p.driveType = (float) type; p.drive = amount; p.driveTone = tone; p.driveMix = mix; return *this; }
    P& dyn(float punch, float glue = 0) { r.patch.punch = punch; r.patch.glue = glue; return *this; }
    P& eq(float low, float mid, float midHz, float high) { auto& p = r.patch; p.eqLow = low; p.eqMid = mid; p.eqMidFreq = midHz; p.eqHigh = high; return *this; }
    P& keys(bool gate = true) { r.patch.keytrack = 1; r.patch.gate = gate ? 1.0f : 0.0f; return *this; }
    operator Preset() const { return r; }
};

inline std::vector<Preset> all() {
    return {
        // The first is what a new instance plays.
        // Club: the pitch hangs around 200 Hz for the first 20 ms and takes a tenth of a second to land, which is the knock.
        P("Club", "Kick Ass").body(48, 48, 100, 0.44f, 55, 170, 0.15f).hang(0.3f).click(Tick, 3200, 2.5f, -13).drive(Warm, 0.15f).dyn(0.3f),
        P("Club", "Club Tight").body(50, 30, 95, 0.13f, 30, 165, 0.25f).hang(0.33f).click(Knock, 400, 10, -14).drive(Warm, 0.2f).dyn(0.2f),
        P("Club", "Club Knock").body(55, 26, 150, 0, 60, 170, 0.15f).hang(0.25f).bodyMore(-3, 8).click(Blip, 750, 14, -5, 0.1f).noise(2500, 12000, 18, -11).drive(Warm, 0.3f),
        P("Club", "Main Room").body(46, 50, 130, 0.46f, 70, 200, 0.1f).hang(0.35f).click(Tick, 4000, 3, -10).noise(3000, 14000, 16, -16).drive(Warm, 0.35f).dyn(0.3f, 0.2f),
        P("Club", "Dark Room").body(45, 28, 110, 0, 60, 170, 0.15f).hang(0.35f).wave(Sine, 0.1f, 0, 3000).noClick().drive(Tape, 0.4f).dyn(0.2f, 0.2f),
        P("Club", "Peak Hour").body(50, 52, 110, 0.48f, 60, 180, 0.1f).hang(0.3f).click(Tick, 5000, 2, -8).noise(3000, 14000, 14, -14).drive(Clip, 0.25f).dyn(0.4f, 0.2f).eq(0, 0, 350, 2),
        P("Club", "Melodic").body(46, 40, 80, 0.4f, 50, 260, 0.3f).hang(0.2f).click(Knock, 500, 8, -14).drive(Warm, 0.1f).dyn(0.2f),
        P("Club", "Tech House").body(54, 44, 85, 0.4f, 35, 140, 0.2f).hang(0.3f).click(Snap, 4500, 5, -12).drive(Warm, 0.2f).dyn(0.4f),
        P("Club", "Minimal").body(52, 40, 70, 0.4f, 25, 110, 0.3f).hang(0.3f).click(Tick, 2500, 2, -14).dyn(0.3f),
        P("Club", "Trance").body(52, 50, 120, 0.45f, 60, 200, 0.1f).hang(0.3f).click(Tick, 4500, 3, -9).noise(4000, 16000, 20, -14).drive(Tube, 0.3f).dyn(0.4f).eq(0, 0, 350, 2),
        P("Club", "Bass House").body(50, 46, 110, 0.4f, 70, 180, 0.1f).hang(0.3f).wave(Sine, 0.35f).click(Tick, 3500, 3, -12).drive(Diode, 0.5f).eq(0, 3, 800, 1),
        P("Club", "Afro Deep").body(44, 26, 110, 0.1f, 40, 240, 0.3f).hang(0.3f).wave(Sine, 0, 0, 4000).click(Knock, 350, 14, -12).drive(Tape, 0.3f),
        P("Club", "Hard Techno").body(50, 34, 120, 0.2f, 90, 200, 0.05f).hang(0.3f).wave(Sine, 0.3f).click(Tick, 4000, 3, -10).drive(Clip, 0.5f, 0.1f).dyn(0.2f, 0.3f).eq(0, 3, 700, 0),
        P("Club", "Big Room").body(55, 44, 140, 0.4f, 90, 260, 0.1f).hang(0.35f).click(Tick, 4500, 3, -10).noise(3000, 14000, 20, -15).drive(Clip, 0.3f).dyn(0.4f, 0.3f),

        // Long, low and round: the pitch falls from a couple of hundred hertz in the first hundredth of a second, then a slow fade.
        P("Sub", "Sub Boom").body(44, 30, 12, 0, 20, 1400, 0.45f).hang(0.2f).click(Pulse, 1200, 2, -18, 0, 4000).drive(Warm, 0.15f),
        P("Sub", "Boom Short").body(46, 30, 12, 0, 15, 440, 0.45f).hang(0.2f).click(Pulse, 1200, 2, -18, 0, 4000).drive(Warm, 0.12f),
        P("Sub", "Boom Long").body(41.2f, 28, 13, 0, 60, 2800, 0.4f).hang(0.2f).click(Pulse, 1000, 2, -20, 0, 3000).drive(Warm, 0.1f),
        P("Sub", "Boom Dirty").body(44, 30, 14, 0, 40, 1100, 0.4f).hang(0.2f).wave(Sine, 0.25f).click(Tick, 2200, 4, -14).drive(Tube, 0.55f, 0.2f).eq(0, 0, 350, 3),
        P("Sub", "Boom Clipped").body(46, 32, 16, 0, 60, 900, 0.3f).hang(0.2f).click(Pulse, 900, 4, -14).drive(Clip, 0.6f, -0.2f).dyn(0.2f),
        P("Sub", "Soft Sine").body(50, 8, 40, 0.2f, 30, 700, 0.5f).bodyMore(-1.5f, 4).noClick(),
        P("Sub", "Deep Thud").body(38, 24, 60, 0, 40, 600, 0.5f).hang(0.2f).wave(Sine, 0, 0.3f).click(Knock, 400, 20, -14).eq(2, -3, 300, 0),
        P("Sub", "Octave Under").body(55, 28, 14, 0, 40, 1000, 0.4f).hang(0.2f).wave(Sine, 0.1f, 0.7f).click(Tick, 2000, 3, -16).drive(Warm, 0.2f),
        P("Sub", "Tuned Bass").body(32.7f, 28, 12, 0, 80, 2500, 0.35f).hang(0.2f).click(Tick, 1800, 3, -16).drive(Warm, 0.25f).keys(),
        P("Sub", "Tuned Fuzz Bass").body(32.7f, 28, 12, 0, 80, 2200, 0.35f).hang(0.2f).wave(Sine, 0.2f).click(Tick, 1800, 3, -16).drive(Fuzz, 0.4f, -0.3f).keys(),
        P("Sub", "Glass Boom").body(45, 30, 12, 0, 30, 1300, 0.4f).hang(0.2f).click(Metal, 2400, 30, -16, 0.2f).drive(Warm, 0.1f),

        // Fast, bright and tight: a short fall from about 170 Hz, a sharp click as loud as the drum and a little noise.
        P("Punch", "Floor Punch").body(52, 21.5f, 34, 0, 0, 330, 0.25f).hang(0.35f).wave(Sine, 0.15f).bodyMore(-5).click(Tick, 5000, 1.5f, -5).noise(1500, 8000, 12, -18).drive(Warm, 0.2f).dyn(0.8f),
        P("Punch", "Floor Long").body(50, 21.5f, 36, 0, 0, 600, 0.3f).hang(0.35f).wave(Sine, 0.15f).bodyMore(-4.5f).click(Tick, 4500, 1.5f, -6).noise(1500, 8000, 14, -19).drive(Warm, 0.2f).dyn(0.7f),
        P("Punch", "Floor Hard").body(54, 24, 34, 0, 0, 300, 0.25f).hang(0.35f).wave(Sine, 0.3f).bodyMore(-4).click(Tick, 5500, 1.5f, -3).noise(1500, 9000, 14, -15).drive(Clip, 0.3f, 0.2f).dyn(0.7f).eq(0, 2, 900, 2),
        P("Punch", "Floor Soft").body(50, 20, 40, 0, 0, 380, 0.3f).hang(0.3f).wave(Sine, 0, 0, 3000).click(Knock, 600, 10, -14).dyn(0.3f),
        P("Punch", "Chest").body(58, 22, 45, 0, 10, 240, 0.3f).hang(0.35f).click(Knock, 700, 12, -10).drive(Tube, 0.3f).dyn(0.5f).eq(1, -2, 400, 1),
        P("Punch", "Tight Tick").body(62, 22, 30, 0, 0, 140, 0.4f).hang(0.3f).click(Tick, 5000, 1.5f, -6).dyn(0.4f),
        P("Punch", "Snappy").body(55, 36, 36, 0.35f, 5, 260, 0.3f).hang(0.35f).click(Snap, 4000, 8, -10).drive(Warm, 0.3f).dyn(0.5f),
        P("Punch", "Round Square").body(48, 22, 45, 0, 20, 300, 0.35f).hang(0.3f).wave(Square, 0, 0, 900).click(Tick, 2500, 3, -12).drive(Warm, 0.2f),
        P("Punch", "Wood Block").body(60, 20, 34, 0, 5, 200, 0.4f).hang(0.3f).click(Knock, 900, 25, -6, 0.4f).dyn(0.3f),

        P("House", "House Round").body(49, 28, 95, 0.1f, 30, 170, 0.25f).hang(0.33f).click(Knock, 450, 10, -13).drive(Warm, 0.2f).dyn(0.2f),
        P("House", "Deep House").body(44, 24, 110, 0, 40, 230, 0.3f).hang(0.3f).wave(Sine, 0, 0, 2500).click(Knock, 350, 14, -14).eq(1, -2, 300, -4),
        P("House", "Garage Skip").body(56, 26, 60, 0.3f, 15, 130, 0.35f).hang(0.25f).click(Rim, 1800, 12, -12).drive(Tape, 0.4f).dyn(0.3f),
        P("House", "Disco Thump").body(52, 22, 60, 0.2f, 25, 200, 0.4f).hang(0.2f).a("rusty-close", -8, 0, 300, 20, 6000).click(Tick, 2500, 3, -16).drive(Tape, 0.3f).dyn(0.2f, 0.2f),
        P("House", "Jackin").body(51, 40, 80, 0.35f, 30, 160, 0.2f).hang(0.3f).click(Pulse, 1200, 5, -12, 0.5f).noise(1500, 9000, 18, -18).drive(Tube, 0.35f).dyn(0.35f),
        P("House", "Piano House").body(47, 44, 100, 0.4f, 40, 220, 0.2f).hang(0.3f).click(Tick, 3800, 3, -10).drive(Warm, 0.3f).dyn(0.25f, 0.2f).eq(1, 0, 350, 2),
        P("House", "Filter Thump").body(48, 28, 95, 0.1f, 30, 200, 0.25f).hang(0.3f).wave(Saw, 0, 0, 20000).click(Tick, 3000, 4, -14).filter(Low24, 180, 0.35f, 40, 90).drive(Warm, 0.3f),
        P("House", "Pedal House").body(48, 28, 95, 0.1f, 30, 190, 0.25f).hang(0.3f).noClick().a("pedal", -4, 0, 200, 400, 20000).drive(Warm, 0.2f).dyn(0.2f),

        P("Techno", "Techno Thud").body(46, 44, 100, 0.4f, 55, 160, 0.15f).hang(0.3f).click(Tick, 2000, 3, -16).drive(Warm, 0.4f).dyn(0.2f, 0.4f).eq(2, 0, 350, 0),
        P("Techno", "Rumble").body(45, 30, 105, 0.15f, 50, 160, 0.15f).hang(0.33f).click(Tick, 2000, 3, -17).noise(20, 220, 800, -6, 80).drive(Tape, 0.5f).dyn(0, 0.5f).eq(2, -2, 400, -2),
        P("Techno", "Warehouse").body(47, 44, 105, 0.4f, 50, 170, 0.15f).hang(0.3f).click(Tick, 2400, 3, -14).b("studio-room", -10, -3, 700, 120, 9000).drive(Tube, 0.45f).dyn(0.2f, 0.4f),
        P("Techno", "Industrial").body(50, 30, 110, 0.15f, 50, 180, 0.1f).hang(0.3f).wave(Square, 0.3f, 0, 2500).click(Metal, 1800, 40, -12, 0.5f).noise(2000, 12000, 60, -18).drive(Diode, 0.6f, 0.2f).dyn(0.3f, 0.3f),
        P("Techno", "Dub Chamber").body(44, 26, 110, 0.05f, 40, 260, 0.3f).hang(0.3f).click(Knock, 450, 20, -12).b("marching-hall", -12, -5, 1500, 80, 5000).filter(Low12, 3000, 0.1f).dyn(0, 0.3f),
        P("Techno", "Acid Kick").body(50, 28, 100, 0.1f, 40, 200, 0.2f).hang(0.3f).wave(Saw, 0.2f).click(Tick, 3000, 3, -14).filter(Low24, 120, 0.7f, 48, 140).drive(Fuzz, 0.3f),
        P("Techno", "Hypnotic").body(48, 26, 90, 0, 40, 140, 0.2f).hang(0.4f).click(Blip, 1400, 8, -14, 0.5f).drive(Warm, 0.35f).dyn(0.3f, 0.3f),
        P("Techno", "Peak Time").body(51, 50, 110, 0.46f, 55, 190, 0.1f).hang(0.3f).wave(Sine, 0.2f).click(Tick, 4500, 2.5f, -9).noise(1200, 9000, 16, -18).drive(Clip, 0.45f, 0.1f).dyn(0.4f, 0.3f).eq(1, 0, 350, 2),
        P("Techno", "Broken Speaker").body(48, 28, 100, 0.1f, 50, 190, 0.15f).hang(0.3f).click(Tick, 2000, 4, -14).drive(Fold, 0.45f, -0.3f).dyn(0.1f, 0.3f),

        // Held loud and clipped flat, with the pitch coming down slowly through the mids.
        P("Hard", "Hard Dance").body(52, 26, 130, 0, 130, 200, 0.15f).hang(0.25f).wave(Sine, 0.6f).click(Tick, 4000, 3, -10).drive(Clip, 0.85f, 0.1f).eq(0, 5, 900, 1),
        P("Hard", "Bite").body(52, 26, 120, 0, 110, 190, 0.15f).hang(0.25f).wave(Triangle, 0.5f).click(Snap, 5000, 6, -10).drive(Fold, 0.6f, 0.2f).eq(0, 4, 1200, 2),
        P("Hard", "Raw Tail").body(48, 28, 150, 0, 200, 500, 0.2f).hang(0.25f).wave(Sine, 0.7f).click(Tick, 3500, 3, -10).drive(Fuzz, 0.7f, 0.1f).filter(Low24, 6000, 0.3f, -12, 400).eq(0, 4, 800, 0),
        P("Hard", "Screech").body(52, 50, 110, 0.3f, 60, 600, 0.35f).wave(Saw, 0.5f).click(Zap, 800, 40, -12, 0.8f).filter(Band, 900, 0.45f, 30, 250).drive(Diode, 0.8f, 0.3f).dyn(0, 0.6f),
        P("Hard", "Hard Punch").body(54, 26, 110, 0, 70, 240, 0.1f).hang(0.25f).wave(Sine, 0.2f).click(Tick, 5000, 2, -8).drive(Clip, 0.4f).dyn(0.5f).eq(1, 3, 1000, 2),
        P("Hard", "Up Tempo").body(60, 28, 90, 0, 70, 140, 0.15f).hang(0.25f).wave(Square, 0.4f, 0, 5000).click(Tick, 5000, 2, -8).drive(Clip, 0.9f, 0.2f).eq(0, 4, 1500, 2),

        P("Trap", "Trap Long").body(41.2f, 30, 12, 0, 80, 2600, 0.35f).hang(0.2f).click(Tick, 2500, 2, -10).drive(Warm, 0.3f),
        P("Trap", "Trap Distorted").body(43.6f, 30, 13, 0, 80, 1800, 0.35f).hang(0.2f).wave(Sine, 0.2f).click(Tick, 2500, 2, -10).drive(Clip, 0.6f, -0.1f),
        P("Trap", "Trap Punch").body(49, 34, 22, 0, 30, 700, 0.45f).hang(0.3f).click(Snap, 3500, 6, -10).drive(Tube, 0.4f).dyn(0.4f),
        P("Trap", "Drill Slide").body(36.7f, 28, 13, 0, 120, 3200, 0.3f).hang(0.2f).click(Tick, 2200, 2, -11).drive(Tape, 0.5f).keys(),
        P("Trap", "Speaker Blow").body(43.6f, 30, 14, 0, 100, 2000, 0.35f).hang(0.2f).wave(Sine, 0.3f, 0.2f).click(Pulse, 700, 5, -12).drive(Diode, 0.7f, -0.3f).eq(2, 0, 350, -2),
        P("Trap", "Cloud").body(38.9f, 8, 30, 0.3f, 150, 3500, 0.25f).bodyMore(-1.5f, 3).noClick().noise(300, 3000, 300, -24, 20).drive(Tape, 0.4f, -0.4f),

        P("Breaks", "Tight Break").body(58, 24, 40, 0.2f, 10, 130, 0.5f).hang(0.25f).click(Snap, 5000, 5, -10).dyn(0.5f),
        P("Breaks", "Neuro").body(55, 40, 60, 0.4f, 20, 170, 0.3f).hang(0.3f).wave(Sine, 0.3f).click(Tick, 4500, 3, -10).drive(Fold, 0.3f, 0.3f).dyn(0.4f).eq(1, 0, 350, 4),
        P("Breaks", "Jungle Weight").body(50, 24, 50, 0.2f, 30, 360, 0.5f).hang(0.25f).a("rusty-close", -6, -2, 250, 60, 8000).click(Tick, 3000, 3, -14).drive(Tape, 0.5f).dyn(0.3f, 0.3f),
        P("Breaks", "Dusty Break").body(54, 20, 40, 0.2f, 20, 220, 0.6f).hang(0.2f).a("studio-lofi", -4, 0, 400, 40, 7000).noClick().drive(Tape, 0.6f, -0.2f).dyn(0.3f, 0.4f),
        P("Breaks", "Half Time").body(46, 30, 70, 0.3f, 40, 440, 0.45f).hang(0.3f).click(Rim, 2200, 14, -12).noise(600, 5000, 40, -20).drive(Tube, 0.4f).dyn(0.4f, 0.2f),

        P("Electro", "Electro Zap").body(50, 60, 80, 0.3f, 20, 300, 0.6f).click(Zap, 600, 30, -12, 0.9f).drive(Warm, 0.2f),
        P("Electro", "Laser").body(60, 72, 150, 0.2f, 20, 350, 0.5f).wave(Triangle).click(Zap, 1500, 60, -10, 1.0f).filter(High12, 60, 0.3f),
        P("Electro", "Synth Tom").body(90, 14, 120, 0.2f, 30, 420, 0.5f).wave(Triangle, 0.1f).click(Tick, 2500, 3, -16).noise(1500, 6000, 30, -22),
        P("Electro", "Bleep").body(55, 36, 40, 0.4f, 20, 240, 0.6f).click(Blip, 1800, 14, -8, 0.7f).dyn(0.3f),
        P("Electro", "Robot").body(52, 30, 50, 0.4f, 25, 300, 0.6f).wave(Square, 0, 0, 1800).click(Pulse, 440, 20, -12, 0.6f).drive(Crush, 0.3f),
        P("Electro", "Resonant").body(50, 30, 50, 0.4f, 25, 340, 0.55f).wave(Saw).click(Tick, 3000, 3, -14).filter(Low12, 150, 0.85f, 36, 200),
        P("Electro", "Metal Hit").body(55, 26, 35, 0.4f, 20, 260, 0.6f).click(Metal, 900, 90, -8, 0.3f).drive(Tube, 0.3f),

        P("Lo-fi", "Crunch").body(50, 24, 50, 0.2f, 25, 320, 0.5f).hang(0.25f).click(Tick, 2500, 4, -12).drive(Crush, 0.5f).eq(0, 0, 350, -3),
        P("Lo-fi", "Eight Bit").body(60, 36, 60, 0.3f, 20, 220, 0.6f).wave(Square).click(Pulse, 600, 10, -12, 0.8f).drive(Crush, 0.75f),
        P("Lo-fi", "Tape Thump").body(48, 24, 80, 0.1f, 30, 300, 0.4f).hang(0.3f).wave(Sine, 0, 0, 1500).click(Knock, 400, 14, -12).noise(400, 4000, 250, -30, 10).drive(Tape, 0.7f, -0.4f).dyn(0, 0.4f),
        P("Lo-fi", "Cassette").body(52, 18, 40, 0.3f, 25, 280, 0.55f).a("studio-lofi", -6, -2, 350, 60, 4000).noClick().drive(Tape, 0.8f, -0.5f).filter(Low12, 3500, 0.1f).dyn(0, 0.5f),
        P("Lo-fi", "Radio").body(55, 24, 40, 0.4f, 20, 240, 0.6f).bodyMore(6).click(Tick, 2500, 4, -2).filter(Band, 700, 0.3f).drive(Diode, 0.5f).dyn(0, 0.5f),
        P("Lo-fi", "Boxy").body(62, 16, 30, 0.3f, 20, 200, 0.6f).a("cajon", -4, 0, 300).noClick().drive(Tape, 0.4f).eq(-2, 4, 450, -2),

        // Mostly the recorded drums, with the body filling in underneath.
        P("Acoustic", "Rusty Kit").noBody().noClick().a("rusty-close", 3, 0, 900).b("rusty-overhead", -5, 0, 1200).dyn(0.2f, 0.4f),
        P("Acoustic", "Rusty Open").noBody().noClick().a("rusty-open", 3, 0, 1500).b("rusty-open-room", -5, 0, 2000).dyn(0, 0.4f),
        P("Acoustic", "Club Kit").noBody().noClick().a("studio-mid", 0, 0, 1200).b("studio-room", -8, 0, 1800).dyn(0.2f, 0.2f),
        P("Acoustic", "Rock Buzz").body(55, 14, 30, 0.3f, 20, 220, 0.6f).bodyMore(-8).noClick().a("buzz", 0, 0, 900).b("rusty-overhead", -8, 0, 1000).drive(Tube, 0.3f).dyn(0.3f, 0.3f),
        P("Acoustic", "Tight Studio").body(58, 16, 28, 0.3f, 15, 180, 0.6f).bodyMore(-4).noClick().a("rusty-close", 5, 0, 220, 30, 12000).dyn(0.4f, 0.3f),
        P("Acoustic", "Cajon Pop").body(60, 14, 30, 0.3f, 15, 200, 0.6f).bodyMore(-6).noClick().a("cajon", 0, 0, 500).dyn(0.3f),
        P("Acoustic", "Marching").noBody().noClick().a("marching-beater", 3, 0, 900).b("marching-reso", -1, 0, 1200).dyn(0, 0.4f),
        P("Acoustic", "Parade Ground").noBody().noClick().a("marching-beater", 3, 0, 900).b("marching-hall", -3, 0, 2500).dyn(0, 0.5f),
        P("Acoustic", "Concert Hall").noBody().noClick().a("concert-hit", 0, 0, 2500).b("concert-boom", -6, 0, 2500),
        P("Acoustic", "Timpani Low").noBody().noClick().a("concert-boom", 3, -5, 2500).dyn(0, 0.3f).eq(2, 0, 350, -2),
        P("Acoustic", "Jazz Feather").noBody().noClick().a("studio-mid", 2, 2, 600, 20, 6000).b("studio-room", -5, 2, 900).dyn(0, 0.3f),
        P("Acoustic", "Vintage Kit").noBody().noClick().a("studio-lofi", 0, 0, 800).b("rusty-overhead", -12, 0, 800, 200).drive(Tape, 0.5f, -0.2f).dyn(0.1f, 0.4f),

        // A synthesised low end with a recorded top, or the other way round.
        P("Layered", "Sub And Skin").body(46, 16, 35, 0.4f, 40, 600, 0.45f).noClick().a("rusty-close", -6, 0, 250, 150, 20000).drive(Warm, 0.2f),
        P("Layered", "Stadium").body(47, 44, 110, 0.4f, 50, 300, 0.25f).hang(0.3f).click(Tick, 3000, 3, -14).a("concert-boom", -10, 0, 2000, 60, 6000).b("marching-hall", -12, 0, 2500, 150, 9000).drive(Warm, 0.3f).dyn(0.2f, 0.4f),
        P("Layered", "Marching Sub").body(44, 14, 30, 0.4f, 60, 900, 0.4f).noClick().a("marching-beater", -4, 0, 400, 120, 20000).drive(Warm, 0.2f),
        P("Layered", "Room Service").body(50, 44, 100, 0.4f, 40, 190, 0.2f).hang(0.3f).click(Tick, 3200, 3, -12).b("rusty-open-room", -12, 0, 900, 200, 10000).drive(Warm, 0.25f).dyn(0.2f, 0.3f),
        P("Layered", "Pedal Sub").body(42, 12, 28, 0.5f, 80, 1500, 0.35f).noClick().a("pedal", -6, 0, 150, 600, 20000).drive(Warm, 0.2f),
        P("Layered", "Buzz Boom").body(44, 14, 28, 0.5f, 60, 1200, 0.35f).noClick().a("buzz", -8, 0, 700, 300, 12000).drive(Tube, 0.4f),
        P("Layered", "Skin On Synth").body(52, 28, 90, 0.1f, 30, 200, 0.25f).hang(0.3f).noClick().a("marching-reso", -8, 3, 200, 200, 14000).noise(900, 7000, 22, -22).drive(Warm, 0.3f).dyn(0.3f),
        P("Layered", "Pitched Down Kit").body(40, 10, 30, 0.3f, 60, 800, 0.4f).bodyMore(-6).noClick().a("rusty-open", 0, -12, 1500, 20, 5000).drive(Tape, 0.5f).dyn(0, 0.3f),
        P("Layered", "Reverse Polarity").body(50, 28, 90, 0.1f, 30, 220, 0.25f).hang(0.3f).click(Tick, 3000, 3, -14).a("studio-mid", -6, 0, 300, 100, 20000, 0, true).drive(Warm, 0.2f),
        P("Layered", "Late Room").body(49, 44, 100, 0.4f, 40, 180, 0.2f).hang(0.3f).click(Tick, 3000, 3, -12).b("studio-room", -8, 0, 1200, 300, 8000, 30).dyn(0.3f, 0.3f),
        P("Layered", "Cajon Sub").body(43, 12, 30, 0.4f, 60, 1000, 0.4f).noClick().a("cajon", -4, 0, 300, 200, 20000).drive(Warm, 0.2f),
        P("Layered", "Everything").body(48, 44, 100, 0.4f, 45, 240, 0.2f).hang(0.3f).wave(Sine, 0.2f).click(Tick, 3500, 3, -12).noise(1000, 8000, 25, -22).a("rusty-close", -8, 0, 300, 100, 20000).b("studio-room", -14, 0, 1000, 200, 9000).drive(Tube, 0.35f).dyn(0.3f, 0.3f).eq(1, -1, 400, 1),
    };
}
} // namespace make

inline const std::vector<Preset>& presets() {
    static const std::vector<Preset> list = [] { auto v = make::all(); for (size_t i = 0; i < v.size(); ++i) v[i].patch.output = i < (size_t) kNumTrims ? kTrims[i] : 0.0f; return v; }();
    return list;
}

} // namespace kickass

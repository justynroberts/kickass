// MIT License - Copyright (c) fintonlabs.com
// Drives the real processor and window without a DAW, with the real samples.
//   <program> --snapshots <folder>   pictures of the window in several states and sizes
//   <program> --trims <file>         measures every preset and writes core/PresetTrims.h (then build again)
//   <program> --render <folder>      every preset as a WAV file, to listen to
#include "Editor.h"
#include <cstdio>
using namespace kickass;
static int checks = 0, failures = 0;
static void check(bool ok, const char* what) { ++checks; if (!ok) ++failures; std::printf("%s %s\n", ok ? "ok:  " : "FAIL:", what); }

static std::vector<float> render(KickAssProcessor& p, int blocks = 60, bool note = true, float velocity = 100.0f / 127.0f) {
    p.setRateAndBufferSizeDetails(48000, 512); p.prepareToPlay(48000, 512); juce::AudioBuffer<float> b(2, 512); std::vector<float> out;
    for (int i = 0; i < blocks; ++i) {
        juce::MidiBuffer m; if (i == 0 && note) m.addEvent(juce::MidiMessage::noteOn(1, 36, velocity), 100);
        b.clear(); p.processBlock(b, m); out.insert(out.end(), b.getReadPointer(0), b.getReadPointer(0) + 512);
    }
    return out;
}
static float peak(const std::vector<float>& v) { float p = 0; for (float x : v) p = std::isfinite(x) ? juce::jmax(p, std::abs(x)) : 99; return p; }
static double loudest50ms(const std::vector<float>& s) {
    const size_t w = 2400; double a = 0, best = 0;
    for (size_t i = 0; i < s.size(); ++i) { a += (double) s[i] * s[i]; if (i >= w) a -= (double) s[i - w] * s[i - w]; best = std::max(best, a); }
    return 10 * std::log10(best / (double) w + 1e-12);
}
static void snapshot(juce::AudioProcessorEditor& e, const juce::File& f) {
    f.deleteFile(); juce::FileOutputStream out(f); juce::PNGImageFormat().writeImageToStream(e.createComponentSnapshot(e.getLocalBounds(), true, e.getWidth() > 1500 ? 1.0f : 2.0f), out);
}
static juce::File writeWav(const juce::File& f, const std::vector<float>& data, double rate = 48000) {
    f.deleteFile(); juce::WavAudioFormat wav; auto stream = std::make_unique<juce::FileOutputStream>(f);
    if (auto w = std::unique_ptr<juce::AudioFormatWriter>(wav.createWriterFor(stream.get(), rate, 1, 24, {}, 0))) { stream.release(); const float* d = data.data(); w->writeFromFloatArrays(&d, 1, (int) data.size()); }
    return f;
}

int main(int argc, char** argv) {
    juce::ScopedJuceInitialiser_GUI init;
    const juce::String mode = argc > 2 ? argv[1] : ""; const auto dir = juce::File::getCurrentWorkingDirectory().getChildFile(argc > 2 ? argv[2] : ".");

    if (mode == "--snapshots") {
        dir.createDirectory(); KickAssProcessor p;
        auto shot = [&](const char* name, int w) { p.editorWidth = w; std::unique_ptr<juce::AudioProcessorEditor> e(p.createEditor()); snapshot(*e, dir.getChildFile(juce::String(name) + ".png")); };
        shot("default", 1312); shot("smallest", 920); shot("largest", 1968);
        p.setValue("bodyPitchDraw", 1); p.setValue("bodyAmpDraw", 1); p.setValue("bodyDrive", 0.4f); shot("drawn", 1312); p.loadPreset(0);
        for (int i = 0; i < p.getNumPrograms(); ++i) { const juce::String n = p.getProgramName(i); if (n == "Everything") { p.loadPreset(i); shot("everything", 1312); } if (n == "Sub Boom") { p.loadPreset(i); shot("sub-boom", 1312); } if (n == "Acid Kick") { p.loadPreset(i); shot("acid", 1312); } if (n == "Concert Hall") { p.loadPreset(i); shot("samples-only", 1312); } }
        const auto bad = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("a-file-with-quite-a-long-name-that-is-not-sound.wav"); bad.replaceWithText("not sound");
        p.setValue("sampAOn", 1); p.setSample(0, "file:" + bad.getFullPathName()); shot("refused-file", 1312); bad.deleteFile();
        return 0;
    }
    if (mode == "--trims" || mode == "--render") {
        KickAssProcessor p; juce::String text = "// MIT License - Copyright (c) fintonlabs.com\n// Written by `kickass_plugin_tests --trims core/PresetTrims.h`. Do not edit by hand.\n// Each preset's output, measured on the hardest hit: turned down until the loudest 50 ms sits at -4.5 dB, and never turned up,\n// so with Limit on no preset can pass full scale.\n#pragma once\nnamespace kickass {\ninline constexpr float kTrims[] = {\n";
        if (mode == "--render") dir.createDirectory();
        for (int i = 0; i < p.getNumPrograms(); ++i) {
            p.loadPreset(i);
            if (mode == "--render") { auto s = render(p, 400); s.resize((size_t) juce::jlimit(24000, 192000, (int) (hitSeconds(p.patch(), p.sample(0).get(), p.sample(1).get()) * 48000) + 9600)); writeWav(dir.getChildFile(juce::String(i + 1).paddedLeft('0', 2) + " " + p.getProgramName(i) + ".wav"), s); continue; }
            p.setValue("output", 0); const auto s = render(p, 300, true, 1.0f); const double loud = loudest50ms(s), pk = 20 * std::log10(peak(s) + 1e-9);
            const double trim = juce::jlimit(-24.0, 0.0, std::min(-4.5 - loud, -0.2 - pk));
            std::printf("%-22s loudest %6.1f dB  peak %6.1f dB  trim %+5.1f\n", p.getProgramName(i).toRawUTF8(), loud, pk, trim);
            text << "    " << juce::String(trim, 1) << "f,   // " << p.getProgramName(i) << "\n";
        }
        if (mode == "--trims") { text << "};\ninline constexpr int kNumTrims = " << p.getNumPrograms() << ";\n}\n"; dir.replaceWithText(text, false, false, "\n"); }
        return 0;
    }

    KickAssProcessor p; bool sane = true; double quiet = 1e9, loud = -1e9; juce::String odd;
    for (int i = 0; i < p.getNumPrograms(); ++i) { p.loadPreset(i); const auto s = render(p, 300, true, 1.0f); const float v = peak(s); const double db = loudest50ms(s);
        if (!(v > .05f && v < .98f)) { sane = false; odd << " " << p.getProgramName(i) << "(" << v << ")"; } quiet = std::min(quiet, db); loud = std::max(loud, db); }
    check(sane, "every preset makes sound and stays below clipping on the hardest hit"); if (odd.isNotEmpty()) std::printf("      %s\n", odd.toRawUTF8());
    std::printf("      %d presets, loudest 50 ms from %.1f to %.1f dB\n", p.getNumPrograms(), quiet, loud);
    check(loud - quiet < 6.0 && loud < -4.0, "and they sit within 6 dB of each other, the loudest at about -4.5 dB");
    check(p.getLatencySamples() == kLatency, "the delay through the drive stage is reported to the host");

    p.loadPreset(20); p.setValue("bodyTune", 61.5f); p.setValue("bodyPitchHang", 0.62f);
    Curve drawn; drawn.count = 3; drawn.x[1] = 0.2f; drawn.x[2] = 1; drawn.y[0] = 1; drawn.y[1] = 0.35f; drawn.bend[0] = 0.4f; p.setCurve(0, drawn); p.setValue("bodyPitchDraw", 1); p.setValue("clickDrive", 0.5f);
    juce::MemoryBlock saved; p.getStateInformation(saved);
    KickAssProcessor q; q.setStateInformation(saved.getData(), (int) saved.getSize());
    check(q.getCurrentProgram() == 20 && std::abs(q.value("bodyTune") - 61.5f) < 1e-3f && std::abs(q.value("bodyPitchHang") - 0.62f) < 1e-3f, "a saved session restores the settings");
    check(q.curve(0) == drawn && q.value("bodyPitchDraw") > 0.5f && q.curve(1).count == 0, "and a drawn envelope, point for point");
    check(render(p) == render(q), "and sounds exactly the same");
    q.setCurrentProgram(20); check(std::abs(q.value("bodyTune") - 61.5f) < 1e-3f, "a host repeating the current program changes nothing");
    const char junk[] = "not a session"; q.setStateInformation(junk, sizeof junk); check(std::abs(q.value("bodyTune") - 61.5f) < 1e-3f, "damaged state is ignored");

    { // A sound of the user's own: loaded, refused with a reason when it is not sound, and kept in the session when the file goes.
      const auto tmp = juce::File::getSpecialLocation(juce::File::tempDirectory); std::vector<float> tone(12000); for (size_t i = 0; i < tone.size(); ++i) tone[i] = 0.9f * std::sin((float) i * 0.05f) * std::exp(-(float) i / 3000.0f);
      const auto good = writeWav(tmp.getChildFile("kickass-test-own.wav"), tone), bad = tmp.getChildFile("kickass-test-bad.wav"); bad.replaceWithText("this is not sound");
      KickAssProcessor a; for (const auto& k : kParams) if (juce::String(k.id).endsWith("On")) a.setValue(k.id, 0); a.setValue("sampAOn", 1); a.setValue("sampALevel", 0); a.setValue("drive", 0);
      const auto builtIn = render(a);
      check(a.setSample(0, "file:" + good.getFullPathName()) && a.sample(0)->name == "kickass-test-own" && a.sampleNote(0).isEmpty(), "a WAV file of the user's own loads into a slot");
      const auto own = render(a); check(peak(own) > 0.3f && own != builtIn, "and is what plays");
      check(!a.setSample(0, "file:" + bad.getFullPathName()) && a.sampleNote(0).contains("not an audio file") && render(a) == own, "a file that is not sound is refused, says why, and changes nothing");
      check(!a.setSample(0, "file:/nowhere/at/all.wav") && a.sampleNote(0).contains("missing"), "and so is a file that is not there");
      juce::MemoryBlock state; a.getStateInformation(state); good.deleteFile(); bad.deleteFile();
      KickAssProcessor b; b.setStateInformation(state.getData(), (int) state.getSize());
      check(b.sample(0) != nullptr && b.sample(0)->name == "kickass-test-own" && render(b) == own, "the session keeps the sound, so it plays exactly the same after the file is deleted");
      juce::MemoryBlock again; b.getStateInformation(again); KickAssProcessor c; c.setStateInformation(again.getData(), (int) again.getSize()); check(render(c) == render(b), "and exactly the same after being saved a second time");
      a.setSample(0, {}); check(peak(render(a)) < 1e-4f, "None empties the slot"); }

    { KickAssProcessor a, first; first.loadPreset(0); check(render(a) == render(first) && a.value("punch") > 0.1f, "a new instance plays the first preset");
      check(peak(render(a, 20, false)) < 1e-6f, "it is silent until played");
      KickAssProcessor b; b.setRateAndBufferSizeDetails(48000, 512); b.prepareToPlay(48000, 512); b.audition(); juce::AudioBuffer<float> buf(2, 512); juce::MidiBuffer none; b.processBlock(buf, none); check(buf.getMagnitude(0, 512) > 0.05f, "Play sounds the kick without a key"); }

    { KickAssProcessor a; a.loadPreset(0); a.setRateAndBufferSizeDetails(48000, 512); a.prepareToPlay(48000, 512); juce::String why; const auto f = a.exportWav(why); juce::WavAudioFormat wav;
      std::unique_ptr<juce::AudioFormatReader> r(f.existsAsFile() ? wav.createReaderFor(f.createInputStream().release(), true) : nullptr); float top = 0;
      if (r != nullptr) { juce::AudioBuffer<float> b(1, (int) r->lengthInSamples); r->read(&b, 0, b.getNumSamples(), 0, true, false); top = b.getMagnitude(0, b.getNumSamples()); }
      check(r != nullptr && why.isEmpty() && r->sampleRate == 48000 && r->lengthInSamples > 7200 && r->lengthInSamples < 14400 && top > 0.5f && top < 1.0f, "the kick comes out as a WAV file: the right length, at the session's rate, below full scale");
      std::printf("      %s\n", f.getFullPathName().toRawUTF8());
      const auto again = a.exportWav(why); a.setValue("bodyTune", 60.0f); const auto other = a.exportWav(why);
      check(again == f && other != f && other.existsAsFile(), "the same kick is the same file, and a changed kick is a new one, so nothing a project uses is written over");
      a.setValue("bodyOn", 0); a.setValue("clickOn", 0); check(!a.exportWav(why).existsAsFile() && why.isNotEmpty(), "a silent kick is not exported, and says why");
      r.reset(); f.deleteFile(); other.deleteFile(); if (f.getParentDirectory().getNumberOfChildFiles(juce::File::findFilesAndDirectories) == 0) f.getParentDirectory().deleteFile(); }

    p.loadPreset(0);
    std::unique_ptr<KickAssEditor> e(static_cast<KickAssEditor*>(p.createEditor())); auto& c = e->content;
    c.knob("bodyTune")->setValue(80.0, juce::sendNotificationSync); check(std::abs(p.value("bodyTune") - 80.0f) < 0.05f, "a knob in the window moves its parameter");
    c.knob("clickType")->setValue(5.0, juce::sendNotificationSync); check(std::abs(p.value("clickType") - 5.0f) < 1e-3f && c.knob("clickType")->getTextFromValue(5.0) == "Pulse", "a type knob steps through its names");
    c.toggle("noiseOn")->setToggleState(true, juce::sendNotificationSync); check(p.value("noiseOn") > 0.5f, "a switch turns its layer on");
    c.next.onClick(); check(p.getCurrentProgram() == 1 && c.preset.getSelectedId() == 2, "the arrow loads the next preset and the menu shows it");
    check(c.display.peak > 0.3f && c.display.seconds > 0.15f && c.display.seconds < 0.5f, "the display draws the kick that is loaded, at its own length");
    c.chooseSample(1, 10 + 7); check(p.sample(1) != nullptr && p.sample(1)->ref == "builtin:cajon" && c.sampleBox[1].getSelectedId() == 17, "a sample chosen in the window is the one loaded");
    { p.loadPreset(0); c.refresh(); const auto knobs = render(p);
      c.toggle("bodyPitchDraw")->setToggleState(true, juce::sendNotificationSync); c.toggle("bodyAmpDraw")->setToggleState(true, juce::sendNotificationSync); c.refresh();
      check(p.curve(0).count > 4 && p.curve(1).count > 4 && c.display.drawing(0) && c.display.drawing(1), "switching Draw on gives the envelope points, taken from the knobs");
      const auto first = c.display.spot(0, 0), last = c.display.spot(1, p.curve(1).count - 1);
      check(c.display.pitchArea().expanded(2).contains(first) && c.display.waveArea().expanded(2).contains(last) && c.knob("bodySnap")->getAlpha() < 0.5f, "the points are on the graphs, and the knobs they replace are faded");
      auto moved = p.curve(1); moved.y[1] = 0.4f; c.display.onCurve(1, moved); check(p.curve(1) == moved && render(p) != knobs, "moving a point changes the kick");
      p.loadPreset(3); c.refresh(); check(p.curve(0).count == 0 && p.value("bodyPitchDraw") < 0.5f && !c.display.drawing(0), "another preset goes back to its own envelope"); p.loadPreset(1); c.refresh(); }
    { const auto before = p.patch(); p.vary(0.05f, 42); const auto after = p.patch(); int moved = 0; bool kept = true;
      for (const auto& k : kParams) { const bool same = before.*k.field == after.*k.field; if (!same) ++moved; if (k.kind == Kind::Toggle || k.kind == Kind::Choice || juce::String(k.id).startsWith("samp") || juce::String(k.id) == "output") kept = kept && same; }
      check(moved > 8 && kept, "Vary nudges the settings in use and leaves switches, types, the output and unused layers alone"); }
    bool named = true; for (auto* child : c.getChildren()) named = named && child->getTitle().isNotEmpty() && child->getWantsKeyboardFocus(); check(named && c.getNumChildComponents() > 70, "every control has a name and can be reached by keyboard");
    e->setSize(920, 452); e.reset(); e.reset(static_cast<KickAssEditor*>(p.createEditor())); check(e->getWidth() == 920, "the window opens at the size it was left");
    std::printf("%d checks, %d failed\n", checks, failures); return failures != 0;
}

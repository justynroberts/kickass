// MIT License - Copyright (c) fintonlabs.com
#include "Processor.h"
#include "Editor.h"
#include "BinaryData.h"
using namespace kickass;

namespace {
juce::String textFor(Kind kind, float v) {
    using juce::String;
    switch (kind) {
        case Kind::Percent: return String(juce::roundToInt(v * 100)) + "%";
        case Kind::Bipolar: { const int n = juce::roundToInt(v * 100); return (n > 0 ? "+" : "") + String(n) + "%"; }
        case Kind::Db:      return (v > 0.04f ? "+" : "") + String(std::abs(v) < 0.05f ? 0.0f : v, 1) + " dB";
        case Kind::Semi:    return String(v, 1) + " st";
        case Kind::Hz:      return v >= 1000 ? String(v / 1000, v >= 10000 ? 1 : 2) + " kHz" : String(v, v < 100 ? 1 : 0) + " Hz";
        case Kind::Ms: case Kind::MsLin: return v >= 1000 ? String(v / 1000, 2) + " s" : String(v, v < 10 ? 1 : 0) + " ms";
        case Kind::Deg:     return String(juce::roundToInt(v)) + juce::String::fromUTF8("\xc2\xb0");
        case Kind::Toggle: case Kind::Choice: break;
    }
    return String(v);
}
float valueFor(Kind kind, const juce::String& text) {
    const auto t = text.trim().toLowerCase(); float v = t.getFloatValue();
    if (kind == Kind::Percent || kind == Kind::Bipolar) return v / 100.0f;
    if (kind == Kind::Hz && t.contains("k")) return v * 1000.0f;
    if ((kind == Kind::Ms || kind == Kind::MsLin) && t.endsWith("s") && !t.endsWith("ms")) return v * 1000.0f;
    return v;
}
}

// A host can hand a switch any value between off and on. It then reports on or off, not the value it was handed,
// or a session restored from it looks different from the one that was saved.
struct Switch : juce::AudioParameterBool {
    using juce::AudioParameterBool::AudioParameterBool;
    float getValue() const override { return get() ? 1.0f : 0.0f; }
};

// Parameter IDs are for ever: sessions and automation are saved by them. They come from the table in core/Params.h.
juce::AudioProcessorValueTreeState::ParameterLayout KickAssProcessor::layout() {
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout out;
    for (const auto& p : kParams) {
        const ParameterID id { p.id, 1 };
        if (p.kind == Kind::Toggle) { out.add(std::make_unique<Switch>(id, p.name, p.def > 0.5f)); continue; }
        if (p.kind == Kind::Choice) { int n = 0; const auto* names = choices(p, n); StringArray list; for (int i = 0; i < n; ++i) list.add(names[i]); out.add(std::make_unique<AudioParameterChoice>(id, p.name, list, (int) p.def)); continue; }
        NormalisableRange<float> range(p.lo, p.hi);
        if (p.kind == Kind::Hz || p.kind == Kind::Ms)       // equal steps of pitch or of ratio along the knob
            range = { p.lo, p.hi, [](float a, float b, float t) { return a * std::pow(b / a, t); }, [](float a, float b, float v) { return std::log(v / a) / std::log(b / a); },
                      [](float a, float b, float v) { return jlimit(a, b, v); } };
        else if (p.kind == Kind::MsLin) range.setSkewForCentre(p.lo + (p.hi - p.lo) * 0.2f);
        const Kind kind = p.kind;
        out.add(std::make_unique<AudioParameterFloat>(id, p.name, range, p.def, AudioParameterFloatAttributes()
            .withStringFromValueFunction([kind](float v, int) { return textFor(kind, v); }).withValueFromStringFunction([kind](const String& s) { return valueFor(kind, s); })));
    }
    return out;
}

KickAssProcessor::KickAssProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo())), apvts(*this, nullptr, "KickAss", layout()) {
    for (int i = 0; i < kNumParams; ++i) raw[(size_t) i] = apvts.getRawParameterValue(kParams[i].id);
    setLatencySamples(kLatency);
    setSample(0, "builtin:rusty-close"); setSample(1, "builtin:studio-room");     // so switching a sample layer on plays something
    for (const auto& k : kParams) setValue(k.id, presets()[0].patch.*k.field);    // a new instance plays the first preset, whatever the knobs reset to
}

bool KickAssProcessor::isBusesLayoutSupported(const BusesLayout& l) const { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() && l.getMainInputChannelSet().isDisabled(); }

Patch KickAssProcessor::patch() const {
    Patch p; for (int i = 0; i < kNumParams; ++i) p.*kParams[i].field = raw[(size_t) i]->load();
    const juce::SpinLock::ScopedLockType l(curveLock); p.pitchCurve = curves[0]; p.ampCurve = curves[1]; return p;
}
void KickAssProcessor::setCurve(int which, const Curve& c) {
    if (which < 0 || which > 1) return;
    const juce::SpinLock::ScopedLockType l(curveLock); curves[which] = c;
}

// A curve in the session: "x,y,bend;x,y,bend". Anything that is not a sane curve reads as none.
static juce::String curveText(const Curve& c) { juce::String t; for (int i = 0; i < c.count; ++i) t << (i ? ";" : "") << juce::String(c.x[i], 5) << "," << juce::String(c.y[i], 5) << "," << juce::String(c.bend[i], 4); return t; }
static Curve curveFrom(const juce::String& text) {
    Curve c; juce::StringArray points; points.addTokens(text, ";", "");
    if (points.size() < 2 || points.size() > Curve::kMax) return {};
    for (const auto& pt : points) {
        juce::StringArray n; n.addTokens(pt, ",", ""); if (n.size() != 3) return {};
        const float x = n[0].getFloatValue(), y = n[1].getFloatValue(), b = n[2].getFloatValue();
        if (!(x >= 0 && x <= 1 && y >= 0 && y <= 1 && b >= -1 && b <= 1) || (c.count > 0 && x < c.x[c.count - 1])) return {};
        c.x[c.count] = x; c.y[c.count] = y; c.bend[c.count] = b; ++c.count;
    }
    return c;
}

void KickAssProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) {
    juce::ScopedNoDenormals noDenormals;
    const int total = buffer.getNumSamples();
    if (buffer.getNumChannels() < 2 || total == 0) return;
    Patch p; for (int i = 0; i < kNumParams; ++i) p.*kParams[i].field = raw[(size_t) i]->load();
    { const juce::SpinLock::ScopedTryLockType l(curveLock); if (l.isLocked()) { heard[0] = curves[0]; heard[1] = curves[1]; } }     // busy for a moment: keep the last ones
    p.pitchCurve = heard[0]; p.ampCurve = heard[1];
    engine.set(p, live[0].load(), live[1].load());
    if (hitNow.exchange(false)) engine.noteOn(36, 100.0f / 127.0f);

    // Notes land on their own sample, not at the start of the block.
    int done = 0;
    auto runTo = [&](int end) { if (end > done) { engine.process(buffer.getWritePointer(0) + done, buffer.getWritePointer(1) + done, end - done); done = end; } };
    for (const auto e : midi) {
        const auto m = e.getMessage(); runTo(juce::jlimit(0, total, e.samplePosition));
        if (m.isNoteOn()) engine.noteOn(m.getNoteNumber(), m.getFloatVelocity());
        else if (m.isNoteOff()) engine.noteOff(m.getNoteNumber());
        else if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allNotesOff();
    }
    runTo(total);
    for (int c = 2; c < buffer.getNumChannels(); ++c) buffer.clear(c, 0, total);
}

void KickAssProcessor::setValue(const juce::String& id, float plain) {
    if (auto* p = apvts.getParameter(id)) p->setValueNotifyingHost(p->convertTo0to1(plain));
}

void KickAssProcessor::vary(float amount, juce::int64 seed) {
    juce::Random r(seed != 0 ? seed : juce::Time::getHighResolutionTicks()); const Patch now = patch();
    const bool on[] = { now.bodyOn > 0.5f, now.clickOn > 0.5f, now.noiseOn > 0.5f, now.sampAOn > 0.5f, now.sampBOn > 0.5f };
    const char* prefix[] = { "body", "click", "noise", "sampA", "sampB" };
    for (const auto& k : kParams) {
        if (k.kind == Kind::Toggle || k.kind == Kind::Choice || k.field == &Patch::output || k.field == &Patch::velocity) continue;
        const juce::String id(k.id); bool skip = false;
        for (int i = 0; i < 5; ++i) skip = skip || (id.startsWith(prefix[i]) && !on[i]);            // a layer that is off stays as it was left
        if (skip || (id.startsWith("filter") && now.filterType < 0.5f)) continue;
        auto* p = apvts.getParameter(id); p->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, p->getValue() + (r.nextFloat() * 2 - 1) * amount));
    }
}

// Hosts repeat the current program after restoring a session: that must not undo the user's edits. They also call off the message thread.
void KickAssProcessor::setCurrentProgram(int i) {
    if (i == program || !juce::isPositiveAndBelow(i, getNumPrograms())) return;
    if (!juce::MessageManager::existsAndIsCurrentThread()) { pending = i; triggerAsyncUpdate(); return; }
    loadPreset(i);
}

void KickAssProcessor::loadPreset(int i) {
    if (!juce::isPositiveAndBelow(i, getNumPrograms())) return;
    program = i; const auto& p = presets()[(size_t) i];
    for (const auto& k : kParams) setValue(k.id, p.patch.*k.field);
    setCurve(0, p.patch.pitchCurve); setCurve(1, p.patch.ampCurve);
    if (*p.sampleA) setSample(0, juce::String("builtin:") + p.sampleA);       // a preset that uses no sample leaves the slot as it was
    if (*p.sampleB) setSample(1, juce::String("builtin:") + p.sampleB);
    updateHostDisplay(ChangeDetails().withProgramChanged(true));
}

// --- Samples ---

std::shared_ptr<LoadedSample> KickAssProcessor::decode(juce::InputStream* stream, juce::String& why) {
    static juce::AudioFormatManager formats; static bool ready = false;
    if (!ready) { formats.registerBasicFormats(); ready = true; }
    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(std::unique_ptr<juce::InputStream>(stream)));
    if (reader == nullptr) { why = "is not an audio file KickAss can read. Try WAV, AIFF, FLAC, OGG or MP3."; return {}; }
    if (reader->lengthInSamples <= 0 || reader->numChannels == 0 || reader->sampleRate <= 0) { why = "has no sound in it."; return {}; }
    const auto wanted = (juce::int64) (reader->sampleRate * 10.0), count = juce::jmin(reader->lengthInSamples, wanted);
    juce::AudioBuffer<float> buffer((int) reader->numChannels, (int) count);
    if (!reader->read(&buffer, 0, (int) count, 0, true, true)) { why = "could not be read to the end."; return {}; }
    auto out = std::make_shared<LoadedSample>(); out->rate = reader->sampleRate; out->data.resize((size_t) count);
    for (int n = 0; n < count; ++n) { float sum = 0; for (int c = 0; c < buffer.getNumChannels(); ++c) sum += buffer.getSample(c, n); out->data[(size_t) n] = sum / (float) buffer.getNumChannels(); }
    for (auto& x : out->data) if (!std::isfinite(x)) x = 0;
    why = reader->lengthInSamples > wanted ? "Only its first 10 seconds are used." : "";
    return out;
}

// The copy of a user's own sound kept in the session: its exact samples, compressed.
static std::shared_ptr<LoadedSample> unpack(const juce::MemoryBlock& block) {
    juce::MemoryInputStream mem(block, false); juce::GZIPDecompressorInputStream zip(mem);
    if (zip.readInt() != 0x4b41534d) return {};
    const double rate = zip.readDouble(); const int count = zip.readInt();
    if (!(rate >= 1000 && rate <= 768000) || count <= 0 || count > 768000 * 10) return {};
    auto out = std::make_shared<LoadedSample>(); out->rate = rate; out->data.resize((size_t) count);
    if (zip.read(out->data.data(), count * (int) sizeof(float)) != count * (int) sizeof(float)) return {};
    for (auto& x : out->data) if (!std::isfinite(x)) x = 0;
    return out;
}

void KickAssProcessor::install(int slot, std::shared_ptr<const LoadedSample> s, const juce::String& note) {
    const juce::ScopedLock l(sampleLock);
    if (slots[slot] != nullptr) retired.push_back({ slots[slot], juce::Time::getMillisecondCounter() });   // the audio thread may still be reading it
    slots[slot] = s; notes[slot] = note; live[slot] = s.get(); ++sampleChanges;
}
void KickAssProcessor::tidy() {
    const juce::ScopedLock l(sampleLock); const auto now = juce::Time::getMillisecondCounter();
    retired.erase(std::remove_if(retired.begin(), retired.end(), [now](const auto& r) { return now - r.second > 5000; }), retired.end());
}

bool KickAssProcessor::setSample(int slot, const juce::String& ref) {
    if (slot < 0 || slot > 1) return false;
    tidy();
    if (ref.isEmpty()) { install(slot, nullptr, {}); return true; }
    if (auto now = sample(slot); now != nullptr && now->ref == ref) return true;
    juce::String why; std::shared_ptr<LoadedSample> s;
    if (ref.startsWith("builtin:")) {
        const auto id = ref.fromFirstOccurrenceOf(":", false, false);
        for (int i = 0; i < BinaryData::namedResourceListSize && s == nullptr; ++i)
            if (juce::String(BinaryData::originalFilenames[i]) == id + ".flac") { int size = 0; const char* data = BinaryData::getNamedResource(BinaryData::namedResourceList[i], size); s = decode(new juce::MemoryInputStream(data, (size_t) size, false), why); }
        if (s != nullptr) for (const auto& n : kSamples) if (id == n.id) s->name = n.name;
        if (s == nullptr) { const juce::ScopedLock l(sampleLock); notes[slot] = "There is no built-in sample called " + id + "."; ++sampleChanges; return false; }
    } else {
        const juce::File file(ref.fromFirstOccurrenceOf("file:", false, false));
        if (!file.existsAsFile()) why = "is missing.";
        else if (file.getSize() > 200 * 1024 * 1024) why = "is larger than 200 MB.";
        else if (auto in = file.createInputStream()) { s = decode(in.release(), why); }
        else why = "could not be opened.";
        if (s == nullptr) { const juce::ScopedLock l(sampleLock); notes[slot] = file.getFileName() + " " + why; ++sampleChanges; return false; }
        s->name = file.getFileNameWithoutExtension();
        // Keep a copy in the session, so it still plays when the file has moved or the session is opened elsewhere.
        { juce::MemoryOutputStream mem(s->packed, false); juce::GZIPCompressorOutputStream zip(mem, 6);
          zip.writeInt(0x4b41534d); zip.writeDouble(s->rate); zip.writeInt((int) s->data.size()); zip.write(s->data.data(), s->data.size() * sizeof(float)); }
    }
    s->ref = ref; install(slot, s, why);
    return true;
}

void KickAssProcessor::getStateInformation(juce::MemoryBlock& out) {
    auto state = apvts.copyState();
    state.setProperty("version", 1, nullptr); state.setProperty("program", program.load(), nullptr); state.setProperty("editorWidth", editorWidth.load(), nullptr);
    state.setProperty("pitchCurve", curveText(curve(0)), nullptr); state.setProperty("ampCurve", curveText(curve(1)), nullptr);
    for (int k = 0; k < 2; ++k) {
        const auto s = sample(k); const juce::String key = k == 0 ? "sampleA" : "sampleB";
        state.setProperty(key, s != nullptr ? s->ref : juce::String(), nullptr);
        if (s != nullptr && s->packed.getSize() > 0) state.setProperty(key + "Data", s->packed.toBase64Encoding(), nullptr); else state.removeProperty(key + "Data", nullptr);
    }
    if (auto xml = state.createXml()) copyXmlToBinary(*xml, out);
}

void KickAssProcessor::setStateInformation(const void* data, int size) {
    const auto xml = getXmlFromBinary(data, size);
    if (!xml || !xml->hasTagName(apvts.state.getType())) return;        // damaged or someone else's: change nothing
    auto state = juce::ValueTree::fromXml(*xml);
    program = juce::jlimit(0, getNumPrograms() - 1, (int) state.getProperty("program", 0));
    editorWidth = juce::jlimit(920, 2100, (int) state.getProperty("editorWidth", 1312));
    setCurve(0, curveFrom(state.getProperty("pitchCurve").toString())); setCurve(1, curveFrom(state.getProperty("ampCurve").toString()));   // none in an older session
    for (int k = 0; k < 2; ++k) {
        const juce::String key = k == 0 ? "sampleA" : "sampleB";
        if (!state.hasProperty(key)) continue;                           // a session from before samples were saved keeps what is loaded
        const juce::String ref = state.getProperty(key).toString(), packed = state.getProperty(key + "Data").toString();
        juce::MemoryBlock block; juce::String why;
        if (ref.startsWith("file:") && packed.isNotEmpty() && block.fromBase64Encoding(packed)) {
            if (auto s = unpack(block)) { s->ref = ref; s->name = juce::File(ref.fromFirstOccurrenceOf("file:", false, false)).getFileNameWithoutExtension(); s->packed = block; install(k, s, {}); continue; }
        }
        setSample(k, ref);
        state.removeProperty(key + "Data", nullptr);
    }
    state.removeProperty("sampleAData", nullptr); state.removeProperty("sampleBData", nullptr);
    apvts.replaceState(state);
}

// --- A WAV of the kick ---

juce::File KickAssProcessor::exportWav(juce::String& why) {
    const double rate = getSampleRate() >= 8000 ? getSampleRate() : 48000.0; const Patch p = patch(); const auto a = sample(0), b = sample(1);
    Engine e; e.prepare(rate); e.set(p, a.get(), b.get()); e.noteOn(36, 1.0f);
    const int count = (int) ((hitSeconds(p, a.get(), b.get()) + 0.1f) * rate) + kLatency; std::vector<float> left((size_t) count), right((size_t) count);
    e.process(left.data(), right.data(), count);
    left.erase(left.begin(), left.begin() + kLatency);                                  // the engine's own delay is not part of the kick
    size_t end = left.size(); while (end > 0 && std::abs(left[end - 1]) < 1e-4f) --end;
    left.resize(juce::jmin(left.size(), end + (size_t) (rate * 0.005)));
    if (end == 0) { why = "There is no sound to export: every layer is off or silent."; return {}; }
    const int fade = juce::jmin((int) left.size(), (int) (rate * 0.003)); for (int i = 0; i < fade; ++i) left[left.size() - 1 - (size_t) i] *= (float) i / (float) fade;

    juce::uint64 hash = 1469598103934665603ull; for (float x : left) { juce::uint32 bits; std::memcpy(&bits, &x, 4); hash = (hash ^ bits) * 1099511628211ull; }
    const juce::String name = juce::File::createLegalFileName(getProgramName(program)) + " " + juce::String::toHexString((juce::int64) (hash & 0xffffff)).paddedLeft('0', 6) + ".wav";
    for (const auto& folder : { juce::File::getSpecialLocation(juce::File::userMusicDirectory).getChildFile("KickAss"), juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("KickAss") }) {
        if (!folder.createDirectory()) continue;
        const auto file = folder.getChildFile(name); if (file.existsAsFile() && file.getSize() > 44) return file;     // the same kick, already there
        juce::WavAudioFormat wav; auto stream = std::make_unique<juce::FileOutputStream>(file);
        if (!stream->openedOk()) continue;
        if (auto w = std::unique_ptr<juce::AudioFormatWriter>(wav.createWriterFor(stream.get(), rate, 1, 24, {}, 0))) {
            stream.release(); const float* d = left.data(); const bool ok = w->writeFromFloatArrays(&d, 1, (int) left.size()); w.reset();
            if (ok) return file;
        }
        file.deleteFile();
    }
    why = "The WAV could not be written to the Music folder or the temporary folder."; return {};
}

juce::AudioProcessorEditor* KickAssProcessor::createEditor() { return new KickAssEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new KickAssProcessor(); }

// MIT License - Copyright (c) fintonlabs.com
#pragma once
#include "Engine.h"
#include "Presets.h"
#include <juce_audio_utils/juce_audio_utils.h>

// A sample in one of the two slots. ref says where it came from: "builtin:<id>" or "file:<path>".
struct LoadedSample : kickass::Sample { juce::String ref, name; juce::MemoryBlock packed; };

class KickAssProcessor : public juce::AudioProcessor, private juce::AsyncUpdater {
public:
    KickAssProcessor();
    ~KickAssProcessor() override { cancelPendingUpdate(); }

    void prepareToPlay(double sampleRate, int) override { engine.prepare(sampleRate); }
    void releaseResources() override {}
    void reset() override { engine.reset(); }
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "KickAss"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 5.0; }

    int getNumPrograms() override { return (int) kickass::presets().size(); }
    int getCurrentProgram() override { return program; }
    void setCurrentProgram(int) override;
    const juce::String getProgramName(int i) override { return juce::isPositiveAndBelow(i, getNumPrograms()) ? kickass::presets()[(size_t) i].name : ""; }
    void changeProgramName(int, const juce::String&) override {}
    void loadPreset(int);                                       // message thread

    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    float value(const juce::String& id) const { return apvts.getRawParameterValue(id)->load(); }
    void setValue(const juce::String& id, float plain);
    kickass::Patch patch() const;                               // message thread: the knobs and the drawn envelopes

    // The drawn envelopes: 0 is the body's pitch, 1 its level. Message thread.
    kickass::Curve curve(int which) const { const juce::SpinLock::ScopedLockType l(curveLock); return curves[which]; }
    void setCurve(int which, const kickass::Curve&);

    // The kick as it is now, as a WAV file to drag into a project. Kept in Music/KickAss, named by what is in it, so a file
    // a project already uses is never written over with a different kick. An empty file and a reason if it could not be made.
    juce::File exportWav(juce::String& why);
    void audition() { hitNow = true; }
    void vary(float amount, juce::int64 seed = 0);              // nudges every setting that can be heard, for a near relation of this kick

    // The two sample slots. A refused file changes nothing but the note, which says why.
    bool setSample(int slot, const juce::String& ref);
    std::shared_ptr<const LoadedSample> sample(int slot) const { const juce::ScopedLock l(sampleLock); return slots[slot]; }
    juce::String sampleNote(int slot) const { const juce::ScopedLock l(sampleLock); return notes[slot]; }
    void tidy();                                                // frees samples the audio thread has let go of

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<int> editorWidth { 1312 }, sampleChanges { 0 };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void handleAsyncUpdate() override { setCurrentProgram(pending.load()); }
    void install(int slot, std::shared_ptr<const LoadedSample>, const juce::String& note);
    static std::shared_ptr<LoadedSample> decode(juce::InputStream* stream, juce::String& why);

    kickass::Engine engine;
    std::array<std::atomic<float>*, (size_t) kickass::kNumParams> raw {};
    std::atomic<int> program { 0 }, pending { 0 };
    std::atomic<bool> hitNow { false };

    mutable juce::SpinLock curveLock;                                   // held only to copy a curve; the audio thread tries it and never waits
    kickass::Curve curves[2], heard[2];                         // heard: the audio thread's own copy

    juce::CriticalSection sampleLock;                           // never taken on the audio thread
    std::shared_ptr<const LoadedSample> slots[2];
    juce::String notes[2];
    std::atomic<const kickass::Sample*> live[2] { { nullptr }, { nullptr } };
    std::vector<std::pair<std::shared_ptr<const LoadedSample>, juce::uint32>> retired;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KickAssProcessor)
};

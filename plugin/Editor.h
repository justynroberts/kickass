// MIT License - Copyright (c) fintonlabs.com
// Laid out once at a fixed size and scaled as a whole. See DESIGN.md for the look.
#pragma once
#include "Processor.h"

class KickAssLook : public juce::LookAndFeel_V4 {
public:
    KickAssLook();
    void drawRotarySlider(juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawToggleButton(juce::Graphics&, juce::ToggleButton&, bool, bool) override;
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawComboBox(juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    juce::Font getLabelFont(juce::Label&) override;
    juce::Font getComboBoxFont(juce::ComboBox&) override;
    juce::Font getTextButtonFont(juce::TextButton&, int) override;
    juce::Font getPopupMenuFont() override;
};

// The kick as it will sound, drawn by running the real engine: each layer in its colour, the finished hit behind them,
// and the body's pitch on the right. Click it, or press Return, to hear it.
class Display : public juce::Component {
public:
    Display();
    void render(const kickass::Patch&, const kickass::Sample*, const kickass::Sample*);
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override { if (onHit) onHit(); }
    bool keyPressed(const juce::KeyPress&) override;
    void focusGained(FocusChangeType) override { repaint(); }
    void focusLost(FocusChangeType) override { repaint(); }
    std::function<void()> onHit;
    juce::String note;                                   // why a file was refused, or nothing
    float peak = 0, seconds = 0.4f;                      // of the last render
private:
    kickass::Engine engine; kickass::Patch patch;
    std::vector<float> low[6], high[6];                  // per column: five layers, then the finished hit
};

class Content : public juce::Component, private juce::Timer {
public:
    static constexpr int kWidth = 1312, kHeight = 644;
    explicit Content(KickAssProcessor&);
    ~Content() override { setLookAndFeel(nullptr); }
    void paint(juce::Graphics&) override;
    void resized() override;

    juce::Slider* knob(const juce::String& id);
    juce::ToggleButton* toggle(const juce::String& id);
    void chooseSample(int slot, int menuId);
    void refresh() { timerCallback(); }

    juce::ComboBox preset, sampleBox[2];
    juce::TextButton previous { "<" }, next { ">" }, vary { "Vary" }, play { "Play" }, info { "i" };
    Display display;
private:
    struct Cell { juce::String id, label; juce::Rectangle<int> area; int panel; };
    void timerCallback() override;
    void showAbout();
    void fillSampleBox(int slot);
    void add(int panel, const char* id, const char* label, int x, int y, int w);

    KickAssProcessor& proc; KickAssLook look;
    std::vector<Cell> cells;
    std::map<juce::String, std::unique_ptr<juce::Slider>> knobs;
    std::map<juce::String, std::unique_ptr<juce::ToggleButton>> toggles;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> knobLinks;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> toggleLinks;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::uint64 drawn = 0; int samplesSeen = -1; bool layerOn[5] = { true, true, true, true, true };
};

class KickAssEditor : public juce::AudioProcessorEditor {
public:
    explicit KickAssEditor(KickAssProcessor&);
    void paint(juce::Graphics&) override;
    void resized() override;
    Content content;
private:
    KickAssProcessor& proc;
};

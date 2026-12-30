// MIT License - Copyright (c) fintonlabs.com
#include "Editor.h"
#include "BinaryData.h"
using namespace juce;
using namespace kickass;

namespace {
// Charcoal Studio, from the uncodixfy tables, with one colour per layer. See DESIGN.md.
const Colour kGround { 0xff1c1c1e }, kRaised { 0xff2c2c2e }, kLine { 0xff48484a }, kText { 0xfff2f2f7 }, kSoft { 0xffb4b4ba }, kHit { 0xff5c5c61 };
const Colour kLayer[5] = { Colour(0xffff375f), Colour(0xffffb340), Colour(0xffc7c7cc), Colour(0xff32d74b), Colour(0xff66d4cf) };
const char* kLayerOn[5] = { "bodyOn", "clickOn", "noiseOn", "sampAOn", "sampBOn" };
const char* kLayerName[5] = { "Body", "Click", "Noise", "Sample A", "Sample B" };
constexpr int kMargin = 16, kCell = 53, kPanelY = 252, kPanelH = 338, kRow1 = kPanelY + 44, kRow2 = kPanelY + 142, kRow3 = kPanelY + 240, kCharY = 598, kCharH = 128, kPitchW = 420;
constexpr int kPanelX[5] = { 16, 462, 643, 824, 1063 }, kPanelW[5] = { 440, 175, 175, 233, 233 };

Font font(float size, bool strong = false) {
    static const Typeface::Ptr regular = Typeface::createSystemTypefaceFor(BinaryData::AtkinsonHyperlegibleRegular_ttf, BinaryData::AtkinsonHyperlegibleRegular_ttfSize);
    static const Typeface::Ptr bold = Typeface::createSystemTypefaceFor(BinaryData::AtkinsonHyperlegibleBold_ttf, BinaryData::AtkinsonHyperlegibleBold_ttfSize);
    return Font(FontOptions(strong ? bold : regular).withHeight(size));
}
String noteName(float hz) {
    static const char* names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    const int n = roundToInt(69.0f + 12.0f * std::log2(hz / 440.0f)); return String(names[((n % 12) + 12) % 12]) + String(n / 12 - 1);
}
}

// --- Look ---

KickAssLook::KickAssLook() {
    setColour(PopupMenu::backgroundColourId, kRaised); setColour(PopupMenu::textColourId, kText); setColour(PopupMenu::headerTextColourId, kSoft);
    setColour(PopupMenu::highlightedBackgroundColourId, kLine); setColour(PopupMenu::highlightedTextColourId, kText);
    setColour(ComboBox::backgroundColourId, kGround); setColour(ComboBox::textColourId, kText); setColour(ComboBox::outlineColourId, kLine);
    setColour(ComboBox::focusedOutlineColourId, kText); setColour(ComboBox::arrowColourId, kSoft);
    setColour(TextButton::buttonColourId, kGround); setColour(TextButton::textColourOffId, kText); setColour(TextButton::textColourOnId, kText);
    setColour(Slider::textBoxTextColourId, kText); setColour(Slider::textBoxOutlineColourId, Colours::transparentBlack); setColour(Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    setColour(Slider::textBoxHighlightColourId, kLine); setColour(Label::textWhenEditingColourId, kText); setColour(Label::backgroundWhenEditingColourId, kGround); setColour(Label::outlineWhenEditingColourId, kLine);
    setColour(TextEditor::highlightColourId, kLine); setColour(TextEditor::highlightedTextColourId, kText); setColour(CaretComponent::caretColourId, kText);
    setColour(ToggleButton::textColourId, kText);
}
Font KickAssLook::getLabelFont(Label&) { return font(12); }
Font KickAssLook::getComboBoxFont(ComboBox&) { return font(13); }
Font KickAssLook::getTextButtonFont(TextButton&, int) { return font(13); }
Font KickAssLook::getPopupMenuFont() { return font(14); }

void KickAssLook::drawRotarySlider(Graphics& g, int x, int y, int w, int h, float pos, float from, float to, Slider& s) {
    const float cx = (float) x + (float) w * 0.5f, cy = (float) y + (float) h * 0.5f + 1, r = 16.0f, angle = from + pos * (to - from);
    const bool centred = s.getMinimum() < 0 && s.getMaximum() > 0;
    const float zero = centred ? from + (float) s.valueToProportionOfLength(0.0) * (to - from) : from;
    Path track; track.addCentredArc(cx, cy, r, r, 0, from, to, true); g.setColour(kLine); g.strokePath(track, PathStrokeType(3.0f));
    Path value; value.addCentredArc(cx, cy, r, r, 0, jmin(zero, angle), jmax(zero, angle), true);
    g.setColour(s.findColour(Slider::rotarySliderFillColourId)); g.strokePath(value, PathStrokeType(3.0f));
    g.setColour(kText); g.drawLine(Line<float>(Point<float>(cx, cy).getPointOnCircumference(5.0f, angle), Point<float>(cx, cy).getPointOnCircumference(r - 4.0f, angle)), 2.0f);
    if (s.hasKeyboardFocus(true)) { g.setColour(kText); g.drawEllipse(cx - r - 5, cy - r - 5, 2 * r + 10, 2 * r + 10, 1.0f); }
}
void KickAssLook::drawToggleButton(Graphics& g, ToggleButton& b, bool over, bool) {
    const auto box = Rectangle<float>(1, ((float) b.getHeight() - 14) * 0.5f, 14, 14); const auto colour = b.findColour(ToggleButton::tickColourId);
    if (b.getToggleState()) { g.setColour(colour); g.fillRoundedRectangle(box, 3); g.setColour(kGround); Path tick; tick.startNewSubPath(box.getX() + 3.5f, box.getCentreY()); tick.lineTo(box.getX() + 6, box.getBottom() - 4); tick.lineTo(box.getRight() - 3, box.getY() + 4); g.strokePath(tick, PathStrokeType(1.8f)); }
    else { g.setColour(over ? kSoft : kLine); g.drawRoundedRectangle(box.reduced(0.5f), 3, 1); }
    g.setColour(b.getToggleState() ? kText : kSoft); g.setFont(font(b.getProperties()["strong"] ? 14.0f : 13.0f, (bool) b.getProperties()["strong"]));
    g.drawText(b.getButtonText(), 22, 0, b.getWidth() - 22, b.getHeight(), Justification::centredLeft);
    if (b.hasKeyboardFocus(true)) { g.setColour(kText); g.drawRoundedRectangle(box.expanded(2.5f), 4, 1); }
}
void KickAssLook::drawButtonBackground(Graphics& g, Button& b, const Colour&, bool over, bool down) {
    const auto r = b.getLocalBounds().toFloat().reduced(0.5f);
    g.setColour(down ? kLine : over ? kRaised.brighter(0.08f) : kGround); g.fillRoundedRectangle(r, 4);
    g.setColour(b.hasKeyboardFocus(true) ? kText : kLine); g.drawRoundedRectangle(r, 4, 1);
}
void KickAssLook::drawComboBox(Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& c) {
    const auto r = Rectangle<float>(0, 0, (float) w, (float) h).reduced(0.5f);
    g.setColour(kGround); g.fillRoundedRectangle(r, 4); g.setColour(c.hasKeyboardFocus(true) ? kText : kLine); g.drawRoundedRectangle(r, 4, 1);
    Path arrow; const float ax = (float) w - 14, ay = (float) h * 0.5f; arrow.startNewSubPath(ax - 4, ay - 2); arrow.lineTo(ax, ay + 2); arrow.lineTo(ax + 4, ay - 2);
    g.setColour(kSoft); g.strokePath(arrow, PathStrokeType(1.5f));
}

// --- Display ---

Display::Display() { setTitle("The kick: press Return to hear it"); setWantsKeyboardFocus(true); engine.prepare(48000); }
bool Display::keyPressed(const KeyPress& k) { if (k == KeyPress::returnKey || k == KeyPress::spaceKey) { if (onHit) onHit(); return true; } return false; }

Rectangle<float> Display::waveArea() const { return { 12.0f, 30.0f, (float) getWidth() - 12 - kPitchW - 36, (float) getHeight() - 56 }; }
Rectangle<float> Display::pitchArea() const { return { (float) getWidth() - kPitchW - 12, 30.0f, (float) kPitchW, (float) getHeight() - 56 }; }
bool Display::drawing(int which) const { return patch.bodyOn > 0.5f && (which == 0 ? patch.bodyPitchDraw : patch.bodyAmpDraw) > 0.5f && curve(which).count > 1; }

// The pitch graph stretches the start of the kick, where the pitch does nearly all of its moving: across is the square root of time.
static float pitchTop(const Patch& p) { return std::log2(jmax(400.0f, p.bodyTune * std::exp2(p.bodyPitch / 12.0f) * 1.1f)); }
static const float kPitchBottom = std::log2(20.0f);

Point<float> Display::spot(int which, int i) const { return place(which, curve(which).x[i], curve(which).y[i]); }
Point<float> Display::place(int which, float along, float height) const {
    const float t = along * bodyLength(patch) / seconds;
    if (which == 1) { const auto w = waveArea(); return { w.getX() + w.getWidth() * t, w.getCentreY() - height * (w.getHeight() * 0.5f - 6) }; }
    const auto a = pitchArea(); const float hz = std::log2(patch.bodyTune) + patch.bodyPitch * height / 12.0f;
    return { a.getX() + a.getWidth() * std::sqrt(jlimit(0.0f, 1.0f, t)), a.getBottom() - a.getHeight() * (hz - kPitchBottom) / (pitchTop(patch) - kPitchBottom) };
}
Point<float> Display::toCurve(int which, Point<float> at) const {      // screen to (place along the body, height), both 0 to 1
    const float scale = seconds / bodyLength(patch);
    if (which == 1) { const auto w = waveArea(); return { jlimit(0.0f, 1.0f, (at.x - w.getX()) / w.getWidth() * scale), jlimit(0.0f, 1.0f, (w.getCentreY() - at.y) / (w.getHeight() * 0.5f - 6)) }; }
    const auto a = pitchArea(); const float across = jlimit(0.0f, 1.0f, (at.x - a.getX()) / a.getWidth()), hz = kPitchBottom + (a.getBottom() - at.y) / a.getHeight() * (pitchTop(patch) - kPitchBottom);
    return { jlimit(0.0f, 1.0f, across * across * scale), jlimit(0.0f, 1.0f, patch.bodyPitch > 0.01f ? (hz - std::log2(patch.bodyTune)) * 12.0f / patch.bodyPitch : 0.0f) };
}
int Display::pointAt(int which, Point<float> at) const { if (!drawing(which)) return -1; int best = -1; float near = 10.0f; for (int i = 0; i < curve(which).count; ++i) if (const float d = spot(which, i).getDistanceFrom(at); d < near) { near = d; best = i; } return best; }
int Display::lineAt(int which, Point<float> at) const {
    if (!drawing(which) || !(which == 0 ? pitchArea() : waveArea()).expanded(4).contains(at)) return -1;
    const auto& c = curve(which); const auto u = toCurve(which, at);
    if (std::abs(place(which, u.x, c.at(u.x)).y - at.y) > 8.0f) return -1;
    int i = 0; while (i < c.count - 2 && u.x >= c.x[i + 1]) ++i; return i;
}

void Display::mouseDown(const MouseEvent& e) {
    dragWhich = dragPoint = dragLine = -1;
    for (int w = 0; w < 2; ++w) if (const int i = pointAt(w, e.position); i >= 0) { dragWhich = w; dragPoint = i; return; }
    for (int w = 0; w < 2; ++w) if (const int i = lineAt(w, e.position); i >= 0) { dragWhich = w; dragLine = i; bendAtStart = curve(w).bend[i]; return; }
    if (onHit) onHit();
}
void Display::mouseDrag(const MouseEvent& e) {
    if (dragWhich < 0) return;
    auto& c = curve(dragWhich);
    if (dragPoint >= 0) {
        const int i = dragPoint; const auto u = toCurve(dragWhich, e.position);
        c.x[i] = i == 0 ? 0.0f : i == c.count - 1 ? 1.0f : jlimit(c.x[i - 1] + 0.002f, c.x[i + 1] - 0.002f, u.x);
        c.y[i] = dragWhich == 1 && i == c.count - 1 ? 0.0f : u.y;                   // the level always ends at nothing, so the kick never stops with a click
    } else if (dragLine >= 0) {
        const bool falling = c.y[dragLine + 1] < c.y[dragLine];
        c.bend[dragLine] = jlimit(-1.0f, 1.0f, bendAtStart + (float) e.getDistanceFromDragStartY() / 90.0f * (falling ? 1.0f : -1.0f));
    }
    if (onCurve) onCurve(dragWhich, c);
}
void Display::mouseDoubleClick(const MouseEvent& e) {
    for (int w = 0; w < 2; ++w) {
        auto& c = curve(w);
        if (const int i = pointAt(w, e.position); i >= 0) {
            if (i == 0 || i == c.count - 1 || c.count <= 2) return;
            for (int k = i; k < c.count - 1; ++k) { c.x[k] = c.x[k + 1]; c.y[k] = c.y[k + 1]; c.bend[k] = c.bend[k + 1]; }
            --c.count; if (onCurve) onCurve(w, c); return;
        }
        if (const int i = lineAt(w, e.position); i >= 0 && c.count < Curve::kMax) {
            const auto u = toCurve(w, e.position); if (u.x <= c.x[i] + 0.002f || u.x >= c.x[i + 1] - 0.002f) return;
            for (int k = c.count; k > i + 1; --k) { c.x[k] = c.x[k - 1]; c.y[k] = c.y[k - 1]; c.bend[k] = c.bend[k - 1]; }
            c.x[i + 1] = u.x; c.y[i + 1] = c.at(u.x); c.bend[i + 1] = 0; c.bend[i] = 0; ++c.count; if (onCurve) onCurve(w, c); return;
        }
    }
}

void Display::render(const Patch& p, const Sample* a, const Sample* b) {
    patch = p; seconds = jlimit(0.06f, 4.0f, hitSeconds(p, a, b) * 1.08f);
    const int count = (int) (seconds * 48000.0f), cols = jmax(8, (int) waveArea().getWidth());
    for (int k = 0; k < 6; ++k) { low[k].assign((size_t) cols, 0.0f); high[k].assign((size_t) cols, 0.0f); }
    engine.reset(); engine.set(p, a, b); engine.noteOn(36, 1.0f); peak = 0;
    auto put = [&](int k, int i, float v) { const auto c = (size_t) ((int64) i * cols / count); low[k][c] = jmin(low[k][c], v); high[k][c] = jmax(high[k][c], v); };
    for (int i = 0; i < count + kLatency; ++i) {
        float l = 0, r = 0; engine.process(&l, &r, 1);
        if (i < count) for (int k = 0; k < 5; ++k) put(k, i, engine.layers[(size_t) k]);
        if (i >= kLatency) { put(5, i - kLatency, l); peak = jmax(peak, std::abs(l)); }      // the finished hit comes out 31 samples late: line it up
    }
    repaint();
}

void Display::paint(Graphics& g) {
    const auto all = getLocalBounds().toFloat();
    g.setColour(kRaised); g.fillRoundedRectangle(all, 6); g.setColour(hasKeyboardFocus(true) ? kText : kLine); g.drawRoundedRectangle(all.reduced(0.5f), 6, 1);
    const auto wave = waveArea(), pitch = pitchArea();
    const float mid = wave.getCentreY(), half = wave.getHeight() * 0.5f;
    auto label = [](float t) { return t >= 1000 ? String(t / 1000, 1) + " s" : String(roundToInt(t)) + (t == 0 ? "" : " ms"); };

    // Time marks: even steps under the kick, and the stretched scale under the pitch.
    const float ms = seconds * 1000.0f; float step = 10; for (float s : { 10.0f, 20.0f, 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f }) { step = s; if (ms / s <= 9) break; }
    g.setFont(font(12));
    for (float t = 0; t <= ms; t += step) {
        const float x = wave.getX() + wave.getWidth() * t / ms;
        g.setColour(kLine.withAlpha(0.6f)); g.fillRect(x, wave.getY(), 1.0f, wave.getHeight());
        if (x + 48 > wave.getRight() + 6) continue;
        g.setColour(kSoft); g.drawText(label(t), Rectangle<float>(x + 4, wave.getBottom() + 2, 60, 16), Justification::centredLeft);
    }
    float lastLabel = -100;
    for (float t : { 0.0f, 5.0f, 10.0f, 20.0f, 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f }) {
        if (t > ms) break;
        const float x = pitch.getX() + pitch.getWidth() * std::sqrt(t / ms);
        g.setColour(kLine.withAlpha(0.6f)); g.fillRect(x, pitch.getY(), 1.0f, pitch.getHeight());
        if (x - lastLabel < 50 || x + 48 > pitch.getRight() + 6) continue;
        lastLabel = x; g.setColour(kSoft); g.drawText(label(t), Rectangle<float>(x + 4, pitch.getBottom() + 2, 60, 16), Justification::centredLeft);
    }
    g.setColour(kLine); g.fillRect(wave.getX(), mid, wave.getWidth(), 1.0f);

    auto outline = [&](int k) { Path p; const auto n = low[k].size(); if (n == 0) return p;
        p.startNewSubPath(wave.getX(), mid - high[k][0] * half);
        for (size_t c = 1; c < n; ++c) p.lineTo(wave.getX() + (float) c * wave.getWidth() / (float) n, mid - jlimit(-1.0f, 1.0f, high[k][c]) * half);
        for (size_t c = n; c-- > 0;) p.lineTo(wave.getX() + (float) c * wave.getWidth() / (float) n, mid - jlimit(-1.0f, 1.0f, low[k][c]) * half);
        p.closeSubPath(); return p; };
    g.setColour(kHit); g.fillPath(outline(5));
    for (int k = 4; k >= 0; --k) { const auto p = outline(k); g.setColour(kLayer[k].withAlpha(0.16f)); g.fillPath(p); g.setColour(kLayer[k]); g.strokePath(p, PathStrokeType(1.0f)); }

    auto points = [&](int which) { for (int i = 0; i < curve(which).count; ++i) { const auto at = spot(which, i); g.setColour(kGround); g.fillEllipse(at.x - 5, at.y - 5, 10, 10); g.setColour(kText); g.drawEllipse(at.x - 4.5f, at.y - 4.5f, 9, 9, 1.5f); } };
    if (drawing(1)) {       // the drawn level, over the kick it makes
        Path p; const float length = bodyLength(patch);
        for (int i = 0; i <= 300; ++i) { const float u = (float) i / 300.0f, x = wave.getX() + wave.getWidth() * u * length / seconds, y = mid - patch.ampCurve.at(u) * (half - 6); if (i == 0) p.startNewSubPath(x, y); else p.lineTo(x, y); }
        g.setColour(kText); g.strokePath(p, PathStrokeType(1.5f)); points(1);
    }

    g.setColour(kText); g.setFont(font(13, true)); g.drawText("Kick", Rectangle<float>(12, 8, 60, 18), Justification::centredLeft);
    g.setColour(kSoft); g.setFont(font(12));
    const float db = Decibels::gainToDecibels(peak, -99.0f);
    g.drawText("Peak " + (peak > 0.0001f ? String(db, 1) + " dB" : String("silent")) + "    " + (ms >= 1000 ? String(ms / 1080, 2) + " s" : String(roundToInt(ms / 1.08f)) + " ms") + "    "
               + (drawing(0) || drawing(1) ? "drag a point or a line, double-click to add or remove a point" : "click to hear it"), Rectangle<float>(56, 8, 520, 18), Justification::centredLeft);
    if (note.isNotEmpty()) { g.setColour(kLayer[1]); g.drawText(note, Rectangle<float>(360, 8, wave.getWidth() - 360, 18), Justification::centredRight); }

    // The body's pitch over the same time, on a scale of octaves.
    g.setColour(kText); g.setFont(font(13, true)); g.drawText("Pitch", Rectangle<float>(pitch.getX(), 8, 60, 18), Justification::centredLeft);
    const float end = patch.bodyTune, start = pitchHz(patch, 0), top = pitchTop(patch);
    g.setColour(kSoft); g.setFont(font(12));
    g.drawText(String(roundToInt(start)) + " to " + String(end, 1) + " Hz, " + noteName(end), Rectangle<float>(pitch.getX() + 50, 8, pitch.getWidth() - 50, 18), Justification::centredRight);
    if (patch.bodyOn > 0.5f) {
        Path p; for (int i = 0; i <= 300; ++i) { const float across = (float) i / 300.0f, t = seconds * across * across, y = pitch.getBottom() - pitch.getHeight() * (std::log2(pitchHz(patch, t)) - kPitchBottom) / (top - kPitchBottom);
            const float x = pitch.getX() + pitch.getWidth() * across; if (i == 0) p.startNewSubPath(x, y); else p.lineTo(x, y); }
        g.setColour(kLayer[0]); g.strokePath(p, PathStrokeType(1.5f));
        if (drawing(0)) points(0);
    }
}

void WavHandle::paint(Graphics& g) {
    const auto r = getLocalBounds().toFloat().reduced(0.5f);
    g.setColour(isMouseOverOrDragging() ? kRaised.brighter(0.08f) : kGround); g.fillRoundedRectangle(r, 4); g.setColour(hasKeyboardFocus(true) ? kText : kLine); g.drawRoundedRectangle(r, 4, 1);
    g.setColour(kSoft); for (int row = 0; row < 3; ++row) for (int col = 0; col < 2; ++col) g.fillEllipse(10.0f + (float) col * 5, (float) getHeight() * 0.5f - 6 + (float) row * 5, 2, 2);      // a grip: this is for dragging
    g.setColour(kText); g.setFont(font(13)); g.drawText("Drag WAV", 24, 0, getWidth() - 28, getHeight(), Justification::centredLeft);
}
void WavHandle::mouseDrag(const MouseEvent& e) {
    if (dragging || e.getDistanceFromDragStart() < 5 || !make) return;
    if (const auto f = make(); f.existsAsFile()) { dragging = true; DragAndDropContainer::performExternalDragDropOfFiles({ f.getFullPathName() }, false, this, [safe = Component::SafePointer<WavHandle>(this)] { if (safe != nullptr) safe->dragging = false; }); }
}
void WavHandle::mouseUp(const MouseEvent& e) { if (!e.mouseWasDraggedSinceMouseDown() && make) if (const auto f = make(); f.existsAsFile()) f.revealToUser(); dragging = false; }
bool WavHandle::keyPressed(const KeyPress& k) { if (k != KeyPress::returnKey) return false; if (make) if (const auto f = make(); f.existsAsFile()) f.revealToUser(); return true; }

// --- Content ---

void Content::add(int panel, const char* id, const char* label, int x, int y, int w) {
    auto s = std::make_unique<Slider>(Slider::RotaryHorizontalVerticalDrag, Slider::TextBoxBelow);
    s->setTextBoxStyle(Slider::TextBoxBelow, false, w, 16); s->setColour(Slider::rotarySliderFillColourId, panel < 5 ? kLayer[panel] : kText);
    auto* p = proc.apvts.getParameter(id); s->setTitle(p->getName(64)); s->setWantsKeyboardFocus(true); addAndMakeVisible(*s);
    knobLinks.push_back(std::make_unique<AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, id, *s));
    s->setDoubleClickReturnValue(true, p->convertFrom0to1(p->getDefaultValue()));
    s->setBounds(x, y + 15, w, 77); cells.push_back({ id, label, { x, y, w, 15 }, panel }); knobs[id] = std::move(s);
}

Content::Content(KickAssProcessor& p) : proc(p) {
    setLookAndFeel(&look);
    const char* group = "";
    for (int i = 0; i < p.getNumPrograms(); ++i) { const auto& pr = presets()[(size_t) i]; if (String(pr.group) != group) { group = pr.group; preset.addSectionHeading(group); } preset.addItem(pr.name, i + 1); }
    preset.setTitle("Preset"); previous.setTitle("Previous preset"); next.setTitle("Next preset"); info.setTitle("About this app");
    vary.setTitle("Vary: a near relation of this kick"); play.setTitle("Play the kick");
    preset.onChange = [this] { if (const int id = preset.getSelectedId(); id > 0 && id - 1 != proc.getCurrentProgram()) proc.loadPreset(id - 1); };
    auto step = [this](int d) { const int n = proc.getNumPrograms(); proc.loadPreset((proc.getCurrentProgram() + d + n) % n); timerCallback(); };
    previous.onClick = [step] { step(-1); }; next.onClick = [step] { step(1); }; info.onClick = [this] { showAbout(); };
    vary.onClick = [this] { proc.vary(0.05f); }; play.onClick = [this] { proc.audition(); }; display.onHit = [this] { proc.audition(); };
    display.onCurve = [this](int which, const Curve& c) { proc.setCurve(which, c); timerCallback(); };
    wav.make = [this] { String why; const auto f = proc.exportWav(why); if (why.isNotEmpty()) { display.note = why; display.repaint(); } return f; };
    for (auto* c : std::initializer_list<Component*> { &previous, &preset, &next, &vary, &wav, &play, &info, &display }) { c->setWantsKeyboardFocus(true); addAndMakeVisible(c); }

    // The five layers: a switch, and two rows of knobs.
    const std::vector<std::vector<std::pair<const char*, const char*>>> rows[5] = {
        { { { "bodyLevel", "Level" }, { "bodyWave", "Wave" }, { "bodyTune", "Tune" }, { "bodyPitch", "Sweep" }, { "bodyPitchTime", "Time" }, { "bodySnap", "Snap" }, { "bodyPitchHang", "Hang" }, { "bodyPhase", "Phase" } },
          { { "bodyAttack", "Attack" }, { "bodyHold", "Hold" }, { "bodyDecay", "Decay" }, { "bodyCurve", "Curve" }, { "bodyShape", "Shape" }, { "bodySub", "Sub" }, { "bodyTone", "Tone" } },
          { { "bodyDrive", "Drive" }, { "bodyEqLow", "EQ low" }, { "bodyEqHigh", "EQ high" } } },
        { { { "clickLevel", "Level" }, { "clickType", "Type" }, { "clickTone", "Tone" } }, { { "clickDecay", "Decay" }, { "clickSweep", "Sweep" }, { "clickCut", "High cut" } }, { { "clickDrive", "Drive" }, { "clickEqLow", "EQ low" }, { "clickEqHigh", "EQ high" } } },
        { { { "noiseLevel", "Level" }, { "noiseLow", "Low cut" }, { "noiseHigh", "High cut" } }, { { "noiseAttack", "Attack" }, { "noiseDecay", "Decay" } }, { { "noiseDrive", "Drive" }, { "noiseEqLow", "EQ low" }, { "noiseEqHigh", "EQ high" } } },
        { { { "sampALevel", "Level" }, { "sampATune", "Tune" }, { "sampAStart", "Start" }, { "sampALength", "Length" } }, { { "sampALow", "Low cut" }, { "sampAHigh", "High cut" } }, { { "sampADrive", "Drive" }, { "sampAEqLow", "EQ low" }, { "sampAEqHigh", "EQ high" } } },
        { { { "sampBLevel", "Level" }, { "sampBTune", "Tune" }, { "sampBStart", "Start" }, { "sampBLength", "Length" } }, { { "sampBLow", "Low cut" }, { "sampBHigh", "High cut" } }, { { "sampBDrive", "Drive" }, { "sampBEqLow", "EQ low" }, { "sampBEqHigh", "EQ high" } } } };
    auto addToggle = [this](const char* id, const String& text, Colour colour, Rectangle<int> area, bool strong) {
        auto t = std::make_unique<ToggleButton>(text); t->setColour(ToggleButton::tickColourId, colour); t->getProperties().set("strong", strong);
        t->setTitle(proc.apvts.getParameter(id)->getName(64)); t->setWantsKeyboardFocus(true); t->setBounds(area); addAndMakeVisible(*t);
        toggleLinks.push_back(std::make_unique<AudioProcessorValueTreeState::ButtonAttachment>(proc.apvts, id, *t)); toggles[id] = std::move(t); };
    for (int k = 0; k < 5; ++k) {
        const int x = kPanelX[k] + 8;
        addToggle(kLayerOn[k], kLayerName[k], kLayer[k], { x, kPanelY + 8, k < 3 ? kPanelW[k] - 16 : 96, 24 }, true);
        for (size_t r = 0; r < 3; ++r) for (size_t c = 0; c < rows[k][r].size(); ++c) add(k, rows[k][r][c].first, rows[k][r][c].second, x + (int) c * kCell, r == 0 ? kRow1 : r == 1 ? kRow2 : kRow3, kCell);
        if (k == 0) { addToggle("bodyPitchDraw", "Draw pitch", kLayer[0], { x + 4 * kCell, kRow3 + 24, 130, 22 }, false); addToggle("bodyAmpDraw", "Draw level", kLayer[0], { x + 4 * kCell, kRow3 + 52, 130, 22 }, false); }
        if (k >= 3) {
            auto& box = sampleBox[k - 3]; box.setTitle(String(kLayerName[k]) + " sound"); box.setWantsKeyboardFocus(true); box.setBounds(x + 100, kPanelY + 8, kPanelW[k] - 116, 24); addAndMakeVisible(box);
            box.onChange = [this, k] { chooseSample(k - 3, sampleBox[k - 3].getSelectedId()); };
            addToggle(k == 3 ? "sampAInvert" : "sampBInvert", "Invert", kLayer[k], { x + 2 * kCell + 4, kRow2 + 2, 104, 22 }, false);
        }
    }
    // One chain after the layers, in the order the sound goes through it.
    const std::vector<std::pair<const char*, const char*>> chain[5] = {
        { { "filterType", "Type" }, { "filterCutoff", "Cutoff" }, { "filterReso", "Reso" }, { "filterEnv", "Sweep" }, { "filterDecay", "Time" } },
        { { "driveType", "Type" }, { "drive", "Amount" }, { "driveTone", "Tone" }, { "driveMix", "Mix" } },
        { { "punch", "Punch" }, { "glue", "Glue" } },
        { { "eqLow", "Low" }, { "eqMid", "Mid" }, { "eqMidFreq", "Mid freq" }, { "eqHigh", "High" } },
        { { "velocity", "Velocity" }, { "output", "Output" } } };
    int x = kMargin + 12;
    for (int gI = 0; gI < 5; ++gI) { for (const auto& c : chain[gI]) { add(5 + gI, c.first, c.second, x, kCharY + 30, 60); x += 60; } x += 24; }
    const char* switches[3][2] = { { "keytrack", "Key track" }, { "gate", "Gate" }, { "limit", "Limit" } };
    for (int i = 0; i < 3; ++i) addToggle(switches[i][0], switches[i][1], kText, { x + 4, kCharY + 38 + i * 26, 110, 22 }, false);

    sendLookAndFeelChange();                                    // the knobs made their value boxes before they had this look
    setSize(kWidth, kHeight); timerCallback(); startTimerHz(20);
}

Slider* Content::knob(const String& id) { const auto it = knobs.find(id); return it != knobs.end() ? it->second.get() : nullptr; }
ToggleButton* Content::toggle(const String& id) { const auto it = toggles.find(id); return it != toggles.end() ? it->second.get() : nullptr; }

void Content::fillSampleBox(int slot) {
    auto& box = sampleBox[slot]; const auto s = proc.sample(slot); box.clear(dontSendNotification);
    box.addItem("None", 1); box.addSeparator(); for (int i = 0; i < kNumSamples; ++i) box.addItem(kSamples[i].name, 10 + i);
    int chosen = 1;
    if (s != nullptr) { if (s->ref.startsWith("file:")) { box.addSeparator(); box.addItem(s->name, 900); chosen = 900; } else for (int i = 0; i < kNumSamples; ++i) if (s->ref == String("builtin:") + kSamples[i].id) chosen = 10 + i; }
    box.addSeparator(); box.addItem("Load a file...", 999); box.setSelectedId(chosen, dontSendNotification);
}

void Content::chooseSample(int slot, int id) {
    if (id == 1) proc.setSample(slot, {});
    else if (id >= 10 && id < 10 + kNumSamples) proc.setSample(slot, String("builtin:") + kSamples[id - 10].id);
    else if (id == 999) {
        fillSampleBox(slot);                                    // show what is loaded again, not "Load a file..."
        chooser = std::make_unique<FileChooser>("Choose a sound for " + String(kLayerName[3 + slot]), File(), "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3");
        chooser->launchAsync(FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [this, slot](const FileChooser& c) { if (const auto f = c.getResult(); f != File()) { proc.setSample(slot, "file:" + f.getFullPathName()); timerCallback(); } });
    }
    timerCallback();
}

// The host can change anything too. Nothing is redrawn unless something did.
void Content::timerCallback() {
    if (const int id = proc.getCurrentProgram() + 1; preset.getSelectedId() != id) preset.setSelectedId(id, dontSendNotification);
    if (const int n = proc.sampleChanges.load(); n != samplesSeen) { samplesSeen = n; fillSampleBox(0); fillSampleBox(1); drawn = 0;
        String note; for (int k = 0; k < 2; ++k) if (const auto why = proc.sampleNote(k); why.isNotEmpty()) note << (note.isEmpty() ? "" : "   ") << kLayerName[3 + k] << ": " << why;
        display.note = note; repaint(); }
    Patch p = proc.patch(); uint64 hash = 1469598103934665603ull + (uint64) samplesSeen;
    // Draw switched on with nothing drawn yet: start from the envelope the knobs make, so the kick does not change.
    if (p.bodyPitchDraw > 0.5f && p.pitchCurve.count < 2) { proc.setCurve(0, curveFromKnobs(p, true)); p.pitchCurve = proc.curve(0); }
    if (p.bodyAmpDraw > 0.5f && p.ampCurve.count < 2) { proc.setCurve(1, curveFromKnobs(p, false)); p.ampCurve = proc.curve(1); }
    auto mix = [&hash](float v) { uint32 bits; std::memcpy(&bits, &v, 4); hash = (hash ^ bits) * 1099511628211ull; };
    for (const auto& k : kParams) mix(p.*k.field);
    for (const auto* c : { &p.pitchCurve, &p.ampCurve }) { mix((float) c->count); for (int i = 0; i < c->count; ++i) { mix(c->x[i]); mix(c->y[i]); mix(c->bend[i]); } }
    if (hash != drawn) {
        drawn = hash; const auto a = proc.sample(0), b = proc.sample(1); display.render(p, a.get(), b.get());
        // A layer that is off is shown faded, and so are the knobs a drawn envelope has taken over from.
        for (int k = 0; k < 5; ++k) { const bool on = proc.value(kLayerOn[k]) > 0.5f; if (on != layerOn[k]) repaint(); layerOn[k] = on;
            if (k >= 3) { sampleBox[k - 3].setAlpha(on ? 1.0f : 0.4f); toggles[k == 3 ? "sampAInvert" : "sampBInvert"]->setAlpha(on ? 1.0f : 0.4f); } }
        for (const auto& c : cells) if (c.panel < 5) {
            const bool taken = (p.bodyPitchDraw > 0.5f && (c.id == "bodyPitchTime" || c.id == "bodySnap" || c.id == "bodyPitchHang")) || (p.bodyAmpDraw > 0.5f && c.id == "bodyCurve");
            knobs[c.id]->setAlpha(layerOn[c.panel] && !taken ? 1.0f : 0.4f); }
        for (const char* id : { "bodyPitchDraw", "bodyAmpDraw" }) toggles[id]->setAlpha(layerOn[0] ? 1.0f : 0.4f);
    }
    proc.tidy();
}

void Content::showAbout() {
    PopupMenu m; m.setLookAndFeel(&look);
    m.addSectionHeader("KickAss " JucePlugin_VersionString); m.addItem("Made by FintonLabs", [] { URL("https://fintonlabs.com").launchInDefaultBrowser(); });
    m.addSeparator(); m.addItem("Samples are CC0, from Karoryfer Samples and Versilian Studios", false, false, [] {});
    m.showMenuAsync(PopupMenu::Options().withTargetComponent(info));
}

void Content::paint(Graphics& g) {
    g.fillAll(kGround);
    // The logo: a kick as the display draws it, fast cycles widening as the pitch falls, on a block of the body's colour.
    const auto mark = Rectangle<float>((float) kMargin, 13, 30, 30); g.setColour(kLayer[0]); g.fillRoundedRectangle(mark, 6);
    Path wave; for (int i = 0; i <= 60; ++i) { const float t = (float) i / 60.0f, phase = MathConstants<float>::twoPi * 2.75f * (1.0f - std::exp(-2.2f * t)) / (1.0f - std::exp(-2.2f));
        const float x = mark.getX() + 5 + 20 * t, y = mark.getCentreY() - 9.0f * (1.0f - 0.72f * t) * std::sin(phase); if (i == 0) wave.startNewSubPath(x, y); else wave.lineTo(x, y); }
    g.setColour(kGround); g.strokePath(wave, PathStrokeType(2.2f, PathStrokeType::curved, PathStrokeType::rounded));
    g.setColour(kText); g.setFont(font(24, true)); g.drawText("KickAss", kMargin + 40, 12, 110, 30, Justification::centredLeft);
    g.setColour(kSoft); g.setFont(font(13)); g.drawText("by Fintonlabs", 156, 19, 120, 20, Justification::centredLeft);
    auto panel = [&](int x, int y, int w, int h) { const auto r = Rectangle<float>((float) x, (float) y, (float) w, (float) h); g.setColour(kRaised); g.fillRoundedRectangle(r, 6); g.setColour(kLine); g.drawRoundedRectangle(r.reduced(0.5f), 6, 1); };
    for (int k = 0; k < 5; ++k) panel(kPanelX[k], kPanelY, kPanelW[k], kPanelH);
    panel(kMargin, kCharY, kWidth - 2 * kMargin, kCharH);
    g.setFont(font(12));
    for (const auto& c : cells) { g.setColour(c.panel < 5 && !layerOn[c.panel] ? kSoft.withAlpha(0.45f) : kSoft); g.drawText(c.label, c.area, Justification::centred); }
    const char* heads[5] = { "Filter", "Drive", "Dynamics", "EQ", "Output" }; int at = 0;
    g.setColour(kText); g.setFont(font(14, true));
    for (const auto& c : cells) if (c.panel >= 5 && c.panel - 5 == at) { g.drawText(heads[at], c.area.getX() + 6, kCharY + 8, 120, 18, Justification::centredLeft); ++at; }
}

void Content::resized() {
    previous.setBounds(430, 14, 30, 28); preset.setBounds(466, 14, 300, 28); next.setBounds(772, 14, 30, 28); vary.setBounds(816, 14, 64, 28); wav.setBounds(894, 14, 104, 28);
    play.setBounds(kWidth - kMargin - 30 - 8 - 64, 14, 64, 28); info.setBounds(kWidth - kMargin - 30, 14, 30, 28);
    display.setBounds(kMargin, 60, kWidth - 2 * kMargin, 184);
}

KickAssEditor::KickAssEditor(KickAssProcessor& p) : AudioProcessorEditor(p), content(p), proc(p) {
    addAndMakeVisible(content); const int w = p.editorWidth.load();
    setResizable(true, true); setResizeLimits(920, roundToInt(920.0 * Content::kHeight / Content::kWidth), 2100, roundToInt(2100.0 * Content::kHeight / Content::kWidth));
    getConstrainer()->setFixedAspectRatio((double) Content::kWidth / Content::kHeight);
    setSize(w, roundToInt(w * (double) Content::kHeight / Content::kWidth));
}
void KickAssEditor::paint(Graphics& g) { g.fillAll(kGround); }
void KickAssEditor::resized() { content.setTransform(AffineTransform::scale((float) getWidth() / Content::kWidth)); proc.editorWidth = getWidth(); }

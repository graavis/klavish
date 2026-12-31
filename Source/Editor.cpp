// SPDX-License-Identifier: AGPL-3.0-only
#include "Editor.h"
#include <BinaryData.h>

namespace {
const juce::Colour paper (0xfff7f4ee), ink (0xff24262d), grey (0xff8b8d96), line (0xffe2ddd2), teal (0xff18a5a0), pink (0xffe5487b);
juce::Font font (float size, bool bold = false)
{
    static const auto r = juce::Typeface::createSystemTypefaceFor (BinaryData::MontserratRegular_ttf, BinaryData::MontserratRegular_ttfSize), b = juce::Typeface::createSystemTypefaceFor (BinaryData::MontserratBold_ttf, BinaryData::MontserratBold_ttfSize);
    return juce::Font (juce::FontOptions (bold ? b : r).withHeight (size));
}
}
Choices::Choices (juce::RangedAudioParameter& p, juce::StringArray n, juce::StringArray h, juce::Colour c) : names (n), hints (h), on (c), link (p, [this] (float v) { value = juce::roundToInt (v); repaint(); }) { link.sendInitialUpdate(); }
void Choices::mouseDown (const juce::MouseEvent& e) { link.setValueAsCompleteGesture ((float) at (e.getPosition())); }
void Choices::mouseMove (const juce::MouseEvent& e) { if (const int h = at (e.getPosition()); h != hover) { hover = h; repaint(); } }
void Choices::paint (juce::Graphics& g)
{
    const float w = (float) getWidth() / (float) names.size();
    for (int i = 0; i < names.size(); ++i)
    {
        auto r = juce::Rectangle<float> ((float) i * w, 0, w, (float) getHeight()).reduced (4, 1); const bool yes = i == value;
        g.setColour (yes ? on : hover == i ? line : juce::Colours::white); g.fillRoundedRectangle (r, 10); if (! yes) { g.setColour (line); g.drawRoundedRectangle (r.reduced (.5f), 10, 1); }
        g.setColour (yes ? juce::Colours::white : ink); g.setFont (font (17, true)); auto top = r.reduced (6, 9); g.drawText (names[i], top.removeFromTop (top.getHeight() * .52f), juce::Justification::centred);
        g.setColour (yes ? juce::Colours::white.withAlpha (.9f) : grey); g.setFont (font (12)); g.drawText (hints[i], top, juce::Justification::centred);
    }
}
PianoEditor::Look::Look() { setDefaultSansSerifTypeface (font (14).getTypefacePtr()); setColour (juce::Slider::textBoxTextColourId, ink); setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack); setColour (juce::Label::textColourId, ink);
    setColour (juce::TextButton::buttonColourId, pink); setColour (juce::TextButton::textColourOffId, juce::Colours::white); setColour (juce::TooltipWindow::backgroundColourId, ink); setColour (juce::TooltipWindow::textColourId, paper); }
void PianoEditor::Look::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    auto b = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (6); const float r = std::min (b.getWidth(), b.getHeight()) / 2, a = a0 + pos * (a1 - a0), zero = s.getMinimum() < 0 && s.getMaximum() == -s.getMinimum() ? (a0 + a1) / 2 : a0; const auto c = b.getCentre(); const float f = s.isEnabled() ? 1.0f : .35f;
    juce::Path back, front; back.addCentredArc (c.x, c.y, r - 3, r - 3, 0, a0, a1, true); front.addCentredArc (c.x, c.y, r - 3, r - 3, 0, std::min (zero, a), std::max (zero, a), true); const juce::PathStrokeType st (5, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    g.setColour (line); g.strokePath (back, st); g.setColour (teal.withMultipliedAlpha (f)); g.strokePath (front, st);
    g.setColour (juce::Colours::white); g.fillEllipse (juce::Rectangle<float> (2 * (r - 11), 2 * (r - 11)).withCentre (c)); g.setColour (ink.withMultipliedAlpha (f)); g.drawLine ({ c.getPointOnCircumference (r * .3f, a), c.getPointOnCircumference (r - 13, a) }, 3);
}
PianoEditor::PianoEditor (PianoProcessor& pp) : AudioProcessorEditor (pp), p (pp),
    sounds (*p.params.getParameter ("sound"), soundNames, { "clean Yamaha", "Steinway", "cuts through a busy mix", "90s glass on top" }, teal),
    endings (*p.params.getParameter ("ending"), endingNames, { "fades like a piano", "stops with the note", "stops, a bit gentler" }, pink),
    keyboard (p.keys, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&look); addAndMakeVisible (sounds); addAndMakeVisible (endings);
    const char *ids[] = { "release", "bright", "level" }, *names[] = { "Release", "Brightness", "Volume" };
    for (size_t i = 0; i < 3; ++i)
    {
        auto& k = knobs[i]; k.s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag); k.s.setColour (juce::Slider::textBoxTextColourId, ink); k.s.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack); k.s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 18); k.s.setTextValueSuffix (i ? " dB" : " ms"); k.name.setText (names[i], juce::dontSendNotification); k.name.setJustificationType (juce::Justification::centred); k.name.setFont (font (14, true));
        addAndMakeVisible (k.s); addAndMakeVisible (k.name); k.link = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.params, ids[i], k.s); k.s.setDoubleClickReturnValue (true, i ? 0 : 130);
    }
    knobs[0].s.setTooltip ("How long a note rings after you let go. Works with the Natural ending.");
    keyboard.setOctaveForMiddleC (3); keyboard.setAvailableRange (21, 108); keyboard.setScrollButtonsVisible (false); keyboard.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, teal.withAlpha (.7f)); keyboard.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, teal.withAlpha (.2f)); addAndMakeVisible (keyboard);
    get.setButtonText ("Download"); skip.setButtonText ("Skip"); skip.setColour (juce::TextButton::buttonColourId, grey); addChildComponent (get); addChildComponent (skip); get.onClick = [this] { updates->openPage(); }; skip.onClick = [this] { updates->dismiss(); refresh(); };
    updates->windowOpened(); setSize (760, 430); refresh(); startTimerHz (10);
}
PianoEditor::~PianoEditor() { setLookAndFeel (nullptr); }
void PianoEditor::timerCallback() { refresh(); }
void PianoEditor::refresh()
{
    const auto st = p.bank->state (packFor (p.sound())); const auto v = updates->notice(); const bool news = v.isNotEmpty(); const auto old = status;
    warn = st == Bank::missing; status = warn ? "Recordings not found. Please install Klavish again." : st != Bank::ready ? "Loading the piano..." : news ? "Klavish " + v + " is out" : juce::String();
    get.setVisible (news && st == Bank::ready); skip.setVisible (get.isVisible()); knobs[0].s.setEnabled (p.ending() == eRegular); knobs[0].name.setEnabled (p.ending() == eRegular); if (status != old) repaint();
}
void PianoEditor::mouseUp (const juce::MouseEvent& e)
{
    if (! nameArea.contains (e.getPosition()) || ! updates->available()) return;
    juce::PopupMenu m; m.addItem ("Tell me about new versions", true, updates->enabled(), [u = updates] { u->setEnabled (! u->enabled()); }); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMousePosition());
}
void PianoEditor::paint (juce::Graphics& g)
{
    g.fillAll (paper); g.setColour (ink); g.setFont (font (27, true)); g.drawText ("Klavish", nameArea, juce::Justification::centredLeft);
    g.setColour (grey); g.setFont (font (12)); g.drawText (KLAVISH_VERSION, nameArea.translated (112, 5), juce::Justification::centredLeft);
    g.setColour (warn ? pink : ink); g.setFont (font (14)); g.drawText (status, getLocalBounds().withHeight (62).withTrimmedRight (get.isVisible() ? 200 : 26), juce::Justification::centredRight);
    g.setColour (grey); g.setFont (font (13, true)); g.drawText ("Piano", 26, 64, 200, 18, juce::Justification::centredLeft); g.drawText ("When a note ends", 26, 160, 200, 18, juce::Justification::centredLeft);
}
void PianoEditor::resized()
{
    auto r = getLocalBounds(); nameArea = { 26, 14, 250, 36 }; get.setBounds (getWidth() - 190, 18, 94, 26); skip.setBounds (getWidth() - 90, 18, 64, 26);
    sounds.setBounds (22, 84, getWidth() - 44, 66); endings.setBounds (22, 180, 404, 66);
    for (int i = 0; i < 3; ++i) { const int x = 440 + i * 100; knobs[(size_t) i].name.setBounds (x, 158, 100, 18); knobs[(size_t) i].s.setBounds (x, 176, 100, 98); }
    keyboard.setBounds (r.removeFromBottom (138)); keyboard.setKeyWidth ((float) getWidth() / 52.0f);
}

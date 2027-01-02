// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include "Processor.h"
#include "Updates.h"
#include <bitset>

// The window is one drawing. Pianos, endings and keys are shapes in it; only the knobs and the update buttons are components.
class PianoEditor final : public juce::AudioProcessorEditor, public juce::TooltipClient, private juce::Timer
{
public:
    explicit PianoEditor (PianoProcessor&);
    ~PianoEditor() override;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent& e) override { press (e.position, e.mods.isPopupMenu()); }
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { letGo(); }
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override { hover = {}; repaint(); }
    juce::String getTooltip() override;
    void press (juce::Point<float>, bool menu = false); void letGo();      // also used by the tests

private:
    enum Kind { nothing, name, piano, ending, key };
    struct Spot { Kind kind = nothing; int index = 0; bool operator== (const Spot&) const = default; };
    struct Look : juce::LookAndFeel_V4 {
        Look();
        void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
        void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
        juce::Font getTextButtonFont (juce::TextButton&, int) override; juce::Font getLabelFont (juce::Label&) override; juce::Slider::SliderLayout getSliderLayout (juce::Slider&) override;
    };
    struct Key { int note; bool black; juce::Rectangle<float> box; };
    struct Shape { int index; juce::Path body; juce::Point<float> text; float size, width; };       // one piano sticker or ending
    void timerCallback() override; void refresh(); void layout(); Spot at (juce::Point<float>) const; void playKey (int note, float velocity);
    void drawStill (juce::Graphics&) const; void drawEye (juce::Graphics&) const; void drawKeys (juce::Graphics&) const; void drawTitle (juce::Graphics&) const; void drawButtons (juce::Graphics&) const;

    PianoProcessor& p; Look look; juce::SharedResourcePointer<updates::Checker> updates; juce::TooltipWindow tips { this, 600 };
    juce::ParameterAttachment soundLink, endingLink; int sound = 0, end = 0;
    struct Knob { juce::Slider s; std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> link; }; std::array<Knob, 3> knobs;
    juce::TextButton get { "DOWNLOAD" }, skip { "SKIP" }; juce::String status; bool warn = false;
    std::vector<Key> keys; std::vector<Shape> pianos, endings; juce::Path title; juce::AffineTransform board; juce::Image still; float stillScale = 0;
    std::bitset<128> down; Spot hover; int playing = -1;
    float gaze = 0, gazeTo = 0, jolt = 0, lid = 0; int blinkIn = 120;      // the eye follows what you play, the title jumps with it
};

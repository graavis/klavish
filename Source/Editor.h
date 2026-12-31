// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include "Processor.h"
#include "Updates.h"

// A row of choices for one parameter.
class Choices final : public juce::Component, public juce::SettableTooltipClient
{
public:
    Choices (juce::RangedAudioParameter& p, juce::StringArray names, juce::StringArray hints, juce::Colour on);
    void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override { hover = -1; repaint(); }
private:
    int at (juce::Point<int> p) const { return juce::jlimit (0, names.size() - 1, p.x * names.size() / juce::jmax (1, getWidth())); }
    juce::StringArray names, hints; juce::Colour on; int value = 0, hover = -1; juce::ParameterAttachment link;
};
class PianoEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PianoEditor (PianoProcessor&);
    ~PianoEditor() override;
    void paint (juce::Graphics&) override; void resized() override; void mouseUp (const juce::MouseEvent&) override;
private:
    struct Look : juce::LookAndFeel_V4 { Look(); void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override; };
    struct Knob { juce::Slider s; juce::Label name; std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> link; };
    void timerCallback() override; void refresh();
    PianoProcessor& p; Look look; juce::SharedResourcePointer<updates::Checker> updates; juce::TooltipWindow tips { this, 600 };
    Choices sounds, endings; std::array<Knob, 3> knobs; juce::MidiKeyboardComponent keyboard; juce::TextButton get, skip; juce::String status; bool warn = false;
    juce::Rectangle<int> nameArea;
};

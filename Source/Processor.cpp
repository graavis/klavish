// SPDX-License-Identifier: AGPL-3.0-only
#include "Processor.h"
#include "Editor.h"

static juce::AudioProcessorValueTreeState::ParameterLayout layout()
{
    using namespace juce; using P = ParameterID; auto num = [] (int places, const char* unit) { return AudioParameterFloatAttributes().withLabel (unit).withStringFromValueFunction ([places] (float v, int) { return String (v, places); }); };
    NormalisableRange<float> rel (30, 2000, 1); rel.setSkewForCentre (250);
    return { std::make_unique<AudioParameterChoice> (P { "sound", 1 }, "Sound", soundNames, sYamaha),
             std::make_unique<AudioParameterChoice> (P { "ending", 1 }, "Note ending", endingNames, eTight),
             std::make_unique<AudioParameterFloat> (P { "release", 1 }, "Release", rel, 130.0f, num (0, "ms")),
             std::make_unique<AudioParameterFloat> (P { "bright", 1 }, "Brightness", NormalisableRange<float> (-10, 10, .1f), 0.0f, num (1, "dB")),
             std::make_unique<AudioParameterFloat> (P { "level", 1 }, "Volume", NormalisableRange<float> (-30, 12, .1f), 0.0f, num (1, "dB")) };
}
PianoProcessor::PianoProcessor() : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)), params (*this, nullptr, "Klavish", layout()),
    pSound (params.getRawParameterValue ("sound")), pEnding (params.getRawParameterValue ("ending")), pRelease (params.getRawParameterValue ("release")), pBright (params.getRawParameterValue ("bright")), pLevel (params.getRawParameterValue ("level"))
{
    params.addParameterListener ("sound", this); bank->want (packFor (sound()));
}
PianoProcessor::~PianoProcessor() { params.removeParameterListener ("sound", this); cancelPendingUpdate(); }

static constexpr float loudness = .35f;                 // a loud two-handed chord stays under full scale at Volume 0
void PianoProcessor::prepareToPlay (double sr, int block)
{
    engine.prepare (sr, block); level.reset (sr, .02); level.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pLevel->load()) * loudness);
    bank->want (packFor (sound()));
}
void PianoProcessor::processBlock (juce::AudioBuffer<float>& a, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals quiet; const int n = a.getNumSamples(); a.clear(); if (n == 0 || a.getNumChannels() < 2) return;
    keys.processNextMidiBuffer (midi, 0, n, true);
    const Engine::Settings s { sound(), ending(), pRelease->load() * .001f, pBright->load() };
    if (isNonRealtime() && bank->get (packFor (s.sound)) == nullptr) { bank->want (packFor (s.sound)); bank->waitFor (packFor (s.sound)); }   // a bounce must not start before the recordings are in
    auto *l = a.getWritePointer (0), *r = a.getWritePointer (1); int at = 0;
    for (const auto e : midi)
    {
        const int to = juce::jlimit (at, n, e.samplePosition); if (to > at) { engine.render (l + at, r + at, to - at, s); at = to; }
        engine.midi (e.getMessage(), *bank, s);
    }
    if (at < n) engine.render (l + at, r + at, n - at, s);
    level.setTargetValue (juce::Decibels::decibelsToGain (pLevel->load()) * loudness); level.applyGain (a, n); midi.clear();
}
void PianoProcessor::getStateInformation (juce::MemoryBlock& m) { if (auto x = params.copyState().createXml()) copyXmlToBinary (*x, m); }
void PianoProcessor::setStateInformation (const void* d, int n) { if (auto x = getXmlFromBinary (d, n); x != nullptr && x->hasTagName (params.state.getType())) { params.replaceState (juce::ValueTree::fromXml (*x)); bank->want (packFor (sound())); } }
juce::AudioProcessorEditor* PianoProcessor::createEditor() { return new PianoEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PianoProcessor(); }

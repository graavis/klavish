// SPDX-License-Identifier: AGPL-3.0-only
// The recordings. One copy in memory for every Klavish open in the same music app, read on a thread of its own.
#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
#include <atomic>
#include <map>
#include <memory>
#include <vector>

struct Sample { int key = 60, layer = 0; float gain = 1; double rate = 48000; int length = 0; std::vector<juce::int16> data; };   // stereo, interleaved

struct Pack
{
    std::vector<std::unique_ptr<Sample>> samples;
    std::map<int, std::vector<const Sample*>> byKey;             // layers from soft to loud
    std::map<int, std::array<float, 16>> levels;                 // Yamaha only: how loud each of the 16 recorded layers was
    int nearestKey (int note) const
    {
        int best = byKey.begin()->first;
        for (auto& k : byKey) if (std::abs (k.first - note) < std::abs (best - note)) best = k.first;
        return best;
    }
};

class Bank : private juce::Thread
{
public:
    enum Which { yamaha, steinway, numPacks };
    enum State { idle, loading, ready, missing };
    Bank() : Thread ("Klavish recordings") {}
    ~Bank() override { stopThread (-1); }
    const Pack* get (int w) const { return pack[(size_t) w].load (std::memory_order_acquire); }
    State state (int w) const { return (State) states[(size_t) w].load(); }
    void want (int w)                                           // not from the audio thread
    {
        const juce::ScopedLock l (lock); int expected = idle;
        if (states[(size_t) w].compare_exchange_strong (expected, loading)) { if (! isThreadRunning()) startThread(); notify(); }
    }
    void waitFor (int w) const { for (int i = 0; i < 3000 && state (w) == loading; ++i) juce::Thread::sleep (10); }

    static juce::File find (const juce::String& file)
    {
        const auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
        juce::Array<juce::File> places;
        if (const auto e = juce::SystemStats::getEnvironmentVariable ("KLAVISH_SAMPLES", {}); e.isNotEmpty()) places.add (juce::File (e));
       #if JUCE_MAC
        places.add (juce::File ("/Library/Application Support/Klavish"));
        places.add (juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Library/Application Support/Klavish"));
       #else
        places.add (juce::File::getSpecialLocation (juce::File::commonApplicationDataDirectory).getChildFile ("Klavish"));
        places.add (juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Klavish"));
       #endif
        places.add (exe.getParentDirectory().getParentDirectory().getChildFile ("Resources")); places.add (exe.getParentDirectory());
        for (auto& p : places) if (p.getChildFile (file).existsAsFile()) return p.getChildFile (file);
        return {};
    }

private:
    void run() override
    {
        while (! threadShouldExit())
        {
            for (int w = 0; w < numPacks; ++w)
                if (states[(size_t) w] == loading)
                {
                    auto p = read (find (w == yamaha ? "yamaha.piano" : "steinway.piano")); if (threadShouldExit()) return;
                    if (p != nullptr) { owned[(size_t) w] = std::move (p); pack[(size_t) w].store (owned[(size_t) w].get(), std::memory_order_release); states[(size_t) w] = ready; }
                    else states[(size_t) w] = missing;
                }
            wait (-1);
        }
    }
    std::unique_ptr<Pack> read (const juce::File& f) const
    {
        if (! f.existsAsFile()) return {};
        juce::ZipFile zip (f); auto text = [&] (const char* n) { std::unique_ptr<juce::InputStream> s (zip.createStreamForEntry (zip.getIndexOfFileName (n))); return s ? s->readEntireStreamAsString() : juce::String(); };
        const auto list = juce::JSON::parse (text ("list.json")); auto* files = list["files"].getArray(); if (files == nullptr || files->isEmpty()) return {};
        auto p = std::make_unique<Pack>(); juce::FlacAudioFormat flac;
        for (auto& e : *files)
        {
            if (threadShouldExit()) return {};
            auto* s = zip.createStreamForEntry (zip.getIndexOfFileName (e["file"].toString())); if (s == nullptr) return {};
            auto bytes = std::make_unique<juce::MemoryBlock>(); s->readIntoMemoryBlock (*bytes); delete s;
            std::unique_ptr<juce::AudioFormatReader> r (flac.createReaderFor (new juce::MemoryInputStream (*bytes, false), true));
            if (r == nullptr || r->numChannels != 2 || r->lengthInSamples < 1000) return {};
            auto a = std::make_unique<Sample>(); a->key = e["key"]; a->layer = e["layer"]; a->gain = (float) (double) e["gain"] / 32768.0f; a->rate = r->sampleRate; a->length = (int) r->lengthInSamples;
            juce::AudioBuffer<float> b (2, a->length); r->read (&b, 0, a->length, 0, true, true); a->data.resize ((size_t) a->length * 2);
            for (int c = 0; c < 2; ++c) { auto* in = b.getReadPointer (c); for (int i = 0; i < a->length; ++i) a->data[(size_t) (i * 2 + c)] = (juce::int16) juce::jlimit (-32768, 32767, juce::roundToInt (in[i] * 32768.0f)); }
            p->byKey[a->key].push_back (a.get()); p->samples.push_back (std::move (a));
        }
        for (auto& k : p->byKey) std::sort (k.second.begin(), k.second.end(), [] (auto* a, auto* b) { return a->layer < b->layer; });
        if (auto* o = list["levels"].getDynamicObject()) for (auto& kv : o->getProperties()) if (auto* v = kv.value.getArray(); v != nullptr && v->size() == 16) for (int i = 0; i < 16; ++i) p->levels[kv.name.toString().getIntValue()][(size_t) i] = (float) (double) (*v)[i];
        return p;
    }
    juce::CriticalSection lock;
    std::array<std::unique_ptr<Pack>, numPacks> owned; std::array<std::atomic<const Pack*>, numPacks> pack {}; std::array<std::atomic<int>, numPacks> states {};
};

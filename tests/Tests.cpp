// SPDX-License-Identifier: AGPL-3.0-only
// usage: Tests <folder for pictures and audio>. Needs KLAVISH_SAMPLES to point at the sample packs.
#include "../Source/Processor.h"
#include "../Source/Editor.h"
#include <iostream>
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();
static int bad = 0; static void check (bool ok, const juce::String& what) { std::cout << (ok ? "ok    " : "FAIL  ") << what << std::endl; bad += ! ok; }
struct N { double at, len; int key, vel; };
static void set (PianoProcessor& p, const char* id, float v) { auto* q = p.params.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }
static juce::AudioBuffer<float> play (PianoProcessor& p, const std::vector<N>& notes, double seconds, double sr = 48000, int block = 256, const juce::MidiBuffer& extra = {})
{
    juce::MidiBuffer all (extra); for (auto& n : notes) { all.addEvent (juce::MidiMessage::noteOn (1, n.key, (juce::uint8) n.vel), (int) (n.at * sr)); all.addEvent (juce::MidiMessage::noteOff (1, n.key), (int) ((n.at + n.len) * sr)); }
    p.setNonRealtime (true); p.setRateAndBufferSizeDetails (sr, block); p.prepareToPlay (sr, block); const int total = (int) (seconds * sr); juce::AudioBuffer<float> out (2, total);
    for (int i = 0; i < total; i += block) { const int n = std::min (block, total - i); juce::AudioBuffer<float> b (2, n); juce::MidiBuffer m; m.addEvents (all, i, n, -i); p.processBlock (b, m); for (int c = 0; c < 2; ++c) out.copyFrom (c, i, b, c, 0, n); }
    return out;
}
static float peak (const juce::AudioBuffer<float>& b, double from, double to, double sr = 48000) { return b.getMagnitude ((int) (from * sr), (int) ((to - from) * sr)); }
static double pitch (const juce::AudioBuffer<float>& b, double f, double sr)      // cents away from f, from the strongest nearby bin
{
    double best = 0, at = 0; const int s0 = (int) (.15 * sr), n = (int) (.8 * sr); auto* x = b.getReadPointer (0);
    for (double c = -40; c <= 40; c += 1) { const double g = f * std::pow (2, c / 1200); double re = 0, im = 0; for (int i = 0; i < n; ++i) { const double w = .5 - .5 * std::cos (6.283185307 * i / n), ph = 6.283185307 * g * i / sr; re += w * x[s0 + i] * std::cos (ph); im += w * x[s0 + i] * std::sin (ph); } if (const double m = re * re + im * im; m > best) { best = m; at = c; } }
    return at;
}
static void save (const juce::AudioBuffer<float>& b, juce::File f, double sr = 48000)
{
    f.deleteFile(); std::unique_ptr<juce::OutputStream> s (f.createOutputStream()); juce::WavAudioFormat w; if (auto wr = w.createWriterFor (s, juce::AudioFormatWriterOptions().withSampleRate (sr).withNumChannels (2).withBitsPerSample (24))) wr->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
}
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui; const juce::File dir (juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "test-out")); dir.createDirectory();
    if (argc == 6 && juce::String (argv[1]) == "render")      // render <in.mid> <out.wav> <sound> <ending>
    {
        PianoProcessor q; set (q, "sound", (float) juce::String (argv[4]).getIntValue()); set (q, "ending", (float) juce::String (argv[5]).getIntValue()); juce::MidiFile f; juce::FileInputStream in ((juce::File (argv[2]))); if (! in.openedOk() || ! f.readFrom (in)) return 1; f.convertTimestampTicksToSeconds();
        std::vector<N> notes; double end = 0; for (int t = 0; t < f.getNumTracks(); ++t) for (auto* e : *f.getTrack (t)) if (e->message.isNoteOn() && e->noteOffObject != nullptr) { const double a = e->message.getTimeStamp(), b = e->noteOffObject->message.getTimeStamp(); notes.push_back ({ a, b - a, e->message.getNoteNumber(), e->message.getVelocity() }); end = std::max (end, b); }
        const auto b = play (q, notes, end + 1); std::cout << argv[3] << " peak " << b.getMagnitude (0, b.getNumSamples()) << std::endl; save (b, juce::File (argv[3])); return 0;
    }
    if (argc >= 4 && juce::String (argv[1]) == "film")      // film <in.mid> <folder> [sound ending seconds]: the window while it plays, 15 pictures a second. Without the numbers it switches piano halfway
    {
        const auto num = [&] (int i, int other) { return argc == 7 ? juce::String (argv[i]).getIntValue() : other; }; PianoProcessor q; set (q, "sound", (float) num (4, 0)); set (q, "ending", (float) num (5, 1)); q.bank->want (0); q.bank->want (1); q.bank->waitFor (0); q.bank->waitFor (1); juce::MidiFile f; juce::FileInputStream in ((juce::File (argv[2]))); if (! in.openedOk() || ! f.readFrom (in)) return 1; f.convertTimestampTicksToSeconds(); juce::MidiMessageSequence all; for (int t = 0; t < f.getNumTracks(); ++t) all.addSequence (*f.getTrack (t), 0);
        const juce::File to (argv[3]); to.createDirectory(); std::unique_ptr<juce::AudioProcessorEditor> e (q.createEditor()); auto* mm = juce::MessageManager::getInstance(); mm->runDispatchLoopUntil (300); const auto t0 = juce::Time::getMillisecondCounterHiRes(); int at = 0;
        for (int i = 0; i < num (6, 8) * 15; ++i)
        {
            const double now = i / 15.0; if (i == 60 && argc == 4) set (q, "sound", 3); for (; at < all.getNumEvents() && all.getEventTime (at) <= now; ++at) { const auto& m = all.getEventPointer (at)->message; if (m.isNoteOnOrOff()) q.keys.processNextMidiEvent (m); }
            mm->runDispatchLoopUntil (std::max (1, (int) (t0 + now * 1000 + 66 - juce::Time::getMillisecondCounterHiRes()))); juce::FileOutputStream o (to.getChildFile (juce::String (i).paddedLeft ('0', 4) + ".png")); juce::PNGImageFormat().writeImageToStream (e->createComponentSnapshot (e->getLocalBounds(), true, 1), o);
        }
        return 0;
    }
    if (argc == 2 && juce::String (argv[1]) == "updates")      // asks the real GitHub, as a copy that is older than any release
    {
        const auto ask = [&] (const char* mine, juce::String& page) { updates::Config c; c.repo = "graavis/klavish"; c.fake = {}; c.current = mine; c.settings = juce::File::createTempFile ("json"); c.open = [&page] (const juce::String& u) { page = u; }; updates::Checker u (c); u.windowOpened(); for (int i = 0; i < 150 && u.rounds == 0; ++i) juce::Thread::sleep (100); u.openPage(); const auto n = u.notice(); c.settings.deleteFile(); return n; };
        juce::String page, other; const auto n = ask ("0.1.0", page); check (n.isNotEmpty() && page == "https://github.com/graavis/klavish/releases/tag/v" + n, "0.1.0 is told about " + n + ", and Download opens " + page);
        check (ask (n.toRawUTF8(), other).isEmpty(), n + " is told nothing"); return bad;
    }
    PianoProcessor p; const auto t0 = juce::Time::getMillisecondCounterHiRes(); p.bank->want (0); p.bank->want (1); p.bank->waitFor (0); p.bank->waitFor (1);
    check (p.bank->state (0) == Bank::ready && p.bank->state (1) == Bank::ready, "both pianos load, in " + juce::String ((juce::Time::getMillisecondCounterHiRes() - t0) / 1000, 1) + " s"); if (bad) return 1;
    size_t bytes = 0; for (int w = 0; w < 2; ++w) for (auto& s : p.bank->get (w)->samples) bytes += s->data.size() * 2; std::cout << "      memory: " << (bytes >> 20) << " MB for both" << std::endl;

    for (int s = 0; s < numSounds; ++s)
    {
        set (p, "sound", (float) s);
        for (int e = 0; e < numEndings; ++e)
        {
            set (p, "ending", (float) e); const auto b = play (p, { { .1, .5, 64, 100 } }, 2.5); const float held = peak (b, .55, .6); juce::String t;
            for (double ms : { 10., 30., 60., 100., 300. }) t << juce::String (juce::roundToInt (juce::Decibels::gainToDecibels (peak (b, .6 + ms / 1000, .605 + ms / 1000) / held, -120.0f))) << " ";
            const float at35 = peak (b, .635, .7), at95 = peak (b, .695, .75), late = peak (b, 2.2, 2.4);
            check (held > .01f && late < 1e-4f && (e == eTight ? at35 < held * .02f : e == eSoft ? at35 > held * .1f && at95 < held * .02f : at95 > held * .2f), soundNames[s] + " / " + endingNames[e] + ", dB at 10 30 60 100 300 ms after the note: " + t);
        }
        // low strings: the second partial carries the pitch, the first is weak and sits lower
        set (p, "ending", eRegular); juce::String cents; double worst = 0; for (int k : { 45, 57, 60, 64, 69, 74, 79, 84 }) { const int h = k < 48 ? 2 : 1; const double c = pitch (play (p, { { 0, 1.2, k, 100 } }, 1.2), h * 440 * std::pow (2, (k - 69) / 12.0), 48000); worst = std::max (worst, std::abs (c)); cents << juce::roundToInt (c) << " "; }
        check (worst <= 15, soundNames[s] + " in tune, cents: " + cents);
        float last = 0; bool up = true; juce::String lv; for (int v : { 10, 30, 50, 70, 90, 110, 127 }) { const auto b = play (p, { { 0, .5, 64, v } }, .5); const float r = b.getRMSLevel (0, 0, 14400); up = up && r > last; last = r; lv << juce::String (juce::roundToInt (juce::Decibels::gainToDecibels (r))) << " "; } check (up, soundNames[s] + " gets louder with velocity, dB: " + lv);
        float top = 0; std::vector<N> chord; for (int k : { 33, 45, 57, 60, 64, 69, 72, 76, 81 }) chord.push_back ({ 0, 1, k, 115 }); top = play (p, chord, 1).getMagnitude (0, 48000); check (top < 1 && top > .2f, soundNames[s] + " loud nine-note chord peaks at " + juce::String (top, 2));
    }
    set (p, "sound", 0); set (p, "ending", eTight);
    { juce::MidiBuffer m; m.addEvent (juce::MidiMessage::controllerEvent (1, 64, 127), 0); m.addEvent (juce::MidiMessage::controllerEvent (1, 64, 0), 48000); const auto b = play (p, { { .1, .2, 60, 100 } }, 1.5, 48000, 256, m); check (peak (b, .8, .95) > .01f && peak (b, 1.05, 1.4) < 1e-4f, "the sustain pedal holds a note, letting go stops it"); }
    { std::vector<N> n; for (int i = 0; i < 400; ++i) n.push_back ({ i * .005, .5, 30 + (i * 7) % 60, 90 }); set (p, "ending", eRegular); const auto t = juce::Time::getMillisecondCounterHiRes(); const auto b = play (p, n, 3); const double ms = juce::Time::getMillisecondCounterHiRes() - t; bool fine = true; for (int i = 0; i < b.getNumSamples(); ++i) fine = fine && std::isfinite (b.getSample (0, i)); check (fine && ms < 1500, "400 fast notes: 3 s of audio took " + juce::String (ms / 1000, 2) + " s"); }
    { set (p, "ending", eTight); const std::vector<N> n { { .0, .3, 60, 100 }, { .11, .3, 67, 80 }, { .5, .2, 60, 120 } }; const auto a = play (p, n, 1, 48000, 512), b = play (p, n, 1, 48000, 37); float d = 0; for (int i = 0; i < 48000; ++i) d = std::max (d, std::abs (a.getSample (0, i) - b.getSample (0, i))); check (d < .01f, "same sound at any buffer size, largest difference " + juce::String (d, 5)); }
    for (double sr : { 44100., 96000. }) { const auto b = play (p, { { 0, 1.2, 69, 100 } }, 1.2, sr); check (std::abs (pitch (b, 440, sr)) <= 15, "in tune at " + juce::String (sr)); }
    { set (p, "sound", 2); set (p, "bright", 3.5f); juce::MemoryBlock m; p.getStateInformation (m); PianoProcessor q; q.setStateInformation (m.getData(), (int) m.getSize()); check (q.sound() == 2 && std::abs (q.params.getRawParameterValue ("bright")->load() - 3.5f) < .01f, "a saved song keeps the settings"); set (p, "bright", 0); set (p, "sound", 0); }
    {
        std::unique_ptr<juce::AudioProcessorEditor> made (p.createEditor()); auto& e = dynamic_cast<PianoEditor&> (*made); const auto wait = [] (int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); };
        const auto shot = [&] (const char* name) { juce::PNGImageFormat png; auto f = dir.getChildFile (name); f.deleteFile(); juce::FileOutputStream o (f); return png.writeImageToStream (e.createComponentSnapshot (e.getLocalBounds(), true, 2), o); };
        const auto set = [&] (const char* id, int v) { auto* q = p.params.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 ((float) v)); wait (50); };
        set ("sound", 0); set ("ending", 1); wait (900); check (shot ("window.png"), "the window opens");
        e.press ({ 820, 295 }); e.letGo(); wait (50); check (p.sound() == 1, "clicking a piano chooses it");
        e.press ({ 100, 500 }); e.letGo(); wait (50); check (p.ending() == 0, "clicking an ending chooses it");
        p.keys.reset(); e.press ({ 350, 430 }); int n = -1; for (int i = 0; i < 128; ++i) if (p.keys.isNoteOn (1, i)) n = i; check (n > 0, "clicking a key plays it"); wait (400); shot ("window-regular.png"); e.letGo(); check (! p.keys.isNoteOn (1, n), "letting go stops it");
        set ("sound", 3); set ("ending", 2); wait (900); shot ("window-bell.png"); set ("sound", 2); wait (900); shot ("window-bright.png"); set ("sound", 0); set ("ending", 1);
    }
    {   // the update notice, with a made-up newer version and no network
        updates::Config c; c.fake = "9.9.9"; updates::Checker u (c); check (u.notice() == "9.9.9", "a newer version is announced"); u.dismiss(); check (u.notice().isEmpty(), "Skip hides it");
        c.fake = "0.0.1"; updates::Checker old (c); check (old.notice().isEmpty(), "an older version is not");
        updates::Config none; none.repo = ""; updates::Checker off (none); off.windowOpened(); juce::Thread::sleep (200); check (! off.available() && off.requests == 0, "with no repository set, nothing touches the network");
    }
    std::cout << (bad ? juce::String (bad) + " failed" : juce::String ("all passed")) << std::endl; return bad ? 1 : 0;
}

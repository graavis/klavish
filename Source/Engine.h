// SPDX-License-Identifier: AGPL-3.0-only
// Notes to sound. Dry on purpose: no reverb, no compressor, no saturation, only recordings, light EQ and the note endings.
#pragma once
#include "Samples.h"
#include <array>
#include <cmath>

enum Sound { sYamaha, sSteinway, sBright, sBell, numSounds };        // saved in projects: only ever add to the end
enum Ending { eRegular, eTight, eSoft, numEndings };
inline int packFor (int sound) { return sound == sSteinway ? Bank::steinway : Bank::yamaha; }

struct Eq                                                           // one biquad for two channels
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0; std::array<double, 2> z1 {}, z2 {};
    enum Kind { peak, shelf, high };
    void set (Kind k, double f, double db, double q, double sr)
    {
        f = std::min (f, sr * .45); const double A = std::pow (10, db / 40), w = 2 * juce::MathConstants<double>::pi * f / sr, c = std::cos (w), a = std::sin (w) / (2 * q), r = 2 * std::sqrt (A) * a; double a0;
        if (k == peak)       { b0 = 1 + a * A; b1 = -2 * c; b2 = 1 - a * A; a0 = 1 + a / A; a1 = -2 * c; a2 = 1 - a / A; }
        else if (k == shelf) { b0 = A * ((A + 1) + (A - 1) * c + r); b1 = -2 * A * ((A - 1) + (A + 1) * c); b2 = A * ((A + 1) + (A - 1) * c - r); a0 = (A + 1) - (A - 1) * c + r; a1 = 2 * ((A - 1) - (A + 1) * c); a2 = (A + 1) - (A - 1) * c - r; }
        else                 { b0 = b2 = (1 + c) / 2; b1 = -(1 + c); a0 = 1 + a; a1 = -2 * c; a2 = 1 - a; }
        b0 /= a0; b1 /= a0; b2 /= a0; a1 /= a0; a2 /= a0;
    }
    void clear() { z1 = {}; z2 = {}; }
    void run (float* x, int n, int ch)
    {
        auto &s1 = z1[(size_t) ch], &s2 = z2[(size_t) ch];
        for (int i = 0; i < n; ++i) { const double in = x[i], y = b0 * in + s1; s1 = b1 * in - a1 * y + s2; s2 = b2 * in - a2 * y; x[i] = (float) y; }
        if (std::abs (s1) + std::abs (s2) < 1e-15) s1 = s2 = 0;
    }
};

class Engine
{
public:
    struct Settings { int sound = sYamaha, ending = eTight; float release = .13f, bright = 0; };
    static constexpr int numVoices = 128, softLimit = 96, taps = 8, phases = 512;

    Engine()
    {
        auto bessel = [] (double x) { double s = 1, t = 1; for (int k = 1; k < 25; ++k) { t *= x / (2 * k) * x / (2 * k); s += t; } return s; };
        for (int p = 0; p <= phases; ++p)
        {
            double sum = 0, v[taps];
            for (int i = 0; i < taps; ++i)
            {
                const double d = i - (taps / 2 - 1) - (double) p / phases, u = d / (taps / 2), x = juce::MathConstants<double>::pi * d * .94;
                v[i] = (std::abs (d) < 1e-9 ? 1 : std::sin (x) / x) * (std::abs (u) < 1 ? bessel (6.5 * std::sqrt (1 - u * u)) : 0); sum += v[i];
            }
            for (int i = 0; i < taps; ++i) kernel[(size_t) p][(size_t) i] = (float) (v[i] / sum);
        }
    }
    void prepare (double sampleRate, int block)
    {
        sr = sampleRate; for (auto& b : bus) b.setSize (2, std::max (block, 32)); reset(); shown = 99;
        natural[0].set (Eq::high, 28, 0, .707, sr); natural[1].set (Eq::peak, 280, -1.5, .7, sr); natural[2].set (Eq::shelf, 5000, 3.5, .707, sr);
        pop[0].set (Eq::high, 110, 0, .707, sr); pop[1].set (Eq::peak, 330, -4, .8, sr); pop[2].set (Eq::peak, 2400, 4, .8, sr); pop[3].set (Eq::shelf, 5000, 8, .707, sr);
    }
    void reset() { for (auto& v : voices) v.on = false; for (auto& e : natural) e.clear(); for (auto& e : pop) e.clear(); tilt.clear(); pedal = false; bend = 1; }
    int active() const { int n = 0; for (auto& v : voices) n += v.on; return n; }

    void midi (const juce::MidiMessage& m, const Bank& bank, const Settings& s)
    {
        if (m.isNoteOn()) start (m.getNoteNumber(), m.getVelocity(), bank, s);
        else if (m.isNoteOff()) stop (m.getNoteNumber(), s);
        else if (m.isSustainPedalOn()) pedal = true;
        else if (m.isSustainPedalOff()) { pedal = false; for (auto& v : voices) if (v.on && v.sustained) end (v, s); }
        else if (m.isPitchWheel()) bend = std::pow (2.0, (m.getPitchWheelValue() - 8192) / 8192.0 * 2 / 12);
        else if (m.isAllNotesOff()) for (auto& v : voices) { if (v.on && ! v.ending) end (v, s); }
        else if (m.isAllSoundOff()) for (auto& v : voices) { if (v.on) fade (v, .004); }
    }
    void render (float* l, float* r, int n, const Settings& s)       // adds nothing: replaces what is in l and r
    {
        if (std::abs (s.bright - shown) > .01f) { shown = s.bright; tilt.set (Eq::shelf, 3500, shown, .6, sr); }
        for (int at = 0; at < n;)
        {
            const int m = std::min (n - at, bus[0].getNumSamples()); for (auto& b : bus) b.clear (0, m);
            for (auto& v : voices) if (v.on) voice (v, bus[v.sound >= sBright ? 1 : 0], m);
            for (int c = 0; c < 2; ++c)
            {
                auto *a = bus[0].getWritePointer (c), *b = bus[1].getWritePointer (c), *o = (c ? r : l) + at;
                for (auto& e : natural) e.run (a, m, c);
                for (auto& e : pop) e.run (b, m, c);
                for (int i = 0; i < m; ++i) o[i] = a[i] + b[i];
                tilt.run (o, m, c);
            }
            at += m;
        }
    }

private:
    struct Voice
    {
        const Sample* s = nullptr; double pos = 0, inc = 1; float gain = 0; int note = 0, sound = 0; juce::uint32 age = 0;
        bool on = false, ending = false, sustained = false, smooth = false; double t = 0, endT = 0, endLen = 0, bellF = 0, bellRatio = 0, bellGain = 0;
    };
    void start (int note, int vel, const Bank& bank, const Settings& s)
    {
        auto* pack = bank.get (packFor (s.sound)); if (pack == nullptr || note < 9 || note > 120) return;
        for (auto& v : voices) if (v.on && v.note == note && ! v.ending) end (v, s);          // the same key again
        Voice* v = nullptr; int busy = 0; Voice* oldest = nullptr;
        for (auto& x : voices) { if (! x.on) { if (v == nullptr) v = &x; continue; } ++busy; if (! (x.ending && x.endLen < .01) && (oldest == nullptr || std::make_pair (! x.ending, x.age) < std::make_pair (! oldest->ending, oldest->age))) oldest = &x; }
        if (busy >= softLimit && oldest != nullptr) fade (*oldest, .004);
        if (v == nullptr) return;

        const int key = pack->nearestKey (note); auto& layers = pack->byKey.at (key); const Sample* smp = layers.front(); float g; const double x = vel / 127.0;
        if (s.sound == sSteinway)
        {
            const int want = vel < 62 ? 2 : vel < 100 ? 3 : 4; for (auto* l : layers) if (l->layer <= want) smp = l;
            g = (float) std::pow (10, (x - 1) * 24 / 20);
        }
        else
        {
            const int want = s.sound == sYamaha ? juce::jlimit (1, 16, (vel + 7) / 8) : juce::jlimit (12, 16, 12 + juce::roundToInt (x * 4));
            for (auto* l : layers) if (std::abs (l->layer - want) < std::abs (smp->layer - want)) smp = l;
            auto& lv = pack->levels.at (key); g = (float) std::pow (x, s.sound == sYamaha ? .9 : .8) * lv[(size_t) want - 1] / lv[(size_t) smp->layer - 1];
        }
        *v = {}; v->s = smp; v->gain = g * smp->gain; v->inc = std::pow (2, (note - key) / 12.0) * smp->rate / sr; v->note = note; v->sound = s.sound; v->age = ++clock; v->on = true;
        if (s.sound == sBell)
        {
            v->bellF = 440 * std::pow (2, (note - 69) / 12.0); v->bellRatio = v->bellF * 15 < 15000 ? 14 : v->bellF * 8 < 15000 ? 7 : 3; v->bellGain = .05 * x;
        }
    }
    void stop (int note, const Settings& s) { for (auto& v : voices) if (v.on && v.note == note && ! v.ending && ! v.sustained) { if (pedal) v.sustained = true; else end (v, s); } }
    void end (Voice& v, const Settings& s) { v.ending = true; v.sustained = false; v.endT = 0; v.smooth = s.ending != eRegular; v.endLen = s.ending == eTight ? .028 : s.ending == eSoft ? .085 : (double) s.release; }
    void fade (Voice& v, double secs) { if (v.ending && v.smooth && v.endLen <= secs) return; const float now = level (v); v.gain *= now; v.bellGain *= now; v.ending = true; v.smooth = true; v.endT = 0; v.endLen = secs; }
    static float level (const Voice& v) { if (! v.ending) return 1; const double u = v.endT / v.endLen; return (float) (v.smooth ? (u >= 1 ? 0 : .5 + .5 * std::cos (juce::MathConstants<double>::pi * u)) : std::exp (-u)); }

    void voice (Voice& v, juce::AudioBuffer<float>& out, int n)
    {
        const double dt = 1 / sr, inc = v.inc * bend, tau = 2 * juce::MathConstants<double>::pi; const bool isPop = v.sound >= sBright; const auto* d = v.s->data.data(); auto *l = out.getWritePointer (0), *r = out.getWritePointer (1);
        for (int i = 0; i < n;)
        {
            const int m = std::min (n - i, 16);                       // envelopes move in straight lines over 16 samples
            auto env = [&] { return level (v) * (isPop ? (float) std::exp (-v.t / 1.6) : 1.0f); };
            const float e0 = env(); v.t += m * dt; if (v.ending) v.endT += m * dt; const float e1 = env(), step = (e1 - e0) / (float) m;
            for (int k = 0; k < m; ++k)
            {
                const int ip = (int) v.pos; if (ip + taps / 2 >= v.s->length) { v.on = false; return; }
                const double fp = (v.pos - ip) * phases; const int p = (int) fp; const float f = (float) (fp - p); auto &a = kernel[(size_t) p], &b = kernel[(size_t) p + 1]; float sl = 0, sr_ = 0;
                for (int q = 0; q < taps; ++q) { const int j = ip + q - (taps / 2 - 1); if (j < 0) continue; const float w = a[(size_t) q] + f * (b[(size_t) q] - a[(size_t) q]); sl += w * d[j * 2]; sr_ += w * d[j * 2 + 1]; }
                const float g = (e0 + step * (float) k); l[i + k] += sl * v.gain * g; r[i + k] += sr_ * v.gain * g; v.pos += inc;
            }
            if (v.bellGain > 0)
                for (int k = 0; k < m; ++k)
                {
                    const double t = v.t + (k - m) * dt, ph = std::fmod (v.bellF * t, 1.0) * tau, y = std::sin (ph + .8 * std::exp (-t / .08) * std::sin (std::fmod (v.bellF * v.bellRatio * t, 1.0) * tau)) * std::exp (-t / .5) * std::min (1.0, t / .0015) * v.bellGain;
                    const float o = (float) y * (level (v)); l[i + k] += o; r[i + k] += o;
                }
            i += m;
            if (v.ending && (v.smooth ? v.endT >= v.endLen : v.endT > v.endLen * 9.5)) { v.on = false; return; }
        }
    }
    std::array<std::array<float, taps>, phases + 1> kernel {}; std::array<Voice, numVoices> voices; std::array<juce::AudioBuffer<float>, 2> bus;
    std::array<Eq, 3> natural; std::array<Eq, 4> pop; Eq tilt; float shown = 99; double sr = 48000, bend = 1; bool pedal = false; juce::uint32 clock = 0;
};

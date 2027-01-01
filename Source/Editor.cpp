// SPDX-License-Identifier: AGPL-3.0-only
#include "Editor.h"
#include <BinaryData.h>
#include <map>

namespace {
using C = juce::Colour; using juce::Path; using T = juce::AffineTransform; using Pt = juce::Point<float>; using Box = juce::Rectangle<float>;
const C k (0xff0a0a14), blue (0xff3a2bff), red (0xffff2a6d), teal (0xff12e6d0), yellow (0xfffff200), white (0xffffffff), wine (0xffb3003f);
const float tilt = juce::degreesToRadians (-7.0f);

juce::Font font (float size)
{
    static const auto face = juce::Typeface::createSystemTypefaceFor (BinaryData::DelaGothicOneSubset_ttf, BinaryData::DelaGothicOneSubset_ttfSize);
    return juce::Font (juce::FontOptions (face).withPointHeight (size));
}
Path svg (const char* d) { return juce::Drawable::parseSVGPath (d); }
Path poly (std::initializer_list<Pt> pts) { Path p; bool first = true; for (auto q : pts) { first ? p.startNewSubPath (q) : p.lineTo (q); first = false; } p.closeSubPath(); return p; }
// Letters as a shape, baseline at 0,0, 100 units tall. Kept, because the window asks for the same few words all the time.
struct Word { Path path; float width; };
const Word& word (const juce::String& t, float kern = 0)
{
    static std::map<juce::String, Word> all; auto [it, fresh] = all.try_emplace (t + juce::String (kern));
    if (fresh) { juce::GlyphArrangement a; const auto f = font (100).withExtraKerningFactor (kern); a.addLineOfText (f, t, 0, 0); a.createPath (it->second.path); it->second.width = a.getBoundingBox (0, -1, true).getWidth(); }
    return it->second;
}
void text (juce::Graphics& g, const juce::String& t, float x, float y, float size, C c, float align = 0, float fit = 0)
{
    const auto& w = word (t); float s = size / 100; if (fit > 0 && w.width * s > fit) { const float n = fit / w.width; y -= (s - n) * 36; s = n; }
    g.setColour (c); g.fillPath (w.path, T::scale (s).translated (x - align * w.width * s, y));
}
void fill (juce::Graphics& g, const Path& p, C c, const T& t = {}) { g.setColour (c); g.fillPath (p, t); }
// yellow and black warning stripes
void tape (juce::Graphics& g, float w, float h) { g.setColour (yellow); g.fillRect (0.0f, 0.0f, w, h); const float lean = h * .7f; for (float x = 17; x < w + lean; x += 34) fill (g, poly ({ { x, 0 }, { x + 17, 0 }, { x + 17 - lean, h }, { x - lean, h } }), k); }
C slotColour (int i) { return i == 0 ? teal : i == 1 ? yellow : red; }
C keyColour (int n) { static const int c[] { 0, 1, 2, 0, 1, 2, 0, 2, 1, 0, 1, 2 }; const C all[] { red, teal, yellow }; return all[c[n % 12]]; }
bool isBlack (int n) { return juce::MidiMessage::isMidiNoteBlack (n); }
constexpr int lowKey = 43, highKey = 76; constexpr float blackHeight = 104;
int shown (int n) { while (n < lowKey) n += 12; while (n > highKey) n -= 12; return n; }      // notes outside the drawn keys light up in the nearest octave
}

//==============================================================================
PianoEditor::Look::Look()
{
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack); setColour (juce::Slider::textBoxBackgroundColourId, k); setColour (juce::Slider::textBoxHighlightColourId, blue);
    setColour (juce::TextEditor::focusedOutlineColourId, juce::Colours::transparentBlack); setColour (juce::CaretComponent::caretColourId, white);
    setColour (juce::TextButton::textColourOffId, k); setColour (juce::TooltipWindow::backgroundColourId, k); setColour (juce::TooltipWindow::textColourId, white); setColour (juce::TooltipWindow::outlineColourId, yellow);
}
juce::Font PianoEditor::Look::getTextButtonFont (juce::TextButton&, int) { return font (12); }
juce::Font PianoEditor::Look::getLabelFont (juce::Label&) { return font (13); }
void PianoEditor::Look::drawButtonBackground (juce::Graphics& g, juce::Button& b, const C& c, bool over, bool) { g.setColour (over ? white : c); g.fillRect (b.getLocalBounds()); }
juce::Slider::SliderLayout PianoEditor::Look::getSliderLayout (juce::Slider& s) { auto r = s.getLocalBounds(); juce::Slider::SliderLayout l; l.textBoxBounds = r.removeFromBottom (18); l.sliderBounds = r; return l; }
void PianoEditor::Look::drawRotarySlider (juce::Graphics& g, int, int, int w, int, float pos, float, float, juce::Slider& s)
{
    const Pt c { (float) w / 2, 46 }; const float a = (pos - .5f) * 4.6f; const bool over = s.isMouseOverOrDragging() && s.isEnabled(); const C col = s.findColour (juce::Slider::thumbColourId);
    Path star; for (int j = 0; j < 32; ++j) { const auto q = c.getPointOnCircumference (j % 2 ? 37.0f : 45.0f, (float) j * juce::MathConstants<float>::pi / 16 + (over ? a : 0)); j ? star.lineTo (q) : star.startNewSubPath (q); } star.closeSubPath();
    fill (g, star, k); g.setColour (col.withMultipliedAlpha (s.isEnabled() ? 1.0f : .55f)); g.fillEllipse (Box (62, 62).withCentre (c));
    g.setColour (k); g.drawLine ({ c.getPointOnCircumference (6, a), c.getPointOnCircumference (30, a) }, 9);
    g.fillRect (2.0f, 88.0f, (float) w - 4, 17.0f); text (g, s.getName(), c.x, 101.5f, 12.5f, white, .5f, (float) w - 8);
}

//==============================================================================
PianoEditor::PianoEditor (PianoProcessor& pp) : AudioProcessorEditor (pp), p (pp),
    soundLink (*p.params.getParameter ("sound"), [this] (float v) { sound = juce::roundToInt (v); jolt = 1; layout(); repaint(); }),
    endingLink (*p.params.getParameter ("ending"), [this] (float v) { end = juce::roundToInt (v); layout(); refresh(); repaint(); })
{
    setLookAndFeel (&look); setOpaque (true); board = T::rotation (tilt).translated (-50, 424);
    int whites = 0; for (int n = lowKey; n <= highKey; ++n) whites += ! isBlack (n);
    const float w = 1030.0f / (float) whites; float x = 0;
    for (int n = lowKey; n <= highKey; ++n) if (! isBlack (n)) { keys.push_back ({ n, false, { x, 0, w, 260 } }); x += w; }
    x = 0; for (int n = lowKey; n <= highKey; ++n) { if (isBlack (n)) keys.push_back ({ n, true, { x - w * .3f, 0, w * .6f, blackHeight } }); else x += w; }

    const char *ids[] = { "release", "bright", "level" }, *names[] = { "RELEASE", "BRIGHT", "VOLUME" };
    for (size_t i = 0; i < 3; ++i)
    {
        auto& s = knobs[i].s; s.setName (names[i]); s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag); s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 18); s.setTextValueSuffix (i ? " dB" : " ms");
        s.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack); s.setColour (juce::Slider::textBoxBackgroundColourId, k); s.setColour (juce::Slider::textBoxHighlightColourId, blue); s.setColour (juce::Slider::thumbColourId, slotColour ((int) i)); s.setColour (juce::Slider::textBoxTextColourId, slotColour ((int) i));
        addAndMakeVisible (s); knobs[i].link = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.params, ids[i], s); s.setDoubleClickReturnValue (true, i ? 0 : 130);
        s.setBounds (638 + (int) i * 84, 432, 84, 123);
    }
    knobs[0].s.setTooltip ("How long a note rings after you let go. Works with the Natural ending."); knobs[1].s.setTooltip ("Darker or brighter sound"); knobs[2].s.setTooltip ("Volume");
    get.setColour (juce::TextButton::buttonColourId, yellow); skip.setColour (juce::TextButton::buttonColourId, teal); addChildComponent (get); addChildComponent (skip); get.setBounds (724, 15, 96, 24); skip.setBounds (826, 15, 56, 24);
    get.onClick = [this] { updates->openPage(); }; skip.onClick = [this] { updates->dismiss(); refresh(); };
    soundLink.sendInitialUpdate(); endingLink.sendInitialUpdate(); jolt = 0;
    updates->windowOpened(); setSize (900, 560); refresh(); startTimerHz (30);
}
PianoEditor::~PianoEditor() { letGo(); setLookAndFeel (nullptr); }

// Where the title, the piano stickers and the ending buttons go. The chosen ending is the big one.
void PianoEditor::layout()
{
    const float grand = word ("GRAND", -.04f).width * 1.5f; title.clear();
    const auto lines = juce::StringArray::fromTokens (soundNames[sound].toUpperCase(), " ", ""); float y = 262;
    for (int i = lines.size(); --i >= 0;) { const auto& w = word (lines[i], -.04f); const float s = std::min (lines.size() > 1 ? .8f : 1.5f, grand / w.width); title.addPath (w.path, T::scale (s).translated (18, y)); y -= s * 86; }

    pianos.clear();
    for (int i = 0, slot = 0; i < soundNames.size(); ++i) if (i != sound)
    {
        const float w = word (soundNames[i].toUpperCase()).width * .19f + 26, x = 880.0f - (float) slot * 10, yy = 300.0f + (float) slot * 29; Path b; b.addRectangle (x - w, yy - 26, w, 30); b.applyTransform (T::rotation (tilt, x, yy));
        pianos.push_back ({ i, b, Pt (x - w / 2, yy - 4), 19, w }); ++slot;
    }
    endings.clear(); float x = 22;
    const char* big[] = { "M6 -18L210 -26L200 78L0 70Z", "M6 -18L200 -26L190 78L0 70Z", "M6 -18H128C166 -18 184 28 194 78H0Z" }, *small[] = { "M0 8L196 0V62L6 66Z", "M0 6L136 0L132 62L4 66Z", "M4 2H100C126 2 134 32 140 64H0Z" };
    for (int i = 0; i < 3; ++i)
    {
        const bool on = i == end; auto b = svg (on ? big[i] : small[i]); const float w = b.getBounds().getWidth();
        endings.push_back ({ i, b, { x, 470 }, on ? 39.0f : i == 0 ? 26.0f : 29.0f, w }); b.applyTransform (T::translation (x, 470)); endings.back().body = b; x += w + (i == 0 ? 52 : 18);
    }
}
PianoEditor::Spot PianoEditor::at (Pt q) const
{
    for (auto i = pianos.rbegin(); i != pianos.rend(); ++i) if (i->body.contains (q)) return { piano, i->index };
    for (auto& e : endings) if (e.body.contains (q)) return { ending, e.index };
    const auto n = q.transformedBy (T::rotation (tilt, 20, 60).inverted()); if (Box (-20, 26, 256, 82).contains (n)) return { name, 0 };
    const auto b = q.transformedBy (board.inverted()); for (auto i = keys.rbegin(); i != keys.rend(); ++i) if (i->box.contains (b)) return { key, i->note };
    return {};
}
void PianoEditor::playKey (int n, float v)
{
    if (n == playing) return;
    if (playing >= 0) p.keys.noteOff (1, playing, 0);
    playing = n; if (n >= 0) p.keys.noteOn (1, n, v);
}
static float force (Pt inBoard, int n) { return juce::jlimit (.25f, 1.0f, .35f + .65f * inBoard.y / (isBlack (n) ? blackHeight : 150.0f)); }      // harder towards the front of the key
void PianoEditor::press (Pt q, bool)
{
    const auto s = at (q);
    if (s.kind == piano) soundLink.setValueAsCompleteGesture ((float) s.index);
    else if (s.kind == ending) endingLink.setValueAsCompleteGesture ((float) s.index);
    else if (s.kind == key) playKey (s.index, force (q.transformedBy (board.inverted()), s.index));
    else if (s.kind == name)
    {
        juce::PopupMenu m; m.addSectionHeader ("Klavish " KLAVISH_VERSION); m.addItem ("Tell me about new versions", updates->available(), updates->available() && updates->enabled(), [u = updates] { u->setEnabled (! u->enabled()); });
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMousePosition());
    }
}
void PianoEditor::letGo() { playKey (-1, 0); }
void PianoEditor::mouseDrag (const juce::MouseEvent& e) { if (playing < 0) return; if (const auto s = at (e.position); s.kind == key) playKey (s.index, force (e.position.transformedBy (board.inverted()), s.index)); }
void PianoEditor::mouseMove (const juce::MouseEvent& e)
{
    auto s = at (e.position); setMouseCursor (s.kind == nothing ? juce::MouseCursor::NormalCursor : juce::MouseCursor::PointingHandCursor);
    if (s.kind == key) s = {}; if (! (s == hover)) { hover = s; repaint(); }
}
juce::String PianoEditor::getTooltip()
{
    const auto s = at (getMouseXYRelative().toFloat());
    if (s.kind == piano) return juce::StringArray { "Clean Yamaha", "Steinway", "Cuts through a busy mix", "90s glass on top" }[s.index];
    if (s.kind == ending) return juce::StringArray { "Notes fade like on a piano", "Notes stop when you let go", "Notes stop, a bit gentler" }[s.index];
    return {};
}
void PianoEditor::refresh()
{
    const auto st = p.bank->state (packFor (p.sound())); const auto v = updates->notice(); const bool news = v.isNotEmpty(); const auto old = status;
    warn = st == Bank::missing; status = warn ? "NO RECORDINGS FOUND. PLEASE INSTALL AGAIN." : st != Bank::ready ? "LOADING..." : news ? v + " IS OUT" : juce::String();
    get.setVisible (news && st == Bank::ready); skip.setVisible (get.isVisible()); if (const bool on = end == eRegular; knobs[0].s.isEnabled() != on) knobs[0].s.setEnabled (on); if (status != old) repaint();
}
void PianoEditor::timerCallback()
{
    refresh(); bool moved = false; std::bitset<128> now; for (int n = 0; n < 128; ++n) if (p.keys.isNoteOnForChannels (0xffff, n)) now.set ((size_t) n);
    if (now != down)
    {
        const auto fresh = now & ~down; down = now; moved = true;
        if (fresh.any()) { jolt = 1; for (int n = 0; n < 128; ++n) if (fresh[(size_t) n]) gazeTo = juce::jlimit (-1.0f, 1.0f, (float) (n - 62) / 20.0f); }
        else if (now.none()) gazeTo = 0;
    }
    if (std::abs (gaze - gazeTo) > .01f) { gaze += (gazeTo - gaze) * .35f; moved = true; }
    if (jolt > 0) { jolt = jolt < .08f ? 0 : jolt * .72f; moved = true; }
    if (--blinkIn <= 0) { static const float shut[] { 0, .45f, 1, 1, .6f, .25f }; lid = shut[-blinkIn < 6 ? 5 + blinkIn : 0]; if (blinkIn <= -5) { lid = 0; blinkIn = 90 + juce::Random::getSystemRandom().nextInt (150); } moved = true; }
    if (moved) repaint();
}

//==============================================================================
void PianoEditor::drawStill (juce::Graphics& g) const
{
    juce::int64 seed = 7; const auto rnd = [&] { seed = seed * 16807 % 2147483647; return (float) ((double) seed / 2147483647.0); };
    g.fillAll (blue); const Pt c (620, 190); const C rays[] { red, teal, k, white, red, k };
    for (int i = 0; i < 110; ++i) { const float a = rnd() * 6.283f, d = .008f + rnd() * .03f, r = 170 + rnd() * 130; fill (g, poly ({ c.getPointOnCircumference (r, a), c.getPointOnCircumference (1100, a - d), c.getPointOnCircumference (1100, a + d) }), rays[i % 6]); }
    const auto shard = svg ("M352 20L930 -70V300L420 372Z"); fill (g, shard, k, T::translation (10, 12)); fill (g, shard, white);
    juce::Graphics::ScopedSaveState keep (g); g.reduceClipRegion (shard); g.setColour (k.withAlpha (.13f)); const auto turn = T::rotation (juce::MathConstants<float>::pi / 4);
    for (int i = 20; i < 90; ++i) for (int j = -70; j < 10; ++j) { const auto q = Pt ((float) i * 10 + 5, (float) j * 10 + 5).transformedBy (turn); if (q.x > 340 && q.x < 910 && q.y > -5 && q.y < 380) g.fillEllipse (Box (5.2f, 5.2f).withCentre (q)); }
}
void PianoEditor::drawEye (juce::Graphics& g) const
{
    static const auto ball = svg ("M-95 -6C-70 -72 48 -92 95 -30C94 28 62 80 12 84C-42 84 -80 48 -95 -6Z"), shade = svg ("M-120 -120H120V-34C60 -78 -50 -70 -100 2Z"), lash = svg ("M-114 8C-88 -84 38 -120 110 -46L134 -62L122 -34L140 -34L100 -4C58 -70 -50 -66 -97 -4Z"), under = svg ("M-34 88Q14 102 70 66");
    const juce::PathStrokeType thin (5, juce::PathStrokeType::curved, juce::PathStrokeType::rounded); juce::Graphics::ScopedSaveState keep (g);
    g.addTransform (T::scale (1, 1 - .88f * lid, 0, 40).scaled (1.55f).translated (655, 192));
    fill (g, lash, teal.withAlpha (.85f), T::translation (-5.8f - 5 * jolt, 0)); g.setColour (teal.withAlpha (.85f)); g.strokePath (under, thin, T::translation (-5.8f, 0));
    fill (g, ball, white);
    {
        juce::Graphics::ScopedSaveState in (g); g.reduceClipRegion (ball); const float x = 6 + gaze * 20, wide = 1 + jolt * .12f; const auto oval = [&] (float y, float rx, float ry, C c) { g.setColour (c); g.fillEllipse (Box (rx * 2, ry * 2).withCentre ({ x, y })); };
        oval (10, 53, 76, wine); oval (34, 46, 50, red); oval (62, 34, 24, yellow); oval (8, 21 * wide, 34 * wide, k); fill (g, shade, k.withAlpha (.22f));
        g.setColour (white); g.fillEllipse (Box (34, 34).withCentre ({ x - 20, -26 })); g.fillEllipse (Box (16, 16).withCentre ({ x + 21, 42 }));
    }
    fill (g, lash, k); g.setColour (k); g.strokePath (under, thin);
}
void PianoEditor::drawKeys (juce::Graphics& g) const
{
    std::bitset<128> lit; for (int n = 0; n < 128; ++n) if (down[(size_t) n]) lit.set ((size_t) shown (n));
    juce::Graphics::ScopedSaveState keep (g); g.addTransform (board); g.setColour (red); g.fillRect (-40, -20, 1100, 420); g.setColour (k); g.fillRect (-40, -9, 1100, 420);
    for (auto& q : keys) { g.setColour (lit[(size_t) q.note] ? keyColour (q.note) : q.black ? k : white); g.fillRect (q.black ? q.box : q.box.reduced (2, 0)); }
}
void PianoEditor::drawTitle (juce::Graphics& g) const
{
    juce::Graphics::ScopedSaveState keep (g); g.addTransform (T::rotation (tilt, 20, 262)); const juce::PathStrokeType edge (3); const float j = jolt;
    fill (g, title, k, T::translation (11, 11));
    { juce::Graphics::ScopedSaveState in (g); juce::RectangleList<int> r (juce::Rectangle<int> (-50, 20, 1000, 186)); r.add (-50, 228, 1000, 120); g.reduceClipRegion (r);
      fill (g, title, teal, T::translation (-6 - 9 * j, 0)); fill (g, title, red, T::translation (6 + 9 * j, 3)); g.setColour (k); g.strokePath (title, edge); fill (g, title, white); }
    { juce::Graphics::ScopedSaveState in (g); g.reduceClipRegion (-50, 206, 1000, 22); const auto t = T::translation (14 + 34 * j, 0); g.setColour (k); g.strokePath (title, edge, t); fill (g, title, j > .3f ? yellow : white, t); }
}
void PianoEditor::drawButtons (juce::Graphics& g) const
{
    {   juce::Graphics::ScopedSaveState keep (g); g.addTransform (T::rotation (tilt, 20, 60)); g.setColour (k); g.fillRect (-20, 26, 300, 54); text (g, "KLAVISH", 22, 67, 38, hover.kind == name ? white : yellow);
        g.setColour (yellow); g.fillRect (-20, 80, 176, 28); text (g, juce::String::fromUTF8 ("\xe3\x82\xaf\xe3\x83\xa9\xe3\x83\xb4\xe3\x82\xa3\xe3\x82\xb7\xe3\x83\xa5"), 22, 101, 19, k); }
    for (size_t i = 0; i < pianos.size(); ++i)
    {
        const auto& s = pianos[i]; const bool over = hover == Spot { piano, s.index }; const auto lift = over ? T::translation (-5, -2) : T(); const Pt turn (880.0f - (float) i * 10, 300.0f + (float) i * 29);
        fill (g, s.body, k, T::translation (4, 4)); fill (g, s.body, over ? white : slotColour ((int) i), lift);
        juce::Graphics::ScopedSaveState keep (g); g.addTransform (T::rotation (tilt, turn.x, turn.y).followedBy (lift)); text (g, soundNames[s.index].toUpperCase(), s.text.x, s.text.y, s.size, k, .5f);
    }
    for (auto& e : endings)
    {
        const bool on = e.index == end, over = ! on && hover == Spot { ending, e.index }; const auto lift = over ? T::translation (-3, -4) : T(); const C face = on ? yellow : over ? red : k;
        if (on) fill (g, e.body, k, T::translation (8, 8));
        fill (g, e.body, face, lift); const float w = e.width, x = e.text.x, y = e.text.y;
        if (e.index == 0) for (int i = 0; i < 3; ++i) { g.setColour ((on ? yellow : k).withAlpha (.8f - .25f * (float) i)); const float top = on ? -22.0f + 6 * (float) i : 2.0f + 3 * (float) i, h = on ? 92.0f - 12 * (float) i : 58.0f - 6 * (float) i; g.fillRect (x + w + 6 + (float) i * 13, y + top, 8.0f, h); }
        text (g, endingNames[e.index].toUpperCase(), x + (on ? 20 : 16), y + (on ? 42 : e.index ? 46 : 45), e.size, on ? k : white, 0, w - (on ? 40 : e.index == 2 ? 38 : 28));
    }
    if (status.isNotEmpty())
    {
        const float w = word (status).width * .14f + 28 + (get.isVisible() ? 176 : 0); const Box b (892 - w, 8, w, 38); g.setColour (warn ? red : k); g.fillRect (b); g.setColour (yellow); g.drawRect (b, 3); text (g, status, b.getX() + 14, 32, 14, white);
    }
}
void PianoEditor::paint (juce::Graphics& g)
{
    // the burst and the dots never change, so they are drawn once for this screen
    if (const float s = juce::jlimit (1.0f, 4.0f, g.getInternalContext().getPhysicalPixelScaleFactor()); still.isNull() || s != stillScale)
    { stillScale = s; still = juce::Image (juce::Image::RGB, juce::roundToInt (900 * s), juce::roundToInt (560 * s), false); juce::Graphics sg (still); sg.addTransform (T::scale (s)); drawStill (sg); }
    g.drawImage (still, getLocalBounds().toFloat()); drawEye (g);
    static const float hair[][3] { { 372, 52, -26 }, { 428, 126, -20 }, { 492, 70, -16 }, { 566, 104, -10 }, { 640, 46, -6 }, { 730, 84, 8 }, { 800, 140, 16 }, { 868, 96, 20 } };
    for (auto [x, l, b] : hair) { fill (g, poly ({ { x - 22, -40 }, { x + 24, -40 }, { x + 22, l * .5f }, { x + b, l + 34 }, { x - 20, l * .45f } }), k); fill (g, poly ({ { x + 10, -40 }, { x + 16, -40 }, { x + 14, l * .4f } }), teal); }
    drawKeys (g); { juce::Graphics::ScopedSaveState keep (g); g.addTransform (T::rotation (tilt).translated (-20, 384)); g.reduceClipRegion (0, 0, 960, 25); tape (g, 960, 25); }
    drawTitle (g); drawButtons (g);
}

#include "PluginEditor.h"

using namespace juce;

namespace col
{
    static Colour body, bodyDark, panel, panelEdge, titleBand, orange, label, dim, cyan, track, ledOn, ledOff, lcd, lcdText, btn, slot, logo, tagline, popup, popupHi, popupHiText, lcdEdge, meter;
    static int style = -1;                       // -1 = SawDeck's own JP look
    static bool jp()     { return style < 0; }
    static bool simple() { return style == 4; }

    static void apply()
    {
        const auto& T = ith::palette();
        const bool own = ith::state().skin == ith::numSkins;
        style = own ? -1 : T.knobStyle;
        if (own)
        {
            // the original JP-8000 colours, moved by the theme panel's adjustments
            const auto& a = ith::state().adj[ith::numSkins];
            const auto d = ith::State::defaults (ith::numSkins);
            const float off = 0.4f * (d.bright - a.bright);
            auto c = [&] (uint32 argb)
            {
                const Colour k (argb);
                const bool tinted = a.tint != d.tint || std::abs (a.tintStrength - d.tintStrength) > 0.005f;
                const auto& t = ith::tints[a.tint];
                return Colour::fromHSL (tinted ? t.hue / 360.0f : k.getHue(), tinted ? jlimit (0.0f, 1.0f, t.sat / 100.0f * a.tintStrength) : k.getSaturationHSL(),
                                        jlimit (0.0f, 1.0f, k.getLightness() + off), 1.0f);
            };
            body = c (0xff3d5573);
            bodyDark = c (0xff324862);
            panel = c (0xff2f445e);
            panelEdge = c (0xff58719a);
            titleBand = c (0xff283b53);
            orange = Colour (0xfff2923f);
            label = Colour (0xffd9e0ea);
            dim = Colour (0xff98a9bf);
            cyan = T.accent;
            track = c (0xff1f2e42);
            ledOn = Colour (0xfff6c445);
            ledOff = c (0xff4a5a70);
            lcd = Colour (0xff080b0e);
            lcdText = Colour (0xff4fd6e6);
            btn = c (0xff24354b);
            slot = c (0xff111a26);
            logo = Colour (0xffc9d3df);
            tagline = Colour (0xff6a83a6);
            popup = c (0xff1e2c3e);
            popupHi = c (0xff3a6f86);
            popupHiText = Colour (0xffffffff);
            lcdEdge = c (0xff1b2735);
            meter = T.accent;
            return;
        }
        const bool light = ! T.dark, graphite = T.dark && style == 3, flat = T.dark && style == 4;
        body = flat ? T.bg : T.bgTop;  bodyDark = T.bg;
        panel = light || graphite || flat ? T.panel : T.inset;
        panelEdge = T.line;  titleBand = T.inset2;
        orange = flat ? T.accent : T.highlight;
        label = T.text;  dim = T.label;  cyan = meter = T.accent;
        track = T.track.withAlpha (0.6f);
        ledOn = T.accent;  ledOff = T.track;
        lcd = light ? Colour (0xff1d2228) : graphite || flat ? T.inset : T.panel;
        lcdText = ith::state().accentNow();                  // the display stays dark in every skin
        lcdEdge = light ? Colour (0xff3a4149) : T.line;
        btn = light ? T.inset : graphite ? T.inset2 : flat ? T.inset : T.panel;
        slot = light ? T.inset2 : T.bg;
        logo = flat ? T.accent : T.text;  tagline = T.label;
        popup = light ? T.panel : T.inset;
        popupHi = ui::fill();  popupHiText = ith::onColour (popupHi);
    }
}

// "FILTER ENV" in most skins, "Filter env" in Simple
static String cap (const String& s) { return col::simple() ? ui::label (s) : s; }

static Font uiFont (float size, bool bold = true)
{
    return Font (FontOptions (size, bold ? Font::bold : Font::plain));
}
static Font monoFont (float size)
{
   #if JUCE_WINDOWS
    return Font (FontOptions ("Consolas", size, Font::bold));
   #else
    return Font (FontOptions (Font::getDefaultMonospacedFontName(), size, Font::bold));
   #endif
}

// =====================================================================
void SawLookAndFeel::refreshColours()
{
    setColour (ComboBox::backgroundColourId, col::lcd);
    setColour (ComboBox::textColourId, col::lcdText);
    setColour (ComboBox::outlineColourId, col::panelEdge);
    setColour (ComboBox::arrowColourId, col::lcdText);
    setColour (PopupMenu::backgroundColourId, col::popup);
    setColour (PopupMenu::textColourId, col::label);
    setColour (PopupMenu::headerTextColourId, col::orange);
    setColour (PopupMenu::highlightedBackgroundColourId, col::popupHi);
    setColour (PopupMenu::highlightedTextColourId, col::popupHiText);
    setColour (TextButton::textColourOffId, col::label);
    setColour (TextButton::textColourOnId, col::label);
    setColour (Label::textColourId, col::label);
    for (int id : { (int) Slider::textBoxOutlineColourId, (int) Slider::textBoxBackgroundColourId }) setColour (id, Colours::transparentBlack);
    setColour (Slider::textBoxTextColourId, col::label);
    setColour (TooltipWindow::backgroundColourId, col::popup);
    setColour (TooltipWindow::textColourId, col::label);
    setColour (TooltipWindow::outlineColourId, col::panelEdge);
}

void SawLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos,
                                       float startAngle, float endAngle, Slider& s)
{
    auto b = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (3.0f);
    const float size = jmin (b.getWidth(), b.getHeight());
    const auto c = b.getCentre();
    const float r = size * 0.5f;
    const float angle = startAngle + pos * (endAngle - startAngle);
    const float arcR = r - 2.0f;
    if (! col::jp())
    {
        ui::knob (g, c, col::simple() ? r - 5.0f : arcR, startAngle, endAngle, pos, (bool) s.getProperties().getWithDefault ("bipolar", false),
                  col::cyan, s.isEnabled(), s.isMouseOverOrDragging());
        return;
    }

    Path trackArc;
    trackArc.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
    g.setColour (col::track);
    g.strokePath (trackArc, PathStrokeType (3.0f, PathStrokeType::curved, PathStrokeType::rounded));

    const bool bipolar = (bool) s.getProperties().getWithDefault ("bipolar", false);
    const float from = bipolar ? (startAngle + endAngle) * 0.5f : startAngle;
    if (std::abs (angle - from) > 0.001f)
    {
        Path v;
        v.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, jmin (from, angle), jmax (from, angle), true);
        g.setColour (s.isEnabled() ? col::cyan : col::dim);
        g.strokePath (v, PathStrokeType (3.0f, PathStrokeType::curved, PathStrokeType::rounded));
    }

    // knob body
    const float kr = r - 7.0f;
    g.setColour (Colours::black.withAlpha (0.35f));
    g.fillEllipse (c.x - kr, c.y - kr + 2.0f, kr * 2.0f, kr * 2.0f);
    ColourGradient grad (Colour (0xff4b525b), c.x, c.y - kr, Colour (0xff1a1d21), c.x, c.y + kr, false);
    g.setGradientFill (grad);
    g.fillEllipse (c.x - kr, c.y - kr, kr * 2.0f, kr * 2.0f);
    const float ir = kr * 0.72f;
    ColourGradient grad2 (Colour (0xff2e3238), c.x, c.y - ir, Colour (0xff3a3f46), c.x, c.y + ir, false);
    g.setGradientFill (grad2);
    g.fillEllipse (c.x - ir, c.y - ir, ir * 2.0f, ir * 2.0f);
    g.setColour (Colours::black.withAlpha (0.6f));
    g.drawEllipse (c.x - kr, c.y - kr, kr * 2.0f, kr * 2.0f, 1.0f);

    // pointer
    Path ptr;
    ptr.addRoundedRectangle (-1.4f, -kr + 2.5f, 2.8f, kr * 0.55f, 1.4f);
    g.setColour (Colours::white.withAlpha (s.isEnabled() ? 0.95f : 0.4f));
    g.fillPath (ptr, AffineTransform::rotation (angle).translated (c.x, c.y));
}

void SawLookAndFeel::drawLinearSlider (Graphics& g, int x, int y, int w, int h, float sliderPos,
                                       float minPos, float maxPos, Slider::SliderStyle style, Slider& s)
{
    if (style != Slider::LinearVertical)
    {
        LookAndFeel_V4::drawLinearSlider (g, x, y, w, h, sliderPos, minPos, maxPos, style, s);
        return;
    }

    const float cx = (float) x + (float) w * 0.5f;
    const float top = (float) y, bottom = (float) (y + h);

    // tick marks
    g.setColour (col::dim.withAlpha (0.5f));
    for (int i = 0; i <= 10; ++i)
    {
        const float ty = top + (bottom - top) * (float) i / 10.0f;
        const float len = (i % 5 == 0) ? 7.0f : 4.0f;
        g.drawLine (cx - 9.0f - len, ty, cx - 9.0f, ty, 1.0f);
    }

    // slot
    auto slot = Rectangle<float> (cx - 3.0f, top - 2.0f, 6.0f, bottom - top + 4.0f);
    g.setColour (col::slot);
    g.fillRoundedRectangle (slot, 3.0f);
    auto fill = Rectangle<float> (cx - 1.5f, sliderPos, 3.0f, bottom - sliderPos);
    g.setColour (col::cyan);
    g.fillRoundedRectangle (fill, 1.5f);

    if (col::simple() || col::style == 3)
    {
        const float hr = s.isMouseOverOrDragging() ? 8.0f : 7.0f;
        g.setColour (col::panel);
        g.fillEllipse (cx - hr - 2.0f, sliderPos - hr - 2.0f, hr * 2.0f + 4.0f, hr * 2.0f + 4.0f);
        g.setColour (col::cyan);
        g.fillEllipse (cx - hr, sliderPos - hr, hr * 2.0f, hr * 2.0f);
        return;
    }

    // cap
    auto cap = Rectangle<float> (cx - 13.0f, sliderPos - 7.0f, 26.0f, 14.0f);
    g.setColour (Colours::black.withAlpha (0.4f));
    g.fillRoundedRectangle (cap.translated (0.0f, 2.0f), 2.5f);
    ColourGradient grad (Colour (0xffd9dde2), cap.getX(), cap.getY(), Colour (0xff8d949c), cap.getX(), cap.getBottom(), false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (cap, 2.5f);
    g.setColour (Colour (0xff22262b));
    g.fillRect (cap.getX() + 3.0f, sliderPos - 0.75f, cap.getWidth() - 6.0f, 1.5f);
}

void SawLookAndFeel::drawToggleButton (Graphics& g, ToggleButton& b, bool highlighted, bool)
{
    auto r = b.getLocalBounds().toFloat();
    const int seg = b.getProperties().getWithDefault ("seg", -1);
    if (seg >= 0 && ! col::jp())
    {
        // one joined strip of three
        const float rad = jmin (ui::round(), r.getHeight() * 0.5f);
        Path p;
        p.addRoundedRectangle (r.getX(), r.getY(), r.getWidth(), r.getHeight(), rad, rad, seg == 0, seg == 2, seg == 0, seg == 2);
        g.setColour (b.getToggleState() ? ui::fill() : highlighted ? ui::button (true) : col::btn);
        g.fillPath (p);
        g.setColour (b.getToggleState() ? ith::onColour (ui::fill()) : col::label);
        g.setFont (uiFont (11.5f));
        g.drawText (b.getButtonText(), r, Justification::centred, false);
        return;
    }
    const float d = 9.0f;
    auto led = Rectangle<float> (r.getX() + 3.0f, r.getCentreY() - d * 0.5f, d, d);
    const bool on = b.getToggleState();
    if (on)
    {
        g.setColour (col::ledOn.withAlpha (0.25f));
        g.fillEllipse (led.expanded (3.0f));
        g.setColour (col::ledOn);
    }
    else g.setColour (highlighted ? col::ledOff.brighter (0.3f) : col::ledOff);
    g.fillEllipse (led);
    g.setColour (Colours::black.withAlpha (0.5f));
    g.drawEllipse (led, 0.8f);

    g.setColour (on ? col::label : col::dim);
    g.setFont (uiFont (11.0f));
    g.drawText (cap (b.getButtonText()), r.withLeft (led.getRight() + 6.0f), Justification::centredLeft, false);
}

void SawLookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool highlighted, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    Colour fill = col::btn;
    if (down) fill = fill.darker (0.3f);
    else if (highlighted) fill = fill.brighter (0.15f);
    g.setColour (fill);
    const float rad = col::style == 3 ? r.getHeight() * 0.5f : 4.0f;
    g.fillRoundedRectangle (r, rad);
    g.setColour (col::panelEdge);
    g.drawRoundedRectangle (r, rad, 1.0f);
}

Font SawLookAndFeel::getTextButtonFont (TextButton&, int) { return uiFont (11.0f); }
Font SawLookAndFeel::getComboBoxFont (ComboBox&)          { return monoFont (13.0f); }
Font SawLookAndFeel::getPopupMenuFont()                   { return uiFont (13.0f, false); }

Label* SawLookAndFeel::createSliderTextBox (Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setFont (monoFont (11.0f));
    l->setColour (Label::textColourId, col::label);
    l->setColour (Label::backgroundColourId, Colours::transparentBlack);
    l->setColour (Label::outlineColourId, Colours::transparentBlack);
    l->setColour (Label::textWhenEditingColourId, col::label);
    l->setColour (TextEditor::backgroundColourId, col::lcd);
    l->setColour (TextEditor::textColourId, col::lcdText);
    l->setColour (TextEditor::highlightColourId, col::cyan.withAlpha (0.3f));
    return l;
}

// =====================================================================
// Knob / fader with caption on top and value box underneath
class KnobBox : public Component
{
public:
    KnobBox (AudioProcessorValueTreeState& state, const String& paramId, const String& title,
             bool fader = false, bool bipolar = false)
        : caption (title)
    {
        slider.setSliderStyle (fader ? Slider::LinearVertical : Slider::RotaryVerticalDrag);
        slider.setTextBoxStyle (Slider::TextBoxBelow, false, 70, 16);
        slider.getProperties().set ("bipolar", bipolar);
        slider.setMouseDragSensitivity (220);
        addAndMakeVisible (slider);
        attachment = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (state, paramId, slider);
        if (auto* p = state.getParameter (paramId))
            slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
    }

    void paint (Graphics& g) override
    {
        g.setColour (col::label);
        g.setFont (uiFont (11.0f));
        g.drawText (cap (caption), getLocalBounds().removeFromTop (14), Justification::centred, false);
    }
    void resized() override
    {
        auto b = getLocalBounds();
        b.removeFromTop (15);
        slider.setBounds (b);
    }

    Slider slider;
private:
    String caption;
    std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment> attachment;
};

// =====================================================================
// Dropdown with a caption on top (LCD style, like the preset box)
class ComboCell : public Component
{
public:
    ComboCell (AudioProcessorValueTreeState& state, const String& paramId, const String& title) : caption (title)
    {
        if (auto* ch = dynamic_cast<AudioParameterChoice*> (state.getParameter (paramId)))
            box.addItemList (ch->choices, 1);
        box.setJustificationType (Justification::centred);
        addAndMakeVisible (box);
        attachment = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (state, paramId, box);
    }
    void paint (Graphics& g) override
    {
        g.setColour (col::label);
        g.setFont (uiFont (11.0f));
        g.drawText (cap (caption), getLocalBounds().removeFromTop (14), Justification::centred, false);
    }
    void resized() override { box.setBounds (getLocalBounds().withTrimmedTop (17).withHeight (24)); }
    ComboBox box;
private:
    String caption;
    std::unique_ptr<AudioProcessorValueTreeState::ComboBoxAttachment> attachment;
};

// =====================================================================
// Small LCD showing the LFO wave with a moving dot
class LfoScope : public Component
{
public:
    explicit LfoScope (SawDeckProcessor& p) : proc (p) {}
    void paint (Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        g.setColour (col::lcd);
        g.fillRoundedRectangle (b, 4.0f);
        auto a = b.reduced (6.0f, 6.0f);
        const int sh = (int) std::round (proc.apvts.getRawParameterValue ("lfoShape")->load());
        auto shape = [sh] (float ph)
        {
            switch (sh)
            {
                case 0: return std::sin (ph * MathConstants<float>::twoPi);
                case 1: return ph < 0.5f ? 4 * ph - 1 : 3 - 4 * ph;
                case 2: return 2 * ph - 1;
                case 3: return 1 - 2 * ph;
                case 4: return ph < 0.5f ? 1.0f : -1.0f;
                case 5: return ph < 0.25f ? 0.6f : ph < 0.5f ? -0.3f : ph < 0.75f ? 0.9f : -0.7f;
                default: return std::sin (ph * 6.283f) * 0.6f + std::sin (ph * 15.0f) * 0.3f;
            }
        };
        Path w;
        for (int i = 0; i <= 48; ++i)
        {
            const float ph = (float) i / 48.0f;
            const Point<float> pt (a.getX() + ph * a.getWidth(), a.getCentreY() - shape (ph) * a.getHeight() * 0.45f);
            if (i == 0) w.startNewSubPath (pt); else w.lineTo (pt);
        }
        g.setColour (col::lcdText.withAlpha (0.35f));
        g.strokePath (w, PathStrokeType (1.3f));
        const float ph = proc.lfo.displayPhase(), v = proc.lfo.lastValue;
        g.setColour (col::lcdText);
        g.fillEllipse (a.getX() + ph * a.getWidth() - 3.0f, a.getCentreY() - v * a.getHeight() * 0.45f - 3.0f, 6.0f, 6.0f);
    }
private:
    SawDeckProcessor& proc;
};

// =====================================================================
// LCD: preset name, the actual saw stack (detune + level) and the stereo field
class SawDisplay : public Component
{
public:
    explicit SawDisplay (SawDeckProcessor& p) : proc (p) { preview.prepare (48000.0); }

    void refresh()
    {
        auto q = proc.getParamSnapshot();
        const String key = String (q.saws) + "|" + String (q.detune, 3) + "|" + String (q.mix, 3) + "|"
                         + String (q.spread, 3) + "|" + proc.currentPresetName + "|" + String (proc.activeVoices.load());
        if (key != lastKey)
        {
            lastKey = key;
            preview.setParams (q);
            repaint();
        }
    }

    void paint (Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        g.setColour (col::lcd);
        g.fillRoundedRectangle (b, 5.0f);
        g.setColour (col::lcdEdge);
        g.drawRoundedRectangle (b.reduced (0.5f), 5.0f, 1.5f);

        auto in = b.reduced (10.0f, 7.0f);
        g.setFont (monoFont (12.0f));
        g.setColour (col::lcdText);
        auto head = in.removeFromTop (16.0f);
        const int n = preview.layoutCount();
        g.drawText (n == 7 ? "7 SAWS  JP" : String (n) + " SAWS", head, Justification::centredRight, false);
        g.drawText (proc.currentPresetName.toUpperCase(), head.withTrimmedRight (90.0f), Justification::centredLeft, true);

        auto stereo = in.removeFromBottom (18.0f);
        in.removeFromBottom (4.0f);
        auto wave = in;

        // grid
        g.setColour (col::lcdText.withAlpha (0.08f));
        for (int i = 1; i < 4; ++i)
            g.drawHorizontalLine ((int) (wave.getY() + wave.getHeight() * i / 4.0f), wave.getX(), wave.getRight());

        float maxGain = 0.0001f;
        for (int i = 0; i < n; ++i) maxGain = jmax (maxGain, preview.layoutGain (i));
        const double det = preview.detuneAmount();
        const float midY = wave.getCentreY(), amp = wave.getHeight() * 0.45f;

        for (int i = 0; i < n; ++i)
        {
            const float gn = preview.layoutGain (i) / maxGain;
            const double ratio = 1.0 + preview.layoutOffset (i) * det * 18.0;
            const double cycles = 2.5 * ratio;
            const double ph = std::fmod (i * 0.137, 1.0);
            Path p;
            const float w = wave.getWidth();
            for (float x = 0.0f; x <= w; x += 1.5f)
            {
                const double t = std::fmod (x / w * cycles + ph, 1.0);
                const float yy = midY - (float) (2.0 * t - 1.0) * amp * (0.35f + 0.65f * gn);
                if (x == 0.0f) p.startNewSubPath (wave.getX() + x, yy);
                else p.lineTo (wave.getX() + x, yy);
            }
            g.setColour (col::lcdText.withAlpha (0.18f + 0.6f * gn));
            g.strokePath (p, PathStrokeType (1.1f));
        }

        // stereo field
        g.setFont (monoFont (10.0f));
        g.setColour (col::lcdText.withAlpha (0.6f));
        g.drawText ("L", stereo.removeFromLeft (12.0f), Justification::centredLeft, false);
        g.drawText ("R", stereo.removeFromRight (12.0f), Justification::centredRight, false);
        g.setColour (col::lcdText.withAlpha (0.25f));
        g.drawHorizontalLine ((int) stereo.getCentreY(), stereo.getX(), stereo.getRight());
        g.drawVerticalLine ((int) stereo.getCentreX(), stereo.getY() + 3.0f, stereo.getBottom() - 3.0f);
        for (int i = 0; i < n; ++i)
        {
            const float gn = preview.layoutGain (i) / maxGain;
            const float px = stereo.getCentreX() + preview.layoutPan (i) * stereo.getWidth() * 0.5f;
            const float rad = 1.5f + 3.0f * gn;
            g.setColour (col::lcdText.withAlpha (0.35f + 0.65f * gn));
            g.fillEllipse (px - rad, stereo.getCentreY() - rad, rad * 2.0f, rad * 2.0f);
        }
    }

private:
    SawDeckProcessor& proc;
    sawdeck::Engine preview;   // only used to compute the saw layout for drawing
    String lastKey;
};

// =====================================================================
class OutputMeter : public Component
{
public:
    void setLevels (float l, float r, int voices)
    {
        lvl[0] = jmax (l, lvl[0] * 0.85f);
        lvl[1] = jmax (r, lvl[1] * 0.85f);
        activeVoices = voices;
        repaint();
    }
    void paint (Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        g.setFont (uiFont (11.0f));
        g.setColour (col::label);
        g.drawText (cap ("OUTPUT"), b.removeFromTop (14.0f), Justification::centred, false);
        auto info = b.removeFromBottom (16.0f);
        g.setFont (monoFont (11.0f));
        g.drawText (String (activeVoices) + " playing", info, Justification::centred, false);
        b.removeFromBottom (4.0f);
        b = b.withSizeKeepingCentre (34.0f, b.getHeight());
        for (int ch = 0; ch < 2; ++ch)
        {
            auto bar = Rectangle<float> (b.getX() + ch * 20.0f, b.getY(), 14.0f, b.getHeight());
            g.setColour (col::slot);
            g.fillRoundedRectangle (bar, 3.0f);
            const float db = Decibels::gainToDecibels (lvl[ch], -60.0f);
            const float frac = jlimit (0.0f, 1.0f, (db + 60.0f) / 66.0f);
            auto f = bar.reduced (2.0f);
            f = f.removeFromBottom (f.getHeight() * frac);
            g.setColour (lvl[ch] >= 1.0f ? Colour (0xffe8503a) : col::meter);
            g.fillRoundedRectangle (f, 2.0f);
            // 0 dB tick
            const float zeroY = bar.getBottom() - 2.0f - (bar.getHeight() - 4.0f) * (60.0f / 66.0f);
            g.setColour (col::orange.withAlpha (0.8f));
            g.drawHorizontalLine ((int) zeroY, bar.getX() - 2.0f, bar.getRight() + 2.0f);
        }
    }
private:
    float lvl[2] { 0.0f, 0.0f };
    int activeVoices = 0;
};

// =====================================================================
class SawDeckContent : public Component
{
public:
    explicit SawDeckContent (SawDeckProcessor& p)
        : proc (p), st (p.apvts), display (p),
          saws (st, "saws", "SAWS"), detune (st, "detune", "DETUNE"), mix (st, "mix", "MIX"), spread (st, "spread", "SPREAD"),
          octave (st, "octave", "OCTAVE", false, true), fine (st, "fine", "FINE", false, true),
          sub (st, "sub", "SUB"), glide (st, "glide", "GLIDE"),
          cutoff (st, "cutoff", "CUTOFF"), reso (st, "reso", "RESO"), fenv (st, "fEnv", "ENV AMT", false, true), key (st, "keyTrk", "KEY TRK"),
          fA (st, "fA", "A", true), fD (st, "fD", "D", true), fS (st, "fS", "S", true), fR (st, "fR", "R", true),
          aA (st, "aA", "A", true), aD (st, "aD", "D", true), aS (st, "aS", "S", true), aR (st, "aR", "R", true),
          vel (st, "vel", "VELOCITY"), voices (st, "voices", "VOICES"), bend (st, "bend", "BEND"), volume (st, "volume", "VOLUME"),
          drive (st, "fDrive", "DRIVE"), model (st, "fModel", "MODEL"),
          nLevel (st, "nLevel", "LEVEL"), nWidth (st, "nWidth", "WIDTH"), nColour (st, "nColour", "COLOUR"), nChannels (st, "nChannels", "CHANNELS"),
          lShape (st, "lfoShape", "SHAPE"), lMode (st, "lfoMode", "MODE"), lDiv (st, "lfoDiv", "RATE"), lRate (st, "lfoRate", "RATE"),
          lT1 (st, "lfoT1", "TARGET 1"), lT2 (st, "lfoT2", "TARGET 2"), lA1 (st, "lfoA1", "AMOUNT 1", false, true), lA2 (st, "lfoA2", "AMOUNT 2", false, true),
          osLive (st, "osLive", "OVERSAMPLE LIVE"), osRender (st, "osRender", "OVERSAMPLE RENDER"), lfoScope (p),
          keyboard (p.keyboardState, MidiKeyboardComponent::horizontalKeyboard)
    {
        for (auto* k : { &saws, &detune, &mix, &spread, &octave, &fine, &sub, &glide, &cutoff, &reso, &fenv, &key,
                         &fA, &fD, &fS, &fR, &aA, &aD, &aS, &aR, &vel, &voices, &bend, &volume,
                         &drive, &nLevel, &nWidth, &lRate, &lA1, &lA2 })
            addAndMakeVisible (k);
        for (auto* c : { &model, &nColour, &nChannels, &lShape, &lMode, &lDiv, &lT1, &lT2, &osLive, &osRender })
            addAndMakeVisible (c);
        addAndMakeVisible (lfoScope);
        osLive.box.setTooltip ("Oversampling while you play and work. Off = lowest CPU.");
        osRender.box.setTooltip ("Oversampling when REAPER renders or freezes (offline). Use 4x or 8x for the cleanest result.");
        model.box.setTooltip ("Moog Ladder, Sallen-Key, State Variable, Acid (303-style diode ladder) or Scream (MS-20-style, self-oscillating).");

        addAndMakeVisible (display);
        addAndMakeVisible (meter);

        setupLed (randPhase, "RANDOM PHASE"); randAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (st, "randPhase", randPhase);
        setupLed (jpHpf, "JP HIGH-PASS");     hpfAtt  = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (st, "jpHpf", jpHpf);
        const char* slopeNames[] = { "6", "12", "24" };
        for (int i = 0; i < 3; ++i)
        {
            setupLed (slopeBtn[i], slopeNames[i]);
            slopeBtn[i].getProperties().set ("seg", i);
            slopeBtn[i].setRadioGroupId (4243);
            slopeBtn[i].onClick = [this, i]
            {
                if (! slopeBtn[i].getToggleState()) return;
                if (auto* prm = st.getParameter ("fSlope"))
                {
                    prm->beginChangeGesture();
                    prm->setValueNotifyingHost (prm->convertTo0to1 ((float) i));
                    prm->endChangeGesture();
                }
            };
        }
        randPhase.setTooltip ("On: every note starts the saws at random phases (like the JP-8000's free-running oscillators). Off: same phases every note, punchier and repeatable.");
        jpHpf.setTooltip ("The JP-8000's pitch-tracking high-pass filter on the saw stack. Cleans up the low end like the original.");

        const char* typeNames[] = { "LP", "BP", "HP" };
        for (int i = 0; i < 3; ++i)
        {
            setupLed (typeBtn[i], typeNames[i]);
            typeBtn[i].getProperties().set ("seg", i);
            typeBtn[i].setRadioGroupId (4242);
            typeBtn[i].onClick = [this, i]
            {
                if (! typeBtn[i].getToggleState()) return;
                if (auto* prm = st.getParameter ("fType"))
                {
                    prm->beginChangeGesture();
                    prm->setValueNotifyingHost (prm->convertTo0to1 ((float) i));
                    prm->endChangeGesture();
                }
            };
        }

        // presets
        for (auto* b : { &prevBtn, &nextBtn, &saveBtn, &loadBtn, &themeBtn }) addAndMakeVisible (b);
        prevBtn.setButtonText ("<"); nextBtn.setButtonText (">");
        themeBtn.setTooltip ("Skins and colours, shared with your other plugins");
        themeBtn.onClick = [this] { theme.setVisible (! theme.isVisible()); theme.toFront (false); };
        addAndMakeVisible (presetBox);
        presetBox.setJustificationType (Justification::centred);
        presetBox.onChange = [this] { onPresetChosen(); };
        prevBtn.onClick = [this] { stepPreset (-1); };
        nextBtn.onClick = [this] { stepPreset (1); };
        saveBtn.onClick = [this] { savePreset(); };
        loadBtn.onClick = [this] { loadPreset(); };
        refreshPresetList();

        // keyboard
        keyboard.setAvailableRange (36, 96);
        keyboard.setScrollButtonsVisible (false);
        keyboard.setWantsKeyboardFocus (false);
        addAndMakeVisible (keyboard);
        addChildComponent (theme);
        refreshTheme();

        setSize (SawDeckEditor::baseW, SawDeckEditor::baseH);
    }

    void refreshTheme()
    {
        saveBtn.setButtonText (cap ("SAVE")); loadBtn.setButtonText (cap ("LOAD")); themeBtn.setButtonText (cap ("THEME"));
        keyboard.setColour (MidiKeyboardComponent::whiteNoteColourId, Colour (0xffeceff2));
        keyboard.setColour (MidiKeyboardComponent::blackNoteColourId, Colour (0xff15181c));
        keyboard.setColour (MidiKeyboardComponent::keySeparatorLineColourId, Colour (0xff6b7480));
        keyboard.setColour (MidiKeyboardComponent::mouseOverKeyOverlayColourId, col::cyan.withAlpha (0.25f));
        keyboard.setColour (MidiKeyboardComponent::keyDownOverlayColourId, col::cyan.withAlpha (0.7f));
        keyboard.setColour (MidiKeyboardComponent::shadowColourId, Colours::black.withAlpha (0.35f));
        repaint();
    }

    ThemePanel theme;

    void tick()
    {
        display.refresh();
        const int t = (int) st.getRawParameterValue ("fType")->load();
        for (int i = 0; i < 3; ++i)
            if (typeBtn[i].getToggleState() != (i == t))
                typeBtn[i].setToggleState (i == t, dontSendNotification);
        const int sl = (int) st.getRawParameterValue ("fSlope")->load();
        for (int i = 0; i < 3; ++i)
            if (slopeBtn[i].getToggleState() != (i == sl))
                slopeBtn[i].setToggleState (i == sl, dontSendNotification);
        const bool synced = st.getRawParameterValue ("lfoMode")->load() < 0.5f;
        lDiv.setVisible (synced);
        lRate.setVisible (! synced);
        lfoScope.repaint();
        const int osNow = proc.currentOversampling();
        if (osNow != lastOs) { lastOs = osNow; repaint (voiceSec); }

        meter.setLevels (proc.peakL.exchange (0.0f), proc.peakR.exchange (0.0f), proc.activeVoices.load());

        if (presetBox.getText() != proc.currentPresetName)
            presetBox.setText (proc.currentPresetName, dontSendNotification);

        const bool mono = (int) st.getRawParameterValue ("voices")->load() <= 1;
        if (mono != lastMono) { lastMono = mono; repaint (voiceSec); }
    }

    void paint (Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        g.setGradientFill (ColourGradient (col::body, 0.0f, 0.0f, col::bodyDark, 0.0f, b.getBottom(), false));
        g.fillAll();

        // header
        g.setColour (col::logo);
        g.setFont (uiFont (28.0f).withExtraKerningFactor (0.12f));
        g.drawText ("SAWDECK", Rectangle<int> (22, 6, 220, 32), Justification::centredLeft, false);
        g.setColour (col::orange);
        g.setFont (uiFont (10.5f).withExtraKerningFactor (0.2f));
        g.drawText (cap ("SUPERSAW SYNTHESIZER"), Rectangle<int> (24, 36, 240, 14), Justification::centredLeft, false);
        const int tagW = roundToInt (GlyphArrangement::getStringWidth (g.getCurrentFont(), cap ("SUPERSAW SYNTHESIZER")));
        g.setColour (col::dim);
        g.setFont (uiFont (10.5f, false));
        g.drawText ("v" JucePlugin_VersionString, Rectangle<int> (24 + tagW + 10, 36, 60, 14), Justification::centredLeft, false);
        g.setColour (col::tagline);
        g.setFont (uiFont (13.5f).withExtraKerningFactor (0.12f));
        g.drawText (cap ("JP-8000 ALGORITHM"), Rectangle<int> (812, 12, 174, 30), Justification::centredRight, false);

        for (auto& s : sections) drawSection (g, s.first, s.second);

        // small hints
        g.setFont (uiFont (10.0f, false));
        g.setColour (col::dim);
        g.drawText ("7 saws = the original JP-8000 layout", Rectangle<int> (238, 226, 240, 14), Justification::centred, false);
        g.drawText (cap ("MODE"), Rectangle<int> (658, 136, 60, 12), Justification::centredLeft, false);
        g.drawText (cap ("SLOPE") + " (dB)", Rectangle<int> (658, 196, 80, 12), Justification::centredLeft, false);
        g.drawText (cap (lastMono ? "MONO / LEGATO" : "POLY") + "   |   running at " + (lastOs <= 0 ? String ("1x") : String (1 << lastOs) + "x"),
                    Rectangle<int> (624, 389, 258, 14), Justification::centred, false);
    }

    void resized() override
    {
        // header
        prevBtn.setBounds (318, 14, 26, 26);
        presetBox.setBounds (348, 14, 250, 26);
        nextBtn.setBounds (602, 14, 26, 26);
        saveBtn.setBounds (636, 14, 50, 26);
        loadBtn.setBounds (690, 14, 50, 26);
        themeBtn.setBounds (748, 14, 58, 26);
        theme.setTopLeftPosition (SawDeckEditor::baseW - theme.panelW - 12, 48);

        // supersaw
        display.setBounds (24, 90, 204, 158);
        SawKnobRow ({ &saws, &detune, &mix, &spread }, 236, 88, 60, 92);
        randPhase.setBounds (242, 190, 118, 20);
        jpHpf.setBounds (362, 190, 118, 20);

        // pitch
        octave.setBounds (497, 88, 68, 82);  fine.setBounds (567, 88, 68, 82);
        sub.setBounds    (497, 172, 68, 82); glide.setBounds (567, 172, 68, 82);

        // filter
        model.setBounds (656, 86, 110, 44);
        for (int i = 0; i < 3; ++i) typeBtn[i].setBounds (656 + i * 38, 150, 38, 20);
        for (int i = 0; i < 3; ++i) slopeBtn[i].setBounds (656 + i * 38, 210, 38, 20);
        cutoff.setBounds (772, 88, 70, 82); reso.setBounds (844, 88, 70, 82); drive.setBounds (916, 88, 70, 82);
        fenv.setBounds   (772, 172, 70, 82); key.setBounds (844, 172, 70, 82);

        // filter env / amp env
        int x = 24;
        for (auto* f : { &fA, &fD, &fS, &fR }) { f->setBounds (x, 292, 58, 156); x += 60; }
        x = 292;
        for (auto* f : { &aA, &aD, &aS, &aR }) { f->setBounds (x, 292, 58, 156); x += 60; }
        vel.setBounds (530, 300, 76, 92);

        // voice / output
        voices.setBounds (632, 292, 80, 94);
        bend.setBounds   (714, 292, 80, 94);
        volume.setBounds (796, 292, 80, 94);
        meter.setBounds  (886, 290, 94, 158);
        osLive.setBounds (628, 406, 124, 44);
        osRender.setBounds (756, 406, 124, 44);

        // noise
        nLevel.setBounds (22, 492, 68, 92);
        nWidth.setBounds (92, 492, 68, 92);
        nColour.setBounds (170, 494, 116, 44);
        nChannels.setBounds (170, 556, 116, 44);

        // lfo
        lfoScope.setBounds (322, 492, 96, 64);
        lShape.setBounds (430, 490, 118, 44);
        lMode.setBounds  (556, 490, 118, 44);
        lDiv.setBounds   (682, 490, 118, 44);
        lRate.setBounds  (706, 482, 70, 80);
        lT1.setBounds    (430, 578, 118, 44);
        lA1.setBounds    (556, 560, 72, 84);
        lT2.setBounds    (682, 578, 118, 44);
        lA2.setBounds    (808, 560, 72, 84);

        keyboard.setBounds (12, 652, 976, 92);
        keyboard.setKeyWidth (976.0f / 36.0f);
    }

private:
    void SawKnobRow (std::initializer_list<KnobBox*> knobs, int x, int y, int w, int h)
    {
        for (auto* k : knobs) { k->setBounds (x, y, w, h); x += w; }
    }

    void setupLed (ToggleButton& b, const String& text)
    {
        b.setButtonText (text);
        addAndMakeVisible (b);
    }

    static void drawSection (Graphics& g, Rectangle<int> r, const String& title)
    {
        auto rf = r.toFloat();
        g.setColour (Colours::black.withAlpha (col::simple() ? 0.0f : ith::palette().dark ? 0.25f : 0.12f));
        g.fillRoundedRectangle (rf.translated (0.0f, 2.0f), 5.0f);
        g.setColour (col::panel);
        g.fillRoundedRectangle (rf, 5.0f);
        auto band = rf.removeFromTop (20.0f);
        g.setColour (col::titleBand);
        g.fillRoundedRectangle (band, 5.0f);
        g.fillRect (band.withTrimmedTop (10.0f));
        g.setColour (col::panelEdge);
        g.drawRoundedRectangle (r.toFloat().reduced (0.5f), 5.0f, 1.0f);

        if (col::simple())
        {
            // flat: the name on a strip, the accent colour under it
            g.setColour (col::cyan.withAlpha (0.35f));
            g.drawRoundedRectangle (r.toFloat().reduced (0.5f), 5.0f, 1.0f);
            g.setColour (col::cyan.withAlpha (0.85f));
            g.fillRect (band.getX(), band.getBottom(), band.getWidth(), 1.2f);
            g.setFont (uiFont (12.5f));
            g.drawText (cap (title), band.withTrimmedLeft (10.0f), Justification::centredLeft, false);
            return;
        }
        g.setFont (uiFont (11.5f).withExtraKerningFactor (0.1f));
        GlyphArrangement ga;
        ga.addLineOfText (g.getCurrentFont(), title, 0.0f, 0.0f);
        const float tw = ga.getBoundingBox (0, -1, true).getWidth() + 16.0f;
        g.setColour (col::orange.withAlpha (0.55f));
        const float cy = band.getCentreY();
        g.drawLine (band.getX() + 12.0f, cy, band.getCentreX() - tw * 0.5f, cy, 1.0f);
        g.drawLine (band.getCentreX() + tw * 0.5f, cy, band.getRight() - 12.0f, cy, 1.0f);
        g.setColour (col::orange);
        g.drawText (title, band, Justification::centred, false);
    }

    // ---- presets ----
    void refreshPresetList()
    {
        presetBox.clear (dontSendNotification);
        auto names = proc.getFactoryPresetNames();
        presetBox.addSectionHeading ("FACTORY");
        for (int i = 0; i < names.size(); ++i) presetBox.addItem (names[i], i + 1);
        userFiles = proc.getUserPresets();
        if (! userFiles.isEmpty())
        {
            presetBox.addSeparator();
            presetBox.addSectionHeading ("USER");
            for (int i = 0; i < userFiles.size(); ++i)
                presetBox.addItem (userFiles[i].getFileNameWithoutExtension(), 1001 + i);
        }
        presetBox.setText (proc.currentPresetName, dontSendNotification);
    }

    void loadById (int id)
    {
        if (id >= 1001) { auto idx = id - 1001; if (isPositiveAndBelow (idx, userFiles.size())) proc.loadUserPreset (userFiles[idx]); }
        else if (id >= 1) proc.loadFactoryPreset (id - 1);
        presetBox.setText (proc.currentPresetName, dontSendNotification);
    }

    void onPresetChosen()
    {
        const int id = presetBox.getSelectedId();
        if (id != 0) loadById (id);
    }

    void stepPreset (int dir)
    {
        Array<int> ids;
        for (int i = 0; i < presetBox.getNumItems(); ++i) ids.add (presetBox.getItemId (i));
        if (ids.isEmpty()) return;
        int cur = -1;
        for (int i = 0; i < presetBox.getNumItems(); ++i)
            if (presetBox.getItemText (i) == proc.currentPresetName) { cur = i; break; }
        int next = cur < 0 ? 0 : (cur + dir + ids.size()) % ids.size();
        loadById (ids[next]);
    }

    void savePreset()
    {
        auto folder = proc.getUserPresetFolder();
        folder.createDirectory();
        chooser = std::make_unique<FileChooser> ("Save SawDeck preset",
                                                 folder.getChildFile (File::createLegalFileName (proc.currentPresetName) + ".sawdeck"),
                                                 "*.sawdeck");
        chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles
                              | FileBrowserComponent::warnAboutOverwriting,
                              [this] (const FileChooser& fc)
                              {
                                  auto f = fc.getResult();
                                  if (f == File()) return;
                                  proc.saveUserPreset (f.withFileExtension ("sawdeck"));
                                  refreshPresetList();
                              });
    }

    void loadPreset()
    {
        chooser = std::make_unique<FileChooser> ("Load SawDeck preset", proc.getUserPresetFolder(), "*.sawdeck");
        chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles,
                              [this] (const FileChooser& fc)
                              {
                                  auto f = fc.getResult();
                                  if (f.existsAsFile()) proc.loadUserPreset (f);
                                  refreshPresetList();
                              });
    }

    SawDeckProcessor& proc;
    AudioProcessorValueTreeState& st;

    SawDisplay display;
    OutputMeter meter;
    KnobBox saws, detune, mix, spread, octave, fine, sub, glide, cutoff, reso, fenv, key,
            fA, fD, fS, fR, aA, aD, aS, aR, vel, voices, bend, volume;
    KnobBox drive;
    ComboCell model;
    KnobBox nLevel, nWidth;
    ComboCell nColour, nChannels, lShape, lMode, lDiv;
    KnobBox lRate;
    ComboCell lT1, lT2;
    KnobBox lA1, lA2;
    ComboCell osLive, osRender;
    LfoScope lfoScope;
    int lastOs = -2;
    ToggleButton randPhase, jpHpf, slopeBtn[3], typeBtn[3];
    std::unique_ptr<AudioProcessorValueTreeState::ButtonAttachment> randAtt, hpfAtt, slopeAtt;

    TextButton prevBtn, nextBtn, saveBtn, loadBtn, themeBtn;
    ComboBox presetBox;
    Array<File> userFiles;
    std::unique_ptr<FileChooser> chooser;

    MidiKeyboardComponent keyboard;
    TooltipWindow tooltipWindow { this, 700 };
    bool lastMono = false;

    const Rectangle<int> voiceSec { 618, 266, 370, 186 };
    const std::vector<std::pair<Rectangle<int>, String>> sections {
        { { 12, 62, 470, 196 },  "SUPERSAW" },
        { { 490, 62, 150, 196 }, "PITCH" },
        { { 648, 62, 340, 196 }, "FILTER" },
        { { 12, 266, 260, 186 }, "FILTER ENV" },
        { { 280, 266, 330, 186 }, "AMP ENV" },
        { voiceSec,              "VOICE / OUTPUT" },
        { { 12, 460, 288, 186 }, "NOISE" },
        { { 308, 460, 680, 186 }, "LFO" },
    };
};

// =====================================================================
SawDeckEditor::SawDeckEditor (SawDeckProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    auto& l = ith::localSkin();
    if (! l.used)
    {
        l.used = true;
        ith::ownAccent() = Colour (0xffff9d4d);          // SawDeck's colour in the Simple skin
        l.def = { "JP", 0.85f, 0xff63d2dc, 1, 0xfff2923f, 0, 0.35f };
        l.file = ith::folder().getChildFile ("SawDeckTheme.json");
    }
    ith::ensureLoaded();
    ith::poll();
    col::apply();
    lnf.refreshColours();
    setLookAndFeel (&lnf);
    content = std::make_unique<SawDeckContent> (p);
    addAndMakeVisible (*content);
    content->sendLookAndFeelChange();
    content->theme.onChange = [this] { themeChanged(); };

    setResizable (true, true);
    setResizeLimits (600, 451, 2000, 1504);
    getConstrainer()->setFixedAspectRatio ((double) baseW / (double) baseH);

    const int w = jlimit (600, 2000, proc.uiWidth);
    sizeReady = true;
    setSize (w, roundToInt (w * (double) baseH / (double) baseW));

    startTimerHz (30);
}

SawDeckEditor::~SawDeckEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void SawDeckEditor::themeChanged()
{
    col::apply();
    lnf.refreshColours();
    sendLookAndFeelChange();
    content->refreshTheme();
}

void SawDeckEditor::paint (Graphics& g) { g.fillAll (col::bodyDark); }

void SawDeckEditor::resized()
{
    if (content == nullptr) return;
    const float scale = (float) getWidth() / (float) baseW;
    content->setTransform (AffineTransform::scale (scale));
    content->setBounds (0, 0, baseW, baseH);
    if (sizeReady)
    {
        proc.uiWidth  = getWidth();
        proc.uiHeight = getHeight();
    }
}

void SawDeckEditor::timerCallback()
{
    if (content == nullptr) return;
    if (++pollTicks >= 30) { pollTicks = 0; if (! content->theme.isVisible() && ith::poll()) themeChanged(); }      // picked in another plugin
    content->tick();
}

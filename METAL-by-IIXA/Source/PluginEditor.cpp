#include "PluginEditor.h"
#include <cmath>

using namespace metal;

namespace
{
    constexpr float kPi    = 3.14159265358979f;
    constexpr float kTwoPi = 6.28318530717959f;
    constexpr int   W = 980, H = 700;

    void drawSparkle (juce::Graphics& g, float cx, float cy, float r)
    {
        juce::Path p;
        p.startNewSubPath (cx, cy - r);
        p.quadraticTo (cx, cy, cx + r, cy);
        p.quadraticTo (cx, cy, cx, cy + r);
        p.quadraticTo (cx, cy, cx - r, cy);
        p.quadraticTo (cx, cy, cx, cy - r);
        p.closeSubPath();
        g.fillPath (p);
    }

    juce::String noteName (float semis, float cents, float& hz)
    {
        static const char* names[12] = { "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" };
        const float total = semis + cents * 0.01f;
        hz = 27.5f * std::pow (2.f, total / 12.f);
        const int midi = 21 + juce::roundToInt (total);
        return juce::String (names[((midi % 12) + 12) % 12]) + juce::String (midi / 12 - 1);
    }
}

//==============================================================================
VisualPanel::VisualPanel (MetalProcessor& p) : proc (p)
{
    setInterceptsMouseClicks (false, false);
    startTimerHz (30);
}

void VisualPanel::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const auto c = b.getCentre();

    juce::Path clip;
    clip.addRoundedRectangle (b, 20.f);
    g.saveState();
    g.reduceClipRegion (clip);

    // fondo
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1a1a1a), c.x, c.y,
                                             juce::Colour (0xff050505), b.getX(), b.getY(), true));
    g.fillAll();
    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.05f), b.getX(), b.getY(),
                                             juce::Colours::transparentWhite, b.getCentreX(), b.getCentreY(), false));
    g.fillAll();

    const float fb     = proc.apvts.getRawParameterValue ("feedback")->load();
    const float grit   = proc.apvts.getRawParameterValue ("grit")->load();
    const float grunge = proc.apvts.getRawParameterValue ("grunge")->load();
    const float lvl    = juce::jlimit (0.f, 1.f, proc.outLevel.load());
    const float t      = (float) juce::Time::getMillisecondCounterHiRes() * 0.001f;

    // ejes tenues
    g.setColour (juce::Colours::white.withAlpha (0.035f));
    g.drawHorizontalLine ((int) c.y, b.getX(), b.getRight());
    g.drawVerticalLine   ((int) c.x, b.getY(), b.getBottom());

    // anillos de puntos
    juce::Random rng (frame / 3);
    constexpr int rings = 11;
    for (int k = 1; k <= rings; ++k)
    {
        const float kf  = (float) k;
        const float r   = 46.f + 25.f * kf + grit * 13.f * std::sin (kf * 2.3f + t * 0.35f);
        const int   n   = 8 + 5 * k;
        const float dir = (k % 2 == 0) ? -1.f : 1.f;
        const float a0  = t * 0.06f * dir / (0.5f + kf * 0.18f);
        const float fall = 1.f - kf / (float) (rings + 2);

        if (k % 2 == 0)
        {
            g.setColour (juce::Colours::white.withAlpha (0.025f + 0.03f * lvl));
            g.drawEllipse (c.x - r, c.y - r, r * 2.f, r * 2.f, 0.6f);
        }

        for (int j = 0; j < n; ++j)
        {
            const float a = a0 + (float) j * kTwoPi / (float) n;
            const float jit = grunge * 5.f;
            const float px = c.x + std::cos (a) * r + (rng.nextFloat() - 0.5f) * jit * 2.f;
            const float py = c.y + std::sin (a) * r + (rng.nextFloat() - 0.5f) * jit * 2.f;
            const float sz = (j % 7 == 0) ? 3.0f : 1.7f;
            const float al = 0.07f + 0.10f * fb * fall + 0.45f * lvl * fall + ((j % 7 == 0) ? 0.08f : 0.f);
            g.setColour (juce::Colours::white.withAlpha (juce::jlimit (0.f, 0.8f, al)));
            g.fillEllipse (px - sz * 0.5f, py - sz * 0.5f, sz, sz);
        }
    }

    // marcas sci-fi
    g.setColour (juce::Colours::white.withAlpha (0.38f));
    g.setFont (ui (11.f, false));
    g.drawText ("METAL // RESONATOR", (int) b.getX() + 22, (int) b.getY() + 18, 220, 14, juce::Justification::left, false);
    g.drawText ("FB " + juce::String (fb, 2) + "   GRIT " + juce::String (grit, 2) + "   GRN " + juce::String (grunge, 2),
                (int) b.getX() + 22, (int) b.getBottom() - 32, 320, 14, juce::Justification::left, false);
    g.drawText ("SYS.01", (int) b.getRight() - 82, (int) b.getY() + 18, 60, 14, juce::Justification::right, false);

    // esquinas
    g.setColour (juce::Colours::white.withAlpha (0.22f));
    const float m = 14.f, L = 14.f;
    g.drawLine (b.getX() + m, b.getY() + m + L, b.getX() + m, b.getY() + m, 1.f);
    g.drawLine (b.getX() + m, b.getY() + m, b.getX() + m + L, b.getY() + m, 1.f);
    g.drawLine (b.getRight() - m, b.getY() + m + L, b.getRight() - m, b.getY() + m, 1.f);
    g.drawLine (b.getRight() - m, b.getY() + m, b.getRight() - m - L, b.getY() + m, 1.f);
    g.drawLine (b.getX() + m, b.getBottom() - m - L, b.getX() + m, b.getBottom() - m, 1.f);
    g.drawLine (b.getX() + m, b.getBottom() - m, b.getX() + m + L, b.getBottom() - m, 1.f);
    g.drawLine (b.getRight() - m, b.getBottom() - m - L, b.getRight() - m, b.getBottom() - m, 1.f);
    g.drawLine (b.getRight() - m, b.getBottom() - m, b.getRight() - m - L, b.getBottom() - m, 1.f);

    g.restoreState();
    g.setColour (col::stroke());
    g.drawRoundedRectangle (b.reduced (0.5f), 20.f, 1.f);
}

//==============================================================================
MetalEditor::MetalEditor (MetalProcessor& p)
    : AudioProcessorEditor (&p), proc (p), visual (p),
      pitchA (p.apvts, "pitch", pitchS),       fineA (p.apvts, "fine", fineS),
      feedbackA (p.apvts, "feedback", feedbackS), filterA (p.apvts, "filter", filterS),
      grungeA (p.apvts, "grunge", grungeS),    gritA (p.apvts, "grit", gritS),
      dryA (p.apvts, "dry", dryS),             wetA (p.apvts, "wet", wetS)
{
    setLookAndFeel (&laf);

    // textura grain precalculada
    grain = juce::Image (juce::Image::ARGB, 192, 192, true);
    juce::Random rnd (1234);
    for (int y = 0; y < 192; ++y)
        for (int x = 0; x < 192; ++x)
        {
            const auto v = (juce::uint8) rnd.nextInt (256);
            grain.setPixelAt (x, y, juce::Colour::fromRGBA (v, v, v, (juce::uint8) rnd.nextInt (256)));
        }

    addAndMakeVisible (visual);

    setupBar  (pitchS,  "Pitch");
    setupBar  (grungeS, "Grunge");
    setupBar  (gritS,   "Grit");
    setupChip (fineS,   "Fine");
    setupChip (filterS, "Filter");
    setupChip (dryS,    "Dry");
    setupChip (wetS,    "Wet");

    feedbackS.setSliderStyle (juce::Slider::LinearBarVertical);
    feedbackS.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    feedbackS.setComponentID ("feedback");
    feedbackS.setName ("Feedback");
    feedbackS.setSliderSnapsToMousePosition (false);
    feedbackS.onValueChange = [this] { repaint(); };
    addAndMakeVisible (feedbackS);

    setSize (W, H);
}

MetalEditor::~MetalEditor() { setLookAndFeel (nullptr); }

void MetalEditor::setupBar (juce::Slider& s, const juce::String& name, const juce::String& id)
{
    s.setSliderStyle (juce::Slider::LinearHorizontal);
    s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    s.setName (name);
    s.setComponentID (id);
    s.setSliderSnapsToMousePosition (false);
    s.onValueChange = [this] { repaint(); };
    addAndMakeVisible (s);
}

void MetalEditor::setupChip (juce::Slider& s, const juce::String& name, const juce::String& id)
{
    s.setSliderStyle (juce::Slider::LinearBar);
    s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    s.setName (name);
    s.setComponentID (id);
    s.setSliderSnapsToMousePosition (false);
    s.onValueChange = [this] { repaint(); };
    addAndMakeVisible (s);
}

void MetalEditor::resized()
{
    visRect     = { 20, 64, 590, 616 };
    pitchPanel  = { 626, 64, 334, 192 };
    grungePanel = { 626, 268, 334, 200 };
    gritPanel   = { 626, 480, 334, 200 };

    visual.setBounds (visRect);

    wetS.setBounds (W - 24 - 120, 16, 120, 34);
    dryS.setBounds (W - 24 - 120 - 12 - 120, 16, 120, 34);

    card = juce::Rectangle<int> (240, 232).withCentre (visRect.getCentre());
    feedbackS.setBounds (card.getX(), card.getY() + 22, card.getWidth(), 130);
    filterS.setBounds (card.getCentreX() - 85, card.getBottom() - 70, 170, 38);

    pitchS.setBounds  (pitchPanel.getX()  + 20, pitchPanel.getY()  + 62, pitchPanel.getWidth()  - 40, 40);
    fineS.setBounds   (pitchPanel.getX()  + 20, pitchPanel.getY()  + 128, 150, 38);
    grungeS.setBounds (grungePanel.getX() + 20, grungePanel.getY() + 62, grungePanel.getWidth() - 40, 40);
    gritS.setBounds   (gritPanel.getX()   + 20, gritPanel.getY()   + 62, gritPanel.getWidth()   - 40, 40);
}

void MetalEditor::paint (juce::Graphics& g)
{
    g.fillAll (col::bg());
    g.setColour (juce::Colour (0xff141414));
    g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), 14.f, 1.f);

    // ---- cabecera
    {
        float x = 36.f;
        const float y = 16.f, h = 34.f;
        g.setColour (juce::Colours::white);
        const auto fb = ui (22.f, false).boldened();
        g.setFont (fb);
        for (auto ch : juce::String ("METAL"))
        {
            const auto s = juce::String::charToString (ch);
            const float w = textWidth (fb, s);
            g.drawText (s, juce::Rectangle<float> (x, y, w + 4.f, h), juce::Justification::centredLeft, false);
            x += w + 2.5f;
        }
        x += 8.f;
        g.setColour (col::dim());
        g.setFont (ui (19.f));
        g.drawText ("by", juce::Rectangle<float> (x, y, 30.f, h), juce::Justification::centredLeft, false);
        x += textWidth (ui (19.f), "by") + 9.f;
        g.setColour (juce::Colours::white);
        g.setFont (fb);
        for (auto ch : juce::String ("IIXA"))
        {
            const auto s = juce::String::charToString (ch);
            const float w = textWidth (fb, s);
            g.drawText (s, juce::Rectangle<float> (x, y, w + 4.f, h), juce::Justification::centredLeft, false);
            x += w + 2.5f;
        }
        drawSparkle (g, x + 5.f, y + 8.f, 6.f);
    }

    // ---- paneles
    auto panel = [&] (juce::Rectangle<int> r)
    {
        g.setColour (col::panel());
        g.fillRoundedRectangle (r.toFloat(), 18.f);
        g.setColour (col::stroke());
        g.drawRoundedRectangle (r.toFloat().reduced (0.5f), 18.f, 1.f);
    };
    auto title = [&] (juce::Rectangle<int> r, const juce::String& t, const juce::String& v)
    {
        g.setColour (col::text());
        g.setFont (ui (23.f));
        g.drawText (t, r.getX() + 24, r.getY() + 16, 180, 30, juce::Justification::centredLeft, false);
        g.setColour (col::dim());
        g.drawText (v, r.getRight() - 24 - 120, r.getY() + 16, 120, 30, juce::Justification::centredRight, false);
    };

    panel (pitchPanel);
    panel (grungePanel);
    panel (gritPanel);

    title (pitchPanel,  "Pitch",  pitchS.getTextFromValue (pitchS.getValue()));
    title (grungePanel, "Grunge", grungeS.getTextFromValue (grungeS.getValue()));
    title (gritPanel,   "Grit",   gritS.getTextFromValue (gritS.getValue()));

    // nota + frecuencia (chip informativo)
    {
        float hz = 0.f;
        const auto nn = noteName ((float) pitchS.getValue(), (float) fineS.getValue(), hz);
        auto r = juce::Rectangle<float> ((float) pitchPanel.getRight() - 20.f - 150.f, (float) pitchPanel.getY() + 128.f, 150.f, 38.f);
        g.setColour (juce::Colour (0xff1f1f1f));
        g.drawRoundedRectangle (r.reduced (1.f), 18.f, 1.2f);
        g.setColour (col::text());
        g.setFont (ui (15.f));
        g.drawText (nn + "   " + juce::String (hz, 1) + " Hz", r, juce::Justification::centred, false);
    }

    // curva de saturacion tanh (Grunge)
    {
        auto a = juce::Rectangle<float> ((float) grungePanel.getX() + 24.f, (float) grungePanel.getY() + 124.f,
                                         (float) grungePanel.getWidth() - 48.f, 54.f);
        const float gr = (float) grungeS.getValue();
        const float d  = 1.f + 20.f * gr * gr;
        g.setColour (juce::Colours::white.withAlpha (0.06f));
        g.drawHorizontalLine ((int) a.getCentreY(), a.getX(), a.getRight());
        g.drawVerticalLine   ((int) a.getCentreX(), a.getY(), a.getBottom());
        juce::Path p;
        for (int i = 0; i <= 120; ++i)
        {
            const float xn = -1.f + 2.f * (float) i / 120.f;
            const float yn = std::tanh (d * xn) / std::tanh (d);
            const float px = a.getX() + (xn + 1.f) * 0.5f * a.getWidth();
            const float py = a.getCentreY() - yn * a.getHeight() * 0.5f;
            if (i == 0) p.startNewSubPath (px, py); else p.lineTo (px, py);
        }
        g.setColour (juce::Colours::white.withAlpha (0.65f));
        g.strokePath (p, juce::PathStrokeType (1.5f));
    }

    // parciales desplazados (Grit)
    {
        auto a = juce::Rectangle<float> ((float) gritPanel.getX() + 24.f, (float) gritPanel.getY() + 120.f,
                                         (float) gritPanel.getWidth() - 48.f, 58.f);
        const float gt = (float) gritS.getValue();
        g.setColour (juce::Colours::white.withAlpha (0.08f));
        g.drawHorizontalLine ((int) a.getBottom(), a.getX(), a.getRight());
        for (int k = 1; k <= 12; ++k)
        {
            const float kf = (float) k;
            const float pk = kf + gt * 0.04f * kf * kf;
            const float x  = a.getX() + pk / 18.f * a.getWidth();
            const float hh = a.getHeight() / std::pow (kf, 0.7f);
            g.setColour (juce::Colours::white.withAlpha (0.12f));
            g.drawLine (x, a.getBottom(), x, a.getBottom() - hh, 1.f);
            g.setColour (juce::Colours::white.withAlpha (0.7f / std::sqrt (kf)));
            g.fillEllipse (x - 2.f, a.getBottom() - hh - 2.f, 4.f, 4.f);
        }
    }

    // tarjeta central
    {
        g.setColour (juce::Colour (0xf0101010));
        g.fillRoundedRectangle (card.toFloat(), 22.f);
        g.setColour (juce::Colour (0xff262626));
        g.drawRoundedRectangle (card.toFloat().reduced (0.5f), 22.f, 1.f);
    }
}

void MetalEditor::paintOverChildren (juce::Graphics& g)
{
    g.setTiledImageFill (grain, 0, 0, 0.075f);
    g.fillAll();
}

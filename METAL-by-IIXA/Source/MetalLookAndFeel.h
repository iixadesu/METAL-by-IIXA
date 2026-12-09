#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

namespace metal
{
    inline juce::Font ui (float h, bool light = true)
    {
        auto o = juce::FontOptions().withHeight (h);
       #if JUCE_WINDOWS
        o = o.withName ("Segoe UI");
        if (light) o = o.withStyle ("Light");
       #elif JUCE_MAC
        o = o.withName ("Helvetica Neue");
        if (light) o = o.withStyle ("Light");
       #else
        juce::ignoreUnused (light);
       #endif
        return juce::Font (o);
    }

    inline float textWidth (const juce::Font& f, const juce::String& s)
    {
        juce::GlyphArrangement ga;
        ga.addLineOfText (f, s, 0.f, 0.f);
        return ga.getBoundingBox (0, -1, true).getWidth();
    }

    namespace col
    {
        inline juce::Colour bg()     { return juce::Colour (0xff050505); }
        inline juce::Colour panel()  { return juce::Colour (0xff0e0e0e); }
        inline juce::Colour stroke() { return juce::Colour (0xff1c1c1c); }
        inline juce::Colour text()   { return juce::Colour (0xffdedede); }
        inline juce::Colour dim()    { return juce::Colour (0xff7a7a7a); }
        inline juce::Colour fill()   { return juce::Colour (0xffeaeaea); }
    }

    class MetalLookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        void drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h,
                               float, float, float,
                               const juce::Slider::SliderStyle style, juce::Slider& s) override
        {
            const juce::Rectangle<float> r ((float) x, (float) y, (float) w, (float) h);
            const bool hot = s.isMouseOverOrDragging();

            // ---- barra tipo pildora (Pitch / Grunge / Grit)
            if (style == juce::Slider::LinearHorizontal)
            {
                g.setColour (juce::Colour (0xff090909));
                g.fillRoundedRectangle (r, h * 0.5f);
                g.setColour (hot ? juce::Colour (0xff343434) : juce::Colour (0xff262626));
                g.drawRoundedRectangle (r.reduced (1.f), h * 0.5f - 1.f, 2.f);

                auto inner = r.reduced (5.f);
                const float p  = (float) s.valueToProportionOfLength (s.getValue());
                const float fw = inner.getHeight() + p * (inner.getWidth() - inner.getHeight());
                g.setColour (col::fill());
                g.fillRoundedRectangle (inner.withWidth (fw), inner.getHeight() * 0.5f);
                return;
            }

            // ---- numero grande (Feedback)
            if (s.getComponentID() == "feedback")
            {
                auto b = r;
                auto top = b.removeFromTop (b.getHeight() * 0.64f);
                g.setColour (juce::Colours::white.withAlpha (hot ? 1.0f : 0.92f));
                g.setFont (ui (58.f));
                g.drawText (s.getTextFromValue (s.getValue()), top, juce::Justification::centred, false);
                g.setColour (juce::Colours::white.withAlpha (0.85f));
                g.setFont (ui (22.f));
                g.drawText ("Feedback", b, juce::Justification::centredTop, false);
                return;
            }

            // ---- chip (Fine / Filter / Dry / Wet)
            if (hot)
            {
                g.setColour (juce::Colours::white.withAlpha (0.05f));
                g.fillRoundedRectangle (r, h * 0.5f);
            }
            g.setColour (hot ? juce::Colour (0xff4c4c4c) : juce::Colour (0xff2c2c2c));
            g.drawRoundedRectangle (r.reduced (1.f), h * 0.5f - 1.f, 1.4f);

            const auto f = ui (15.f);
            g.setFont (f);
            const juce::String name = s.getName();
            const juce::String val  = s.getTextFromValue (s.getValue());
            const float wn = textWidth (f, name + " ");
            const float wv = textWidth (f, val);
            const float tx = r.getCentreX() - (wn + wv) * 0.5f;

            g.setColour (col::text());
            g.drawText (name, juce::Rectangle<float> (tx, r.getY(), wn + 6.f, r.getHeight()), juce::Justification::centredLeft, false);
            g.setColour (col::dim());
            g.drawText (val, juce::Rectangle<float> (tx + wn, r.getY(), wv + 8.f, r.getHeight()), juce::Justification::centredLeft, false);
        }
    };
}

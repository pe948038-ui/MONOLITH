#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

inline juce::Font monoFont (float height)
{
    return juce::Font (juce::FontOptions ("Arial Narrow", height, juce::Font::bold));
}

class MonolithLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    // Potenciometro de acero estriado con marcas
    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float start, float end, juce::Slider&) override
    {
        const auto area = juce::Rectangle<int> (x, y, w, h).toFloat();
        const auto c = area.getCentre();
        const float r = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f - 9.0f;

        g.setColour (juce::Colour (0xffb9bbbd));
        for (int i = 0; i <= 10; ++i)
        {
            const float a = start + (end - start) * (float) i / 10.0f;
            g.drawLine ({ c.getPointOnCircumference (r + 3.0f, a), c.getPointOnCircumference (r + 8.0f, a) }, 1.6f);
        }

        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.fillEllipse (juce::Rectangle<float> (2 * r, 2 * r).withCentre (c.translated (0, 4)));

        juce::Path knurl;
        constexpr int teeth = 72;
        const float spin = start + (end - start) * pos;
        for (int i = 0; i < teeth; ++i)
        {
            const float a = spin + juce::MathConstants<float>::twoPi * (float) i / teeth;
            const auto p = c.getPointOnCircumference (i % 2 == 0 ? r : r - 2.0f, a);
            if (i == 0) knurl.startNewSubPath (p); else knurl.lineTo (p);
        }
        knurl.closeSubPath();
        g.setGradientFill ({ juce::Colour (0xff8d9092), c.x - r, c.y - r, juce::Colour (0xff1c1d1f), c.x + r, c.y + r, false });
        g.fillPath (knurl);

        const float cap = r * 0.74f;
        g.setGradientFill ({ juce::Colour (0xffe4e5e6), c.x - cap, c.y - cap, juce::Colour (0xff55585b), c.x + cap, c.y + cap, false });
        g.fillEllipse (juce::Rectangle<float> (2 * cap, 2 * cap).withCentre (c));

        g.setColour (juce::Colour (0xffc62a1f));
        g.drawLine ({ c.getPointOnCircumference (cap * 0.3f, spin), c.getPointOnCircumference (cap * 0.95f, spin) }, 3.0f);
    }

    // Interruptor de palanca (arriba = activado)
    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool, bool) override
    {
        const auto area = b.getLocalBounds().toFloat();
        const auto c = area.getCentre();
        drawNut (g, c);
        drawLever (g, c, c.translated (0, b.getToggleState() ? -19.0f : 19.0f));
    }

    // Selector de 3 posiciones (voicing)
    void drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float,
                           juce::Slider::SliderStyle, juce::Slider&) override
    {
        const auto c = juce::Rectangle<int> (x, y, w, h).toFloat().getCentre();
        const float t = juce::jlimit (-1.0f, 1.0f, (pos - c.x) / ((float) w * 0.5f));
        drawNut (g, c);
        drawLever (g, c, c.translated (t * 28.0f, -6.0f));
    }

private:
    static void drawNut (juce::Graphics& g, juce::Point<float> c)
    {
        juce::Path hex;
        hex.addPolygon (c, 6, 18.0f);
        g.setGradientFill ({ juce::Colour (0xffc8cacc), c.x - 18, c.y - 18, juce::Colour (0xff3a3c3f), c.x + 18, c.y + 18, false });
        g.fillPath (hex);
        g.setColour (juce::Colour (0xff17181a));
        g.fillEllipse (juce::Rectangle<float> (18, 18).withCentre (c));
    }
    static void drawLever (juce::Graphics& g, juce::Point<float> from, juce::Point<float> to)
    {
        g.setColour (juce::Colour (0xff9ea1a4));
        g.drawLine ({ from, to }, 8.0f);
        g.setGradientFill ({ juce::Colours::white, to.x - 7, to.y - 7, juce::Colour (0xff6a6d70), to.x + 7, to.y + 7, false });
        g.fillEllipse (juce::Rectangle<float> (15, 15).withCentre (to));
    }
};

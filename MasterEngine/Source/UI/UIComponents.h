#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_basics/juce_audio_basics.h>

namespace me::ui
{
    namespace colours
    {
        const juce::Colour bgTop      { 0xff1c1d22 };
        const juce::Colour bgBottom   { 0xff111216 };
        const juce::Colour panel      { 0x14ffffff };   // glass-like translucent white
        const juce::Colour panelEdge  { 0x22ffffff };
        const juce::Colour text       { 0xfff2f2f5 };
        const juce::Colour textDim    { 0x99f2f2f5 };
        const juce::Colour blue       { 0xff5aa2ff };
        const juce::Colour violet     { 0xffa07bff };
        const juce::Colour warn       { 0xffff6b6b };
    }

    inline juce::Font font (float size, bool bold = false)
    {
        return juce::Font (juce::FontOptions (size, bold ? juce::Font::bold : juce::Font::plain));
    }

    inline void drawGlassPanel (juce::Graphics& g, juce::Rectangle<float> r, float corner = 14.0f)
    {
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillRoundedRectangle (r.translated (0.0f, 2.0f), corner);          // soft depth
        g.setGradientFill (juce::ColourGradient (colours::panel.withAlpha (0.10f), r.getX(), r.getY(),
                                                 colours::panel.withAlpha (0.04f), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, corner);
        g.setColour (colours::panelEdge);
        g.drawRoundedRectangle (r.reduced (0.5f), corner, 1.0f);
    }

    //==========================================================================
    class MeLookAndFeel final : public juce::LookAndFeel_V4
    {
    public:
        MeLookAndFeel()
        {
            setColour (juce::Slider::textBoxTextColourId,    colours::text);
            setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
            setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
            setColour (juce::TooltipWindow::backgroundColourId, juce::Colour (0xee25262c));
            setColour (juce::TooltipWindow::textColourId, colours::text);
            setColour (juce::TooltipWindow::outlineColourId, colours::panelEdge);
        }

        void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                               float startAngle, float endAngle, juce::Slider& s) override
        {
            auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (8.0f);
            const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
            const auto centre  = bounds.getCentre();
            const float arcR   = radius - 4.0f;
            const float angle  = startAngle + pos * (endAngle - startAngle);

            // knob body
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff34353c), centre.x, centre.y - radius,
                                                     juce::Colour (0xff1e1f24), centre.x, centre.y + radius, false));
            g.fillEllipse (juce::Rectangle<float> (arcR * 1.45f, arcR * 1.45f).withCentre (centre));

            juce::Path track;
            track.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
            g.setColour (juce::Colours::white.withAlpha (0.10f));
            g.strokePath (track, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

            // value arc from the zero point (12 o'clock for a bipolar control)
            const float zeroPos   = (float) s.valueToProportionOfLength (0.0);
            const float zeroAngle = startAngle + zeroPos * (endAngle - startAngle);
            juce::Path val;
            val.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, zeroAngle, angle, true);
            g.setGradientFill (juce::ColourGradient (colours::blue, bounds.getX(), bounds.getBottom(),
                                                     colours::violet, bounds.getRight(), bounds.getY(), false));
            g.strokePath (val, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

            // pointer
            juce::Path p;
            p.addRoundedRectangle (-1.5f, -arcR * 0.72f, 3.0f, arcR * 0.30f, 1.5f);
            g.setColour (colours::text);
            g.fillPath (p, juce::AffineTransform::rotation (angle).translated (centre));
        }

        void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool hover, bool) override
        {
            auto r = b.getLocalBounds().toFloat().reduced (1.0f);
            const bool on = b.getToggleState();
            g.setColour (on ? colours::warn.withAlpha (0.25f) : colours::panel.withAlpha (hover ? 0.18f : 0.10f));
            g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
            g.setColour (on ? colours::warn : colours::panelEdge);
            g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.0f);
            g.setColour (on ? colours::text : colours::textDim);
            g.setFont (font (12.0f, true));
            g.drawText (b.getButtonText(), r.toNearestInt(), juce::Justification::centred);
        }
    };

    //==========================================================================
    /** Vertical peak meter with fast attack, smooth release and peak-hold. */
    class LevelMeter final : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        static constexpr float minDb = -60.0f, maxDb = 6.0f;

        void pushPeak (float linearPeak, float dtSeconds)
        {
            const float db = juce::Decibels::gainToDecibels (linearPeak, minDb - 10.0f);
            level = db > level ? db : juce::jmax (db, level - releaseDbPerSec * dtSeconds);

            if (db >= hold) { hold = db; holdTime = 1.2f; }
            else if ((holdTime -= dtSeconds) <= 0.0f) hold = juce::jmax (level, hold - 30.0f * dtSeconds);

            if (db > 0.0f) clipped = true;
            repaint();
        }

        void mouseDown (const juce::MouseEvent&) override { clipped = false; hold = minDb - 10.0f; repaint(); }

        void paint (juce::Graphics& g) override
        {
            auto r = getLocalBounds().toFloat();
            g.setColour (juce::Colours::black.withAlpha (0.45f));
            g.fillRoundedRectangle (r, 5.0f);

            auto inner = r.reduced (2.0f);
            auto yFor = [&] (float db) { return inner.getBottom() - inner.getHeight() * juce::jlimit (0.0f, 1.0f, (db - minDb) / (maxDb - minDb)); };

            auto fill = inner.withTop (yFor (level));
            g.setGradientFill (juce::ColourGradient (colours::violet, 0.0f, inner.getY(),
                                                     colours::blue, 0.0f, inner.getBottom(), false));
            g.fillRoundedRectangle (fill, 3.0f);

            // 0 dBFS marker
            g.setColour (juce::Colours::white.withAlpha (0.35f));
            g.drawHorizontalLine ((int) yFor (0.0f), inner.getX(), inner.getRight());

            g.setColour (hold > 0.0f ? colours::warn : colours::text);
            g.fillRect (inner.getX(), yFor (hold) - 1.0f, inner.getWidth(), 2.0f);

            if (clipped) { g.setColour (colours::warn); g.fillRoundedRectangle (r.removeFromTop (6.0f).reduced (2.0f, 0.0f), 2.0f); }
        }

    private:
        static constexpr float releaseDbPerSec = 28.0f;
        float level = minDb - 10.0f, hold = minDb - 10.0f, holdTime = 0.0f;
        bool clipped = false;
    };
}

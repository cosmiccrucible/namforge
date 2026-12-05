#pragma once

#include <cmath>

#include <juce_gui_basics/juce_gui_basics.h>

#include "KnobColours.h"

/** Coin knob: a one-piece metal body whose outline is a ring of rounded beads
    (24), a flat brushed face and a straight bar pointer from the edge to near
    the centre.

    All metal: the palette is the metal finish set (aluminium, gold, brushed
    black), default aluminium. There is no plastic palette; `knobFinish` does
    not apply. The pointer is black (#111111) on aluminium and gold and warm
    white (#FFF8E8) on brushed black.

    The beads turn with the body; every highlight, shadow and gradient comes
    from the KnobLight and stays on the panel.
*/
class CoinLookAndFeel : public KnobLookAndFeel
{
public:
    CoinLookAndFeel() = default;

    void setMetalColour (juce::Colour c) noexcept { metalColour = c; }
    juce::Colour getMetalColour() const noexcept  { return metalColour; }

    void setMetalFinish (KnobMetalFinish f) noexcept
    {
        metalFinish = f;
        metalColour = getKnobMetalColour (f);
    }

    KnobMetalFinish getMetalFinish() const noexcept { return metalFinish; }

    void drawRotarySlider (juce::Graphics& g,
                           int x, int y, int width, int height,
                           float sliderPos,
                           float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider& slider) override
    {
        const auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat();
        const float side  = juce::jmin (bounds.getWidth(), bounds.getHeight());

        if (side < 10.0f)
            return;

        juce::Graphics::ScopedSaveState state (g);

        KnobDisabledLayer disabledLayer (g, slider);

        const auto centre = bounds.getCentre();
        const float R     = side * 0.44f;
        const float discR = R * 0.940f;

        const int   beads = 24;
        const float br    = R * 0.045f;
        const float ringR = R * 0.935f;

        const float angle = rotaryStartAngle
                          + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        const auto dir = light.unitDirection();

        auto circle = [&centre] (float r)
        {
            return juce::Rectangle<float> (centre.x - r, centre.y - r,
                                           r * 2.0f, r * 2.0f);
        };

        auto beadCentre = [&] (int i)
        {
            return centre.getPointOnCircumference (
                ringR, angle + juce::MathConstants<float>::twoPi * (float) i / (float) beads);
        };

        // Outline: disc plus beads as one union (same winding, non-zero fill).
        juce::Path outline;
        outline.addEllipse (circle (discR));

        for (int i = 0; i < beads; ++i)
        {
            const auto c = beadCentre (i);
            outline.addEllipse (juce::Rectangle<float> (br * 2.0f, br * 2.0f).withCentre (c));
        }

        outline.setUsingNonZeroWinding (true);

        // Contact shadow.
        for (int i = 4; i >= 1; --i)
        {
            const float grow = (float) i * R * 0.020f;
            g.setColour (juce::Colours::black.withAlpha (0.05f));
            g.fillEllipse (light.panelRect (circle (R + grow), R * 0.012f, R * 0.028f));
        }

        // Metal body.
        {
            juce::ColourGradient body (metalLight (0.30f),
                                       centre.x + dir.x * R * 0.62f,
                                       centre.y + dir.y * R * 0.62f,
                                       metalDark (0.38f),
                                       centre.x - dir.x * R * 0.62f,
                                       centre.y - dir.y * R * 0.62f,
                                       false);
            body.addColour (0.26, metalLight (0.12f));
            body.addColour (0.55, metalColour);
            body.addColour (0.82, metalDark (0.16f));
            g.setGradientFill (body);
            g.fillPath (outline);
        }

        // Brushed grain, clipped to the body.
        {
            juce::Graphics::ScopedSaveState clip (g);
            g.reduceClipRegion (outline, {});

            const int rings = juce::jlimit (40, 180, (int) (R * 0.55f));

            for (int i = 1; i <= rings; ++i)
            {
                const float t  = (float) i / (float) rings;
                const float rr = R * (0.035f + 0.950f * t);
                g.setColour ((i & 1 ? juce::Colours::white : juce::Colours::black)
                                 .withAlpha (0.016f));
                g.drawEllipse (circle (rr), 0.7f);
            }

            for (int i = 0; i < 120; ++i)
            {
                const float a = juce::MathConstants<float>::twoPi * (float) i / 120.0f;
                const float lit = light.key (a);
                g.setColour (juce::Colours::white.withAlpha (
                    light.metalHighlight (0.008f + 0.034f * std::pow (lit, 4.0f))));
                g.drawLine (centre.x + std::cos (a) * R * 0.05f,
                            centre.y + std::sin (a) * R * 0.05f,
                            centre.x + std::cos (a) * R * 0.98f,
                            centre.y + std::sin (a) * R * 0.98f,
                            juce::jmax (0.55f, R * 0.0026f));
            }
        }

        // Edge bevel along the scalloped outline, lit upper-left and dark
        // lower-right. Only the visible arcs are stroked (disc arcs between the
        // beads, bead arcs outside the disc), so the bumps read as part of the
        // same metal body.
        {
            const float lw  = juce::jmax (1.0f, R * 0.016f);
            const auto  big = circle (R * 1.5f);

            juce::ColourGradient bevel (juce::Colours::white.withAlpha (light.metalHighlight (0.55f)),
                                        centre.x + dir.x * R, centre.y + dir.y * R,
                                        juce::Colours::black.withAlpha (light.metalDark (0.65f)),
                                        centre.x - dir.x * R, centre.y - dir.y * R, false);
            g.setGradientFill (bevel);

            {
                juce::Graphics::ScopedSaveState clip (g);
                juce::Path outside;
                outside.addRectangle (big);
                outside.addEllipse (circle (discR));
                outside.setUsingNonZeroWinding (false);
                g.reduceClipRegion (outside, {});

                for (int i = 0; i < beads; ++i)
                    g.drawEllipse (juce::Rectangle<float> (br * 2.0f, br * 2.0f)
                                       .withCentre (beadCentre (i)), lw);
            }

            {
                juce::Graphics::ScopedSaveState clip (g);
                juce::Path outside;
                outside.addRectangle (big);

                for (int i = 0; i < beads; ++i)
                    outside.addEllipse (juce::Rectangle<float> (br * 2.0f, br * 2.0f)
                                            .withCentre (beadCentre (i)));

                outside.setUsingNonZeroWinding (false);
                g.reduceClipRegion (outside, {});
                g.drawEllipse (circle (discR), lw);
            }
        }

        // Pointer bar.
        {
            const float halfWidth = R * 0.050f;
            const float outerEnd  = R * 0.88f;
            const float innerEnd  = R * 0.15f;

            juce::Path bar;
            bar.addRoundedRectangle (centre.x - halfWidth, centre.y - outerEnd,
                                     halfWidth * 2.0f, outerEnd - innerEnd,
                                     R * 0.006f);
            bar.applyTransform (juce::AffineTransform::rotation (angle, centre.x, centre.y));

            const bool lightMetal = metalColour.getPerceivedBrightness() > 0.52f;
            const auto pointer = lightMetal ? juce::Colour (0xff111111)
                                            : juce::Colour (0xfffff8e8);

            // Seat shadow, away from the light.
            {
                juce::Path seat (bar);
                seat.applyTransform (juce::AffineTransform::translation (-dir.x * R * 0.012f,
                                                                         -dir.y * R * 0.012f));
                g.setColour (juce::Colours::black.withAlpha (0.40f));
                g.fillPath (seat);
            }

            g.setColour (pointer);
            g.fillPath (bar);

            g.setColour (lightMetal ? juce::Colours::white.withAlpha (0.35f)
                                    : juce::Colours::black.withAlpha (0.55f));
            g.strokePath (bar, juce::PathStrokeType (juce::jmax (0.7f, R * 0.008f)));
        }
    }

private:
    juce::Colour metalLight (float t) const
    {
        return metalColour.interpolatedWith (juce::Colours::white, light.metalHighlight (t));
    }

    juce::Colour metalDark (float t) const
    {
        return metalColour.interpolatedWith (juce::Colours::black, light.metalDark (t));
    }

    KnobMetalFinish metalFinish { KnobMetalFinish::aluminium };
    juce::Colour metalColour { 0xffc8c3b7 };
};

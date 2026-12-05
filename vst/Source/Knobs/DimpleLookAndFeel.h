#pragma once

#include <cmath>

#include <juce_gui_basics/juce_gui_basics.h>

#include "KnobColours.h"

/** Dimple knob: a plain round metal knob whose pointer is a small circular
    indent near the edge.

    - a smooth brushed metal face with a rounded edge, lit upper-left,
    - one shallow spherical dimple at 0.70 of the radius: its wall is in shadow
      on the side toward the light and catches a bright lip on the far side,
      as a hollow does.

    All metal: the palette is the metal finish set (aluminium, gold, brushed
    black), default aluminium. There is no plastic palette; `knobFinish` does
    not apply. The pointer is made of shading only, so it has no colour of its
    own; the dimple is darkened a little more on brushed black to stay legible.

    Only the dimple moves with the value; every highlight, shadow and gradient
    comes from the KnobLight and stays on the panel.
*/
class DimpleLookAndFeel : public KnobLookAndFeel
{
public:
    DimpleLookAndFeel() = default;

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

        const float angle = rotaryStartAngle
                          + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        const auto dir = light.unitDirection();

        auto circle = [&centre] (float r)
        {
            return juce::Rectangle<float> (centre.x - r, centre.y - r,
                                           r * 2.0f, r * 2.0f);
        };

        // Contact shadow.
        for (int i = 4; i >= 1; --i)
        {
            const float grow = (float) i * R * 0.020f;
            g.setColour (juce::Colours::black.withAlpha (0.05f));
            g.fillEllipse (light.panelRect (circle (R + grow), R * 0.012f, R * 0.028f));
        }

        juce::Path disc;
        disc.addEllipse (circle (R));

        // Metal face.
        {
            juce::ColourGradient face (metalLight (0.30f),
                                       centre.x + dir.x * R * 0.62f,
                                       centre.y + dir.y * R * 0.62f,
                                       metalDark (0.38f),
                                       centre.x - dir.x * R * 0.62f,
                                       centre.y - dir.y * R * 0.62f,
                                       false);
            face.addColour (0.26, metalLight (0.12f));
            face.addColour (0.55, metalColour);
            face.addColour (0.82, metalDark (0.16f));
            g.setGradientFill (face);
            g.fillPath (disc);
        }

        // Brushed grain, clipped to the face.
        {
            juce::Graphics::ScopedSaveState clip (g);
            g.reduceClipRegion (disc, {});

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

            // Rounded edge: a bright band toward the light, dark opposite.
            juce::ColourGradient edge (juce::Colours::white.withAlpha (light.metalHighlight (0.60f)),
                                       centre.x + dir.x * R, centre.y + dir.y * R,
                                       juce::Colours::black.withAlpha (light.metalDark (0.55f)),
                                       centre.x - dir.x * R, centre.y - dir.y * R, false);
            edge.addColour (0.38, juce::Colours::transparentBlack);
            edge.addColour (0.62, juce::Colours::transparentBlack);
            g.setGradientFill (edge);
            g.drawEllipse (circle (R - R * 0.030f), juce::jmax (1.2f, R * 0.060f));
        }

        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.drawEllipse (circle (R), juce::jmax (0.8f, R * 0.010f));

        // Dimple pointer.
        {
            const auto  c  = centre.getPointOnCircumference (R * 0.70f, angle);
            const float dr = R * 0.165f;
            const bool  darkMetal = metalColour.getPerceivedBrightness() < 0.35f;
            const auto  dimple = juce::Rectangle<float> (dr * 2.0f, dr * 2.0f).withCentre (c);

            juce::Path hole;
            hole.addEllipse (dimple);

            juce::Graphics::ScopedSaveState clip (g);
            g.reduceClipRegion (hole, {});

            // Floor: shaded on the light side, lit toward the far wall.
            juce::ColourGradient floor (metalDark (darkMetal ? 0.70f : 0.50f),
                                        c.x + dir.x * dr, c.y + dir.y * dr,
                                        metalLight (darkMetal ? 0.30f : 0.20f),
                                        c.x - dir.x * dr, c.y - dir.y * dr, false);
            floor.addColour (0.55, metalColour.interpolatedWith (juce::Colours::black,
                                                                 light.metalDark (darkMetal ? 0.35f : 0.18f)));
            g.setGradientFill (floor);
            g.fillPath (hole);

            // The near rim shades the floor (a soft crescent on the light side).
            for (int i = 0; i < 4; ++i)
            {
                const float off = dr * (0.10f + 0.07f * (float) i);
                juce::Path shadow;
                shadow.addEllipse (dimple.expanded (dr));
                shadow.addEllipse (dimple.translated (-dir.x * off, -dir.y * off));
                shadow.setUsingNonZeroWinding (false);
                g.setColour (juce::Colours::black.withAlpha (light.shade (0.12f)));
                g.fillPath (shadow);
            }

            // Bright lip on the far wall, where the hollow faces the light.
            juce::ColourGradient lip (juce::Colours::transparentWhite,
                                      c.x + dir.x * dr * 0.2f, c.y + dir.y * dr * 0.2f,
                                      juce::Colours::white.withAlpha (light.metalHighlight (0.65f)),
                                      c.x - dir.x * dr, c.y - dir.y * dr, false);
            lip.addColour (0.70, juce::Colours::transparentWhite);
            g.setGradientFill (lip);
            g.drawEllipse (dimple.reduced (dr * 0.06f), juce::jmax (1.0f, dr * 0.14f));

            g.setColour (juce::Colours::black.withAlpha (0.35f));
            g.drawEllipse (dimple, juce::jmax (0.6f, dr * 0.04f));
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

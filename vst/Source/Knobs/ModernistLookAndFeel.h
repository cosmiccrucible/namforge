#pragma once

#include <cmath>

#include <juce_gui_basics/juce_gui_basics.h>

#include "KnobColours.h"

/** Modernist knob: a plain flat plastic disc with a straight bar pointer.

    - a flat, matte face in the plastic finish, with only a slight lift toward
      the light,
    - a thin rounded edge: lit on the light side, shaded opposite,
    - a straight square-ended pointer bar running in from the edge, with a
      narrow bevel outline.

    The palette colours the body (default Modern Orange). The pointer follows
    the collection rule: warm white on the dark and coloured finishes, near
    black on White and Cream.

    Only the pointer turns. Every highlight, shadow and gradient comes from the
    KnobLight and stays on the panel.
*/
class ModernistLookAndFeel : public KnobLookAndFeel
{
public:
    ModernistLookAndFeel() = default;

    void setPlasticColour (juce::Colour c) noexcept { plasticColour = c; }
    juce::Colour getPlasticColour() const noexcept  { return plasticColour; }

    void setPlasticFinish (KnobFinish f) noexcept
    {
        plasticFinish = f;
        plasticColour = getKnobFinishColour (f);
    }

    KnobFinish getPlasticFinish() const noexcept { return plasticFinish; }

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
        const float R = side * 0.44f;

        const float angle = rotaryStartAngle
                          + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        const auto dir = light.unitDirection();

        auto circle = [] (juce::Point<float> c, float r)
        {
            return juce::Rectangle<float> (c.x - r, c.y - r, r * 2.0f, r * 2.0f);
        };

        // Soft contact shadow.
        for (int i = 4; i >= 1; --i)
        {
            const float grow = (float) i * R * 0.018f;
            g.setColour (juce::Colours::black.withAlpha (0.045f));
            g.fillEllipse (light.panelRect (circle (centre, R + grow), R * 0.010f, R * 0.026f));
        }

        // Flat face: almost one colour, a slight lift toward the light.
        {
            juce::ColourGradient face (plasticLit (0.05f),
                                       centre.x + dir.x * R, centre.y + dir.y * R,
                                       plasticDark (0.12f),
                                       centre.x - dir.x * R, centre.y - dir.y * R,
                                       false);
            face.addColour (0.5, plasticColour);
            g.setGradientFill (face);
            g.fillEllipse (circle (centre, R));

            juce::Path faceArea;
            faceArea.addEllipse (circle (centre, R));
            texturePlastic (g, faceArea, side);
        }

        // Rounded edge: a narrow band, lit toward the light, shaded opposite.
        {
            juce::Path disc;
            disc.addEllipse (circle (centre, R));

            juce::Graphics::ScopedSaveState clip (g);
            g.reduceClipRegion (disc, {});

            juce::ColourGradient edge (juce::Colours::white.withAlpha (0.28f * glossScale()),
                                       centre.x + dir.x * R, centre.y + dir.y * R,
                                       juce::Colours::black.withAlpha (light.shade (0.50f)),
                                       centre.x - dir.x * R, centre.y - dir.y * R,
                                       false);
            edge.addColour (0.40, juce::Colours::transparentBlack);
            edge.addColour (0.60, juce::Colours::transparentBlack);
            g.setGradientFill (edge);
            g.drawEllipse (circle (centre, R - R * 0.020f), juce::jmax (1.2f, R * 0.040f));
        }

        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.drawEllipse (circle (centre, R), juce::jmax (0.7f, R * 0.007f));

        // Pointer bar: square ends, from just inside the edge toward the hub.
        {
            const float halfWidth = R * 0.042f;
            const float outerEnd  = R * 0.95f;
            const float innerEnd  = R * 0.22f;

            juce::Path bar;
            bar.addRectangle (centre.x - halfWidth, centre.y - outerEnd,
                              halfWidth * 2.0f, outerEnd - innerEnd);
            bar.applyTransform (juce::AffineTransform::rotation (angle, centre.x, centre.y));

            const auto base = getKnobIndicatorColour (plasticColour);
            const bool lightBar = base.getPerceivedBrightness() > 0.5f;

            {
                juce::Path seat (bar);
                seat.applyTransform (juce::AffineTransform::translation (-dir.x * R * 0.010f,
                                                                         -dir.y * R * 0.010f));
                g.setColour (juce::Colours::black.withAlpha (0.25f));
                g.fillPath (seat);
            }

            g.setColour (base);
            g.fillPath (bar);

            // Narrow bevel outline, as on the reference: grey on a light bar,
            // a soft light line on a dark one.
            g.setColour (lightBar ? juce::Colour (0xff8c8c88).withAlpha (0.85f)
                                  : juce::Colours::white.withAlpha (0.25f));
            g.strokePath (bar, juce::PathStrokeType (juce::jmax (0.8f, R * 0.012f)));
        }
    }

private:
    juce::Colour plasticLit (float t) const noexcept
    {
        return plasticColour.interpolatedWith (juce::Colours::white, t);
    }

    juce::Colour plasticDark (float t) const noexcept
    {
        return plasticColour.interpolatedWith (juce::Colours::black, light.shade (t));
    }

    float glossScale() const noexcept
    {
        return juce::jmap (plasticColour.getPerceivedBrightness(),
                           0.12f, 0.90f, 1.00f, 0.45f);
    }

    KnobFinish plasticFinish { KnobFinish::modernOrange };
    juce::Colour plasticColour { getKnobFinishColour (KnobFinish::modernOrange) };
};

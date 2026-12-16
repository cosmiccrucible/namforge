#pragma once

#include <cmath>

#include <juce_gui_basics/juce_gui_basics.h>

#include "KnobColours.h"

/** Vaporwave knob: a flat plastic disc in a thin dark bezel with a straight
    bar pointer.

    - a near-black bevelled bezel ring, lightening to grey toward the light
      and darkest on the far side,
    - a flat solid face (plastic finish) with a thin light rim on the lit edge
      and a soft shadow on the far edge,
    - a square-ended bar pointer running from the face edge in towards the hub.

    Only the pointer moves with the value. Every shading term is derived from
    the KnobLight, so the bezel and the face shading stay put on the panel.
*/
class VaporwaveLookAndFeel : public KnobLookAndFeel
{
public:
    VaporwaveLookAndFeel() = default;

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
        const float R = side * 0.40f;
        const float faceR = R * 0.90f;   // bezel ring 0.10R wide

        const float angle = rotaryStartAngle
                          + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        const auto lightDir = light.unitDirection();

        auto circle = [&centre] (float r)
        {
            return juce::Rectangle<float> (centre.x - r, centre.y - r,
                                           r * 2.0f, r * 2.0f);
        };

        // Bezel: a raised near-black ring, lightening to grey toward the light
        // and darkest on the far side, like the rest of the collection.
        {
            juce::Path ring;
            ring.addEllipse (circle (R));
            ring.addEllipse (circle (faceR));
            ring.setUsingNonZeroWinding (false);

            const auto lit    = light.litPoint (centre, R);
            const auto shaded = light.shadedPoint (centre, R);

            juce::ColourGradient bezel (juce::Colour (0xff555555), lit.x, lit.y,
                                        juce::Colour (0xff070707), shaded.x, shaded.y,
                                        false);
            bezel.addColour (0.45, juce::Colour (0xff101010));
            g.setGradientFill (bezel);
            g.fillPath (ring);
            texturePlastic (g, ring, side);
        }

        // Flat face.
        g.setColour (plasticColour);
        g.fillEllipse (circle (faceR));
        texturePlastic (g, circle (faceR), side);

        // Inner shadow on the far edge and a thin light rim on the lit edge.
        {
            juce::Graphics::ScopedSaveState clip (g);
            juce::Path faceClip;
            faceClip.addEllipse (circle (faceR));
            g.reduceClipRegion (faceClip, {});

            const int layers = 6;

            for (int i = 0; i < layers; ++i)
            {
                const float t = (float) i / (float) (layers - 1);

                // The hole is the face moved toward the light, so a crescent
                // of the face stays covered on the far side.
                const float shadowShift = R * (0.012f + 0.040f * (1.0f - t));
                const auto  shadowC = centre + lightDir * shadowShift;

                juce::Path shadow;
                shadow.addRectangle (circle (faceR * 1.3f));
                shadow.addEllipse (juce::Rectangle<float> (shadowC.x - faceR, shadowC.y - faceR,
                                                           faceR * 2.0f, faceR * 2.0f));
                shadow.setUsingNonZeroWinding (false);

                g.setColour (juce::Colours::black.withAlpha (light.shade (0.12f)));
                g.fillPath (shadow);
            }

            const float rimShift = R * 0.012f;
            const auto  rimC = centre - lightDir * rimShift;

            juce::Path rim;
            rim.addRectangle (circle (faceR * 1.3f));
            rim.addEllipse (juce::Rectangle<float> (rimC.x - faceR, rimC.y - faceR,
                                                    faceR * 2.0f, faceR * 2.0f));
            rim.setUsingNonZeroWinding (false);

            // The hole moved away from the light leaves a thin sliver of the
            // face on the lit side, which catches the light.
            g.setColour (juce::Colours::white.withAlpha (0.30f));
            g.fillPath (rim);
        }

        // Bar pointer: square ends, thin lighter outline.
        {
            const float halfWidth = R * 0.035f;
            const float outerEnd  = faceR;
            const float innerEnd  = R * 0.20f;

            juce::Path bar;
            bar.addRectangle (centre.x - halfWidth, centre.y - outerEnd,
                              halfWidth * 2.0f, outerEnd - innerEnd);

            bar.applyTransform (juce::AffineTransform::rotation (angle, centre.x, centre.y));

            const auto marker = getKnobIndicatorColour (plasticColour);

            g.setColour (marker);
            g.fillPath (bar);

            g.setColour (marker.brighter (0.25f).withAlpha (0.80f));
            g.strokePath (bar, juce::PathStrokeType (juce::jmax (0.6f, R * 0.007f)));
        }
    }

private:
    KnobFinish plasticFinish { KnobFinish::modernOrange };
    juce::Colour plasticColour { getKnobFinishColour (KnobFinish::modernOrange) };
};

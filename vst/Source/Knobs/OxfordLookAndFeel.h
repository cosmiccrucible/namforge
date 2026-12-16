#pragma once

#include <cmath>

#include <juce_gui_basics/juce_gui_basics.h>

#include "KnobColours.h"

/**
    Oxford knob: a grey ribbed plastic cylinder with a coloured,
    slightly domed insert and a white pointer line.
*/
class OxfordLookAndFeel : public KnobLookAndFeel
{
public:
    OxfordLookAndFeel() = default;

    void setPlasticColour (juce::Colour c) noexcept
    {
        plasticColour = c;
        darkMarkers = isKnobPointerLightColour (c);
    }

    juce::Colour getPlasticColour() const noexcept { return plasticColour; }

    void setPlasticFinish (KnobFinish f) noexcept
    {
        plasticColour = getKnobFinishColour (f);
        darkMarkers = isKnobPointerLightColour (plasticColour);
    }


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
        const float R = side * 0.455f;
        const float capR = R * 0.875f;   // outer ring about 0.12R wide
        const auto angle = rotaryStartAngle
                         + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        const auto panelLight = light.unitDirection();

        auto circle = [&centre] (float r)
        {
            return juce::Rectangle<float> (centre.x - r, centre.y - r,
                                           r * 2.0f, r * 2.0f);
        };

        for (int i = 5; i >= 1; --i)
        {
            const float grow  = (float) i * R * 0.022f;
            const float alpha = 0.035f - (float) i * 0.0055f;

            g.setColour (juce::Colours::black.withAlpha (juce::jmax (0.0f, alpha)));
            g.fillEllipse (light.panelRect (circle (R + grow), R * 0.016f, R * 0.038f));
        }

        // Grey ribbed body.
        {
            juce::ColourGradient body (juce::Colour (0xffdeddd7),
                                       centre.x + panelLight.x * R * 0.62f,
                                       centre.y + panelLight.y * R * 0.62f,
                                       light.shadeToward (juce::Colour (0xffb9b8b2), juce::Colour (0xff777671)),
                                       centre.x - panelLight.x * R * 0.62f,
                                       centre.y - panelLight.y * R * 0.62f,
                                       false);
            body.addColour (0.46, juce::Colour (0xffb9b8b2));
            g.setGradientFill (body);
            g.fillEllipse (circle (R));
            texturePlastic (g, circle (R), side);
        }

        {
            juce::Graphics::ScopedSaveState clip (g);
            juce::Path clipPath;
            clipPath.addEllipse (circle (R));
            g.reduceClipRegion (clipPath, {});

            juce::ColourGradient gloss (juce::Colours::white.withAlpha (0.16f),
                                        centre.x + panelLight.x * R * 0.68f,
                                        centre.y + panelLight.y * R * 0.68f,
                                        juce::Colours::transparentWhite,
                                        centre.x - panelLight.x * R * 0.16f,
                                        centre.y - panelLight.y * R * 0.16f,
                                        false);
            g.setGradientFill (gloss);
            g.fillEllipse (circle (R));
        }

        // Segmented grey grip ring.
        {
            constexpr int segments = 24;
            const float inner = capR * 1.02f;

            for (int i = 0; i < segments; ++i)
            {
                const float a0 = juce::MathConstants<float>::twoPi
                               * (float) i / (float) segments;
                const float a1 = juce::MathConstants<float>::twoPi
                               * (float) (i + 1) / (float) segments;
                const float am = 0.5f * (a0 + a1);
                const float lit = light.key (am);

                const auto shade = light.shadeToward (juce::Colour (0xffd4d3cd), juce::Colour (0xff878681))
                                       .interpolatedWith (juce::Colour (0xffd4d3cd),
                                                          0.38f + 0.48f * lit
                                                              + (i % 2 == 0 ? 0.04f : -0.03f));

                juce::Path segment;
                constexpr int arcSteps = 8;
                for (int s = 0; s <= arcSteps; ++s)
                {
                    const float a = a0 + (a1 - a0) * (float) s / (float) arcSteps;
                    const auto p = centre.getPointOnCircumference (R * 1.002f, a);
                    if (s == 0) segment.startNewSubPath (p);
                    else segment.lineTo (p);
                }
                for (int s = arcSteps; s >= 0; --s)
                {
                    const float a = a0 + (a1 - a0) * (float) s / (float) arcSteps;
                    segment.lineTo (centre.getPointOnCircumference (inner, a));
                }
                segment.closeSubPath();

                g.setColour (shade);
                g.fillPath (segment);

                g.setColour (juce::Colours::black.withAlpha (0.24f));
                g.drawLine ({ centre.getPointOnCircumference (inner, a0),
                              centre.getPointOnCircumference (R * 1.002f, a0) },
                            juce::jmax (0.8f, R * 0.012f));

                g.setColour (juce::Colours::white.withAlpha (0.08f * lit));
                g.drawLine ({ centre.getPointOnCircumference (inner, a0 + 0.035f),
                              centre.getPointOnCircumference (R * 0.995f, a0 + 0.035f) },
                            juce::jmax (0.7f, R * 0.007f));
            }

            g.setColour (juce::Colours::black.withAlpha (0.28f));
            g.drawEllipse (circle (inner), 1.0f);
        }

        g.setColour (juce::Colours::black.withAlpha (0.30f));
        g.drawEllipse (circle (R).reduced (0.5f), 1.0f);

        // Recessed edge around the insert.
        g.setColour (juce::Colours::black.withAlpha (0.40f));
        g.fillEllipse (circle (capR + R * 0.035f).translated (0.0f, R * 0.012f));

        // Coloured, matte insert.
        {
            juce::ColourGradient insert (plasticLit (0.10f),
                                         centre.x + panelLight.x * capR * 0.62f,
                                         centre.y + panelLight.y * capR * 0.62f,
                                         plasticDark (0.38f),
                                         centre.x - panelLight.x * capR * 0.56f,
                                         centre.y - panelLight.y * capR * 0.56f,
                                         false);
            insert.addColour (0.55, plasticColour);
            g.setGradientFill (insert);
            g.fillEllipse (circle (capR));
            texturePlastic (g, circle (capR), side);
        }

        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.drawEllipse (circle (capR), juce::jmax (0.7f, R * 0.008f));

        {
            juce::Path highlight;
            const float arcCentre = KnobLight::toArcAngle (light.screenAzimuthRadians());
            const float halfSpan  = juce::MathConstants<float>::pi * 0.30f;
            highlight.addCentredArc (centre.x, centre.y, capR * 0.98f, capR * 0.98f,
                                     0.0f,
                                     arcCentre - halfSpan,
                                     arcCentre + halfSpan,
                                     true);
            g.setColour (juce::Colours::white.withAlpha (0.14f));
            g.strokePath (highlight, juce::PathStrokeType (juce::jmax (0.7f, R * 0.008f)));
        }

        // White pointer line.
        {
            const float thickness = juce::jmax (1.7f, R * 0.036f);
            const auto start = centre.getPointOnCircumference (capR * 0.08f, angle);
            const auto end   = centre.getPointOnCircumference (capR * 0.86f, angle);

            g.setColour (juce::Colours::black.withAlpha (0.28f));
            g.drawLine ({ start.translated (0.0f, thickness * 0.18f),
                          end.translated (0.0f, thickness * 0.18f) },
                        thickness);

            g.setColour (markerColour());
            g.drawLine ({ start, end }, thickness);
            g.fillEllipse (juce::Rectangle<float> (thickness, thickness).withCentre (end));
        }
    }

private:
    juce::Colour plasticLit (float t) const { return plasticColour.interpolatedWith (juce::Colours::white, t); }
    juce::Colour plasticDark (float t) const { return plasticColour.interpolatedWith (juce::Colours::black, light.shade (t)); }

    juce::Colour markerColour() const
    {
        return darkMarkers ? juce::Colour (0xff1b1b1b) : juce::Colour (0xfffff8e8);
    }

    juce::Colour plasticColour { 0xff3a7a9b };
    bool darkMarkers = false;
};

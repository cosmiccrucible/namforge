#pragma once

#include <cmath>

#include <juce_gui_basics/juce_gui_basics.h>

#include "KnobColours.h"

/** American knob: four-lobed metal body with a coloured insert and a
    Japan-style position dot.

    The body takes the metal palette (`setMetalFinish`, HISE `knobMetal`;
    default brushed black), the insert the plastic palette. The dot follows
    the pointer rule against the metal: warm white on brushed black, near
    black on aluminium and gold. The dark ring that bounds the insert is
    concentric and of constant width; every offset shadow is placed in panel
    space, so nothing swings as the HISE wrapper turns the knob.
*/
class AmericanLookAndFeel : public KnobLookAndFeel
{
public:
    AmericanLookAndFeel() = default;

    void setPlasticColour (juce::Colour c) noexcept { plasticColour = c; }

    juce::Colour getPlasticColour() const noexcept { return plasticColour; }

    void setPlasticFinish (KnobFinish f) noexcept
    {
        plasticColour = getKnobFinishColour (f);
    }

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
        const float R = side * 0.455f;
        const float capR = R * 0.685f;
        const auto angle = rotaryStartAngle
                         + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        const auto panelLight = light.unitDirection();

        auto circle = [&centre] (float r)
        {
            return juce::Rectangle<float> (centre.x - r, centre.y - r,
                                           r * 2.0f, r * 2.0f);
        };

        // Six-lobed body outline.
        auto makeBody = [&] (float radius)
        {
            constexpr int steps = 512;
            juce::Path p;

            for (int i = 0; i <= steps; ++i)
            {
                const float a = juce::MathConstants<float>::twoPi
                              * (float) i / (float) steps;
                const float r = radius * (1.0f
                                          + 0.072f * std::cos (4.0f * a)
                                          + 0.026f * std::cos (a));
                const float px = centre.x + std::cos (a) * r;
                const float py = centre.y + std::sin (a) * r;

                if (i == 0)
                    p.startNewSubPath (px, py);
                else
                    p.lineTo (px, py);
            }

            p.closeSubPath();
            return p;
        };

        for (int i = 5; i >= 1; --i)
        {
            const float grow  = (float) i * R * 0.022f;
            const float alpha = 0.035f - (float) i * 0.0055f;

            g.setColour (juce::Colours::black.withAlpha (juce::jmax (0.0f, alpha)));
            g.fillPath (makeBody (R + grow));
        }

        const auto body = makeBody (R);

        // Metal body: the collection's metal gradient, lit toward the light.
        {
            juce::ColourGradient fill (metalLight (0.30f),
                                       centre.x + panelLight.x * R * 0.62f,
                                       centre.y + panelLight.y * R * 0.62f,
                                       metalDark (0.62f),
                                       centre.x - panelLight.x * R * 0.60f,
                                       centre.y - panelLight.y * R * 0.60f,
                                       false);
            fill.addColour (0.26, metalLight (0.10f));
            fill.addColour (0.48, metalColour);
            fill.addColour (0.78, metalDark (0.28f));
            g.setGradientFill (fill);
            g.fillPath (body);
        }

        {
            juce::Graphics::ScopedSaveState clip (g);
            juce::Path clipPath;
            clipPath.addPath (body);
            g.reduceClipRegion (clipPath, {});

            // Fine brushed grain: concentric, so it reads the same at any angle.
            const int rings = juce::jlimit (30, 160, (int) (R * 0.55f));

            for (int i = 1; i <= rings; ++i)
            {
                const float rr = R * (0.05f + 1.05f * (float) i / (float) rings);
                g.setColour ((i & 1 ? juce::Colours::white : juce::Colours::black).withAlpha (0.018f));
                g.drawEllipse (circle (rr), 0.7f);
            }

            juce::ColourGradient gloss (juce::Colours::white.withAlpha (light.metalHighlight (0.16f)),
                                        centre.x + panelLight.x * R * 0.68f,
                                        centre.y + panelLight.y * R * 0.68f,
                                        juce::Colours::transparentWhite,
                                        centre.x - panelLight.x * R * 0.16f,
                                        centre.y - panelLight.y * R * 0.16f,
                                        false);
            g.setGradientFill (gloss);
            g.fillPath (body);
        }

        // Broad highlight on each of the four lobes, brightest on the one that
        // faces the fixed light.
        {
            for (int i = 0; i < 4; ++i)
            {
                const float a = juce::MathConstants<float>::twoPi * (float) i / 4.0f;
                const auto p0 = centre.getPointOnCircumference (R * 0.80f, a);
                const auto p1 = centre.getPointOnCircumference (R * 1.045f, a);

                const float lit = light.key (a);
                g.setColour (juce::Colours::white.withAlpha (0.04f + 0.26f * lit));
                g.drawLine ({ p0, p1 }, juce::jmax (1.0f, R * 0.018f));
            }
        }

        g.setColour (juce::Colours::black.withAlpha (0.70f));
        g.strokePath (body, juce::PathStrokeType (juce::jmax (0.8f, R * 0.010f)));

        // Recess round the insert: a concentric dark ring of constant width,
        // plus a soft drop on the panel-down side placed in panel space.
        g.setColour (juce::Colours::black.withAlpha (0.25f));
        g.fillEllipse (light.panelRect (circle (capR * 1.10f), 0.0f, R * 0.012f));
        g.setColour (juce::Colours::black.withAlpha (0.62f));
        g.fillEllipse (circle (capR * 1.10f));

        {
            juce::ColourGradient insert (plasticLit (0.10f),
                                         centre.x + panelLight.x * capR * 0.62f,
                                         centre.y + panelLight.y * capR * 0.62f,
                                         plasticDark (0.42f),
                                         centre.x - panelLight.x * capR * 0.56f,
                                         centre.y - panelLight.y * capR * 0.56f,
                                         false);
            insert.addColour (0.55, plasticColour);
            g.setGradientFill (insert);
            g.fillEllipse (circle (capR));
            texturePlastic (g, circle (capR), side);
        }

        g.setColour (juce::Colours::black.withAlpha (0.50f));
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
            g.setColour (juce::Colours::white.withAlpha (0.12f));
            g.strokePath (highlight, juce::PathStrokeType (juce::jmax (0.7f, R * 0.008f)));
        }

        // Japan-style position dot: white/charcoal gradient, shadow and specular
        // highlight, placed on the knob angle so it reads the actual position.
        {
            const float dotRadius = juce::jmax (3.5f, R * 0.060f);
            const float dotDist   = R * 0.905f;
            const auto dotCentre = centre.getPointOnCircumference (
                dotDist, angle);

            g.setColour (juce::Colours::black.withAlpha (0.65f));
            g.fillEllipse (juce::Rectangle<float> (dotRadius * 2.32f,
                                                   dotRadius * 2.32f)
                               .withCentre (dotCentre + light.panelOffset (0.0f, R * 0.010f)));

            // Pointer rule on metal, as Domed: near black on aluminium and
            // gold, warm white on brushed black.
            const auto indicator = metalColour.getPerceivedBrightness() > 0.5f
                                       ? juce::Colour (0xff111111)
                                       : juce::Colour (0xfffff8e8);
            juce::ColourGradient dot (indicator.interpolatedWith (juce::Colours::white, 0.10f),
                                      dotCentre.x + panelLight.x * dotRadius * 0.42f,
                                      dotCentre.y + panelLight.y * dotRadius * 0.42f,
                                      indicator.darker (0.12f),
                                      dotCentre.x - panelLight.x * dotRadius * 0.44f,
                                      dotCentre.y - panelLight.y * dotRadius * 0.44f,
                                      true);
            g.setGradientFill (dot);
            g.fillEllipse (juce::Rectangle<float> (dotRadius * 2.0f,
                                                   dotRadius * 2.0f)
                               .withCentre (dotCentre));

            g.setColour (juce::Colours::white.withAlpha (
                indicator.getPerceivedBrightness() > 0.55f ? 0.18f : 0.72f));
            g.fillEllipse (juce::Rectangle<float> (dotRadius * 0.66f,
                                                   dotRadius * 0.50f)
                               .withCentre (dotCentre.translated (panelLight.x * dotRadius * 0.28f,
                                                                  panelLight.y * dotRadius * 0.28f)));
        }
    }

private:
    juce::Colour plasticLit (float t) const { return plasticColour.interpolatedWith (juce::Colours::white, t); }
    juce::Colour plasticDark (float t) const { return plasticColour.interpolatedWith (juce::Colours::black, light.shade (t)); }

    juce::Colour metalLight (float t) const
    {
        return metalColour.interpolatedWith (juce::Colours::white, light.metalHighlight (t));
    }

    juce::Colour metalDark (float t) const
    {
        return metalColour.interpolatedWith (juce::Colours::black, light.metalDark (t));
    }

    juce::Colour plasticColour { 0xff2f6fb5 };
    KnobMetalFinish metalFinish { KnobMetalFinish::black };
    juce::Colour metalColour { getKnobMetalColour (KnobMetalFinish::black) };
};

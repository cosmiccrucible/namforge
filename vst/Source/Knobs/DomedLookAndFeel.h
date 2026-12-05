#pragma once

#include <cmath>

#include <juce_gui_basics/juce_gui_basics.h>

#include "KnobColours.h"

/** Domed knob: a skirtless metal knob with a large position pointer.

    Unlike the other classic knobs, the Domed knob has no plastic skirt or grip:
    the whole body is brushed metal. Its palette is the metal finish set
    (aluminium/silver, gold, brushed black), and a large tapered pointer runs
    from the hub to the rim so the knob position is unambiguous.
*/
class DomedLookAndFeel : public KnobLookAndFeel
{
public:
    DomedLookAndFeel() = default;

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
        const float R = side * 0.460f;          // full body radius; no skirt
                const auto angle = rotaryStartAngle
                         + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        const auto panelLight = light.unitDirection();

        auto circle = [&centre] (float r)
        {
            return juce::Rectangle<float> (centre.x - r, centre.y - r,
                                           r * 2.0f, r * 2.0f);
        };

        // Soft contact shadow. This is not a skirt; it only sits under the body.
        for (int i = 5; i >= 1; --i)
        {
            const float grow  = (float) i * R * 0.022f;
            const float alpha = 0.030f - (float) i * 0.0045f;

            g.setColour (juce::Colours::black.withAlpha (juce::jmax (0.0f, alpha)));
            g.fillEllipse (light.panelRect (circle (R + grow), R * 0.012f, R * 0.030f));
        }

        // Machined outer bevel.
        {
            juce::ColourGradient bevel (metalLight (0.62f),
                                        centre.x + panelLight.x * R * 0.66f,
                                        centre.y + panelLight.y * R * 0.66f,
                                        metalDark (0.72f),
                                        centre.x - panelLight.x * R * 0.66f,
                                        centre.y - panelLight.y * R * 0.66f,
                                        false);
            bevel.addColour (0.45, metalColour);
            g.setGradientFill (bevel);
            g.fillEllipse (circle (R));
        }

        // Main metal body: one dome. A radial gradient centred toward the
        // light gives a soft hotspot that rolls off to the edge.
        const float domeR = R * 0.955f;
        {
            const auto hot = centre + panelLight * (domeR * 0.38f);
            juce::ColourGradient dome (metalLight (0.62f), hot.x, hot.y,
                                       metalDark (0.62f),
                                       hot.x + domeR * 1.38f, hot.y,
                                       true);
            dome.addColour (0.18, metalLight (0.40f));
            dome.addColour (0.45, metalLight (0.08f));
            dome.addColour (0.70, metalDark (0.22f));
            g.setGradientFill (dome);
            g.fillEllipse (circle (domeR));
        }

        // Concentric brushing and radial grain, clipped to the body.
        {
            juce::Graphics::ScopedSaveState clip (g);
            juce::Path clipPath;
            clipPath.addEllipse (circle (domeR));
            g.reduceClipRegion (clipPath, {});

            const int rings = juce::jlimit (40, 180, (int) (R * 0.55f));
            for (int i = 1; i <= rings; ++i)
            {
                const float t = (float) i / (float) rings;
                const float rr = R * (0.035f + 0.900f * t);
                g.setColour ((i & 1 ? juce::Colours::white : juce::Colours::black)
                                 .withAlpha (0.016f));
                g.drawEllipse (circle (rr), 0.7f);
            }

            for (int i = 0; i < 120; ++i)
            {
                const float a = juce::MathConstants<float>::twoPi
                              * (float) i / 120.0f;
                const float lit = light.key (a);
                g.setColour (juce::Colours::white.withAlpha (
                    light.metalHighlight (0.008f + 0.034f * std::pow (lit, 4.0f))));
                g.drawLine (centre.x + std::cos (a) * R * 0.05f,
                            centre.y + std::sin (a) * R * 0.05f,
                            centre.x + std::cos (a) * R * 0.93f,
                            centre.y + std::sin (a) * R * 0.93f,
                            juce::jmax (0.55f, R * 0.0026f));
            }
        }

        // Rim falloff: the dome curves away near its edge on every side.
        {
            juce::ColourGradient edge (juce::Colours::transparentBlack, centre.x, centre.y,
                                       juce::Colours::black.withAlpha (light.shade (0.30f)),
                                       centre.x + domeR, centre.y, true);
            edge.addColour (0.72, juce::Colours::transparentBlack);
            g.setGradientFill (edge);
            g.fillEllipse (circle (domeR));
        }

        g.setColour (juce::Colours::black.withAlpha (0.28f));
        g.drawEllipse (circle (domeR), juce::jmax (0.7f, R * 0.007f));

        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.drawEllipse (circle (R), juce::jmax (0.9f, R * 0.010f));

        // Large tapered pointer from the hub toward the rim.
        drawIndicator (g, centre, R, angle);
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

    void drawIndicator (juce::Graphics& g,
                        juce::Point<float> centre,
                        float R,
                        float angle) const
    {
        const float indicatorAngle = angle;
        const auto dotCentre = centre.getPointOnCircumference (R * 0.70f, indicatorAngle);
        const float dotR = juce::jmax (7.0f, R * 0.095f);
        const auto panelLight = light.unitDirection();

        const bool lightMetal = metalColour.getPerceivedBrightness() > 0.52f;
        const auto pointerColour = lightMetal
                                       ? juce::Colour (0xff111111)
                                       : juce::Colour (0xfffff8e8);
        const auto contrast = lightMetal
                                  ? juce::Colours::white.withAlpha (0.35f)
                                  : juce::Colours::black.withAlpha (0.55f);

        // Contact shadow under the dot.
        g.setColour (juce::Colours::black.withAlpha (0.48f));
        g.fillEllipse (juce::Rectangle<float> (dotR * 2.45f, dotR * 2.45f)
                           .withCentre (dotCentre.translated (0.0f, R * 0.014f)));

        // Contrast ring keeps the dot legible on both bright and dark metal.
        g.setColour (contrast);
        g.fillEllipse (juce::Rectangle<float> (dotR * 2.10f, dotR * 2.10f)
                           .withCentre (dotCentre));

        juce::ColourGradient dot (pointerColour.interpolatedWith (juce::Colours::white, 0.10f),
                                  dotCentre.x + panelLight.x * dotR * 0.42f,
                                  dotCentre.y + panelLight.y * dotR * 0.42f,
                                  pointerColour.interpolatedWith (juce::Colours::black, 0.18f),
                                  dotCentre.x - panelLight.x * dotR * 0.44f,
                                  dotCentre.y - panelLight.y * dotR * 0.44f,
                                  true);
        g.setGradientFill (dot);
        g.fillEllipse (juce::Rectangle<float> (dotR * 2.0f, dotR * 2.0f)
                           .withCentre (dotCentre));

        // Small specular highlight on the lit side of the dot.
        g.setColour (lightMetal
                         ? juce::Colours::white.withAlpha (0.55f)
                         : juce::Colours::black.withAlpha (0.30f));
        g.fillEllipse (juce::Rectangle<float> (dotR * 0.55f, dotR * 0.45f)
                           .withCentre (dotCentre.translated (panelLight.x * dotR * 0.26f,
                                                              panelLight.y * dotR * 0.26f)));
    }

    KnobMetalFinish metalFinish { KnobMetalFinish::aluminium };
    juce::Colour metalColour { 0xffc8c3b7 };
};

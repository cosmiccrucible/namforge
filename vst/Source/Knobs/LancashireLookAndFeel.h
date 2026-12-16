#pragma once

#include <cmath>

#include <juce_gui_basics/juce_gui_basics.h>

#include "KnobColours.h"

/**
    Lancashire: a straight-on plastic knob with fine vertical flutes, a raised
    outer rim, a recessed circular top and a single radial pointer.

    This model is drawn axially, as it appears mounted on a flat panel. The
    fluted side is represented by the scalloped outer edge; there is deliberately
    no three-quarter projection.
*/
class LancashireLookAndFeel : public KnobLookAndFeel
{
public:
    LancashireLookAndFeel() = default;

    void setPlasticColour (juce::Colour newColour) noexcept { plasticColour = newColour; }
    juce::Colour getPlasticColour() const noexcept         { return plasticColour; }

    void setPlasticFinish (KnobFinish finish) noexcept
    {
        plasticColour = getKnobFinishColour (finish);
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
        const float R       = side * 0.445f;
        const float recessR = R * 0.695f;
        const auto angle = rotaryStartAngle
                         + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        const auto panelLight = light.unitDirection();

        // Contact shadow.
        for (int i = 5; i >= 1; --i)
        {
            const float grow  = (float) i * R * 0.024f;
            const float alpha = 0.035f - (float) i * 0.0055f;

            g.setColour (juce::Colours::black.withAlpha (juce::jmax (0.0f, alpha)));
            g.fillEllipse (oval (light.panelPoint (centre,
                                                  R * 0.018f,
                                                  R * 0.035f + grow * 0.20f),
                                 R + grow, R + grow));
        }

        const auto body = flutedPath (centre, R, R);

        // Soft satin body: a long, gentle light-to-shade gradient.
        {
            juce::ColourGradient fill (plasticLit (0.10f),
                                       centre.x + panelLight.x * R, centre.y + panelLight.y * R,
                                       plasticDark (0.50f),
                                       centre.x - panelLight.x * R, centre.y - panelLight.y * R,
                                       false);
            fill.addColour (0.50, plasticColour);
            g.setGradientFill (fill);
            g.fillPath (body);
            texturePlastic (g, body, side);
        }

        {
            juce::Graphics::ScopedSaveState clip (g);
            g.reduceClipRegion (body, {});

            // Broad sheen over the lit half.
            juce::ColourGradient gloss (juce::Colours::white.withAlpha (0.12f * glossScale()),
                                        centre.x + panelLight.x * R * 0.85f,
                                        centre.y + panelLight.y * R * 0.85f,
                                        juce::Colours::transparentWhite,
                                        centre.x, centre.y,
                                        false);
            g.setGradientFill (gloss);
            g.fillPath (body);

            // Rounded fluted edge: catches the light on one side, rolls into
            // shade on the other.
            juce::ColourGradient edge (juce::Colours::white.withAlpha (0.26f * glossScale()),
                                       centre.x + panelLight.x * R, centre.y + panelLight.y * R,
                                       juce::Colours::black.withAlpha (light.shade (0.40f)),
                                       centre.x - panelLight.x * R, centre.y - panelLight.y * R,
                                       false);
            edge.addColour (0.40, juce::Colours::transparentBlack);
            edge.addColour (0.60, juce::Colours::transparentBlack);
            g.setGradientFill (edge);
            g.strokePath (body, juce::PathStrokeType (juce::jmax (1.2f, R * 0.045f)));
        }

        g.setColour (juce::Colours::black.withAlpha (0.38f));
        g.strokePath (body, juce::PathStrokeType (juce::jmax (0.7f, R * 0.007f)));

        // Recessed circular top: a shallow step, concentric with the body.
        {
            juce::Path recessPath;
            recessPath.addEllipse (oval (centre, recessR, recessR));

            juce::Graphics::ScopedSaveState clip (g);
            g.reduceClipRegion (recessPath, {});

            juce::ColourGradient recessFill (plasticDark (0.18f),
                                             centre.x + panelLight.x * recessR,
                                             centre.y + panelLight.y * recessR,
                                             plasticDark (0.06f),
                                             centre.x - panelLight.x * recessR,
                                             centre.y - panelLight.y * recessR,
                                             false);
            g.setGradientFill (recessFill);
            g.fillPath (recessPath);
            texturePlastic (g, recessPath, side);

            // The step shades the floor softly on the light side.
            for (int i = 0; i < 5; ++i)
            {
                const float off = R * (0.014f + 0.010f * (float) i);

                juce::Path shadow;
                shadow.addEllipse (oval (centre, recessR * 1.2f, recessR * 1.2f));
                shadow.addEllipse (oval (centre - panelLight * off, recessR, recessR));
                shadow.setUsingNonZeroWinding (false);

                g.setColour (juce::Colours::black.withAlpha (light.shade (0.08f)));
                g.fillPath (shadow);
            }

            // Step wall: dark facing away from the light, lit opposite.
            juce::ColourGradient wall (juce::Colours::black.withAlpha (light.shade (0.32f)),
                                       centre.x + panelLight.x * recessR,
                                       centre.y + panelLight.y * recessR,
                                       juce::Colours::white.withAlpha (0.18f * glossScale()),
                                       centre.x - panelLight.x * recessR,
                                       centre.y - panelLight.y * recessR,
                                       false);
            wall.addColour (0.40, juce::Colours::transparentBlack);
            wall.addColour (0.62, juce::Colours::transparentBlack);
            g.setGradientFill (wall);
            g.drawEllipse (oval (centre, recessR - R * 0.010f, recessR - R * 0.010f),
                           juce::jmax (1.0f, R * 0.022f));
        }

        drawPointer (g, centre, R * 0.93f, angle, 0.725f,
                     juce::jmax (1.6f, R * 0.030f));
    }

private:
    static constexpr float kFlutes = 18.0f;

    static float lobe (float a) noexcept
    {
        // A single cosine: round crests and equally round valleys.
        return 1.0f + 0.024f * std::cos (kFlutes * a);
    }

    juce::Colour plasticLit (float amount) const
    {
        return plasticColour.interpolatedWith (juce::Colours::white, amount);
    }

    juce::Colour plasticDark (float amount) const
    {
        return plasticColour.interpolatedWith (juce::Colours::black, light.shade (amount));
    }

    juce::Colour indicatorColour() const
    {
        return getKnobIndicatorColour (plasticColour);
    }

    float glossScale() const
    {
        return juce::jmap (plasticColour.getPerceivedBrightness(),
                           0.12f, 0.90f, 1.00f, 0.45f);
    }

    juce::Rectangle<float> oval (juce::Point<float> c, float rx, float ry) const
    {
        return { c.x - rx, c.y - ry, rx * 2.0f, ry * 2.0f };
    }

    juce::Path flutedPath (juce::Point<float> c, float rx, float ry) const
    {
        constexpr int steps = 512;
        juce::Path p;

        for (int i = 0; i <= steps; ++i)
        {
            const float a = juce::MathConstants<float>::twoPi
                          * (float) i / (float) steps;
            const float r = lobe (a);
            const float px = c.x + std::cos (a) * rx * r;
            const float py = c.y + std::sin (a) * ry * r;

            if (i == 0)
                p.startNewSubPath (px, py);
            else
                p.lineTo (px, py);
        }

        p.closeSubPath();
        return p;
    }

    void drawPointer (juce::Graphics& g, juce::Point<float> centre,
                      float radius, float angle,
                      float innerFraction, float thickness) const
    {
        // JUCE measures the rotary angle clockwise from 12 o'clock, so the
        // screen direction of the pointer is angle - 90 deg.
        const float screenAngle = angle - juce::MathConstants<float>::halfPi;

        const auto start = centre.translated (std::cos (screenAngle) * radius,
                                              std::sin (screenAngle) * radius);
        const auto end   = centre.translated (std::cos (screenAngle) * radius * innerFraction,
                                              std::sin (screenAngle) * radius * innerFraction);

        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.drawLine ({ start.translated (0.0f, thickness * 0.22f),
                      end.translated (0.0f, thickness * 0.22f) },
                    thickness);

        const auto colour = indicatorColour();
        g.setColour (colour);
        g.drawLine ({ start, end }, thickness);
        g.fillEllipse (juce::Rectangle<float> (thickness, thickness).withCentre (start));
        g.fillEllipse (juce::Rectangle<float> (thickness, thickness).withCentre (end));
    }

    juce::Colour plasticColour { 0xff6b363a };
};

#pragma once

#include <cmath>

#include <juce_gui_basics/juce_gui_basics.h>

#include "KnobColours.h"

/** Spaceship knob: brushed metal core, knurled plastic ring, metal skirt.

    The body is three concentric parts:

    - an outer metal skirt that carries the position pointer,
    - a black knurled plastic ring between skirt and core,
    - a flat brushed metal core in the middle.

    It reads as a machined hi-fi part rather than an amp knob: the pointer is a
    black triangle sitting on the skirt near the rim, so the ring and the core
    stay uninterrupted. Metal finish sets the skirt and the core, plastic finish
    sets the knurled ring.
*/
class SpaceshipLookAndFeel : public KnobLookAndFeel
{
public:
    SpaceshipLookAndFeel() = default;

    void setMetalColour (juce::Colour c) noexcept { metalColour = c; }
    juce::Colour getMetalColour() const noexcept  { return metalColour; }

    void setMetalFinish (KnobMetalFinish f) noexcept
    {
        metalFinish = f;
        metalColour = getKnobMetalColour (f);
    }

    KnobMetalFinish getMetalFinish() const noexcept { return metalFinish; }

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
        const float R = side * 0.460f;

        // Radii as fractions of R, measured off the reference part.
        const float rimR       = R;
        const float grooveR    = R * 0.795f;
        const float ringOuterR = R * 0.715f;
        const float ringInnerR = R * 0.565f;
        const float coreR      = R * 0.545f;

        const float angle = rotaryStartAngle
                          + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        const auto panelLight = light.unitDirection();
        const bool detailed = R > 26.0f;

        auto circle = [&centre] (float r)
        {
            return juce::Rectangle<float> (centre.x - r, centre.y - r,
                                           r * 2.0f, r * 2.0f);
        };

        auto polar = [&centre] (float r, float screenAngle)
        {
            return juce::Point<float> (centre.x + std::cos (screenAngle) * r,
                                       centre.y + std::sin (screenAngle) * r);
        };

        // Contact shadow on the panel, below the skirt.
        for (int i = 5; i >= 1; --i)
        {
            const float grow  = (float) i * R * 0.020f;
            const float alpha = 0.040f - (float) i * 0.0055f;

            g.setColour (juce::Colours::black.withAlpha (juce::jmax (0.0f, alpha)));
            g.fillEllipse (light.panelRect (circle (rimR + grow), 0.0f, R * 0.026f));
        }

        // Outer skirt: machined aluminium, domed towards the top left.
        {
            juce::ColourGradient dome (metalLight (0.46f),
                                       centre.x + panelLight.x * rimR * 0.70f,
                                       centre.y + panelLight.y * rimR * 0.70f,
                                       metalDark (0.70f),
                                       centre.x - panelLight.x * rimR * 0.80f,
                                       centre.y - panelLight.y * rimR * 0.80f,
                                       false);
            dome.addColour (0.34, metalMid (0.10f));
            dome.addColour (0.66, metalMid (0.0f));
            g.setGradientFill (dome);
            g.fillEllipse (circle (rimR));
        }

        // Radial brushing on the skirt.
        if (detailed)
        {
            const int lines = 190;

            for (int i = 0; i < lines; ++i)
            {
                const float a = juce::MathConstants<float>::twoPi * (float) i / (float) lines;
                const float k = light.key (a);

                if (k < 0.05f)
                    continue;

                const float grain = light.metalHighlight (0.008f + 0.048f * k * k);
                const float jitter = 0.55f + 0.9f * detailNoise ((float) i * 1.37f);

                g.setColour (juce::Colours::white.withAlpha (grain * jitter));
                g.drawLine ({ polar (grooveR * 1.020f, a), polar (rimR * 0.968f, a) },
                            juce::jmax (0.5f, R * 0.005f));
            }
        }

        // Outer rim: bright on the lit side, dark undercut on the shadow side.
        {
            const int steps = 128;

            for (int i = 0; i < steps; ++i)
            {
                const float a0 = juce::MathConstants<float>::twoPi * (float) i / (float) steps;
                const float a1 = juce::MathConstants<float>::twoPi * (float) (i + 1) / (float) steps;
                const float k = light.key (a0 + 0.5f * (a1 - a0));

                g.setColour (juce::Colours::white.withAlpha (light.metalHighlight (0.015f + 0.30f * k * k)));
                g.drawLine ({ polar (rimR * 0.982f, a0), polar (rimR * 0.982f, a1) },
                            juce::jmax (0.8f, R * 0.010f));

                g.setColour (juce::Colours::black.withAlpha (0.20f * (1.0f - k) * (1.0f - k)));
                g.drawLine ({ polar (rimR * 0.996f, a0), polar (rimR * 0.996f, a1) },
                            juce::jmax (0.8f, R * 0.012f));
            }
        }

        // Groove between skirt and ring: recessed, so dark inside and lit on the
        // lower lip.
        {
            g.setColour (juce::Colours::black.withAlpha (0.42f));
            g.drawEllipse (circle (grooveR), juce::jmax (1.4f, R * 0.020f));

            g.setColour (metalLight (0.30f).withAlpha (0.42f));
            g.drawEllipse (circle (grooveR * 1.024f), juce::jmax (0.8f, R * 0.008f));
        }

        // Knurled plastic ring.
        {
            juce::Path ring;
            ring.addEllipse (circle (ringOuterR));
            ring.addEllipse (circle (ringInnerR));
            ring.setUsingNonZeroWinding (false);

            juce::ColourGradient ringFill (plasticColour.brighter (0.45f),
                                           centre.x + panelLight.x * ringOuterR,
                                           centre.y + panelLight.y * ringOuterR,
                                           plasticColour.darker (light.shade (0.88f)),
                                           centre.x - panelLight.x * ringOuterR,
                                           centre.y - panelLight.y * ringOuterR,
                                           false);
            g.setGradientFill (ringFill);
            g.fillPath (ring);
            texturePlastic (g, ring, side);

            if (detailed)
            {
                const int knurls = 120;
                const float bandRadius = 0.5f * (ringOuterR + ringInnerR);
                const float toothWidth = juce::MathConstants<float>::twoPi * bandRadius
                                       / (float) knurls * 0.30f;

                for (int i = 0; i < knurls; ++i)
                {
                    const float a = juce::MathConstants<float>::twoPi * (float) i / (float) knurls;
                    const float k = light.key (a);
                    const float spec = light.spec (a, -0.30f, 10.0f);

                    const auto p0 = polar (ringInnerR + R * 0.004f, a);
                    const auto p1 = polar (ringOuterR - R * 0.004f, a);

                    g.setColour (juce::Colours::black.withAlpha (light.shade (0.22f + 0.20f * (1.0f - k))));
                    g.drawLine ({ p0, p1 }, juce::jmax (0.5f, toothWidth));

                    if (k > 0.12f)
                    {
                        g.setColour (juce::Colours::white.withAlpha (0.018f + 0.14f * spec));
                        g.drawLine ({ p0, p1 }, juce::jmax (0.4f, toothWidth * 0.45f));
                    }
                }
            }

            // Machined bevels on both edges of the ring.
            g.setColour (metalLight (0.42f).withAlpha (0.30f));
            g.drawEllipse (circle (ringOuterR * 1.006f), juce::jmax (0.7f, R * 0.008f));

            g.setColour (juce::Colours::black.withAlpha (0.62f));
            g.drawEllipse (circle (ringInnerR), juce::jmax (1.0f, R * 0.012f));
        }

        // Flat brushed metal core.
        {
            juce::ColourGradient core (metalLight (0.74f),
                                       centre.x + panelLight.x * coreR * 0.50f,
                                       centre.y + panelLight.y * coreR * 0.50f,
                                       metalDark (0.40f),
                                       centre.x - panelLight.x * coreR * 0.95f,
                                       centre.y - panelLight.y * coreR * 0.95f,
                                       false);
            core.addColour (0.46, metalMid (0.26f));
            g.setGradientFill (core);
            g.fillEllipse (circle (coreR));

            if (detailed)
            {
                juce::Graphics::ScopedSaveState clip (g);
                g.reduceClipRegion (circle (coreR * 0.985f).toNearestInt());

                const int lines = 300;

                for (int i = 0; i < lines; ++i)
                {
                    const float a = juce::MathConstants<float>::twoPi * (float) i / (float) lines;
                    const float k = light.key (a);
                    const float n = detailNoise ((float) i * 2.71f);
                    const float jitter = 0.35f + 0.9f * n;

                    const bool bright = (k > 0.05f) || (n > 0.55f);
                    const float alpha = 0.008f + 0.032f * jitter * (0.35f + 0.65f * k);

                    g.setColour ((bright ? juce::Colours::white : juce::Colours::black)
                                     .withAlpha (alpha));
                    g.drawLine ({ polar (coreR * 0.55f, a), polar (coreR, a) },
                                juce::jmax (0.5f, coreR * 0.010f));
                }
            }

            // Specular blob on the lit side of the core. The clip is the core
            // itself and the falloff runs along the light axis, so nothing here
            // depends on the knob's rotation.
            {
                juce::Graphics::ScopedSaveState clip (g);
                g.reduceClipRegion (circle (coreR * 0.985f).toNearestInt());

                const auto lit = centre + panelLight * coreR * 0.26f;

                g.setGradientFill (juce::ColourGradient (
                    juce::Colours::white.withAlpha (light.metalHighlight (0.30f)), lit.x, lit.y,
                    juce::Colours::transparentWhite,
                    lit.x - panelLight.x * coreR * 0.95f,
                    lit.y - panelLight.y * coreR * 0.95f,
                    true));
                g.fillAll();
            }

            g.setColour (metalLight (0.46f).withAlpha (0.34f));
            g.drawEllipse (circle (coreR * 0.993f), juce::jmax (0.7f, R * 0.006f));
        }

        // Triangular pointer on the skirt, clipped so it can never leave the rim.
        {
            juce::Graphics::ScopedSaveState clip (g);
            g.reduceClipRegion (circle (rimR * 0.994f).toNearestInt());

            const float pointerAngle = angle - juce::MathConstants<float>::halfPi;

            // The apex points outward, towards the rim, with the base sitting on
            // the groove so the triangle spans the skirt band.
            const float tipR   = R * 0.962f;
            const float baseR  = R * 0.790f;
            const float halfW  = R * 0.076f;

            const auto tip = polar (tipR, pointerAngle);
            const auto b0  = polar (baseR, pointerAngle - halfW / baseR);
            const auto b1  = polar (baseR, pointerAngle + halfW / baseR);

            juce::Path pointer;
            pointer.startNewSubPath (tip);
            pointer.lineTo (b0);
            pointer.lineTo (b1);
            pointer.closeSubPath();

            // Cast shadow on the skirt, kept put on the panel by the light.
            {
                const auto shadowOffset = light.panelOffset (0.0f, R * 0.018f);
                auto shadowed = pointer;
                shadowed.applyTransform (juce::AffineTransform::translation (shadowOffset.x,
                                                                             shadowOffset.y));

                g.setColour (juce::Colours::black.withAlpha (0.45f));
                g.fillPath (shadowed);
            }

            g.setColour (juce::Colour (0xff151515));
            g.fillPath (pointer);

            // Lit edge on the upper side of the pointer.
            g.setColour (juce::Colours::white.withAlpha (0.09f));
            g.strokePath (pointer, juce::PathStrokeType (juce::jmax (0.5f, R * 0.007f)));
        }
    }

private:
    /** Cheap deterministic noise in 0..1, used for the brushing grain. */
    static float detailNoise (float v) noexcept
    {
        const float s = std::sin (v * 12.9898f) * 43758.5453f;
        return s - std::floor (s);
    }

    juce::Colour metalLight (float t) const noexcept
    {
        return neutral (metalColour).brighter (light.metalHighlight (t));
    }

    juce::Colour metalMid (float t) const noexcept
    {
        return neutral (metalColour).brighter (t);
    }

    juce::Colour metalDark (float t) const noexcept
    {
        return neutral (metalColour).darker (light.metalDark (t));
    }

    /** The reference part is a neutral grey; the palette aluminium is warm, so
        pull the saturation out without losing the finish tint.
    */
    static juce::Colour neutral (juce::Colour c) noexcept
    {
        return c.interpolatedWith (juce::Colour (0xffb8bbbf), 0.32f);
    }

    KnobMetalFinish metalFinish { KnobMetalFinish::aluminium };
    KnobFinish plasticFinish { KnobFinish::black };

    juce::Colour metalColour { 0xffc8c3b7 };
    juce::Colour plasticColour { 0xff202020 };
};

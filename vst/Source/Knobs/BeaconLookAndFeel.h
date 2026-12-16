#pragma once

#include <cmath>

#include <juce_gui_basics/juce_gui_basics.h>

#include "KnobColours.h"

/** Beacon knob: an all-black plastic knob with a coloured pointer insert.

    - a black skirt with a faint ring of small beads inside its edge,
    - a slightly smaller raised black cap, concentric with the skirt, that
      casts a thin shadow onto the skirt away from the light,
    - a straight rectangular pointer bar on the cap, running from near the cap
      edge towards the centre (0.60 of the radius long).

    Unlike the other models the palette does not colour the body: the body is
    always the collection's Black plastic (#202020). The plastic finish
    (`setPlasticFinish` / `setPlasticColour`) colours the pointer bar instead,
    default Modern Orange. With the Black finish the pointer would vanish on the
    body, so it is drawn warm white (#FFF8E8) in that case.

    The beads rotate with the body. Every highlight, shadow and gradient comes
    from the KnobLight and stays on the panel.
*/
class BeaconLookAndFeel : public KnobLookAndFeel
{
public:
    BeaconLookAndFeel() = default;

    /** Sets the POINTER colour; the body stays black plastic. */
    void setPlasticColour (juce::Colour c) noexcept { pointerBase = c; }
    juce::Colour getPlasticColour() const noexcept  { return pointerBase; }

    void setPlasticFinish (KnobFinish f) noexcept
    {
        plasticFinish = f;
        pointerBase = getKnobFinishColour (f);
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
        const float R      = side * 0.44f;
        const float skirtR = R * 0.945f;   // body radius of the skirt
        const float capR   = R * 0.89f;    // about 0.93 of the skirt radius

        const float angle = rotaryStartAngle
                          + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        // Panel-space light direction (already corrected for a host rotation).
        const auto dir = light.unitDirection();

        const auto body    = getKnobFinishColour (KnobFinish::black);
        const auto litCol  = body.interpolatedWith (juce::Colours::white, 0.10f);
        const auto darkCol = body.interpolatedWith (juce::Colours::black, light.shade (0.80f));

        auto circle = [] (juce::Point<float> c, float r)
        {
            return juce::Rectangle<float> (c.x - r, c.y - r, r * 2.0f, r * 2.0f);
        };

        // Soft contact shadow under the whole knob.
        for (int i = 4; i >= 1; --i)
        {
            const float grow = (float) i * R * 0.020f;
            g.setColour (juce::Colours::black.withAlpha (0.05f));
            g.fillEllipse (light.panelRect (circle (centre, R + grow), R * 0.012f, R * 0.028f));
        }

        // Skirt: a plain smooth disc. The bead knurl is a faint texture inside
        // the skirt annulus, so nothing protrudes past the skirt edge.
        const int   bumps = 32;
        const float bumpR = R * 0.034f;
        const float ringR = R * 0.90f;

        juce::Path skirt;
        skirt.addEllipse (circle (centre, skirtR));

        {
            juce::ColourGradient grad (litCol, centre.x + dir.x * R, centre.y + dir.y * R,
                                       darkCol, centre.x - dir.x * R, centre.y - dir.y * R,
                                       false);
            grad.addColour (0.5, body);
            g.setGradientFill (grad);
            g.fillPath (skirt);
            texturePlastic (g, skirt, side);
        }

        // Low-contrast bumps; they turn with the body, their light stays put.
        {
            juce::Graphics::ScopedSaveState clip (g);
            g.reduceClipRegion (skirt, {});

            for (int i = 0; i < bumps; ++i)
            {
                const float a = angle + juce::MathConstants<float>::twoPi
                                          * (float) i / (float) bumps;
                const auto c = centre.getPointOnCircumference (ringR, a);

                juce::ColourGradient bump (juce::Colours::white.withAlpha (0.08f),
                                           c.x + dir.x * bumpR, c.y + dir.y * bumpR,
                                           juce::Colours::black.withAlpha (light.shade (0.40f)),
                                           c.x - dir.x * bumpR, c.y - dir.y * bumpR, false);
                g.setGradientFill (bump);
                g.fillEllipse (circle (c, bumpR));
            }
        }

        // Soft lit rim on the outer skirt edge, upper-left.
        {
            juce::ColourGradient rim (juce::Colours::white.withAlpha (0.20f),
                                      centre.x + dir.x * skirtR, centre.y + dir.y * skirtR,
                                      juce::Colours::black.withAlpha (light.shade (0.30f)),
                                      centre.x - dir.x * skirtR, centre.y - dir.y * skirtR,
                                      false);
            rim.addColour (0.40, juce::Colours::transparentBlack);
            rim.addColour (0.65, juce::Colours::transparentBlack);
            g.setGradientFill (rim);
            g.drawEllipse (circle (centre, skirtR - R * 0.004f), juce::jmax (1.0f, R * 0.010f));
        }

        // Cap: raised, nearly as large as the skirt, concentric with it (the
        // design is symmetrical; only the light makes one side differ).
        const auto capC = centre;

        // Shadow of the cap on the skirt, away from the light.
        {
            juce::Graphics::ScopedSaveState clip (g);
            g.reduceClipRegion (skirt, {});

            for (int i = 0; i < 6; ++i)
            {
                const float grow = (float) i * R * 0.008f;
                const auto  c = capC - dir * (R * 0.022f);

                g.setColour (juce::Colours::black.withAlpha (0.20f));
                g.fillEllipse (circle (c, capR + grow));
            }
        }

        // Matte cap: a gentle light-to-dark gradient, no hotspot.
        {
            juce::ColourGradient cap (body.interpolatedWith (juce::Colours::white, 0.07f),
                                      capC.x + dir.x * capR, capC.y + dir.y * capR,
                                      body.interpolatedWith (juce::Colours::black, light.shade (0.45f)),
                                      capC.x - dir.x * capR, capC.y - dir.y * capR, false);
            g.setGradientFill (cap);
            g.fillEllipse (circle (capC, capR));
            texturePlastic (g, circle (capC, capR), side);

            // Soft rim light on the upper-left edge, a dark edge opposite.
            juce::ColourGradient rim (juce::Colours::white.withAlpha (0.22f),
                                      capC.x + dir.x * capR, capC.y + dir.y * capR,
                                      juce::Colours::black.withAlpha (light.shade (0.55f)),
                                      capC.x - dir.x * capR, capC.y - dir.y * capR,
                                      false);
            rim.addColour (0.45, juce::Colours::transparentBlack);
            rim.addColour (0.65, juce::Colours::transparentBlack);
            g.setGradientFill (rim);
            g.drawEllipse (circle (capC, capR - R * 0.004f), juce::jmax (1.0f, R * 0.014f));
        }

        // Pointer bar: a coloured insert, square ends, subtle edge bevel.
        {
            const float halfWidth = R * 0.050f;
            const float outerEnd  = R * 0.82f;
            const float innerEnd  = R * 0.22f;

            juce::Path bar;
            bar.addRectangle (centre.x - halfWidth, centre.y - outerEnd,
                              halfWidth * 2.0f, outerEnd - innerEnd);
            bar.applyTransform (juce::AffineTransform::rotation (angle, centre.x, centre.y));

            const bool onBlack = pointerBase.getBrightness() < 0.2f;
            const auto base = onBlack ? juce::Colour (0xfffff8e8) : pointerBase;

            {
                juce::Path seat (bar);
                seat.applyTransform (juce::AffineTransform::translation (-dir.x * R * 0.012f,
                                                                         -dir.y * R * 0.012f));
                g.setColour (juce::Colours::black.withAlpha (0.40f));
                g.fillPath (seat);
            }

            const auto mid   = bar.getBounds().getCentre();
            const float len  = (outerEnd - innerEnd) * 0.5f;
            const float ta   = angle - juce::MathConstants<float>::halfPi;
            const float proj = halfWidth * std::abs (dir.x * std::cos (angle) + dir.y * std::sin (angle))
                             + len * std::abs (dir.x * std::cos (ta) + dir.y * std::sin (ta));
            const float ext  = juce::jmax (halfWidth, proj);

            juce::ColourGradient lens (brighter (base, 0.06f), mid.x + dir.x * ext, mid.y + dir.y * ext,
                                       darker (base, light.shade (0.25f)),
                                       mid.x - dir.x * ext, mid.y - dir.y * ext, false);
            lens.addColour (0.5, base);
            g.setGradientFill (lens);
            g.fillPath (bar);

            juce::ColourGradient edge (juce::Colours::white.withAlpha (0.22f),
                                       mid.x + dir.x * ext, mid.y + dir.y * ext,
                                       juce::Colours::black.withAlpha (0.30f),
                                       mid.x - dir.x * ext, mid.y - dir.y * ext, false);
            g.setGradientFill (edge);
            g.strokePath (bar, juce::PathStrokeType (juce::jmax (0.6f, R * 0.007f)));
        }
    }

private:
    // HSB changes keep the colour saturated; Colour::brighter mixes toward white.
    static juce::Colour brighter (juce::Colour c, float amount) noexcept
    {
        return juce::Colour::fromHSV (c.getHue(), c.getSaturation(),
                                      juce::jmin (1.0f, c.getBrightness() + amount),
                                      c.getFloatAlpha());
    }

    static juce::Colour darker (juce::Colour c, float amount) noexcept
    {
        return juce::Colour::fromHSV (c.getHue(), c.getSaturation(),
                                      c.getBrightness() * (1.0f - amount),
                                      c.getFloatAlpha());
    }

    KnobFinish plasticFinish { KnobFinish::modernOrange };
    juce::Colour pointerBase { getKnobFinishColour (KnobFinish::modernOrange) };
};

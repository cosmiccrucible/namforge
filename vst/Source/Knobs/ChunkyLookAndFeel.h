#pragma once

#include <cmath>

#include <juce_gui_basics/juce_gui_basics.h>

#include "KnobColours.h"

/** Chunky: an all-plastic knob built in tiers.

    - a round flat skirt with a lit rounded edge and a small pointer triangle
      at its rim,
    - an eight-tooth gear standing up from the skirt: lit and shaded side
      walls, a bevelled top edge, and a marker hole near the tip of the tooth
      under the pointer,
    - a light grey plastic ring set into the gear,
    - a round centre cap inside the ring.

    The plastic palette colours the skirt, the gear and the cap (default
    Black); the grey ring is always light grey plastic. The pointer triangle
    and the rim of the marker hole follow the collection rule: warm white, or
    near black on White and Cream.

    The gear, triangle and hole turn with the value; every highlight, shadow
    and gradient comes from the KnobLight and stays on the panel.
*/
class ChunkyLookAndFeel : public KnobLookAndFeel
{
public:
    ChunkyLookAndFeel() = default;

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
        const float R      = side * 0.45f;   // skirt
        const float tipR   = R * 0.885f;     // gear tooth tips
        const float rootR  = R * 0.730f;     // gear roots
        const float ringO  = R * 0.655f;     // grey ring, outer
        const float ringI  = R * 0.565f;     // grey ring, inner
        const float capR   = R * 0.545f;     // centre cap
        const float wall   = R * 0.045f;     // visible height of the gear wall

        const float angle = rotaryStartAngle
                          + sliderPos * (rotaryEndAngle - rotaryStartAngle);
        const float crest = angle - juce::MathConstants<float>::halfPi;   // screen angle of the pointer

        const auto dir = light.unitDirection();
        const auto ink = getKnobIndicatorColour (plasticColour);

        auto circle = [&centre] (float r)
        {
            return juce::Rectangle<float> (centre.x - r, centre.y - r, r * 2.0f, r * 2.0f);
        };

        auto polar = [&centre] (float r, float a)
        {
            return juce::Point<float> (centre.x + std::cos (a) * r, centre.y + std::sin (a) * r);
        };

        const auto gear = gearPath (centre, tipR, rootR, crest, R * 0.035f);

        // Contact shadow of the whole knob on the panel.
        {
            const auto o = light.panelOffset (0.0f, R * 0.030f) - dir * (R * 0.020f);

            for (int i = 4; i >= 1; --i)
            {
                g.setColour (juce::Colours::black.withAlpha (0.05f));
                g.fillEllipse (circle (R + (float) i * R * 0.018f).translated (o.x, o.y));
            }
        }

        // Skirt: a flat disc with a rounded, lit edge.
        {
            juce::ColourGradient skirt (plasticLit (0.12f),
                                        centre.x + dir.x * R, centre.y + dir.y * R,
                                        plasticDark (0.50f),
                                        centre.x - dir.x * R, centre.y - dir.y * R, false);
            skirt.addColour (0.5, plasticDark (0.06f));
            g.setGradientFill (skirt);
            g.fillEllipse (circle (R));
            texturePlastic (g, circle (R), side);

            juce::Path disc;
            disc.addEllipse (circle (R));

            juce::Graphics::ScopedSaveState clip (g);
            g.reduceClipRegion (disc, {});

            juce::ColourGradient edge (juce::Colours::white.withAlpha (0.38f * glossScale()),
                                       centre.x + dir.x * R, centre.y + dir.y * R,
                                       juce::Colours::black.withAlpha (light.shade (0.45f)),
                                       centre.x - dir.x * R, centre.y - dir.y * R, false);
            edge.addColour (0.36, juce::Colours::transparentBlack);
            edge.addColour (0.64, juce::Colours::transparentBlack);
            g.setGradientFill (edge);
            g.drawEllipse (circle (R - R * 0.03f), juce::jmax (1.2f, R * 0.060f));

            // The gear shades the skirt away from the light.
            for (int i = 0; i < 5; ++i)
            {
                juce::Path s (gear);
                const auto o = -(dir * (R * (0.020f + 0.012f * (float) i)));
                s.applyTransform (juce::AffineTransform::translation (o.x, o.y + R * 0.006f * (float) i));
                g.setColour (juce::Colours::black.withAlpha (light.shade (0.12f)));
                g.fillPath (s);
            }
        }

        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.drawEllipse (circle (R), juce::jmax (0.7f, R * 0.008f));

        // Pointer triangle at the skirt rim.
        {
            const float tip  = R * 0.975f;
            const float base = R * 0.895f;
            const float half = R * 0.034f;

            juce::Path tri;
            tri.addTriangle (centre.x, centre.y - tip,
                             centre.x - half, centre.y - base,
                             centre.x + half, centre.y - base);
            tri.applyTransform (juce::AffineTransform::rotation (angle, centre.x, centre.y));

            g.setColour (ink.interpolatedWith (juce::Colours::black, light.shade (0.10f)));
            g.fillPath (tri);
            g.setColour (juce::Colours::black.withAlpha (0.25f));
            g.strokePath (tri, juce::PathStrokeType (juce::jmax (0.5f, R * 0.005f)));
        }

        // Gear wall: the gear's side, seen on the side away from the light.
        {
            for (int i = 3; i >= 1; --i)
            {
                juce::Path w (gear);
                const auto o = -(dir * (wall * (float) i / 3.0f));
                w.applyTransform (juce::AffineTransform::translation (o.x, o.y));
                g.setColour (plasticDark (0.70f));
                g.fillPath (w);
            }
        }

        // Gear top: nearly flat, a little brighter toward the light.
        {
            juce::ColourGradient top (plasticLit (0.10f),
                                      centre.x + dir.x * tipR, centre.y + dir.y * tipR,
                                      plasticDark (0.35f),
                                      centre.x - dir.x * tipR, centre.y - dir.y * tipR, false);
            top.addColour (0.5, plasticColour);
            g.setGradientFill (top);
            g.fillPath (gear);
        }

        texturePlastic (g, gear, side);

        // Bevel: a rounded top edge, lit on the faces toward the light and
        // dark on the far faces.
        {
            juce::Graphics::ScopedSaveState clip (g);
            g.reduceClipRegion (gear, {});

            juce::ColourGradient bevel (juce::Colours::white.withAlpha (0.42f * glossScale()),
                                        centre.x + dir.x * tipR, centre.y + dir.y * tipR,
                                        juce::Colours::black.withAlpha (light.shade (0.55f)),
                                        centre.x - dir.x * tipR, centre.y - dir.y * tipR, false);
            bevel.addColour (0.42, juce::Colours::white.withAlpha (0.06f * glossScale()));
            bevel.addColour (0.58, juce::Colours::black.withAlpha (light.shade (0.10f)));
            g.setGradientFill (bevel);
            g.strokePath (gear, juce::PathStrokeType (juce::jmax (1.2f, R * 0.050f)));

            // Soft sheen on the gear face toward the light.
            const auto spot = centre + dir * (tipR * 0.55f);
            juce::ColourGradient sheen (juce::Colours::white.withAlpha (0.10f * glossScale()), spot.x, spot.y,
                                        juce::Colours::transparentWhite, spot.x + tipR * 0.55f, spot.y, true);
            g.setGradientFill (sheen);
            g.fillPath (gear);
        }

        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.strokePath (gear, juce::PathStrokeType (juce::jmax (0.7f, R * 0.009f)));

        // Marker hole near the tip of the pointer tooth: a ring in the
        // pointer colour round a dark bore.
        {
            const auto hc   = polar (R * 0.790f, crest);
            const float hr  = R * 0.043f;
            const float bore = R * 0.026f;
            auto disc = [&hc] (float r) { return juce::Rectangle<float> (hc.x - r, hc.y - r, r * 2.0f, r * 2.0f); };

            g.setColour (juce::Colours::black.withAlpha (0.35f));
            g.fillEllipse (disc (hr * 1.18f).translated (-dir.x * hr * 0.15f, -dir.y * hr * 0.15f));

            juce::ColourGradient rim (ink.interpolatedWith (juce::Colours::white, 0.15f),
                                      hc.x + dir.x * hr, hc.y + dir.y * hr,
                                      ink.interpolatedWith (juce::Colours::black, light.shade (0.30f)),
                                      hc.x - dir.x * hr, hc.y - dir.y * hr, false);
            g.setGradientFill (rim);
            g.fillEllipse (disc (hr));

            // The bore: dark, its far wall catching a little light.
            juce::ColourGradient hole (juce::Colour (0xff050505), hc.x + dir.x * bore, hc.y + dir.y * bore,
                                       juce::Colour (0xff2a2a2a), hc.x - dir.x * bore, hc.y - dir.y * bore, false);
            g.setGradientFill (hole);
            g.fillEllipse (disc (bore));
        }

        // Grey ring: light grey plastic, a gentle dome lit toward the light.
        {
            juce::Path ring;
            ring.addEllipse (circle (ringO));
            ring.addEllipse (circle (ringI));
            ring.setUsingNonZeroWinding (false);

            // A seat shadow round its outer edge on the far side.
            g.setColour (juce::Colours::black.withAlpha (light.shade (0.40f)));
            g.drawEllipse (circle (ringO).translated (-dir.x * R * 0.012f, -dir.y * R * 0.012f), juce::jmax (1.0f, R * 0.020f));

            juce::ColourGradient grey (ringGrey.interpolatedWith (juce::Colours::white, 0.30f),
                                       centre.x + dir.x * ringO, centre.y + dir.y * ringO,
                                       ringGrey.interpolatedWith (juce::Colours::black, light.shade (0.40f)),
                                       centre.x - dir.x * ringO, centre.y - dir.y * ringO, false);
            grey.addColour (0.5, ringGrey);
            g.setGradientFill (grey);
            g.fillPath (ring);
            texturePlastic (g, ring, side);

            // Rounded top: a highlight band on the lit half, a soft fall-off
            // on its inner and outer edges.
            juce::Graphics::ScopedSaveState clip (g);
            g.reduceClipRegion (ring, {});

            const float mid = (ringO + ringI) * 0.5f;
            juce::ColourGradient crown (juce::Colours::white.withAlpha (0.45f),
                                        centre.x + dir.x * mid, centre.y + dir.y * mid,
                                        juce::Colours::transparentWhite,
                                        centre.x - dir.x * mid * 0.2f, centre.y - dir.y * mid * 0.2f, false);
            g.setGradientFill (crown);
            g.drawEllipse (circle (mid), (ringO - ringI) * 0.35f);

            g.setColour (juce::Colours::black.withAlpha (0.22f));
            g.drawEllipse (circle (ringO), juce::jmax (0.8f, R * 0.016f));
            g.drawEllipse (circle (ringI), juce::jmax (0.8f, R * 0.016f));
        }

        // Gap between the ring and the cap.
        g.setColour (juce::Colours::black.withAlpha (0.85f));
        g.fillEllipse (circle (ringI));

        // Centre cap: a flat-topped disc with a rounded edge.
        {
            const auto hot = centre + dir * (capR * 0.45f);
            juce::ColourGradient face (plasticLit (0.08f), hot.x, hot.y,
                                       plasticDark (0.30f), hot.x + capR * 1.4f, hot.y, true);
            face.addColour (0.45, plasticColour);
            g.setGradientFill (face);
            g.fillEllipse (circle (capR));
            texturePlastic (g, circle (capR), side);

            juce::Path cap;
            cap.addEllipse (circle (capR));

            juce::Graphics::ScopedSaveState clip (g);
            g.reduceClipRegion (cap, {});

            // Edge roll: lit toward the light, dark away.
            juce::ColourGradient roll (juce::Colours::white.withAlpha (0.30f * glossScale()),
                                       centre.x + dir.x * capR, centre.y + dir.y * capR,
                                       juce::Colours::black.withAlpha (light.shade (0.55f)),
                                       centre.x - dir.x * capR, centre.y - dir.y * capR, false);
            roll.addColour (0.40, juce::Colours::transparentBlack);
            roll.addColour (0.60, juce::Colours::transparentBlack);
            g.setGradientFill (roll);
            g.drawEllipse (circle (capR - capR * 0.04f), juce::jmax (1.0f, capR * 0.08f));

            // The grey ring shades the cap's edge on the light side.
            juce::Path lip;
            lip.addEllipse (circle (capR * 1.02f));
            lip.addEllipse (circle (capR * 1.02f).translated (-dir.x * capR * 0.06f, -dir.y * capR * 0.06f));
            lip.setUsingNonZeroWinding (false);
            g.setColour (juce::Colours::black.withAlpha (light.shade (0.30f)));
            g.fillPath (lip);
        }

        g.setColour (juce::Colours::black.withAlpha (0.50f));
        g.drawEllipse (circle (capR), juce::jmax (0.7f, R * 0.008f));
    }

private:
    static constexpr int kTeeth = 8;

    /** Eight trapezoid teeth with rounded corners; tooth 0 centred on
        `crestAngle` (screen angle). */
    static juce::Path gearPath (juce::Point<float> c, float tipR, float rootR,
                                float crestAngle, float corner)
    {
        constexpr float tipHalf  = 0.160f;   // half-width of a tooth tip (radians)
        constexpr float rootHalf = 0.250f;   // half-width of a tooth at its root

        auto polar = [c] (float r, float a)
        {
            return juce::Point<float> (c.x + std::cos (a) * r, c.y + std::sin (a) * r);
        };

        juce::Path poly;
        const float pitch = juce::MathConstants<float>::twoPi / (float) kTeeth;

        for (int k = 0; k < kTeeth; ++k)
        {
            const float a = crestAngle + pitch * (float) k;
            const auto p0 = polar (rootR, a - rootHalf);

            if (k == 0) poly.startNewSubPath (p0);
            else        poly.lineTo (p0);

            poly.lineTo (polar (tipR, a - tipHalf));
            poly.lineTo (polar (tipR, a));
            poly.lineTo (polar (tipR, a + tipHalf));
            poly.lineTo (polar (rootR, a + rootHalf));

            // Root arc to the next tooth.
            for (int s = 1; s <= 3; ++s)
                poly.lineTo (polar (rootR, a + rootHalf + (pitch - 2.0f * rootHalf) * (float) s / 4.0f));
        }

        poly.closeSubPath();
        return poly.createPathWithRoundedCorners (corner);
    }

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

    const juce::Colour ringGrey { 0xffb4b4b2 };
    KnobFinish plasticFinish { KnobFinish::black };
    juce::Colour plasticColour { getKnobFinishColour (KnobFinish::black) };
};

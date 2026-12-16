#pragma once

#include <cmath>

#include <juce_gui_basics/juce_gui_basics.h>

#include "KnobColours.h"

/** Marconi knob: a dished plastic disc with two tapered wings.

    One moulded plastic part, seen straight on:

    - a round body with a broad flat rim and a shallow recessed dish in the
      middle,
    - two tapered wings on opposite sides, blended into the body with soft
      fillets and finished with square, slightly rounded tips,
    - an inlaid index line running along the pointer wing.

    The whole outline turns with the value; the body and the dish are circular,
    so every gradient is laid out in panel space and the light stays on the
    panel while the wings turn. The wings point straight up at the middle of
    the range, whatever absolute angles the host passes.
*/
class MarconiLookAndFeel : public KnobLookAndFeel
{
public:
    MarconiLookAndFeel() = default;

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

        // The wing tips are the widest part, so the body is sized from them.
        const float R     = side * 0.272f;   // body radius
        const float dishR = R * 0.870f;      // recessed dish

        const float angle = rotaryStartAngle
                          + sliderPos * (rotaryEndAngle - rotaryStartAngle);
        const float mid   = (rotaryStartAngle + rotaryEndAngle) * 0.5f;

        // Local frame: the pointer wing runs along +x.
        const float wingAngle = (angle - mid) - juce::MathConstants<float>::halfPi;
        const auto  toPanel   = juce::AffineTransform::rotation (wingAngle)
                                    .translated (centre.x, centre.y);

        const auto dir = light.unitDirection();

        auto circle = [] (juce::Point<float> c, float r)
        {
            return juce::Rectangle<float> (c.x - r, c.y - r, r * 2.0f, r * 2.0f);
        };

        auto outline = wingedOutline (R);
        outline.applyTransform (toPanel);

        // Contact shadow, kept on the panel.
        for (int i = 4; i >= 1; --i)
        {
            // dir is already in this renderer's frame; only the drop needs panelOffset.
            const auto o = light.panelOffset (0.0f, R * 0.020f) - dir * (R * 0.030f);
            juce::Path s (outline);
            s.applyTransform (juce::AffineTransform::translation (o.x, o.y));

            g.setColour (juce::Colours::black.withAlpha (0.055f));
            g.strokePath (s, juce::PathStrokeType ((float) i * R * 0.030f));
            g.fillPath (s);
        }

        // Body and wings: one flat moulded top, softly lit across the panel.
        {
            juce::ColourGradient top (plasticLit (0.12f),
                                      centre.x + dir.x * R * 1.2f, centre.y + dir.y * R * 1.2f,
                                      plasticDark (0.55f),
                                      centre.x - dir.x * R * 1.2f, centre.y - dir.y * R * 1.2f,
                                      false);
            top.addColour (0.45, plasticColour);
            g.setGradientFill (top);
            g.fillPath (outline);
            texturePlastic (g, outline, side);
        }

        // Rounded top edge: lit toward the light, darker on the far side.
        {
            juce::Graphics::ScopedSaveState clip (g);
            g.reduceClipRegion (outline, {});

            juce::ColourGradient edge (juce::Colours::white.withAlpha (0.30f * glossScale()),
                                       centre.x + dir.x * R * 1.3f, centre.y + dir.y * R * 1.3f,
                                       juce::Colours::black.withAlpha (light.shade (0.45f)),
                                       centre.x - dir.x * R * 1.3f, centre.y - dir.y * R * 1.3f,
                                       false);
            edge.addColour (0.42, juce::Colours::transparentBlack);
            edge.addColour (0.58, juce::Colours::transparentBlack);
            g.setGradientFill (edge);
            g.strokePath (outline, juce::PathStrokeType (juce::jmax (1.2f, R * 0.050f)));
        }

        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.strokePath (outline, juce::PathStrokeType (juce::jmax (0.7f, R * 0.010f)));

        // Recessed dish.
        {
            juce::Path dish;
            dish.addEllipse (circle (centre, dishR));

            juce::Graphics::ScopedSaveState clip (g);
            g.reduceClipRegion (dish, {});

            // Floor: a touch darker than the rim, gently lit the other way
            // round, as a shallow concave face is.
            juce::ColourGradient floor (plasticDark (0.20f),
                                        centre.x + dir.x * dishR, centre.y + dir.y * dishR,
                                        plasticDark (0.08f),
                                        centre.x - dir.x * dishR, centre.y - dir.y * dishR,
                                        false);
            g.setGradientFill (floor);
            g.fillEllipse (circle (centre, dishR));
            texturePlastic (g, circle (centre, dishR), side);

            // The rim shades the floor on the light side.
            for (int i = 0; i < 5; ++i)
            {
                const float off = R * (0.020f + 0.012f * (float) i);

                juce::Path shadow;
                shadow.addEllipse (circle (centre, dishR * 1.2f));
                shadow.addEllipse (circle (centre - dir * off, dishR));
                shadow.setUsingNonZeroWinding (false);

                g.setColour (juce::Colours::black.withAlpha (light.shade (0.09f)));
                g.fillPath (shadow);
            }

            // Wall: dark where it faces away from the light, lit opposite.
            juce::ColourGradient wall (juce::Colours::black.withAlpha (light.shade (0.40f)),
                                       centre.x + dir.x * dishR, centre.y + dir.y * dishR,
                                       juce::Colours::white.withAlpha (0.20f * glossScale()),
                                       centre.x - dir.x * dishR, centre.y - dir.y * dishR,
                                       false);
            wall.addColour (0.40, juce::Colours::transparentBlack);
            wall.addColour (0.62, juce::Colours::transparentBlack);
            g.setGradientFill (wall);
            g.drawEllipse (circle (centre, dishR - R * 0.012f), juce::jmax (1.0f, R * 0.026f));
        }

        // Index inlay along the pointer wing.
        {
            const float x0    = R * 0.97f;
            const float x1    = R * 1.46f;
            const float halfW = R * 0.030f;

            juce::Path inlay;
            inlay.addRoundedRectangle (x0, -halfW, x1 - x0, halfW * 2.0f, halfW * 0.6f);

            juce::Path groove (inlay);
            groove.applyTransform (toPanel);

            juce::Path line (inlay);
            line.applyTransform (toPanel);

            const auto o = -(dir * (R * 0.012f));
            groove.applyTransform (juce::AffineTransform::translation (o.x, o.y));

            g.setColour (juce::Colours::black.withAlpha (0.35f));
            g.fillPath (groove);

            g.setColour (getKnobIndicatorColour (plasticColour));
            g.fillPath (line);
        }
    }

private:
    /** Body circle plus two tapered wings along the local x axis, in one
        outline with soft fillets where the wings meet the body. */
    static juce::Path wingedOutline (float R)
    {
        const float rootX = R * 0.80f;   // where the wing edges start, inside the body
        const float rootW = R * 0.28f;   // half width at the root
        const float tipX  = R * 1.55f;
        const float tipW  = R * 0.175f;  // half width at the tip
        const float tipRound = R * 0.07f;
        const float fillet   = 0.11f;    // radians of body edge given to the fillet
        const float filletRun = R * 0.11f;

        // Wing edge y at a given x (upper edge, y > 0).
        auto edgeY = [=] (float px)
        {
            return rootW + (tipW - rootW) * (px - rootX) / (tipX - rootX);
        };

        // Where the upper edge leaves the body circle (solve by bisection).
        float lo = rootX, hi = R;
        for (int i = 0; i < 40; ++i)
        {
            const float m = 0.5f * (lo + hi);
            if (m * m + edgeY (m) * edgeY (m) < R * R) lo = m; else hi = m;
        }
        const float px = lo;
        const float py = edgeY (px);
        const float meet = std::atan2 (py, px);

        // Outline built for the +x wing; the -x wing is the same, rotated pi.
        juce::Path p;
        bool started = false;

        auto add = [&] (float ax, float ay)
        {
            if (! started) { p.startNewSubPath (ax, ay); started = true; }
            else           p.lineTo (ax, ay);
        };

        auto quad = [&] (juce::Point<float> c, juce::Point<float> e)
        {
            p.quadraticTo (c, e);
        };

        for (int wing = 0; wing < 2; ++wing)
        {
            const float rot = juce::MathConstants<float>::pi * (float) wing;
            const float cr = std::cos (rot), sr = std::sin (rot);
            auto T = [&] (float ax, float ay)
            {
                return juce::Point<float> (cr * ax - sr * ay, sr * ax + cr * ay);
            };

            // Lower edge of this wing (y < 0): body arc into fillet, out to tip.
            const float filletEndX = px + filletRun;
            const auto  a0 = T (R * std::cos (-meet - fillet), R * std::sin (-meet - fillet));
            if (! started) add (a0.x, a0.y); else p.lineTo (a0);
            quad (T (px, -py), T (filletEndX, -edgeY (filletEndX)));

            p.lineTo (T (tipX - tipRound, -edgeY (tipX - tipRound)));
            quad (T (tipX, -tipW), T (tipX, -tipW + tipRound));
            p.lineTo (T (tipX, tipW - tipRound));
            quad (T (tipX, tipW), T (tipX - tipRound, edgeY (tipX - tipRound)));

            // Upper edge back to the body.
            p.lineTo (T (filletEndX, edgeY (filletEndX)));
            quad (T (px, py), T (R * std::cos (meet + fillet), R * std::sin (meet + fillet)));

            // Body arc to the next wing.
            const float b0 = meet + fillet;
            const float b1 = juce::MathConstants<float>::pi - meet - fillet;
            const int steps = 48;
            for (int i = 1; i <= steps; ++i)
            {
                const float a = b0 + (b1 - b0) * (float) i / (float) steps;
                p.lineTo (T (R * std::cos (a), R * std::sin (a)));
            }
        }

        p.closeSubPath();
        return p;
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

    KnobFinish plasticFinish { KnobFinish::black };
    juce::Colour plasticColour { 0xff1c1c1c };
};

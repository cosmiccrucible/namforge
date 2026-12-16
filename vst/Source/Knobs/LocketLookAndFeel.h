#pragma once

#include <cmath>

#include <juce_gui_basics/juce_gui_basics.h>

#include "KnobColours.h"

/** Locket knob: a glossy black body with a pointer tab and a coloured cap.

    - a round, glossy black plastic body with one short tab on its edge, like
      the bail of a locket, blended in with small fillets,
    - a white pointer line inlaid along the tab,
    - a large raised cap in the plastic finish, with a lit lip toward the light
      and a soft shadow cast onto the black body.

    The palette colours the cap (default Modern Orange); the body is always the
    collection's Black plastic. The pointer sits on black, so it is always warm
    white. The outline turns with the value and points straight up at the
    middle of the range; every gradient is laid out in panel space, so the
    light stays on the panel.
*/
class LocketLookAndFeel : public KnobLookAndFeel
{
public:
    LocketLookAndFeel() = default;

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

        // The tab tip is the furthest point, so the body is sized from it.
        const float R    = side * 0.372f;   // body radius
        const float capR = R * 0.865f;      // coloured cap
        const float tipY = R * 1.23f;       // tab length from the centre

        const float angle = rotaryStartAngle
                          + sliderPos * (rotaryEndAngle - rotaryStartAngle);
        const float mid   = (rotaryStartAngle + rotaryEndAngle) * 0.5f;

        // Local frame: the tab points along -y (up at mid travel).
        const auto toPanel = juce::AffineTransform::rotation (angle - mid)
                                 .translated (centre.x, centre.y);

        const auto dir  = light.unitDirection();
        const auto body = getKnobFinishColour (KnobFinish::black);

        auto circle = [] (juce::Point<float> c, float r)
        {
            return juce::Rectangle<float> (c.x - r, c.y - r, r * 2.0f, r * 2.0f);
        };

        auto outline = tabbedOutline (R, tipY);
        outline.applyTransform (toPanel);

        // Contact shadow, kept on the panel.
        for (int i = 4; i >= 1; --i)
        {
            // dir is already in this renderer's frame; only the drop needs panelOffset.
            const auto o = light.panelOffset (0.0f, R * 0.022f) - dir * (R * 0.030f);
            juce::Path s (outline);
            s.applyTransform (juce::AffineTransform::translation (o.x, o.y));

            g.setColour (juce::Colours::black.withAlpha (0.055f));
            g.strokePath (s, juce::PathStrokeType ((float) i * R * 0.030f));
            g.fillPath (s);
        }

        // Glossy black body and tab.
        {
            juce::ColourGradient fill (body.interpolatedWith (juce::Colours::white, 0.12f),
                                       centre.x + dir.x * R, centre.y + dir.y * R,
                                       body.interpolatedWith (juce::Colours::black, light.shade (0.80f)),
                                       centre.x - dir.x * R, centre.y - dir.y * R,
                                       false);
            fill.addColour (0.5, body);
            g.setGradientFill (fill);
            g.fillPath (outline);
            texturePlastic (g, outline, side);
        }

        // Rounded glossy edge: a bright band toward the light, dark opposite.
        {
            juce::Graphics::ScopedSaveState clip (g);
            g.reduceClipRegion (outline, {});

            juce::ColourGradient edge (juce::Colours::white.withAlpha (0.40f),
                                       centre.x + dir.x * R * 1.1f, centre.y + dir.y * R * 1.1f,
                                       juce::Colours::black.withAlpha (light.shade (0.50f)),
                                       centre.x - dir.x * R * 1.1f, centre.y - dir.y * R * 1.1f,
                                       false);
            edge.addColour (0.38, juce::Colours::transparentBlack);
            edge.addColour (0.62, juce::Colours::transparentBlack);
            g.setGradientFill (edge);
            g.strokePath (outline, juce::PathStrokeType (juce::jmax (1.2f, R * 0.060f)));
        }

        g.setColour (juce::Colours::black.withAlpha (0.60f));
        g.strokePath (outline, juce::PathStrokeType (juce::jmax (0.7f, R * 0.010f)));

        // Pointer line inlaid along the tab.
        {
            const float halfW = R * 0.034f;
            const float y0    = tipY - R * 0.075f;   // near the tab tip
            const float y1    = capR + R * 0.01f;    // runs down to the cap

            juce::Path line;
            line.addRectangle (-halfW, -y0, halfW * 2.0f, y0 - y1);

            juce::Path groove (line);
            groove.applyTransform (toPanel);
            line.applyTransform (toPanel);

            const auto o = -(dir * (R * 0.012f));
            groove.applyTransform (juce::AffineTransform::translation (o.x, o.y));

            g.setColour (juce::Colours::black.withAlpha (0.55f));
            g.fillPath (groove);

            juce::ColourGradient ink (juce::Colour (0xfffff8e8),
                                      centre.x + dir.x * R, centre.y + dir.y * R,
                                      juce::Colour (0xfffff8e8).interpolatedWith (juce::Colours::black,
                                                                                  light.shade (0.30f)),
                                      centre.x - dir.x * R, centre.y - dir.y * R, false);
            g.setGradientFill (ink);
            g.fillPath (line);
        }

        // Cap shadow on the body, away from the light.
        {
            juce::Graphics::ScopedSaveState clip (g);
            g.reduceClipRegion (outline, {});

            for (int i = 0; i < 6; ++i)
            {
                const float grow = (float) i * R * 0.008f;
                g.setColour (juce::Colours::black.withAlpha (0.16f));
                g.fillEllipse (circle (centre - dir * (R * 0.030f), capR + grow));
            }
        }

        // Raised coloured cap: nearly flat, with a lit lip and a shaded lip.
        {
            juce::ColourGradient cap (plasticLit (0.06f),
                                      centre.x + dir.x * capR, centre.y + dir.y * capR,
                                      plasticDark (0.16f),
                                      centre.x - dir.x * capR, centre.y - dir.y * capR, false);
            cap.addColour (0.5, plasticColour);
            g.setGradientFill (cap);
            g.fillEllipse (circle (centre, capR));
            texturePlastic (g, circle (centre, capR), side);

            juce::Path capPath;
            capPath.addEllipse (circle (centre, capR));

            juce::Graphics::ScopedSaveState clip (g);
            g.reduceClipRegion (capPath, {});

            juce::ColourGradient lip (juce::Colours::white.withAlpha (0.45f * glossScale()),
                                      centre.x + dir.x * capR, centre.y + dir.y * capR,
                                      juce::Colours::black.withAlpha (light.shade (0.45f)),
                                      centre.x - dir.x * capR, centre.y - dir.y * capR, false);
            lip.addColour (0.36, juce::Colours::transparentBlack);
            lip.addColour (0.64, juce::Colours::transparentBlack);
            g.setGradientFill (lip);
            g.drawEllipse (circle (centre, capR - R * 0.030f), juce::jmax (1.2f, R * 0.060f));
        }

        g.setColour (juce::Colours::black.withAlpha (0.40f));
        g.drawEllipse (circle (centre, capR), juce::jmax (0.7f, R * 0.008f));
    }

private:
    /** Body circle plus one tab along local -y, in a single outline with
        small fillets where the tab meets the body and rounded tab corners. */
    static juce::Path tabbedOutline (float R, float tipY)
    {
        const float halfW     = R * 0.165f;
        const float corner    = R * 0.09f;
        const float filletArc = 0.12f;        // radians of body edge in the fillet
        const float filletRun = R * 0.10f;

        // Angle (screen, from +x) where the tab's right edge (x = +halfW)
        // meets the circle on the upper side.
        const float meetY = -std::sqrt (R * R - halfW * halfW);
        const float aRight = std::atan2 (meetY, halfW);                        // about -80 deg
        const float aLeft  = std::atan2 (meetY, -halfW);                       // about -100 deg

        juce::Path p;

        // Start just right of the tab on the body, go clockwise round the body
        // to just left of the tab.
        const float b0 = aRight + filletArc;
        const float b1 = aLeft - filletArc + juce::MathConstants<float>::twoPi;
        const int steps = 96;

        for (int i = 0; i <= steps; ++i)
        {
            const float a = b0 + (b1 - b0) * (float) i / (float) steps;
            const juce::Point<float> pt (R * std::cos (a), R * std::sin (a));

            if (i == 0) p.startNewSubPath (pt);
            else        p.lineTo (pt);
        }

        // Left fillet into the tab, up the left edge, rounded tip, down the right.
        p.quadraticTo ({ -halfW, meetY }, { -halfW, meetY - filletRun });
        p.lineTo (-halfW, -tipY + corner);
        p.quadraticTo ({ -halfW, -tipY }, { -halfW + corner, -tipY });
        p.lineTo (halfW - corner, -tipY);
        p.quadraticTo ({ halfW, -tipY }, { halfW, -tipY + corner });
        p.lineTo (halfW, meetY - filletRun);
        p.quadraticTo ({ halfW, meetY }, { R * std::cos (b0), R * std::sin (b0) });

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

    KnobFinish plasticFinish { KnobFinish::modernOrange };
    juce::Colour plasticColour { getKnobFinishColour (KnobFinish::modernOrange) };
};

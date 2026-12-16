#pragma once

#include <cmath>

#include <juce_gui_basics/juce_gui_basics.h>

#include "KnobColours.h"

/** Chicken-head pointer knob, drawn straight-on.

    Chicken Head Skirted (`ChickenHeadSkirtedLookAndFeel`) sets the same body
    on a round, softly domed skirt of the same plastic, a little smaller than
    the tail's reach, so the tail overhangs it and the pointer reaches out
    past it. The skirt stays on the panel with
    a lit edge, and the body shades it away from the light.
*/
class ChickenHeadLookAndFeel : public KnobLookAndFeel
{
public:
    explicit ChickenHeadLookAndFeel (bool withSkirt = false) : hasSkirt (withSkirt) {}

    void setPlasticColour (juce::Colour c) noexcept { plasticColour = c; }
    juce::Colour getPlasticColour() const noexcept  { return plasticColour; }
    void setPlasticFinish (KnobFinish f) noexcept   { plasticColour = getKnobFinishColour (f); }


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
        // Skirted: the skirt sits inside the reach of the tail (0.80 R), so
        // a little of the fatter half overhangs it and the pointer runs out
        // over the panel.
        const float R = side * 0.420f;
        const float skirtR = R * 0.70f;
        const auto angle = rotaryStartAngle
                         + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        if (hasSkirt)
            drawSkirt (g, centre, skirtR, R, side);

        auto makeBody = [&] (float yOffset)
        {
            juce::Path p;

            // Rounded tail.
            p.addEllipse (juce::Rectangle<float> (-0.80f * R, -0.38f * R + yOffset,
                                                  0.96f * R, 0.76f * R));

            // Tapered pointer with a blunt, rounded end.
            juce::Path pointer;
            pointer.startNewSubPath (0.02f * R, -0.32f * R + yOffset);
            pointer.lineTo (0.92f * R, -0.14f * R + yOffset);
            pointer.lineTo (1.035f * R, -0.10f * R + yOffset);
            pointer.quadraticTo (1.065f * R, yOffset, 1.035f * R, 0.10f * R + yOffset);
            pointer.lineTo (0.92f * R, 0.14f * R + yOffset);
            pointer.lineTo (0.02f * R, 0.32f * R + yOffset);
            pointer.closeSubPath();
            p.addPath (pointer);

            // Central hub.
            p.addEllipse (juce::Rectangle<float> (-0.40f * R, -0.40f * R + yOffset,
                                                  0.80f * R, 0.80f * R));
            return p;
        };

        // Contact shadow: the body silhouette offset down the panel. It is drawn
        // inside the body's rotated frame so it follows the pointer, but the
        // offset itself is taken in panel space so it stays under the knob.
        {
            juce::Graphics::ScopedSaveState rotated (g);
            g.addTransform (juce::AffineTransform::rotation (angle - juce::MathConstants<float>::halfPi)
                                .translated (centre.x, centre.y));

            auto shadow = makeBody (0.0f);
            const auto offset = light.panelOffset (0.0f, R * 0.050f);
            shadow.applyTransform (juce::AffineTransform::translation (offset.x, offset.y));

            for (int i = 3; i >= 1; --i)
            {
                g.setColour (juce::Colours::black.withAlpha (0.030f));
                g.fillPath (shadow);
            }

            // On the skirt the body needs a clearer cast shadow, thrown away
            // from the light, to stand off a surface of its own colour.
            if (hasSkirt)
            {
                const auto away = light.unitDirectionInRotatedSpace (angle - juce::MathConstants<float>::halfPi);

                for (int i = 0; i < 5; ++i)
                {
                    auto cast = makeBody (0.0f);
                    const float k = R * (0.020f + 0.012f * (float) i);
                    cast.applyTransform (juce::AffineTransform::translation (-away.x * k, -away.y * k));
                    g.setColour (juce::Colours::black.withAlpha (light.shade (0.09f)));
                    g.fillPath (cast);
                }
            }
        }

        // The body rotates with the control, so the light has to be brought
        // into the body's local frame. Without this the broad highlight travels
        // around with the knob instead of staying upper-left.
        const auto localLight = light.unitDirectionInRotatedSpace (angle - juce::MathConstants<float>::halfPi);

        {
            juce::Graphics::ScopedSaveState rotated (g);
            g.addTransform (juce::AffineTransform::rotation (angle - juce::MathConstants<float>::halfPi)
                                .translated (centre.x, centre.y));

            const auto body = makeBody (0.0f);

            // Outline of the silhouette only: the tail, pointer and hub are
            // separate overlapping shapes, so the stroke goes down first at
            // double width and the fill covers its inner half, hiding the
            // lines where the shapes overlap.
            g.setColour (juce::Colours::black.withAlpha (0.72f));
            g.strokePath (body, juce::PathStrokeType (juce::jmax (1.6f, R * 0.020f)));

            juce::ColourGradient fill (plasticLit (0.16f),
                                       localLight.x * R * 0.76f,
                                       localLight.y * R * 0.76f,
                                       plasticDark (0.78f),
                                       -localLight.x * R * 0.76f,
                                       -localLight.y * R * 0.76f,
                                       false);
            fill.addColour (0.55, plasticColour);
            g.setGradientFill (fill);
            g.fillPath (body);
            texturePlastic (g, body, side);

            // Satin gloss on the tail and pointer.
            juce::Graphics::ScopedSaveState clip (g);
            juce::Path clipPath;
            clipPath.addPath (body);
            g.reduceClipRegion (clipPath, {});

            juce::ColourGradient gloss (juce::Colours::white.withAlpha (0.15f * glossScale()),
                                        localLight.x * R * 0.62f,
                                        localLight.y * R * 0.62f,
                                        juce::Colours::transparentWhite,
                                        -localLight.x * R * 0.22f,
                                        -localLight.y * R * 0.22f,
                                        false);
            g.setGradientFill (gloss);
            g.fillPath (body);
        }

        // Raised hub.
        {
            juce::Graphics::ScopedSaveState rotated (g);
            g.addTransform (juce::AffineTransform::rotation (angle - juce::MathConstants<float>::halfPi)
                                .translated (centre.x, centre.y));

            const auto hub = juce::Rectangle<float> (-0.34f * R, -0.34f * R,
                                                     0.68f * R, 0.68f * R);

            g.setColour (juce::Colours::black.withAlpha (0.28f));
            g.fillEllipse (hub.translated (0.0f, R * 0.018f));

            juce::ColourGradient hubFill (plasticLit (0.10f),
                                          localLight.x * R * 0.27f,
                                          localLight.y * R * 0.27f,
                                          plasticDark (0.60f),
                                          -localLight.x * R * 0.27f,
                                          -localLight.y * R * 0.27f,
                                          false);
            hubFill.addColour (0.55, plasticColour);
            g.setGradientFill (hubFill);
            g.fillEllipse (hub);
            texturePlastic (g, hub, side);

            g.setColour (juce::Colours::black.withAlpha (0.55f));
            g.drawEllipse (hub, juce::jmax (0.6f, R * 0.007f));

            g.setColour (juce::Colours::white.withAlpha (0.10f));
            g.drawEllipse (hub.reduced (R * 0.055f), 0.8f);
        }

        // White index line near the pointer tip.
        {
            juce::Graphics::ScopedSaveState rotated (g);
            g.addTransform (juce::AffineTransform::rotation (angle - juce::MathConstants<float>::halfPi)
                                .translated (centre.x, centre.y));

            const float thickness = juce::jmax (1.8f, R * 0.045f);

            g.setColour (juce::Colours::black.withAlpha (0.30f));
            g.fillRoundedRectangle (juce::Rectangle<float> (0.76f * R,
                                                            -thickness * 0.5f + R * 0.018f,
                                                            0.23f * R, thickness),
                                    thickness * 0.5f);

            g.setColour (indicatorColour());
            g.fillRoundedRectangle (juce::Rectangle<float> (0.76f * R,
                                                            -thickness * 0.5f,
                                                            0.23f * R, thickness),
                                    thickness * 0.5f);
        }
    }

private:
    /** Round, softly domed skirt in panel space: contact shadow, a broad
        radial dome lit toward the light, a gentle falloff to the edge and the
        body's shade away from the light. */
    void drawSkirt (juce::Graphics& g, juce::Point<float> centre, float skirtR, float R, float side) const
    {
        const auto dir = light.unitDirection();

        auto circle = [&centre] (float r)
        {
            return juce::Rectangle<float> (centre.x - r, centre.y - r, r * 2.0f, r * 2.0f);
        };

        for (int i = 4; i >= 1; --i)
        {
            const float grow = (float) i * skirtR * 0.018f;
            g.setColour (juce::Colours::black.withAlpha (0.05f));
            g.fillEllipse (light.panelRect (circle (skirtR + grow), skirtR * 0.010f, skirtR * 0.028f));
        }

        juce::Path disc;
        disc.addEllipse (circle (skirtR));

        // Dome: a broad radial gradient whose hotspot sits toward the light.
        {
            const auto hot = centre + dir * (skirtR * 0.42f);
            juce::ColourGradient dome (plasticLit (0.20f), hot.x, hot.y,
                                       plasticDark (0.60f), hot.x + skirtR * 1.45f, hot.y, true);
            dome.addColour (0.30, plasticLit (0.07f));
            dome.addColour (0.58, plasticColour);
            dome.addColour (0.82, plasticDark (0.30f));
            g.setGradientFill (dome);
            g.fillPath (disc);
            texturePlastic (g, disc, side);
        }

        juce::Graphics::ScopedSaveState clip (g);
        g.reduceClipRegion (disc, {});

        // Gentle falloff toward the rim, all round: the dome curves away.
        {
            juce::ColourGradient falloff (juce::Colours::transparentBlack, centre.x, centre.y,
                                          juce::Colours::black.withAlpha (light.shade (0.30f)),
                                          centre.x + skirtR, centre.y, true);
            falloff.addColour (0.62, juce::Colours::transparentBlack);
            g.setGradientFill (falloff);
            g.fillPath (disc);
        }

        // A soft sheen on the lit shoulder instead of a hard edge band.
        {
            const auto s = centre + dir * (skirtR * 0.62f);
            juce::ColourGradient sheen (juce::Colours::white.withAlpha (0.10f * glossScale()), s.x, s.y,
                                        juce::Colours::transparentWhite, s.x + skirtR * 0.45f, s.y, true);
            g.setGradientFill (sheen);
            g.fillPath (disc);
        }

        // A soft shade round the hub, away from the light: the body stands on
        // the skirt. (The body's own silhouette shadow follows it as it turns.)
        for (int i = 0; i < 4; ++i)
        {
            const auto o = -(dir * (R * (0.03f + 0.02f * (float) i)));
            g.setColour (juce::Colours::black.withAlpha (light.shade (0.07f)));
            g.fillEllipse (circle (R * 0.42f).translated (o.x, o.y));
        }

        g.setColour (juce::Colours::black.withAlpha (0.25f));
        g.drawEllipse (circle (skirtR), juce::jmax (0.6f, skirtR * 0.006f));
    }

    juce::Colour plasticLit (float t) const { return plasticColour.interpolatedWith (juce::Colours::white, t); }
    juce::Colour plasticDark (float t) const { return plasticColour.interpolatedWith (juce::Colours::black, light.shade (t)); }
    juce::Colour indicatorColour() const { return getKnobIndicatorColour (plasticColour); }
    float glossScale() const
    {
        return juce::jmap (plasticColour.getPerceivedBrightness(), 0.12f, 0.90f, 1.00f, 0.45f);
    }

    bool hasSkirt;
    juce::Colour plasticColour { 0xff202020 };
};

/** Chicken Head Skirted: the chicken-head body on a round flat skirt. */
class ChickenHeadSkirtedLookAndFeel : public ChickenHeadLookAndFeel
{
public:
    ChickenHeadSkirtedLookAndFeel() : ChickenHeadLookAndFeel (true) {}
};

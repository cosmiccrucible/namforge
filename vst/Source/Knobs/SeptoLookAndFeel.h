#pragma once

#include <cmath>

#include <juce_gui_basics/juce_gui_basics.h>

#include "KnobColours.h"

/** Septo knobs: a glossy plastic body with seven rounded lobes.

    - a seven-lobed body: steep lobed flanks around a softly domed lobed top
      with a bright gloss line along the top edge,
    - an inlaid straight pointer bar running from one lobe crest toward the
      centre,
    - Septo Skirted adds a round flat skirt of the same plastic around the
      body; Septo is the lobed body alone, filling the knob.

    The plastic palette colours the body and the skirt (default Black). The
    pointer follows the collection rule: warm white, or near black on White and
    Cream.

    The lobes turn with the value; every highlight, shadow and gradient comes
    from the KnobLight and stays on the panel.
*/
class SeptoKnobLookAndFeel : public KnobLookAndFeel
{
public:
    explicit SeptoKnobLookAndFeel (bool withSkirt) : hasSkirt (withSkirt) {}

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
        const float outerR = side * 0.45f;                       // skirt, or the lobe crests
        const float bodyR  = hasSkirt ? outerR * 0.90f : outerR; // lobe crest radius
        const float topK   = 0.86f;                              // top face scale of the body

        const float angle = rotaryStartAngle
                          + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        // A lobe crest sits under the pointer. Screen angle of the pointer:
        const float crest = angle - juce::MathConstants<float>::halfPi;

        const auto dir = light.unitDirection();

        auto circle = [&centre] (float r)
        {
            return juce::Rectangle<float> (centre.x - r, centre.y - r, r * 2.0f, r * 2.0f);
        };

        const auto body = lobedPath (centre, bodyR, crest);
        const auto top  = lobedPath (centre, bodyR * topK, crest);

        // Contact shadow.
        {
            const auto o = light.panelOffset (0.0f, outerR * 0.030f) - dir * (outerR * 0.020f);

            for (int i = 4; i >= 1; --i)
            {
                g.setColour (juce::Colours::black.withAlpha (0.05f));

                if (hasSkirt)
                {
                    g.fillEllipse (circle (outerR + (float) i * outerR * 0.018f).translated (o.x, o.y));
                }
                else
                {
                    juce::Path s (body);
                    s.applyTransform (juce::AffineTransform::translation (o.x, o.y));
                    g.strokePath (s, juce::PathStrokeType ((float) i * outerR * 0.030f));
                    g.fillPath (s);
                }
            }
        }

        // Skirt: a flat disc with a rounded, lit edge.
        if (hasSkirt)
        {
            juce::ColourGradient skirt (plasticLit (0.10f),
                                        centre.x + dir.x * outerR, centre.y + dir.y * outerR,
                                        plasticDark (0.55f),
                                        centre.x - dir.x * outerR, centre.y - dir.y * outerR, false);
            skirt.addColour (0.5, plasticDark (0.08f));
            g.setGradientFill (skirt);
            g.fillEllipse (circle (outerR));
            texturePlastic (g, circle (outerR), side);

            juce::Path disc;
            disc.addEllipse (circle (outerR));

            juce::Graphics::ScopedSaveState clip (g);
            g.reduceClipRegion (disc, {});

            juce::ColourGradient edge (juce::Colours::white.withAlpha (0.30f * glossScale()),
                                       centre.x + dir.x * outerR, centre.y + dir.y * outerR,
                                       juce::Colours::black.withAlpha (light.shade (0.45f)),
                                       centre.x - dir.x * outerR, centre.y - dir.y * outerR, false);
            edge.addColour (0.38, juce::Colours::transparentBlack);
            edge.addColour (0.62, juce::Colours::transparentBlack);
            g.setGradientFill (edge);
            g.drawEllipse (circle (outerR - outerR * 0.025f), juce::jmax (1.2f, outerR * 0.050f));

            // The body shades the skirt away from the light.
            for (int i = 0; i < 5; ++i)
            {
                juce::Path s (body);
                const auto o = -(dir * (outerR * (0.020f + 0.010f * (float) i)));
                s.applyTransform (juce::AffineTransform::translation (o.x, o.y));
                g.setColour (juce::Colours::black.withAlpha (light.shade (0.12f)));
                g.fillPath (s);
            }
        }

        if (hasSkirt)
        {
            g.setColour (juce::Colours::black.withAlpha (0.45f));
            g.drawEllipse (circle (outerR), juce::jmax (0.7f, outerR * 0.008f));
        }

        // Flanks: the steep lobed wall, strongly lit on one side only.
        {
            juce::ColourGradient flank (plasticLit (0.22f),
                                        centre.x + dir.x * bodyR, centre.y + dir.y * bodyR,
                                        plasticDark (0.85f),
                                        centre.x - dir.x * bodyR, centre.y - dir.y * bodyR, false);
            flank.addColour (0.5, plasticDark (0.30f));
            g.setGradientFill (flank);
            g.fillPath (body);
        }

        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.strokePath (body, juce::PathStrokeType (juce::jmax (0.7f, bodyR * 0.010f)));

        // Top face: a gentle dome, lit toward the light.
        {
            const auto hot = centre + dir * (bodyR * 0.40f);
            juce::ColourGradient face (plasticLit (0.10f), hot.x, hot.y,
                                       plasticDark (0.40f), hot.x + bodyR * 1.30f, hot.y, true);
            face.addColour (0.45, plasticColour);
            g.setGradientFill (face);
            g.fillPath (top);
        }

        texturePlastic (g, body, side);

        {
            juce::Graphics::ScopedSaveState clip (g);
            g.reduceClipRegion (top, {});

            // Gloss: a soft specular patch on the lit side of the dome.
            const auto spot = centre + dir * (bodyR * 0.48f);
            juce::ColourGradient gloss (juce::Colours::white.withAlpha (0.13f * glossScale()),
                                        spot.x, spot.y,
                                        juce::Colours::transparentWhite,
                                        spot.x + bodyR * 0.38f, spot.y, true);
            g.setGradientFill (gloss);
            g.fillPath (top);
        }

        // Gloss line along the top edge: bright toward the light.
        {
            juce::ColourGradient lip (juce::Colours::white.withAlpha (0.55f * glossScale()),
                                      centre.x + dir.x * bodyR, centre.y + dir.y * bodyR,
                                      juce::Colours::white.withAlpha (0.10f * glossScale()),
                                      centre.x - dir.x * bodyR, centre.y - dir.y * bodyR, false);
            g.setGradientFill (lip);
            g.strokePath (top, juce::PathStrokeType (juce::jmax (0.9f, bodyR * 0.016f)));
        }

        // Pointer bar: an inlay from the crest toward the centre.
        {
            const float halfW    = bodyR * 0.042f;
            const float outerEnd = bodyR * topK * 0.90f;
            const float innerEnd = bodyR * 0.02f;

            juce::Path bar;
            bar.addRectangle (centre.x - halfW, centre.y - outerEnd, halfW * 2.0f, outerEnd - innerEnd);
            bar.applyTransform (juce::AffineTransform::rotation (angle, centre.x, centre.y));

            {
                juce::Path seat (bar);
                seat.applyTransform (juce::AffineTransform::translation (-dir.x * bodyR * 0.012f,
                                                                         -dir.y * bodyR * 0.012f));
                g.setColour (juce::Colours::black.withAlpha (0.45f));
                g.fillPath (seat);
            }

            const auto ink = getKnobIndicatorColour (plasticColour);
            juce::ColourGradient fill (ink.interpolatedWith (juce::Colours::white, 0.10f),
                                       centre.x + dir.x * bodyR, centre.y + dir.y * bodyR,
                                       ink.interpolatedWith (juce::Colours::black, light.shade (0.25f)),
                                       centre.x - dir.x * bodyR, centre.y - dir.y * bodyR, false);
            g.setGradientFill (fill);
            g.fillPath (bar);

            g.setColour (juce::Colours::black.withAlpha (0.30f));
            g.strokePath (bar, juce::PathStrokeType (juce::jmax (0.6f, bodyR * 0.006f)));
        }
    }

private:
    static constexpr int kLobes = 7;

    /** Seven rounded lobes; crest 0 at `crestAngle` (screen angle). */
    static juce::Path lobedPath (juce::Point<float> c, float crestR, float crestAngle)
    {
        constexpr int steps = 420;
        constexpr float depth = 0.110f;   // valley depth as a fraction of the crest radius

        juce::Path p;

        for (int i = 0; i <= steps; ++i)
        {
            const float a = juce::MathConstants<float>::twoPi * (float) i / (float) steps;
            const float u = std::cos ((float) kLobes * (a - crestAngle));
            // Rounded crests and broad, gently curved valleys.
            const float r = crestR * (1.0f - depth * 0.5f * (1.0f - u));
            const juce::Point<float> pt (c.x + std::cos (a) * r, c.y + std::sin (a) * r);

            if (i == 0) p.startNewSubPath (pt);
            else        p.lineTo (pt);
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

    bool hasSkirt;
    KnobFinish plasticFinish { KnobFinish::black };
    juce::Colour plasticColour { getKnobFinishColour (KnobFinish::black) };
};

/** Septo: the seven-lobed body alone. */
class SeptoLookAndFeel : public SeptoKnobLookAndFeel
{
public:
    SeptoLookAndFeel() : SeptoKnobLookAndFeel (false) {}
};

/** Septo Skirted: the seven-lobed body on a round flat skirt. */
class SeptoSkirtedLookAndFeel : public SeptoKnobLookAndFeel
{
public:
    SeptoSkirtedLookAndFeel() : SeptoKnobLookAndFeel (true) {}
};

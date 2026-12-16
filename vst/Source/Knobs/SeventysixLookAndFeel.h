#pragma once

#include <cmath>

#include <juce_gui_basics/juce_gui_basics.h>

#include "KnobColours.h"

/** Seventysix knobs: a brushed metal centre held in a plastic casing.

    - a flat brushed metal insert with one small spherical dimple near its
      edge as the pointer,
    - a plastic ring round the insert, with a lit lip toward the light,
    - Seventysix Skirted puts the ring on a wide sloped plastic skirt with an
      inlaid pointer line, lined up with the dimple; Seventysix is the ring
      and insert alone, filling the knob.

    Two palettes: the plastic palette colours the casing and skirt (default
    Black), the metal finish colours the insert (default aluminium). The
    pointer line follows the collection rule: warm white, or near black on
    White and Cream.

    Only the pointer line and the dimple move with the value; every highlight,
    shadow and gradient comes from the KnobLight and stays on the panel.
*/
class SeventysixKnobLookAndFeel : public KnobLookAndFeel
{
public:
    explicit SeventysixKnobLookAndFeel (bool withSkirt) : hasSkirt (withSkirt) {}

    void setPlasticColour (juce::Colour c) noexcept { plasticColour = c; }
    juce::Colour getPlasticColour() const noexcept  { return plasticColour; }

    void setPlasticFinish (KnobFinish f) noexcept
    {
        plasticFinish = f;
        plasticColour = getKnobFinishColour (f);
    }

    KnobFinish getPlasticFinish() const noexcept { return plasticFinish; }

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

        // Skirted: skirt, ring and insert as on the reference (0.71 / 0.665).
        // Plain: the ring is the whole knob and the insert fills 0.88 of it.
        const float outerR = hasSkirt ? side * 0.45f : side * 0.44f;
        const float ringR  = hasSkirt ? outerR * 0.71f : outerR;
        const float metalR = hasSkirt ? outerR * 0.665f : outerR * 0.88f;

        const float angle = rotaryStartAngle
                          + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        const auto dir = light.unitDirection();

        auto circle = [&centre] (float r)
        {
            return juce::Rectangle<float> (centre.x - r, centre.y - r, r * 2.0f, r * 2.0f);
        };

        // Contact shadow.
        for (int i = 4; i >= 1; --i)
        {
            const float grow = (float) i * outerR * 0.018f;
            g.setColour (juce::Colours::black.withAlpha (0.05f));
            g.fillEllipse (light.panelRect (circle (outerR + grow), outerR * 0.010f, outerR * 0.028f));
        }

        if (hasSkirt)
            drawSkirt (g, centre, outerR, ringR, angle, dir, side);

        drawRing (g, centre, ringR, metalR, dir, side);
        drawInsert (g, centre, metalR, angle, dir);
    }

private:
    void drawSkirt (juce::Graphics& g, juce::Point<float> centre,
                    float outerR, float ringR, float angle,
                    juce::Point<float> dir, float side) const
    {
        auto circle = [&centre] (float r)
        {
            return juce::Rectangle<float> (centre.x - r, centre.y - r, r * 2.0f, r * 2.0f);
        };

        juce::Path disc;
        disc.addEllipse (circle (outerR));

        // A shallow cone: broad and soft, lighter toward the light.
        {
            juce::ColourGradient skirt (plasticLit (0.20f),
                                        centre.x + dir.x * outerR, centre.y + dir.y * outerR,
                                        plasticDark (0.45f),
                                        centre.x - dir.x * outerR, centre.y - dir.y * outerR, false);
            skirt.addColour (0.30, plasticLit (0.07f));
            skirt.addColour (0.60, plasticDark (0.12f));
            g.setGradientFill (skirt);
            g.fillPath (disc);
            texturePlastic (g, disc, side);
        }

        juce::Graphics::ScopedSaveState clip (g);
        g.reduceClipRegion (disc, {});

        // The slope darkens toward its foot at the ring.
        {
            juce::ColourGradient foot (juce::Colours::black.withAlpha (light.shade (0.30f)),
                                       centre.x, centre.y,
                                       juce::Colours::transparentBlack,
                                       centre.x + outerR, centre.y, true);
            foot.addColour (ringR / outerR, juce::Colours::black.withAlpha (light.shade (0.22f)));
            foot.addColour (juce::jmin (0.98, ringR / outerR + 0.22), juce::Colours::transparentBlack);
            g.setGradientFill (foot);
            g.fillPath (disc);
        }

        // Rounded outer edge: lit toward the light, shaded opposite.
        {
            juce::ColourGradient edge (juce::Colours::white.withAlpha (0.30f * glossScale()),
                                       centre.x + dir.x * outerR, centre.y + dir.y * outerR,
                                       juce::Colours::black.withAlpha (light.shade (0.40f)),
                                       centre.x - dir.x * outerR, centre.y - dir.y * outerR, false);
            edge.addColour (0.38, juce::Colours::transparentBlack);
            edge.addColour (0.62, juce::Colours::transparentBlack);
            g.setGradientFill (edge);
            g.drawEllipse (circle (outerR - outerR * 0.022f), juce::jmax (1.2f, outerR * 0.044f));
        }

        // The raised ring casts a soft shadow onto the skirt, away from the light.
        for (int i = 0; i < 5; ++i)
        {
            const auto o = -(dir * (outerR * (0.012f + 0.009f * (float) i)));
            g.setColour (juce::Colours::black.withAlpha (light.shade (0.10f)));
            g.fillEllipse (circle (ringR + outerR * 0.006f * (float) i).translated (o.x, o.y));
        }

        // Pointer line inlaid in the skirt, from near its edge to the ring.
        {
            const float halfW    = outerR * 0.048f;
            const float outerEnd = outerR * 0.975f;
            const float innerEnd = ringR + outerR * 0.02f;

            juce::Path line;
            line.addRectangle (centre.x - halfW, centre.y - outerEnd, halfW * 2.0f, outerEnd - innerEnd);
            line.applyTransform (juce::AffineTransform::rotation (angle, centre.x, centre.y));

            {
                juce::Path seat (line);
                seat.applyTransform (juce::AffineTransform::translation (-dir.x * outerR * 0.010f,
                                                                         -dir.y * outerR * 0.010f));
                g.setColour (juce::Colours::black.withAlpha (0.45f));
                g.fillPath (seat);
            }

            const auto ink = getKnobIndicatorColour (plasticColour);
            juce::ColourGradient fill (ink.interpolatedWith (juce::Colours::white, 0.10f),
                                       centre.x + dir.x * outerR, centre.y + dir.y * outerR,
                                       ink.interpolatedWith (juce::Colours::black, light.shade (0.22f)),
                                       centre.x - dir.x * outerR, centre.y - dir.y * outerR, false);
            g.setGradientFill (fill);
            g.fillPath (line);
        }

        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.drawEllipse (circle (outerR), juce::jmax (0.7f, outerR * 0.008f));
    }

    void drawRing (juce::Graphics& g, juce::Point<float> centre,
                   float ringR, float metalR, juce::Point<float> dir, float side) const
    {
        auto circle = [&centre] (float r)
        {
            return juce::Rectangle<float> (centre.x - r, centre.y - r, r * 2.0f, r * 2.0f);
        };

        juce::Path ring;
        ring.addEllipse (circle (ringR));

        {
            juce::ColourGradient body (plasticLit (0.14f),
                                       centre.x + dir.x * ringR, centre.y + dir.y * ringR,
                                       plasticDark (0.50f),
                                       centre.x - dir.x * ringR, centre.y - dir.y * ringR, false);
            body.addColour (0.5, plasticDark (0.10f));
            g.setGradientFill (body);
            g.fillPath (ring);
            texturePlastic (g, ring, side);
        }

        // Lip of the ring: a bright arc toward the light, shaded opposite.
        {
            juce::Graphics::ScopedSaveState clip (g);
            g.reduceClipRegion (ring, {});

            const float band = ringR - metalR;

            juce::ColourGradient lip (juce::Colours::white.withAlpha (0.42f * glossScale()),
                                      centre.x + dir.x * ringR, centre.y + dir.y * ringR,
                                      juce::Colours::black.withAlpha (light.shade (0.45f)),
                                      centre.x - dir.x * ringR, centre.y - dir.y * ringR, false);
            lip.addColour (0.36, juce::Colours::transparentBlack);
            lip.addColour (0.64, juce::Colours::transparentBlack);
            g.setGradientFill (lip);
            g.drawEllipse (circle (ringR - band * 0.40f), juce::jmax (1.0f, band * 0.55f));
        }

        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.drawEllipse (circle (ringR), juce::jmax (0.7f, ringR * 0.010f));

        // Seat of the insert: a dark gap, wider away from the light.
        g.setColour (juce::Colours::black.withAlpha (0.80f));
        g.fillEllipse (circle (metalR + ringR * 0.012f));
        g.setColour (juce::Colours::black.withAlpha (light.shade (0.40f)));
        g.fillEllipse (circle (metalR + ringR * 0.010f).translated (-dir.x * ringR * 0.012f,
                                                                     -dir.y * ringR * 0.012f));
    }

    void drawInsert (juce::Graphics& g, juce::Point<float> centre,
                     float R, float angle, juce::Point<float> dir) const
    {
        auto circle = [&centre] (float r)
        {
            return juce::Rectangle<float> (centre.x - r, centre.y - r, r * 2.0f, r * 2.0f);
        };

        juce::Path disc;
        disc.addEllipse (circle (R));

        // Flat metal face.
        {
            juce::ColourGradient face (metalLight (0.26f),
                                       centre.x + dir.x * R * 0.70f, centre.y + dir.y * R * 0.70f,
                                       metalDark (0.30f),
                                       centre.x - dir.x * R * 0.70f, centre.y - dir.y * R * 0.70f,
                                       false);
            face.addColour (0.28, metalLight (0.10f));
            face.addColour (0.55, metalColour);
            face.addColour (0.82, metalDark (0.12f));
            g.setGradientFill (face);
            g.fillPath (disc);
        }

        {
            juce::Graphics::ScopedSaveState clip (g);
            g.reduceClipRegion (disc, {});

            // Brushed grain: fine rings and a lit sheen along the light axis.
            const int rings = juce::jlimit (30, 150, (int) (R * 0.55f));

            for (int i = 1; i <= rings; ++i)
            {
                const float t  = (float) i / (float) rings;
                const float rr = R * (0.035f + 0.950f * t);
                g.setColour ((i & 1 ? juce::Colours::white : juce::Colours::black).withAlpha (0.016f));
                g.drawEllipse (circle (rr), 0.7f);
            }

            for (int i = 0; i < 120; ++i)
            {
                const float a   = juce::MathConstants<float>::twoPi * (float) i / 120.0f;
                const float lit = light.key (a);
                g.setColour (juce::Colours::white.withAlpha (
                    light.metalHighlight (0.008f + 0.030f * std::pow (lit, 4.0f))));
                g.drawLine (centre.x + std::cos (a) * R * 0.05f, centre.y + std::sin (a) * R * 0.05f,
                            centre.x + std::cos (a) * R * 0.98f, centre.y + std::sin (a) * R * 0.98f,
                            juce::jmax (0.55f, R * 0.0026f));
            }

            // Sharp lathe edge: a thin lit chamfer toward the light.
            juce::ColourGradient edge (juce::Colours::white.withAlpha (light.metalHighlight (0.55f)),
                                       centre.x + dir.x * R, centre.y + dir.y * R,
                                       juce::Colours::black.withAlpha (light.metalDark (0.40f)),
                                       centre.x - dir.x * R, centre.y - dir.y * R, false);
            edge.addColour (0.40, juce::Colours::transparentBlack);
            edge.addColour (0.60, juce::Colours::transparentBlack);
            g.setGradientFill (edge);
            g.drawEllipse (circle (R - R * 0.015f), juce::jmax (0.9f, R * 0.030f));
        }

        // Dimple pointer, near the edge of the insert.
        {
            const float ringPos = hasSkirt ? 0.77f : 0.80f;
            const float dr      = R * (hasSkirt ? 0.130f : 0.110f);
            const auto  c       = centre.getPointOnCircumference (R * ringPos, angle);
            const bool  darkMetal = metalColour.getPerceivedBrightness() < 0.35f;
            const auto  dimple  = juce::Rectangle<float> (dr * 2.0f, dr * 2.0f).withCentre (c);

            juce::Path hole;
            hole.addEllipse (dimple);

            juce::Graphics::ScopedSaveState clip (g);
            g.reduceClipRegion (hole, {});

            // Floor: shaded on the light side, lit toward the far wall.
            juce::ColourGradient floor (metalDark (darkMetal ? 0.75f : 0.60f),
                                        c.x + dir.x * dr, c.y + dir.y * dr,
                                        metalLight (darkMetal ? 0.30f : 0.15f),
                                        c.x - dir.x * dr, c.y - dir.y * dr, false);
            floor.addColour (0.55, metalColour.interpolatedWith (juce::Colours::black,
                                                                 light.metalDark (darkMetal ? 0.40f : 0.25f)));
            g.setGradientFill (floor);
            g.fillPath (hole);

            // The near rim shades the floor.
            for (int i = 0; i < 4; ++i)
            {
                const float off = dr * (0.10f + 0.07f * (float) i);
                juce::Path shadow;
                shadow.addEllipse (dimple.expanded (dr));
                shadow.addEllipse (dimple.translated (-dir.x * off, -dir.y * off));
                shadow.setUsingNonZeroWinding (false);
                g.setColour (juce::Colours::black.withAlpha (light.shade (0.14f)));
                g.fillPath (shadow);
            }

            // Bright lip on the far wall.
            juce::ColourGradient lip (juce::Colours::transparentWhite,
                                      c.x + dir.x * dr * 0.2f, c.y + dir.y * dr * 0.2f,
                                      juce::Colours::white.withAlpha (light.metalHighlight (0.65f)),
                                      c.x - dir.x * dr, c.y - dir.y * dr, false);
            lip.addColour (0.70, juce::Colours::transparentWhite);
            g.setGradientFill (lip);
            g.drawEllipse (dimple.reduced (dr * 0.06f), juce::jmax (1.0f, dr * 0.14f));

            g.setColour (juce::Colours::black.withAlpha (0.40f));
            g.drawEllipse (dimple, juce::jmax (0.6f, dr * 0.05f));
        }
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

    juce::Colour metalLight (float t) const
    {
        return metalColour.interpolatedWith (juce::Colours::white, light.metalHighlight (t));
    }

    juce::Colour metalDark (float t) const
    {
        return metalColour.interpolatedWith (juce::Colours::black, light.metalDark (t));
    }

    bool hasSkirt;
    KnobFinish plasticFinish { KnobFinish::black };
    juce::Colour plasticColour { getKnobFinishColour (KnobFinish::black) };
    KnobMetalFinish metalFinish { KnobMetalFinish::aluminium };
    juce::Colour metalColour { getKnobMetalColour (KnobMetalFinish::aluminium) };
};

/** Seventysix: the plastic ring and metal insert alone. */
class SeventysixLookAndFeel : public SeventysixKnobLookAndFeel
{
public:
    SeventysixLookAndFeel() : SeventysixKnobLookAndFeel (false) {}
};

/** Seventysix Skirted: the ring and insert on a sloped plastic skirt with a
    pointer line. */
class SeventysixSkirtedLookAndFeel : public SeventysixKnobLookAndFeel
{
public:
    SeventysixSkirtedLookAndFeel() : SeventysixKnobLookAndFeel (true) {}
};

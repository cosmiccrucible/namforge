#pragma once

#include <cmath>

#include <juce_gui_basics/juce_gui_basics.h>

#include "KnobColours.h"

/** Cap top shape: `ridged` (grip ridges either side of a shallow dish) or
    `classic` (mixing-desk mountain-valley: crests near both ends, the value
    line in the central valley). */
enum class FaderProfile
{
    ridged,
    classic,
    crest,     ///< the inverse of classic: the value line on a central crest
    round,     ///< a domed disc with the value line across it
    dimple,    ///< a disc with a large concave dimple inside a thin rim
    bevel      ///< a wide, short block: flat face, chamfered edges, line across
};

/** Fader: a plastic or metal cap riding in a recessed slot, for
    LinearVertical and LinearHorizontal sliders.

    Six models: Fader (ridged plastic), Fader Metal (ridged metal), Classic
    Fader (mountain-valley plastic), Classic Fader Metal, Crest Fader (central
    crest plastic) and Crest Fader Metal, plus LED Fader: the crest cap in
    black plastic with an LED strip in place of the line, coloured by the
    plastic palette. Round Fader, Round Fader Metal and Round Fader LED put a
    domed disc cap on the same track, and Dimple Fader, Dimple Fader Metal
    and Dimple Fader LED a disc with a large concave dimple (the LED version
    lights a ring round it). Bevel Fader, Bevel Fader Metal and Bevel Fader
    LED are a wide, short block with a flat face and chamfered edges. Each block-cap model also has a Slim
    version (`setSlim`): a narrower, shorter cap on the same track. A metal cap takes
    the metal palette (`setMetalFinish`, HISE `knobMetal`; default aluminium),
    brushing along the travel and the metal pointer rule; a plastic cap the
    plastic palette and grain. The track is the same for all four.

    The cap is a rounded block with a shallow concave top, cross ridges for
    grip and an inked centre line that reads the value (pointer rule: warm
    white on dark plastics, charcoal on White and Cream). It takes the plastic
    palette (`setPlasticFinish`, HISE `knobFinish`; default Black) and the
    plastic grain. The track is a dark slot with a lit lip on the side away
    from the light, plus a scale of eleven ticks either side (major at the
    ends and the middle). Lighting is the collection's fixed upper-left light,
    the same for both orientations.

    getSliderThumbRadius returns half the cap length, so JUCE maps the value
    range onto the travel the cap centre actually covers. Other slider styles
    fall back to LookAndFeel_V4.
*/
class FaderLookAndFeel : public KnobLookAndFeel
{
public:
    explicit FaderLookAndFeel (FaderProfile profileToUse = FaderProfile::ridged,
                               bool metalCap = false,
                               bool ledStrip = false) noexcept
        : profile (profileToUse), metal (metalCap && ! ledStrip), led (ledStrip)
    {
        if (led)
            setPlasticFinish (KnobFinish::white);
    }

    /** Slim cap (the "Slim ..." models): a smaller cap against the track
        length, for block caps (length 11.2 % of the track) and round and
        dimple caps (diameter 9 % of the track). */
    void setSlim (bool shouldBeSlim) noexcept { slim = shouldBeSlim; }
    bool isSlim() const noexcept               { return slim; }

    /** LED Fader: true when the centre strip is an LED (the body is then
        fixed black plastic and the palette colours the LED). */
    bool hasLedStrip() const noexcept { return led; }

    void setLedColour (juce::Colour c) noexcept { ledColour = c; }
    juce::Colour getLedColour() const noexcept  { return ledColour; }

    void setMetalColour (juce::Colour c) noexcept { metalColour = c; }
    juce::Colour getMetalColour() const noexcept  { return metalColour; }

    void setMetalFinish (KnobMetalFinish f) noexcept
    {
        metalFinish = f;
        metalColour = getKnobMetalColour (f);
    }

    KnobMetalFinish getMetalFinish() const noexcept { return metalFinish; }
    FaderProfile getProfile() const noexcept         { return profile; }
    bool hasMetalCap() const noexcept                { return metal; }

    void setPlasticColour (juce::Colour c) noexcept { plasticColour = c; }
    juce::Colour getPlasticColour() const noexcept  { return plasticColour; }

    /** The plastic palette: the cap colour, or on the LED Fader the LED
        colour (Black lights warm white, as on Encoder). */
    void setPlasticFinish (KnobFinish f) noexcept
    {
        if (led)
            ledColour = (f == KnobFinish::black) ? juce::Colour (0xfffff8e8)
                                                 : getKnobFinishColour (f);
        else
            plasticColour = getKnobFinishColour (f);
    }

    /** Draws the scale ticks beside the slot (default on). */
    void setShowTicks (bool shouldShow) noexcept { showTicks = shouldShow; }

    int getSliderThumbRadius (juce::Slider& slider) override
    {
        if (! isFaderStyle (slider.getSliderStyle()))
            return juce::LookAndFeel_V4::getSliderThumbRadius (slider);

        // The travel is always the regular cap's, so a Slim fader keeps the
        // regular track length and value positions; only its cap is smaller.
        const auto geo = geometryFor (slider.getLocalBounds().toFloat(), isVertical (slider.getSliderStyle()), true);
        return (int) std::ceil (geo.capLength * 0.5f) + 1;
    }

    void drawLinearSlider (juce::Graphics& g,
                           int x, int y, int width, int height,
                           float sliderPos, float minSliderPos, float maxSliderPos,
                           juce::Slider::SliderStyle style,
                           juce::Slider& slider) override
    {
        if (! isFaderStyle (style))
        {
            juce::LookAndFeel_V4::drawLinearSlider (g, x, y, width, height, sliderPos,
                                                    minSliderPos, maxSliderPos, style, slider);
            return;
        }

        const bool vertical = isVertical (style);
        const auto area = juce::Rectangle<int> (x, y, width, height).toFloat();
        const auto geo      = geometryFor (slider.getLocalBounds().toFloat(), vertical);
        auto trackGeo       = geometryFor (slider.getLocalBounds().toFloat(), vertical, true);   // regular track
        trackGeo.tickCap    = geo.capCross;   // ticks hug the cap actually drawn (closer on Slim)

        if (geo.capCross < 6.0f)
            return;

        juce::Graphics::ScopedSaveState state (g);
        KnobDisabledLayer disabledLayer (g, slider);

        // Frame: u runs across the travel, v along it. `toScreen` maps a
        // (u, v) rectangle centred on `origin` to screen space.
        const float crossCentre = vertical ? area.getCentreX() : area.getCentreY();

        auto rect = [vertical] (float c, float a, float halfCross, float halfAlong)
        {
            return vertical ? juce::Rectangle<float> (c - halfCross, a - halfAlong, halfCross * 2.0f, halfAlong * 2.0f)
                            : juce::Rectangle<float> (a - halfAlong, c - halfCross, halfAlong * 2.0f, halfCross * 2.0f);
        };

        auto point = [vertical] (float c, float a)
        {
            return vertical ? juce::Point<float> (c, a) : juce::Point<float> (a, c);
        };

        // JUCE's min/max positions are a range slider's extra thumbs; the
        // travel is the area itself (already inset by the thumb radius).
        juce::ignoreUnused (minSliderPos, maxSliderPos);
        const float travelStart = vertical ? area.getY() : area.getX();
        const float travelEnd   = vertical ? area.getBottom() : area.getRight();

        drawTrack (g, trackGeo, vertical, crossCentre, travelStart, travelEnd, rect, point);
        // Whole-pixel cap position: the cap (ridges, grain, line) then draws
        // identically wherever it is, with no antialiasing shimmer in a drag.
        drawCap   (g, geo, vertical, crossCentre, std::round (sliderPos), rect, point);
    }

private:
    struct Geometry
    {
        float cross      = 0.0f;   // component size across the travel
        float capCross   = 0.0f;
        float capLength  = 0.0f;
        float slot       = 0.0f;   // slot width
        float tickCap    = 0.0f;   // cap width the ticks clear (0: capCross)
    };

    static bool isVertical (juce::Slider::SliderStyle s) noexcept
    {
        return s == juce::Slider::LinearVertical;
    }

    static bool isFaderStyle (juce::Slider::SliderStyle s) noexcept
    {
        return s == juce::Slider::LinearVertical || s == juce::Slider::LinearHorizontal;
    }

    /** Cap and track geometry. `regular` ignores Slim: the track, ticks and
        travel always use it, so Slim changes the cap alone. */
    Geometry geometryFor (juce::Rectangle<float> bounds, bool vertical, bool regular = false) const noexcept
    {
        const bool useSlim = slim && ! regular;
        Geometry geo;
        geo.cross = vertical ? bounds.getWidth() : bounds.getHeight();
        const float along = vertical ? bounds.getHeight() : bounds.getWidth();

        geo.capCross  = geo.cross * 0.50f;

        if (profile == FaderProfile::round || profile == FaderProfile::dimple)
        {
            // A disc a little wider than the block caps, as long as it is wide.
            // Slim: sized from the track (diameter 9 % of its length), about
            // half the normal disc, never wider than it.
            geo.capCross  = juce::jmin (geo.cross * 0.56f, along * 0.30f);

            if (useSlim)
                geo.capCross = juce::jmin (geo.capCross, along * 0.09f);

            geo.capLength = geo.capCross;
            geo.slot      = juce::jlimit (3.0f, 12.0f, geo.cross * 0.075f);
            return geo;
        }

        if (profile == FaderProfile::bevel)
        {
            // Wide and short: across the track it is wider than the block caps,
            // along it under half as long as it is wide. Slim: width 10 % of
            // the track length, about half the normal cap, never wider.
            geo.capCross = juce::jmin (geo.cross * 0.62f, along * 0.40f);

            if (useSlim)
                geo.capCross = juce::jmin (geo.capCross, along * 0.10f);

            geo.capLength = geo.capCross * 0.42f;
            geo.slot      = juce::jlimit (3.0f, 12.0f, geo.cross * 0.075f);
            return geo;
        }

        if (useSlim)
        {
            // Slim: the normal cap's proportions, sized from the track length
            // (about a ninth of it) so it is smaller against the track in
            // both directions; never wider than the normal cap.
            geo.capLength = along * 0.112f;
            geo.capCross  = juce::jmin (geo.capLength / 1.55f, geo.cross * 0.50f);
            geo.capLength = geo.capCross * 1.55f;
        }
        else
        {
            geo.capLength = juce::jmin (geo.capCross * 1.55f, along * 0.34f);
        }

        geo.capCross  = juce::jmin (geo.capCross, geo.capLength * 1.10f);
        geo.slot      = juce::jlimit (3.0f, 12.0f, geo.cross * 0.075f);
        return geo;
    }

    template <typename RectFn, typename PointFn>
    void drawTrack (juce::Graphics& g, const Geometry& geo, bool vertical, float c,
                    float minPos, float maxPos, RectFn rect, PointFn point) const
    {
        const auto L = light.unitDirection();
        const float lo = juce::jmin (minPos, maxPos);
        const float hi = juce::jmax (minPos, maxPos);
        const float overhang = geo.capLength * 0.18f;
        const float halfSlot = geo.slot * 0.5f;

        const auto slot = rect (c, (lo + hi) * 0.5f, halfSlot, (hi - lo) * 0.5f + overhang);
        const float corner = halfSlot;

        // Lit lip on the side away from the light, then the slot itself.
        g.setColour (juce::Colours::white.withAlpha (0.38f));
        g.fillRoundedRectangle (slot.expanded (1.0f).translated (-L.x * 1.0f, -L.y * 1.0f), corner + 1.0f);
        g.setColour (juce::Colours::black.withAlpha (0.30f));
        g.fillRoundedRectangle (slot.expanded (1.0f).translated (L.x * 0.8f, L.y * 0.8f), corner + 1.0f);

        {
            const auto centre = slot.getCentre();
            juce::ColourGradient fill (juce::Colour (0xff030303),
                                       centre.x + L.x * halfSlot, centre.y + L.y * halfSlot,
                                       juce::Colour (0xff262626),
                                       centre.x - L.x * halfSlot, centre.y - L.y * halfSlot,
                                       false);
            g.setGradientFill (fill);
            g.fillRoundedRectangle (slot, corner);
        }

        // Inner shadow along the wall nearest the light.
        {
            juce::Graphics::ScopedSaveState clip (g);
            juce::Path p;
            p.addRoundedRectangle (slot, corner);
            g.reduceClipRegion (p, {});
            g.setColour (juce::Colours::black.withAlpha (0.65f));
            g.strokePath (p, juce::PathStrokeType (juce::jmax (1.0f, geo.slot * 0.22f)),
                          juce::AffineTransform::translation (-L.x * geo.slot * 0.18f, -L.y * geo.slot * 0.18f));
        }

        if (! showTicks)
            return;

        // Scale: eleven ticks either side, major at both ends and the middle.
        const float gap   = (geo.tickCap > 0.0f ? geo.tickCap : geo.capCross) * 0.5f
                          + juce::jmax (2.0f, geo.cross * 0.035f);
        const float major = geo.cross * 0.13f;
        const float minor = geo.cross * 0.075f;
        const float thick = juce::jmax (1.0f, geo.cross * 0.012f);

        for (int i = 0; i <= 10; ++i)
        {
            const float a = lo + (hi - lo) * (float) i / 10.0f;
            const bool isMajor = (i == 0 || i == 5 || i == 10);
            const float len = isMajor ? major : minor;

            g.setColour (juce::Colour (0xff8c8a86).withAlpha (isMajor ? 0.95f : 0.75f));

            for (float side : { -1.0f, 1.0f })
            {
                const auto p0 = point (c + side * gap, a);
                const auto p1 = point (c + side * (gap + len), a);
                g.drawLine ({ p0, p1 }, isMajor ? thick * 1.4f : thick);
            }
        }

        juce::ignoreUnused (vertical);
    }

    template <typename RectFn, typename PointFn>
    void drawCap (juce::Graphics& g, const Geometry& geo, bool vertical, float c,
                  float pos, RectFn rect, PointFn point) const
    {
        const auto L = light.unitDirection();
        const float hc = geo.capCross * 0.5f;
        const float hl = geo.capLength * 0.5f;
        const auto cap = rect (c, pos, hc, hl);
        const bool dimple = profile == FaderProfile::dimple;
        const bool round  = profile == FaderProfile::round || dimple;
        const bool shaped = profile == FaderProfile::classic || profile == FaderProfile::crest;
        const bool bevel  = profile == FaderProfile::bevel;
        const float bw    = bevel ? juce::jmin (hc, hl) * 0.40f : 0.0f;   // chamfer width
        const float corner = round ? hc : geo.capCross * (bevel ? 0.05f : shaped ? 0.14f : 0.10f);
        const auto base = capColour();

        juce::Path capPath;
        capPath.addRoundedRectangle (cap, corner);

        // Soft drop shadow, cast away from the light.
        for (int i = 4; i >= 1; --i)
        {
            const float grow = (float) i * geo.capCross * 0.022f;
            const float off  = geo.capCross * 0.05f;
            g.setColour (juce::Colours::black.withAlpha (0.055f + 0.02f * (float) (4 - i)));
            g.fillRoundedRectangle (cap.expanded (grow).translated (-L.x * off, -L.y * off + geo.capCross * 0.02f),
                                    corner + grow);
        }

        // Along-travel axis in screen space, and which way along it faces the
        // light: facing > 0 means a surface rising toward +v is lit.
        const juce::Point<float> A = vertical ? juce::Point<float> (0.0f, 1.0f) : juce::Point<float> (1.0f, 0.0f);
        const float facing  = -(A.x * L.x + A.y * L.y);
        const float litSign = facing >= 0.0f ? 1.0f : -1.0f;
        const auto ctr = cap.getCentre();
        const float r  = juce::jmax (hc, hl);

        if (shaped)
        {
            // Mountain-valley top (Crest: the same profile inverted): from each end the surface climbs to a crest
            // at |s| = crestS, then falls into the central valley that holds
            // the line. Each strip is shaded by its slope against the light.
            const auto e0 = point (c, pos - hl);
            const auto e1 = point (c, pos + hl);
            juce::ColourGradient top (base, e0.x, e0.y, base, e1.x, e1.y, false);
            constexpr int stops = 48;

            for (int i = 0; i <= stops; ++i)
            {
                const float s = -1.0f + 2.0f * (float) i / (float) stops;
                const float lit = juce::jlimit (-1.0f, 1.0f, profileSlope (s) * facing * (metal ? 0.55f : 0.95f));
                top.addColour ((double) i / stops, lit >= 0.0f ? capLit (0.30f * lit) : capDark (0.55f * -lit));
            }

            g.setGradientFill (top);
            g.fillPath (capPath);

            // Across the cap: the whole block still sits in the panel light.
            juce::ColourGradient across (juce::Colours::white.withAlpha (0.10f), ctr.x + L.x * r, ctr.y + L.y * r,
                                         juce::Colours::black.withAlpha (light.shade (0.18f)), ctr.x - L.x * r, ctr.y - L.y * r, false);
            across.addColour (0.5, juce::Colours::transparentBlack);
            g.setGradientFill (across);
            g.fillPath (capPath);
        }
        else if (round)
        {
            // Domed disc: a soft hotspot toward the light, darker round the
            // far side.
            const auto hot = ctr + L * (r * 0.38f);
            juce::ColourGradient dome (capLit (0.24f), hot.x, hot.y,
                                       capDark (0.55f), hot.x - L.x * r * 1.35f, hot.y - L.y * r * 1.35f, true);
            dome.addColour (0.42, base);
            g.setGradientFill (dome);
            g.fillPath (capPath);
        }
        else
        {
            juce::ColourGradient body (capLit (0.16f), ctr.x + L.x * r, ctr.y + L.y * r,
                                       capDark (0.50f), ctr.x - L.x * r, ctr.y - L.y * r, false);
            body.addColour (0.45, base);
            g.setGradientFill (body);
            g.fillPath (capPath);
        }

        if (metal)
            brushMetal (g, capPath, cap, vertical, round);
        else
            texturePlastic (g, capPath, geo.capCross * 3.0f, cap.getTopLeft());   // grain rides with the cap

        {
            juce::Graphics::ScopedSaveState clip (g);
            g.reduceClipRegion (capPath, {});

            const float stroke = juce::jmax (0.8f, geo.capLength * 0.010f);
            const float uInset = hc * 0.86f;

            if (profile == FaderProfile::crest)
            {
                // Valley creases: a dark fold with a lit lip on the side
                // whose slope faces the light.
                for (float half : { -1.0f, 1.0f })
                {
                    const float v = pos + half * hl * crestW;
                    g.setColour (juce::Colours::black.withAlpha (light.shade (metal ? 0.45f : 0.40f)));
                    g.drawLine ({ point (c - hc, v), point (c + hc, v) }, stroke * 1.3f);
                    g.setColour (juce::Colours::white.withAlpha ((metal ? 0.30f : 0.16f) * gloss()));
                    g.drawLine ({ point (c - hc, v + litSign * stroke * 1.4f), point (c + hc, v + litSign * stroke * 1.4f) },
                                stroke);
                }

                // Crest highlight just on the lit side of the line.
                g.setColour (juce::Colours::white.withAlpha ((metal ? 0.45f : 0.24f) * gloss()));
                const float glint = juce::jmax (geo.capLength * 0.036f, hl * crestW * 0.40f);
                g.drawLine ({ point (c - hc, pos - litSign * glint), point (c + hc, pos - litSign * glint) }, stroke);
            }
            else if (profile == FaderProfile::classic)
            {
                // Crest edges: a bright line on the light side of each crest
                // and a soft shadow just past it.
                for (float half : { -1.0f, 1.0f })
                {
                    const float v = pos + half * hl * crestS;
                    const float lightSide = (half * litSign) > 0.0f ? 1.0f : -1.0f;
                    g.setColour (juce::Colours::white.withAlpha ((metal ? 0.55f : 0.30f) * gloss()));
                    g.drawLine ({ point (c - hc, v), point (c + hc, v) }, stroke * 1.2f);
                    g.setColour (juce::Colours::black.withAlpha (light.shade (0.20f)));
                    g.drawLine ({ point (c - hc, v - lightSide * stroke * 1.6f), point (c + hc, v - lightSide * stroke * 1.6f) },
                                stroke * 1.4f);
                }

                // Fine grip ribs on the outer slopes.
                for (float half : { -1.0f, 1.0f })
                {
                    for (int i = 1; i <= 3; ++i)
                    {
                        const float s = crestS + (0.95f - crestS) * (float) i / 4.0f;
                        const float v = pos + half * hl * s;

                        if (hl * (0.95f - crestS) / 4.0f < 2.6f)
                            break;

                        g.setColour (juce::Colours::black.withAlpha (light.shade (0.35f)));
                        g.drawLine ({ point (c - uInset, v - litSign * stroke * 0.5f), point (c + uInset, v - litSign * stroke * 0.5f) }, stroke * 0.8f);
                        g.setColour (juce::Colours::white.withAlpha (0.14f * gloss()));
                        g.drawLine ({ point (c - uInset, v + litSign * stroke * 0.5f), point (c + uInset, v + litSign * stroke * 0.5f) }, stroke * 0.8f);
                    }
                }
            }
            else if (round)
            {
                // Rounded shoulder: darkens toward the rim, and a soft sheen
                // on the dome facing the light.
                juce::ColourGradient rimShade (juce::Colours::transparentBlack, ctr.x, ctr.y,
                                               juce::Colours::black.withAlpha (light.shade (0.30f)), ctr.x + hc, ctr.y, true);
                rimShade.addColour (0.72, juce::Colours::transparentBlack);
                g.setGradientFill (rimShade);
                g.fillPath (capPath);

                const auto s = ctr + L * (hc * 0.42f);
                juce::ColourGradient sheen (juce::Colours::white.withAlpha ((metal ? 0.30f : 0.16f) * gloss()), s.x, s.y,
                                            juce::Colours::transparentWhite, s.x + hc * 0.55f, s.y, true);
                g.setGradientFill (sheen);
                g.fillPath (capPath);

                if (dimple)
                    drawDimple (g, cap, ctr, hc, vertical);
            }
            else if (bevel)
            {
                drawBevel (g, cap, bw);
            }
            else
            {
                // Concave top: the half whose slope faces the light is brighter.
                const auto e0 = point (c, pos - hl * litSign);
                const auto e1 = point (c, pos + hl * litSign);
                juce::ColourGradient dish (juce::Colours::black.withAlpha (light.shade (0.22f)), e0.x, e0.y,
                                           juce::Colours::white.withAlpha (0.10f * gloss()), e1.x, e1.y, false);
                dish.addColour (0.47, juce::Colours::transparentBlack);
                dish.addColour (0.53, juce::Colours::transparentWhite);
                g.setGradientFill (dish);
                g.fillPath (capPath);

                // Grip ridges: a shadowed and a lit wall per groove.
                const float inner = geo.capLength * 0.12f;
                const float outer = geo.capLength * 0.42f;
                int count = 5;

                while (count > 1 && (outer - inner) / (float) count < 3.2f)
                    --count;

                for (float half : { -1.0f, 1.0f })
                {
                    for (int i = 0; i < count; ++i)
                    {
                        const float t = count == 1 ? 0.5f : (float) i / (float) (count - 1);
                        const float v = pos + half * (inner + (outer - inner) * t);

                        g.setColour (juce::Colours::black.withAlpha (light.shade (metal ? 0.65f : 0.55f)));
                        g.drawLine ({ point (c - uInset, v - litSign * stroke * 0.6f),
                                      point (c + uInset, v - litSign * stroke * 0.6f) }, stroke);

                        g.setColour (juce::Colours::white.withAlpha ((metal ? 0.40f : 0.20f) * gloss()));
                        g.drawLine ({ point (c - uInset, v + litSign * stroke * 0.6f),
                                      point (c + uInset, v + litSign * stroke * 0.6f) }, stroke);
                    }
                }
            }

            // Centre line: a dark seat, then the ink (or the LED strip).
            const float lineW = juce::jmax (1.6f, geo.capLength * (bevel ? 0.075f : shaped ? 0.040f : 0.050f));
            const auto ink = indicatorColour();

            if (dimple)
            {
                // No line: the cap's position reads the value, as on a real
                // dimpled cap. The LED version lights a ring round the dimple.
                if (led)
                    drawLedRing (g, ctr, hc * dimpleR, hc);
            }
            else if (led)
            {
                drawLedStrip (g, geo, c, pos, hc, lineW, litSign, rect, point);
            }
            else
            {

            g.setColour (juce::Colours::black.withAlpha (0.55f));
            const float lineHalf = round ? hc * 0.80f            // a disc's line stops short of the rim
                                 : bevel ? hc - bw : hc;         // a bevel cap's spans the flat face
            g.fillRect (rect (c, pos - litSign * lineW * 0.20f, lineHalf, lineW * 0.75f));

            juce::ColourGradient inkFill (ink.interpolatedWith (juce::Colours::white, 0.10f),
                                          ctr.x + L.x * hc, ctr.y + L.y * hc,
                                          ink.interpolatedWith (juce::Colours::black, 0.08f),
                                          ctr.x - L.x * hc, ctr.y - L.y * hc, false);
            g.setGradientFill (inkFill);
            g.fillRect (rect (c, pos, lineHalf, lineW * 0.5f));
            }
        }

        // Edges: lit rim toward the light, dark outline round the silhouette.
        {
            juce::ColourGradient rim (juce::Colours::white.withAlpha ((metal ? 0.55f : 0.34f) * gloss()),
                                      ctr.x + L.x * r, ctr.y + L.y * r,
                                      juce::Colours::transparentWhite, ctr.x, ctr.y, false);
            g.setGradientFill (rim);
            g.strokePath (capPath, juce::PathStrokeType (juce::jmax (1.0f, geo.capCross * 0.018f)),
                          juce::AffineTransform::translation (L.x * 0.4f, L.y * 0.4f));
        }

        g.setColour (juce::Colours::black.withAlpha (0.60f));
        g.strokePath (capPath, juce::PathStrokeType (juce::jmax (0.8f, geo.capCross * 0.012f)));
    }

    /** The LED Fader's centre strip: a black bezel slot across the crest, a
        glow on the cap round it, the lit lens with a bright core, and a glint
        on the lens edge facing the light. Always lit; the disabled layer dims
        it with the rest of the fader. */
    template <typename RectFn, typename PointFn>
    void drawLedStrip (juce::Graphics& g, const Geometry& geo, float c, float pos,
                       float hc, float lineW, float litSign, RectFn rect, PointFn point) const
    {
        // An LED emits: lift the palette colour to LED brightness, keep its hue.
        const auto lens = ledColour.withBrightness (juce::jmax (ledColour.getBrightness(), 0.92f));
        const float halfLen = profile == FaderProfile::round ? hc * 0.66f                 // across the cap
                            : profile == FaderProfile::bevel ? hc - juce::jmin (hc, geo.capLength * 0.5f) * 0.40f - 1.0f
                            : hc * 0.86f;
        const float halfW   = juce::jmax (1.5f, juce::jmax (lineW * 0.62f, geo.capLength * 0.030f));
        const float bezel   = juce::jmax (1.0f, lineW * 0.30f);

        // Glow on the cap surface round the strip: a soft disc on a round cap
        // (a band would catch the rim), a band either side on the others.
        if (profile == FaderProfile::round)
        {
            const auto ctr = point (c, pos);
            const float gr = halfLen * 1.15f;
            juce::ColourGradient glow (lens.withAlpha (0.42f), ctr.x, ctr.y,
                                       lens.withAlpha (0.0f), ctr.x + gr, ctr.y, true);
            glow.addColour (0.40, lens.withAlpha (0.16f));
            g.setGradientFill (glow);
            g.fillEllipse (juce::Rectangle<float> (gr * 2.0f, gr * 2.0f).withCentre (ctr));
        }
        else
        {
            const float reach = juce::jmax (halfW * 5.0f, geo.capLength * 0.16f);
            const auto g0 = point (c, pos);
            const auto g1 = point (c, pos + reach);
            juce::ColourGradient glow (lens.withAlpha (0.50f), g0.x, g0.y,
                                       lens.withAlpha (0.0f), g1.x, g1.y, false);
            glow.addColour (0.30, lens.withAlpha (0.22f));
            juce::ColourGradient mirror = glow;
            mirror.point2 = point (c, pos - reach);

            g.setGradientFill (glow);
            g.fillRect (rect (c, pos + reach * 0.5f, hc, reach * 0.5f));
            g.setGradientFill (mirror);
            g.fillRect (rect (c, pos - reach * 0.5f, hc, reach * 0.5f));
        }

        // Black bezel slot.
        const auto slot = rect (c, pos, halfLen + bezel, halfW + bezel);
        g.setColour (juce::Colours::black.withAlpha (0.88f));
        g.fillRoundedRectangle (slot, halfW + bezel);

        // Lit lens: colour at the edges, near white in the core.
        const auto lensRect = rect (c, pos, halfLen, halfW);
        {
            const auto e0 = point (c, pos - halfW);
            const auto e1 = point (c, pos + halfW);
            juce::ColourGradient full (lens, e0.x, e0.y, lens, e1.x, e1.y, false);
            full.addColour (0.5, lens.interpolatedWith (juce::Colours::white, 0.45f));
            g.setGradientFill (full);
            g.fillRoundedRectangle (lensRect, halfW);
        }

        // Glint on the lens edge that faces the light.
        g.setColour (juce::Colours::white.withAlpha (0.55f));
        const float gv = pos - litSign * halfW * 0.45f;
        g.drawLine ({ point (c - halfLen * 0.80f, gv), point (c + halfLen * 0.80f, gv) },
                    juce::jmax (0.6f, halfW * 0.30f));
    }

    /** The Bevel cap's top: four chamfers round a flat face, each chamfer
        lit or shaded by how its slope faces the light, a crisp fold where it
        meets the face, and a faint sheen on the face toward the light. Drawn
        as overlays, so the plastic grain or metal brushing shows through. */
    void drawBevel (juce::Graphics& g, juce::Rectangle<float> cap, float bw) const
    {
        const auto L = light.unitDirection();
        const auto face = cap.reduced (bw);
        const float slopeLight = metal ? 0.50f : 0.34f;

        struct Facet { juce::Point<float> a, b, c, d, n; };
        const Facet facets[] = {
            { cap.getTopLeft(),     cap.getTopRight(),    face.getTopRight(),    face.getTopLeft(),     {  0.0f, -1.0f } },
            { cap.getBottomLeft(),  cap.getBottomRight(), face.getBottomRight(), face.getBottomLeft(),  {  0.0f,  1.0f } },
            { cap.getTopLeft(),     cap.getBottomLeft(),  face.getBottomLeft(),  face.getTopLeft(),     { -1.0f,  0.0f } },
            { cap.getTopRight(),    cap.getBottomRight(), face.getBottomRight(), face.getTopRight(),    {  1.0f,  0.0f } },
        };

        for (const auto& f : facets)
        {
            juce::Path p;
            p.startNewSubPath (f.a);
            p.lineTo (f.b);
            p.lineTo (f.c);
            p.lineTo (f.d);
            p.closeSubPath();

            // A chamfer tilts 45 degrees: half its light comes from facing up.
            const float lit = 0.35f + 0.65f * (f.n.x * L.x + f.n.y * L.y);

            if (lit >= 0.0f)
                g.setColour (juce::Colours::white.withAlpha (slopeLight * lit * gloss()));
            else
                g.setColour (juce::Colours::black.withAlpha (light.shade (0.55f * -lit)));

            g.fillPath (p);

            // A whisper of darkening toward the outer edge reads as curvature.
            g.setColour (juce::Colours::black.withAlpha (0.04f));
            g.fillPath (p);
        }

        // Flat face: a soft sheen toward the light, darker toward the far side.
        {
            const auto ctr = face.getCentre();
            const float r = juce::jmax (face.getWidth(), face.getHeight()) * 0.5f;
            juce::ColourGradient sheen (juce::Colours::white.withAlpha ((metal ? 0.16f : 0.07f) * gloss()),
                                        ctr.x + L.x * r, ctr.y + L.y * r,
                                        juce::Colours::black.withAlpha (light.shade (0.10f)),
                                        ctr.x - L.x * r, ctr.y - L.y * r, false);
            g.setGradientFill (sheen);
            g.fillRect (face);
        }

        // Folds: a dark line on the face's edges away from the light, a lit
        // one on the edges facing it.
        const float w = juce::jmax (0.7f, bw * 0.09f);

        for (int side = 0; side < 4; ++side)
        {
            const juce::Point<float> n = side == 0 ? juce::Point<float> (0.0f, -1.0f)
                                       : side == 1 ? juce::Point<float> (0.0f,  1.0f)
                                       : side == 2 ? juce::Point<float> (-1.0f, 0.0f)
                                                   : juce::Point<float> (1.0f,  0.0f);
            const juce::Line<float> edge = side == 0 ? juce::Line<float> (face.getTopLeft(), face.getTopRight())
                                         : side == 1 ? juce::Line<float> (face.getBottomLeft(), face.getBottomRight())
                                         : side == 2 ? juce::Line<float> (face.getTopLeft(), face.getBottomLeft())
                                                     : juce::Line<float> (face.getTopRight(), face.getBottomRight());
            const float facingLight = n.x * L.x + n.y * L.y;

            if (facingLight > 0.0f)
                g.setColour (juce::Colours::white.withAlpha ((metal ? 0.45f : 0.26f) * gloss() * facingLight));
            else
                g.setColour (juce::Colours::black.withAlpha (light.shade (0.40f * (0.3f - facingLight))));

            g.drawLine (edge, w);
        }
    }

    /** Radius of the Dimple cap's dish, as a fraction of the cap radius. */
    static constexpr float dimpleR = 0.78f;

    /** The Dimple cap's dish: a concave floor (the wall nearest the light in
        shade, the far wall lit), the cap's grain or turning carried into it,
        a soft shadow crescent cast by the rim on the light side and a lit lip
        on the far side, plus a crisp highlight on the rim's light side. */
    void drawDimple (juce::Graphics& g, juce::Rectangle<float> cap, juce::Point<float> ctr,
                     float hc, bool vertical) const
    {
        const auto L = light.unitDirection();
        const float dR = hc * dimpleR;
        const auto disc = [ctr] (float r) { return juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (ctr); };

        juce::Path dish;
        dish.addEllipse (disc (dR));

        {
            juce::ColourGradient floor (capDark (0.42f), ctr.x + L.x * dR, ctr.y + L.y * dR,
                                        capLit (0.22f),  ctr.x - L.x * dR, ctr.y - L.y * dR, false);
            floor.addColour (0.5, capColour());
            g.setGradientFill (floor);
            g.fillPath (dish);
        }

        if (metal)
            brushMetal (g, dish, disc (dR), vertical, true);
        else
            texturePlastic (g, dish, hc * 6.0f, cap.getTopLeft());

        // Rim shadow: a soft crescent on the light side of the floor.
        {
            juce::Graphics::ScopedSaveState clip (g);
            g.reduceClipRegion (dish, {});

            for (int i = 1; i <= 3; ++i)
            {
                juce::Path crescent;
                crescent.addEllipse (disc (dR));
                crescent.addEllipse (disc (dR).translated (-L.x * dR * 0.06f * (float) i, -L.y * dR * 0.06f * (float) i));
                crescent.setUsingNonZeroWinding (false);
                g.setColour (juce::Colours::black.withAlpha (light.shade (0.14f)));
                g.fillPath (crescent);
            }
        }

        // Lit lip on the far side of the dish, where its wall faces the light.
        {
            juce::ColourGradient lip (juce::Colours::white.withAlpha (0.0f), ctr.x + L.x * dR, ctr.y + L.y * dR,
                                      juce::Colours::white.withAlpha ((metal ? 0.55f : 0.40f) * gloss()),
                                      ctr.x - L.x * dR, ctr.y - L.y * dR, false);
            g.setGradientFill (lip);
            g.strokePath (dish, juce::PathStrokeType (juce::jmax (1.0f, hc * 0.03f)));
        }

        // Rim top: a crisp highlight just outside the dish on the light side.
        {
            juce::Path rimLine;
            rimLine.addEllipse (disc (dR * 1.05f));
            juce::ColourGradient hi (juce::Colours::white.withAlpha ((metal ? 0.50f : 0.32f) * gloss()),
                                     ctr.x + L.x * dR, ctr.y + L.y * dR,
                                     juce::Colours::white.withAlpha (0.0f), ctr.x - L.x * dR * 0.2f, ctr.y - L.y * dR * 0.2f, false);
            g.setGradientFill (hi);
            g.strokePath (rimLine, juce::PathStrokeType (juce::jmax (0.8f, hc * 0.022f)));
        }
    }

    /** Dimple Fader LED: a lit ring set round the dimple's edge in a black
        bezel, glowing onto the floor and the rim, with a glint on the side
        facing the light. Always lit; the disabled layer dims it. */
    void drawLedRing (juce::Graphics& g, juce::Point<float> ctr, float dR, float hc) const
    {
        const auto L = light.unitDirection();
        const auto lens = ledColour.withBrightness (juce::jmax (ledColour.getBrightness(), 0.92f));
        const float ringW = juce::jmax (1.4f, hc * 0.075f);
        const auto disc = [ctr] (float r) { return juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (ctr); };

        // Glow either side of the ring.
        {
            const float gr = dR + ringW * 4.0f;
            juce::ColourGradient glow (lens.withAlpha (0.0f), ctr.x, ctr.y,
                                       lens.withAlpha (0.0f), ctr.x + gr, ctr.y, true);
            glow.addColour (juce::jlimit (0.0, 0.98, (double) ((dR - ringW * 4.5f) / gr)), lens.withAlpha (0.0f));
            glow.addColour ((double) (dR / gr), lens.withAlpha (0.45f));
            g.setGradientFill (glow);
            g.fillEllipse (disc (gr));
        }

        g.setColour (juce::Colours::black.withAlpha (0.88f));
        g.drawEllipse (disc (dR), ringW * 1.9f);

        g.setColour (lens);
        g.drawEllipse (disc (dR), ringW);
        g.setColour (lens.interpolatedWith (juce::Colours::white, 0.45f));
        g.drawEllipse (disc (dR), juce::jmax (0.6f, ringW * 0.40f));

        // Glint on the light side of the ring.
        juce::Path glint;
        const float a = KnobLight::toArcAngle (light.screenAzimuthRadians());
        glint.addCentredArc (ctr.x, ctr.y, dR, dR, 0.0f, a - 0.55f, a + 0.55f, true);
        g.setColour (juce::Colours::white.withAlpha (0.55f));
        g.strokePath (glint, juce::PathStrokeType (juce::jmax (0.6f, ringW * 0.30f)));
        juce::ignoreUnused (L);
    }

    /** Crest position of the classic profile, as a fraction of half the cap length. */
    static constexpr float crestS = 0.56f;

    /** Slope dh/ds of the classic profile at s in [-1, 1]: a rounded valley
        rising to crests at +-crestS, then a steeper fall to the ends. */
    static float classicSlope (float s) noexcept
    {
        const float a = std::abs (s);
        const float sign = s < 0.0f ? -1.0f : 1.0f;

        if (a <= crestS)
        {
            const float t = a / crestS;                          // 0 valley .. 1 crest
            return sign * 1.6f * std::sin (t * juce::MathConstants<float>::pi * 0.5f)
                        * (1.0f - t * 0.35f);
        }

        const float t = (a - crestS) / (1.0f - crestS);          // 0 crest .. 1 edge
        return -sign * 1.9f * std::sin (t * juce::MathConstants<float>::pi * 0.5f);
    }

    /** Half-width of the crest profile's central ridge, as a fraction of half
        the cap length (the valleys sit here). */
    static constexpr float crestW = 0.30f;

    /** Slope dh/ds of the crest profile: a narrow rounded ridge under the
        line, valleys at +-crestW, a near-flat top beyond them and a convex
        roll-off into both ends, so the block reads raised, not dished. */
    static float crestSlope (float s) noexcept
    {
        constexpr float pi = juce::MathConstants<float>::pi;
        constexpr float edge = 0.84f;
        const float a = std::abs (s);
        const float sign = s < 0.0f ? -1.0f : 1.0f;

        if (a <= crestW)
            return -sign * 2.1f * std::sin (pi * a / crestW);

        if (a <= edge)
            return sign * 0.12f * std::sin (pi * (a - crestW) / (edge - crestW));

        return -sign * 1.7f * std::sin (0.5f * pi * (a - edge) / (1.0f - edge));
    }

    /** Slope of the current shaped profile. */
    float profileSlope (float s) const noexcept
    {
        return profile == FaderProfile::crest ? crestSlope (s) : classicSlope (s);
    }

    /** Fine brushing along the travel, clipped to the cap. */
    void brushMetal (juce::Graphics& g, const juce::Path& area,
                     juce::Rectangle<float> cap, bool vertical, bool concentric = false) const
    {
        juce::Graphics::ScopedSaveState clip (g);
        g.reduceClipRegion (area, {});

        // A round cap is turned: concentric rings, as on the metal knobs.
        if (concentric)
        {
            juce::Random ringRng (0x7ade);
            const float rMax = cap.getWidth() * 0.5f;
            const int rings = juce::jlimit (8, 160, (int) (rMax / 0.9f));

            for (int i = 1; i <= rings; ++i)
            {
                const float rr = rMax * (float) i / (float) rings;
                g.setColour ((ringRng.nextBool() ? juce::Colours::white : juce::Colours::black)
                                 .withAlpha (0.012f + 0.022f * ringRng.nextFloat()));
                g.drawEllipse (juce::Rectangle<float> (rr * 2.0f, rr * 2.0f).withCentre (cap.getCentre()), 0.7f);
            }

            return;
        }

        const float across = vertical ? cap.getWidth() : cap.getHeight();
        const int lines = juce::jlimit (8, 200, (int) (across / 1.4f));
        juce::Random rng (0x7ade);

        for (int i = 0; i <= lines; ++i)
        {
            const float u = (float) i / (float) lines;
            const bool lightLine = rng.nextBool();
            g.setColour ((lightLine ? juce::Colours::white : juce::Colours::black)
                             .withAlpha (0.010f + 0.018f * rng.nextFloat()));

            if (vertical)
            {
                const float x = cap.getX() + u * cap.getWidth();
                g.drawLine (x, cap.getY(), x, cap.getBottom(), 0.8f);
            }
            else
            {
                const float y = cap.getY() + u * cap.getHeight();
                g.drawLine (cap.getX(), y, cap.getRight(), y, 0.8f);
            }
        }
    }

    juce::Colour capColour() const noexcept
    {
        if (led)
            return getKnobFinishColour (KnobFinish::black);

        return metal ? metalColour : plasticColour;
    }

    juce::Colour capLit (float t) const noexcept
    {
        return capColour().interpolatedWith (juce::Colours::white, metal ? light.metalHighlight (t) : t);
    }

    juce::Colour capDark (float t) const noexcept
    {
        return capColour().interpolatedWith (juce::Colours::black, metal ? light.metalDark (t) : light.shade (t));
    }

    float gloss() const noexcept
    {
        if (metal)
            return 1.0f;

        return juce::jmap (capColour().getPerceivedBrightness(), 0.12f, 0.90f, 1.00f, 0.45f);
    }

    /** Pointer rule: plastic follows the body colour; metal is near black on
        aluminium and gold, warm white on brushed black. */
    juce::Colour indicatorColour() const noexcept
    {
        if (metal)
            return metalColour.getPerceivedBrightness() > 0.5f ? juce::Colour (0xff111111)
                                                               : juce::Colour (0xfffff8e8);

        return getKnobIndicatorColour (plasticColour);
    }

    FaderProfile profile = FaderProfile::ridged;
    bool metal = false;
    bool led = false;
    bool slim = false;
    juce::Colour ledColour { getKnobFinishColour (KnobFinish::white) };
    juce::Colour plasticColour { getKnobFinishColour (KnobFinish::black) };
    KnobMetalFinish metalFinish { KnobMetalFinish::aluminium };
    juce::Colour metalColour { getKnobMetalColour (KnobMetalFinish::aluminium) };
    bool showTicks = true;
};

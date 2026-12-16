#pragma once

#include <cmath>

#include <juce_gui_basics/juce_gui_basics.h>

#include "KnobColours.h"

/**
    Shared implementation for the Japan family of knobs.

    The reference object is a tall, eight-lobed knob with a spun-aluminium cap
    and a white position dot. The family is deliberately parameterised rather
    than copied: derived classes choose whether the knob has the wide black
    skirt, and the same vector shading code draws every size.

    Named models live in JapanSkirtedLookAndFeel.h and JapanLookAndFeel.h.
*/
class JapanKnobLookAndFeel : public KnobLookAndFeel
{
public:

protected:
    explicit JapanKnobLookAndFeel (bool hasSkirt)
        : skirted (hasSkirt),
          lobeDepth (hasSkirt ? 0.072f : 0.040f),
          lobeSecond (hasSkirt ? 0.016f : 0.008f)
    {
    }

public:

    /** Sets the moulded-plastic colour. Metal, shadow and specular highlights
        stay neutral and are derived from this colour at draw time.
    */
    void setPlasticColour (juce::Colour newColour) noexcept { plasticColour = newColour; }
    juce::Colour getPlasticColour() const noexcept         { return plasticColour; }

    /** Convenience for the curated library finishes. */
    void setPlasticFinish (KnobFinish finish) noexcept
    {
        plasticColour = getKnobFinishColour (finish);
    }

    void setMetalColour (juce::Colour newColour) noexcept { metalColour = newColour; }
    juce::Colour getMetalColour() const noexcept         { return metalColour; }

    /** Convenience for the brushed-metal finishes. */
    void setMetalFinish (KnobMetalFinish finish) noexcept
    {
        metalColour = getKnobMetalColour (finish);
    }

    void drawRotarySlider (juce::Graphics& g,
                           int x, int y, int width, int height,
                           float sliderPos,
                           float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider& slider) override
    {
        drawTopDown (g, x, y, width, height, sliderPos,
                     rotaryStartAngle, rotaryEndAngle, slider);
    }

private:

    /** Axial view: a flat rack-panel control. Everything is a true circle, so
        the knob reads correctly when the panel is viewed head-on.
    */
    void drawTopDown (juce::Graphics& g,
                      int x, int y, int width, int height,
                      float sliderPos,
                      float rotaryStartAngle, float rotaryEndAngle,
                      juce::Slider& slider)
    {
        const auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat();
        const float side  = juce::jmin (bounds.getWidth(), bounds.getHeight());

        if (side < 10.0f)
            return;

        juce::Graphics::ScopedSaveState state (g);

        KnobDisabledLayer disabledLayer (g, slider);

        const float R = side * 0.475f;
        const auto centre = bounds.getCentre();

        // The skirted model nests the body inside a wide flange. The skirtless
        // model uses the fluted body itself as the outer diameter, which makes
        // the knob read larger without changing the cap size much.
        const float bodyR = skirted ? R * 0.800f : side * 0.455f;
        const float faceR = skirted ? R * 0.660f : bodyR * 0.735f;
        const float angle = rotaryStartAngle
                          + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        auto circle = [&centre] (float r)
        {
            return juce::Rectangle<float> (centre.x - r, centre.y - r,
                                           r * 2.0f, r * 2.0f);
        };

        // All the shading below is placed on the panel, not on the knob. A host
        // that rotates the finished drawing (HISE's rotating wrapper) reports
        // that angle through the light; these helpers undo it so the gloss,
        // arcs and shadows stay where they are on the panel. With no host
        // rotation they are pass-throughs.
        const float frameRotation = light.preRotationRadians;

        auto grad = [&] (juce::Colour c1, float dx1, float dy1,
                         juce::Colour c2, float dx2, float dy2, bool radial)
        {
            const auto p1 = light.panelPoint (centre, dx1, dy1);
            const auto p2 = light.panelPoint (centre, dx2, dy2);
            return juce::ColourGradient (c1, p1.x, p1.y, c2, p2.x, p2.y, radial);
        };

        // juce arcs start at 12 o'clock, so a panel arc is drawn shifted back by
        // the host rotation.
        auto arc = [&] (juce::Path& path, float rx, float ry, float from, float to)
        {
            path.addCentredArc (centre.x, centre.y, rx, ry, 0.0f,
                                from - frameRotation, to - frameRotation, true);
        };

        // ------------------------------------------------------------------
        // Contact shadow and the wide gloss-black skirt.
        // ------------------------------------------------------------------
        if (skirted)
        {
            for (int i = 6; i >= 1; --i)
            {
                const float grow  = (float) i * R * 0.030f;
                const float alpha = 0.028f - (float) i * 0.0032f;

                g.setColour (juce::Colours::black.withAlpha (juce::jmax (0.0f, alpha)));
                g.fillEllipse (light.panelRect (circle (R + grow),
                                                R * 0.018f, R * 0.045f + grow * 0.25f));
            }

            {
                auto skirtFill = grad (plasticLit (0.24f), -R * 0.40f, -R * 0.44f,
                                       plasticDark (0.86f), R * 0.42f, R * 0.82f, false);
                skirtFill.addColour (0.34, plasticLit (0.10f));
                skirtFill.addColour (0.62, plasticDark (0.55f));

                g.setGradientFill (skirtFill);
                g.fillEllipse (circle (R));
                texturePlastic (g, circle (R), side);
            }

            {
                juce::Graphics::ScopedSaveState clip (g);
                juce::Path skirtClip;
                skirtClip.addEllipse (circle (R));
                g.reduceClipRegion (skirtClip, {});

                auto sheen = grad (juce::Colours::white.withAlpha (0.11f), -R * 0.64f, R * 0.36f,
                                   juce::Colours::transparentWhite, -R * 0.02f, R * 0.64f, true);
                g.setGradientFill (sheen);
                g.fillEllipse (light.panelRect (circle (R * 0.72f), -R * 0.22f, R * 0.24f));

                auto topGloss = grad (juce::Colours::white.withAlpha (0.08f), -R * 0.20f, -R * 0.78f,
                                      juce::Colours::transparentWhite, -R * 0.02f, -R * 0.10f, true);
                g.setGradientFill (topGloss);
                g.fillEllipse (light.panelRect (circle (R * 0.76f), -R * 0.12f, -R * 0.22f));
            }

            // Rolled outer lip.
            g.setColour (juce::Colours::black.withAlpha (0.80f));
            g.drawEllipse (circle (R).reduced (0.6f), 1.5f);

            {
                juce::Path lowerRim;
                arc (lowerRim, R * 0.985f, R * 0.985f,
                     juce::MathConstants<float>::pi * 0.06f,
                     juce::MathConstants<float>::pi * 0.94f);
                g.setColour (juce::Colours::white.withAlpha (0.30f));
                g.strokePath (lowerRim, juce::PathStrokeType (1.1f));

                juce::Path topRim;
                arc (topRim, R * 0.975f, R * 0.975f,
                     juce::MathConstants<float>::pi * 1.08f,
                     juce::MathConstants<float>::pi * 1.92f);
                g.setColour (juce::Colours::white.withAlpha (0.16f));
                g.strokePath (topRim, juce::PathStrokeType (0.9f));

                juce::Path innerLip;
                arc (innerLip, R * 0.925f, R * 0.925f,
                     juce::MathConstants<float>::pi * 0.52f,
                     juce::MathConstants<float>::pi * 1.00f);
                g.setColour (juce::Colours::white.withAlpha (0.12f));
                g.strokePath (innerLip, juce::PathStrokeType (juce::jmax (1.0f, R * 0.012f)));
            }
        }
        else
        {
            // No flange: a tighter contact shadow under the fluted body.
            for (int i = 4; i >= 1; --i)
            {
                const float grow  = (float) i * R * 0.014f;
                const float alpha = 0.045f - (float) i * 0.0075f;

                g.setColour (juce::Colours::black.withAlpha (juce::jmax (0.0f, alpha)));
                g.fillEllipse (light.panelRect (circle (bodyR + grow),
                                                R * 0.012f, R * 0.030f + grow * 0.20f));
            }
        }

        // ------------------------------------------------------------------
        // Fluted body, seen from directly above. There is no side wall, just
        // the scalloped top edge and the glossy black ring around the cap.
        // ------------------------------------------------------------------
        auto makeLobed = [&centre, this] (float radius)
        {
            constexpr int steps = 256;
            juce::Path p;

            for (int i = 0; i <= steps; ++i)
            {
                const float a = juce::MathConstants<float>::twoPi
                              * (float) i / (float) steps;
                const float r = radius * lobeScaleStyle (a);
                const float px = centre.x + std::cos (a) * r;
                const float py = centre.y + std::sin (a) * r;

                if (i == 0)
                    p.startNewSubPath (px, py);
                else
                    p.lineTo (px, py);
            }

            p.closeSubPath();
            return p;
        };

        const auto body = makeLobed (bodyR);

        // Cast shadow onto the skirt, offset down-right.
        for (int i = 4; i >= 1; --i)
        {
            const float grow = (float) i * R * 0.018f;
            g.setColour (juce::Colours::black.withAlpha (0.09f));
            g.fillEllipse (light.panelRect (circle (bodyR + grow),
                                            R * 0.020f + grow * 0.4f,
                                            R * 0.035f + grow * 0.4f));
        }

        {
            const float bodyTopMix = 0.12f
                                   * (1.0f - plasticColour.getPerceivedBrightness() * 0.80f);

            auto bodyFill = grad (plasticColour.interpolatedWith (juce::Colours::white,
                                                                  bodyTopMix),
                                  -bodyR * 0.42f, -bodyR * 0.48f,
                                  plasticDark (0.82f), bodyR * 0.42f, bodyR * 0.72f, false);
            bodyFill.addColour (0.30, plasticColour);
            bodyFill.addColour (0.58, plasticDark (0.58f));
            g.setGradientFill (bodyFill);
            g.fillPath (body);
            texturePlastic (g, body, side);
        }

        // Darken the outer lip so the body reads as a raised cylinder, and
        // bounce a little light around the upper-left.
        {
            juce::Graphics::ScopedSaveState clip (g);
            juce::Path bodyClip;
            bodyClip.addPath (body);
            g.reduceClipRegion (bodyClip, {});

            auto edgeShade = grad (juce::Colours::transparentBlack, 0.0f, 0.0f,
                                   juce::Colours::black.withAlpha (light.shade (0.52f * plasticShadowScale())),
                                   bodyR * 1.02f, bodyR * 1.02f, true);
            g.setGradientFill (edgeShade);
            g.fillPath (body);

            auto bodyGloss = grad (juce::Colours::white.withAlpha ((skirted ? 0.18f : 0.20f)
                                                                   * plasticGlossScale()),
                                   -bodyR * 0.58f, -bodyR * 0.58f,
                                   juce::Colours::transparentWhite,
                                   bodyR * 0.18f, bodyR * 0.30f, false);
            g.setGradientFill (bodyGloss);
            g.fillPath (body);

            auto lowerGloss = grad (juce::Colours::white.withAlpha ((skirted ? 0.08f : 0.12f)
                                                                    * plasticGlossScale()),
                                    -bodyR * 0.52f, bodyR * 0.58f,
                                    juce::Colours::transparentWhite,
                                    -bodyR * 0.02f, bodyR * 0.12f, true);
            g.setGradientFill (lowerGloss);
            g.fillPath (body);
        }

        // Scalloped edge highlight: short lit segments around the lobes.
        {
            constexpr int steps = 256;
            for (int i = 0; i < steps; ++i)
            {
                const float a0 = juce::MathConstants<float>::twoPi * (float) i / (float) steps;
                const float a1 = juce::MathConstants<float>::twoPi * (float) (i + 1) / (float) steps;
                const float am = 0.5f * (a0 + a1);

                const float upper = lightKey (am);
                const float lower = lightKey (am + juce::MathConstants<float>::pi);
                const float lit   = 0.72f * upper * upper + 0.55f * lower * lower;
                const float alpha = 0.02f + (skirted ? 0.26f : 0.38f) * lit;

                const float r0 = bodyR * lobeScaleStyle (a0);
                const float r1 = bodyR * lobeScaleStyle (a1);

                g.setColour (juce::Colours::white.withAlpha (alpha));
                g.drawLine (centre.x + std::cos (a0) * r0,
                            centre.y + std::sin (a0) * r0,
                            centre.x + std::cos (a1) * r1,
                            centre.y + std::sin (a1) * r1,
                            juce::jmax (0.7f, R * (skirted ? 0.008f : 0.011f)));
            }

            g.setColour (juce::Colours::black.withAlpha (skirted ? 0.72f : 0.56f));
            g.strokePath (body, juce::PathStrokeType (juce::jmax (0.8f, R * 0.009f)));
        }

        // ------------------------------------------------------------------
        // Spun-aluminium cap, concentric with the skirt.
        // ------------------------------------------------------------------
        const auto face = circle (faceR);

        // The body ring casts a shadow into the recess around the cap.
        g.setColour (juce::Colours::black.withAlpha (0.60f * plasticShadowScale()));
        g.fillEllipse (light.panelRect (circle (faceR + R * 0.055f), 0.0f, R * 0.020f));

        // The cap is drawn in panel space: the gradients are built from
        // absolute panel offsets instead of being compensated per point, so
        // the broad specular cannot travel with the body under a host that
        // rotates the finished drawing.
        {
            juce::Graphics::ScopedSaveState panelSpace (g);
            g.addTransform (juce::AffineTransform::rotation (-frameRotation,
                                                             centre.x, centre.y));

            auto pgrad = [&] (juce::Colour c1, float dx1, float dy1,
                              juce::Colour c2, float dx2, float dy2, bool radial)
            {
                return juce::ColourGradient (c1, centre.x + dx1, centre.y + dy1,
                                             c2, centre.x + dx2, centre.y + dy2, radial);
            };

            auto pfill = [&] (juce::Rectangle<float> r, float dx, float dy)
            {
                return r.translated (dx, dy);
            };

            {
            auto bezel = pgrad (juce::Colour (0xff505050), -faceR * 0.82f, -faceR * 0.82f,
                               juce::Colour (0xff030303), faceR * 0.58f, faceR * 0.90f, true);
            g.setGradientFill (bezel);
            g.fillEllipse (circle (faceR + R * 0.035f));
        }

        {
            juce::Graphics::ScopedSaveState clip (g);
            juce::Path faceClip;
            faceClip.addEllipse (face);
            g.reduceClipRegion (faceClip, {});

            auto metal = pgrad (metalColour.interpolatedWith (juce::Colours::white, light.metalHighlight (0.78f)),
                               -faceR * 0.55f, -faceR * 0.58f,
                               metalColour.interpolatedWith (juce::Colours::black, light.metalDark (0.59f)),
                               faceR * 0.55f, faceR * 0.70f, false);
            metal.addColour (0.16, metalColour.interpolatedWith (juce::Colours::white, light.metalHighlight (0.54f)));
            metal.addColour (0.38, metalColour.interpolatedWith (juce::Colours::white, light.metalHighlight (0.11f)));
            metal.addColour (0.58, metalColour.interpolatedWith (juce::Colours::black, light.metalDark (0.15f)));
            metal.addColour (0.78, metalColour.interpolatedWith (juce::Colours::black, light.metalDark (0.36f)));
            g.setGradientFill (metal);
            g.fillEllipse (face);

            // Broad upper-left key reflection, then a narrow polished streak.
            {
                juce::Graphics::ScopedSaveState s (g);
                g.addTransform (juce::AffineTransform::rotation (-0.58f,
                                                                 centre.x, centre.y));

                auto key = pgrad (juce::Colours::white.withAlpha (light.metalHighlight (0.34f)), -faceR * 0.52f, -faceR * 0.54f,
                                 juce::Colours::transparentWhite, -faceR * 0.02f, -faceR * 0.04f, true);
                g.setGradientFill (key);
                g.fillEllipse (pfill (circle (faceR * 0.72f),
                                                -faceR * 0.24f, -faceR * 0.28f));

                auto streak = pgrad (juce::Colours::white.withAlpha (light.metalHighlight (0.55f)), -faceR * 0.62f, -faceR * 0.38f,
                                    juce::Colours::transparentWhite, -faceR * 0.12f, -faceR * 0.06f, true);
                g.setGradientFill (streak);
                g.fillEllipse (pfill (circle (faceR * 0.46f),
                                                -faceR * 0.28f, -faceR * 0.27f));
            }

            // Lower-left specular crescent and lower-right falloff.
            {
                // Already in panel space: no host-rotation shift here.
                juce::Path crescent;
                crescent.addCentredArc (centre.x, centre.y,
                                        faceR * 0.885f, faceR * 0.885f, 0.0f,
                                        juce::MathConstants<float>::pi * 0.67f,
                                        juce::MathConstants<float>::pi * 1.12f, true);
                g.setColour (juce::Colours::white.withAlpha (light.metalHighlight (0.26f)));
                g.strokePath (crescent, juce::PathStrokeType (juce::jmax (1.5f, R * 0.035f)));

                auto falloff = pgrad (juce::Colours::transparentBlack, 0.0f, 0.0f,
                                     juce::Colour (0xff0e0e0d).withAlpha (light.metalDark (0.40f)),
                                     faceR * 0.92f, faceR * 0.86f, true);
                g.setGradientFill (falloff);
                g.fillEllipse (face);
            }


            // Concentric brushing.
            const int rings = juce::jlimit (36, 190, (int) (faceR * 0.68f));
            for (int i = 1; i <= rings; ++i)
            {
                const float t  = (float) i / (float) rings;
                const float rr = faceR * (0.030f + 0.970f * t);
                const float n  = 0.5f + 0.5f * std::sin ((float) i * 2.399f + 0.8f);

                g.setColour ((i & 1 ? juce::Colours::white : juce::Colours::black)
                                 .withAlpha (0.014f + 0.024f * n));
                g.drawEllipse (circle (rr), 0.7f);
            }

            // Directional sunburst wedges. The angles are panel angles here, and
            // lightKey expects drawing-frame angles, hence the frameRotation shift.
            constexpr int wedges = 72;
            for (int i = 0; i < wedges; ++i)
            {
                const float a0 = juce::MathConstants<float>::twoPi * (float) i / (float) wedges;
                const float a1 = juce::MathConstants<float>::twoPi * (float) (i + 1) / (float) wedges;
                const float am = 0.5f * (a0 + a1);
                const float lit = lightKey (am - frameRotation);

                juce::Path wedge;
                wedge.startNewSubPath (centre.x, centre.y);
                wedge.lineTo (centre.x + std::cos (a0) * faceR,
                              centre.y + std::sin (a0) * faceR);
                wedge.lineTo (centre.x + std::cos (a1) * faceR,
                              centre.y + std::sin (a1) * faceR);
                wedge.closeSubPath();

                g.setColour (juce::Colours::white.withAlpha (light.metalHighlight (0.004f + 0.040f * std::pow (lit, 3.0f))));
                g.fillPath (wedge);
            }

            // Fine radial grain.
            const int spokes = juce::jlimit (72, 240, (int) (faceR * 1.25f));
            for (int i = 0; i < spokes; ++i)
            {
                const float a   = juce::MathConstants<float>::twoPi * (float) i / (float) spokes;
                const float lit = lightKey (a - frameRotation);
                const float r0  = faceR * 0.055f;
                const float r1  = faceR * (0.985f - 0.015f *
                                           (0.5f + 0.5f * std::sin ((float) i * 1.71f)));
                const bool  lightSpoke = (i % 2) == 0;
                const float alpha = lightSpoke
                                    ? light.metalHighlight (0.014f + 0.045f * std::pow (lit, 4.0f))
                                    : 0.008f + 0.024f * (1.0f - lit);

                g.setColour ((lightSpoke ? juce::Colours::white : juce::Colours::black)
                                 .withAlpha (alpha));
                g.drawLine (centre.x + std::cos (a) * r0,
                            centre.y + std::sin (a) * r0,
                            centre.x + std::cos (a) * r1,
                            centre.y + std::sin (a) * r1,
                            juce::jmax (0.55f, R * 0.0024f));
            }

            // Spindle shadow and a small polished centre.
            g.setColour (juce::Colours::black.withAlpha (0.10f));
            g.fillEllipse (circle (faceR * 0.075f));

            auto hub = pgrad (juce::Colours::white.withAlpha (light.metalHighlight (0.28f)), -faceR * 0.03f, -faceR * 0.03f,
                             juce::Colours::transparentWhite, faceR * 0.04f, faceR * 0.04f, true);
            g.setGradientFill (hub);
            g.fillEllipse (circle (faceR * 0.055f));
        }

        }

        // Machined rim around the metal cap.
        g.setColour (juce::Colour (0xff141414));
        g.drawEllipse (face.reduced (0.2f), juce::jmax (0.8f, R * 0.010f));

        // Glossy bevel on the black body, just outside the cap.
        {
            juce::Path bodyLip;
            arc (bodyLip, faceR * 1.105f, faceR * 1.105f,
                 juce::MathConstants<float>::pi * 0.86f,
                 juce::MathConstants<float>::pi * 1.62f);
            g.setColour (juce::Colours::white.withAlpha (0.20f));
            g.strokePath (bodyLip, juce::PathStrokeType (juce::jmax (1.2f, R * 0.020f)));

            juce::Path lowerBodyLip;
            arc (lowerBodyLip, faceR * 1.115f, faceR * 1.115f,
                 juce::MathConstants<float>::pi * 0.45f,
                 juce::MathConstants<float>::pi * 0.94f);
            g.setColour (juce::Colours::white.withAlpha (0.13f));
            g.strokePath (lowerBodyLip, juce::PathStrokeType (juce::jmax (0.8f, R * 0.012f)));
        }

        {
            juce::Path upperChamfer;
            arc (upperChamfer, faceR * 1.004f, faceR * 1.004f,
                 juce::MathConstants<float>::pi * 0.92f,
                 juce::MathConstants<float>::pi * 1.92f);
            g.setColour (juce::Colours::white.withAlpha (light.metalHighlight (0.58f)));
            g.strokePath (upperChamfer, juce::PathStrokeType (juce::jmax (0.7f, R * 0.010f)));

            juce::Path lowerChamfer;
            arc (lowerChamfer, faceR * 1.008f, faceR * 1.008f,
                 juce::MathConstants<float>::pi * 0.02f,
                 juce::MathConstants<float>::pi * 0.70f);
            g.setColour (juce::Colours::black.withAlpha (0.55f));
            g.strokePath (lowerChamfer, juce::PathStrokeType (juce::jmax (0.8f, R * 0.012f)));
        }

        // ------------------------------------------------------------------
        // Position dot on the skirt.
        // ------------------------------------------------------------------
        {
            const float dotRadius = skirted ? R * 0.052f : bodyR * 0.040f;
            const float dotDist   = skirted ? R * 0.905f : bodyR * 0.860f;

            // JUCE measures the rotary angle clockwise from 12 o'clock, so the
            // screen direction is angle - 90 deg.
            const float dotAngle = angle - juce::MathConstants<float>::halfPi;
            const juce::Point<float> dotCentre (centre.x + std::cos (dotAngle) * dotDist,
                                                centre.y + std::sin (dotAngle) * dotDist);

            g.setColour (juce::Colours::black.withAlpha (0.65f));
            const auto dotShadowOffset = light.panelOffset (0.0f, R * 0.010f);
            g.fillEllipse (circle (dotRadius * 1.18f)
                               .translated (dotCentre.x - centre.x + dotShadowOffset.x,
                                            dotCentre.y - centre.y + dotShadowOffset.y));

            const auto indicator = plasticIndicator();

            const auto dotA = light.panelPoint (dotCentre, -dotRadius * 0.35f, -dotRadius * 0.42f);
            const auto dotB = light.panelPoint (dotCentre, dotRadius * 0.35f, dotRadius * 0.50f);

            auto dot = juce::ColourGradient (indicator.interpolatedWith (juce::Colours::white, 0.10f),
                                             dotA.x, dotA.y,
                                             indicator.darker (0.12f),
                                             dotB.x, dotB.y,
                                             true);
            g.setGradientFill (dot);
            g.fillEllipse (juce::Rectangle<float> (dotRadius * 2.0f, dotRadius * 2.0f)
                               .withCentre (dotCentre));

            g.setColour (juce::Colours::white.withAlpha (
                indicator.getPerceivedBrightness() > 0.55f ? 0.18f : 0.72f));
            const auto specular = light.panelPoint (dotCentre, -dotRadius * 0.25f,
                                                    -dotRadius * 0.28f);
            g.fillEllipse (juce::Rectangle<float> (dotRadius * 0.66f, dotRadius * 0.50f)
                               .withCentre (specular));
        }
    }
    /** Radius multiplier for the eight flutes on the knob body. The second
        harmonic makes the valleys narrower and the lobes rounder than a plain
        cosine, which is what gives the moulded bakelite its scalloped edge.
    */
    juce::Colour plasticLit (float amount) const
    {
        return plasticColour.interpolatedWith (juce::Colours::white, amount);
    }

    juce::Colour plasticDark (float amount) const
    {
        return plasticColour.interpolatedWith (juce::Colours::black,
                                               light.shade (amount * plasticShadowScale()));
    }

    float plasticShadowScale() const
    {
        return juce::jmap (plasticColour.getPerceivedBrightness(),
                           0.10f, 0.90f, 1.00f, 0.30f);
    }

    juce::Colour plasticIndicator() const
    {
        return getKnobIndicatorColour (plasticColour);
    }

    float plasticGlossScale() const
    {
        return juce::jmap (plasticColour.getPerceivedBrightness(),
                           0.12f, 0.90f, 1.00f, 0.38f);
    }

    // The fixed key light: one source for every lit term in this renderer.
    float lightKey (float screenAngle) const
    {
        return light.key (screenAngle);
    }

    float lightSpec (float screenAngle, float offset, float exponent) const
    {
        return light.spec (screenAngle, offset, exponent);
    }

    float lobeScaleStyle (float a) const
    {
        return 1.0f + lobeDepth * std::cos (8.0f * a)
                    - lobeSecond * std::cos (16.0f * a);
    }
    bool  skirted = true;
    float lobeDepth = 0.072f;
    float lobeSecond = 0.016f;
    juce::Colour plasticColour { 0xff202020 };
    juce::Colour metalColour { 0xffc8c3b7 };
};

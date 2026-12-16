#pragma once

#include <cmath>

#include <juce_gui_basics/juce_gui_basics.h>

#include "KnobColours.h"

/** Encoder knob: a black crenellated cap inside a ring of LEDs.

    - a matte black bezel carrying a ring of round LEDs over the travel of the
      knob; the LEDs light one after another as the value rises (the first is
      lit at the minimum, all are lit at the maximum, and the next one fades in
      between steps),
    - a dark well around a black cap with tight crenellations on its edge and
      a shallow dished top; the cap turns with the value.

    The palette colours the LEDs (default White). Black LEDs make no sense, so
    the Black finish lights them warm white (#FFF8E8), as Beacon does for its
    pointer. The body is always black.

    The LED ring must stay on the panel and read the value, so this model draws
    its own rotation (`handlesOwnRotation`): a rotating host passes the real
    value through instead of turning the finished drawing.
*/
class EncoderLookAndFeel : public KnobLookAndFeel
{
public:
    EncoderLookAndFeel() = default;

    bool handlesOwnRotation() const noexcept override { return true; }

    void setPlasticColour (juce::Colour c) noexcept { ledColour = c; }
    juce::Colour getPlasticColour() const noexcept  { return ledColour; }

    void setPlasticFinish (KnobFinish f) noexcept
    {
        ledFinish = f;
        ledColour = (f == KnobFinish::black) ? juce::Colour (0xfffff8e8)
                                             : getKnobFinishColour (f);
    }

    KnobFinish getPlasticFinish() const noexcept { return ledFinish; }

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

        const float bezelR = side * 0.470f;   // outer bezel
        const float ledRingR = side * 0.398f; // LED centres
        const float ledR   = side * 0.034f;   // LED lens
        const float wellR  = side * 0.335f;   // dark well round the cap
        const float capR   = side * 0.305f;   // crest of the crenellations

        const float angle = rotaryStartAngle
                          + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        const auto dir = light.unitDirection();
        const auto body = getKnobFinishColour (KnobFinish::black);

        auto circle = [&centre] (float r)
        {
            return juce::Rectangle<float> (centre.x - r, centre.y - r, r * 2.0f, r * 2.0f);
        };

        // Contact shadow.
        for (int i = 4; i >= 1; --i)
        {
            const float grow = (float) i * bezelR * 0.016f;
            g.setColour (juce::Colours::black.withAlpha (0.05f));
            g.fillEllipse (light.panelRect (circle (bezelR + grow), bezelR * 0.010f, bezelR * 0.026f));
        }

        // Bezel: flat matte black with a rounded edge.
        {
            juce::ColourGradient face (body.interpolatedWith (juce::Colours::white, 0.07f),
                                       centre.x + dir.x * bezelR, centre.y + dir.y * bezelR,
                                       body.interpolatedWith (juce::Colours::black, light.shade (0.60f)),
                                       centre.x - dir.x * bezelR, centre.y - dir.y * bezelR, false);
            face.addColour (0.5, body.interpolatedWith (juce::Colours::black, 0.25f));
            g.setGradientFill (face);
            g.fillEllipse (circle (bezelR));
            texturePlastic (g, circle (bezelR), side);

            juce::Path disc;
            disc.addEllipse (circle (bezelR));

            juce::Graphics::ScopedSaveState clip (g);
            g.reduceClipRegion (disc, {});

            juce::ColourGradient edge (juce::Colours::white.withAlpha (0.20f),
                                       centre.x + dir.x * bezelR, centre.y + dir.y * bezelR,
                                       juce::Colours::black.withAlpha (light.shade (0.45f)),
                                       centre.x - dir.x * bezelR, centre.y - dir.y * bezelR, false);
            edge.addColour (0.38, juce::Colours::transparentBlack);
            edge.addColour (0.62, juce::Colours::transparentBlack);
            g.setGradientFill (edge);
            g.drawEllipse (circle (bezelR - bezelR * 0.020f), juce::jmax (1.0f, bezelR * 0.040f));
        }

        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.drawEllipse (circle (bezelR), juce::jmax (0.7f, bezelR * 0.008f));

        drawLeds (g, centre, ledRingR, ledR, sliderPos, rotaryStartAngle, rotaryEndAngle, dir);

        // Well: a dark recess round the cap, lit on its far wall.
        {
            juce::ColourGradient well (juce::Colours::black,
                                       centre.x + dir.x * wellR, centre.y + dir.y * wellR,
                                       body.interpolatedWith (juce::Colours::white, 0.06f),
                                       centre.x - dir.x * wellR, centre.y - dir.y * wellR, false);
            well.addColour (0.55, juce::Colour (0xff050505));
            g.setGradientFill (well);
            g.fillEllipse (circle (wellR));
        }

        // Cap shadow in the well, away from the light.
        for (int i = 0; i < 4; ++i)
        {
            juce::Path s = crenellated (centre, capR, angle);
            const auto o = -(dir * (capR * (0.012f + 0.010f * (float) i)));
            s.applyTransform (juce::AffineTransform::translation (o.x, o.y));
            g.setColour (juce::Colours::black.withAlpha (0.30f));
            g.fillPath (s);
        }

        // Crenellated cap: the teeth are its side wall, lit on one side.
        const auto cap = crenellated (centre, capR, angle);
        {
            juce::ColourGradient wall (body.interpolatedWith (juce::Colours::white, 0.16f),
                                       centre.x + dir.x * capR, centre.y + dir.y * capR,
                                       body.interpolatedWith (juce::Colours::black, light.shade (0.75f)),
                                       centre.x - dir.x * capR, centre.y - dir.y * capR, false);
            wall.addColour (0.5, body.interpolatedWith (juce::Colours::black, 0.20f));
            g.setGradientFill (wall);
            g.fillPath (cap);
            texturePlastic (g, cap, side);

            // Each tooth catches the light on its lit flank.
            juce::Graphics::ScopedSaveState clip (g);
            g.reduceClipRegion (cap, {});

            for (int t = 0; t < kTeeth; ++t)
            {
                const float a   = angle + juce::MathConstants<float>::twoPi * (float) t / (float) kTeeth;
                const float lit = light.key (a - juce::MathConstants<float>::halfPi);
                const auto  p0  = centre.getPointOnCircumference (capR * 0.90f, a);
                const auto  p1  = centre.getPointOnCircumference (capR * 1.01f, a);
                g.setColour (juce::Colours::white.withAlpha (0.10f * std::pow (lit, 3.0f)));
                g.drawLine ({ p0, p1 }, juce::jmax (0.7f, capR * 0.030f));
            }
        }

        g.setColour (juce::Colours::black.withAlpha (0.70f));
        g.strokePath (cap, juce::PathStrokeType (juce::jmax (0.6f, capR * 0.008f)));

        // Top: a shallow dish inside the teeth, with a lit far rim.
        {
            const float topR = capR * 0.80f;

            juce::ColourGradient dish (body.interpolatedWith (juce::Colours::black, light.shade (0.45f)),
                                       centre.x + dir.x * topR, centre.y + dir.y * topR,
                                       body.interpolatedWith (juce::Colours::white, 0.10f),
                                       centre.x - dir.x * topR, centre.y - dir.y * topR, false);
            dish.addColour (0.5, body);
            g.setGradientFill (dish);
            g.fillEllipse (circle (topR));
            texturePlastic (g, circle (topR), side);

            juce::ColourGradient rim (juce::Colours::white.withAlpha (0.16f),
                                      centre.x + dir.x * topR, centre.y + dir.y * topR,
                                      juce::Colours::black.withAlpha (0.35f),
                                      centre.x - dir.x * topR, centre.y - dir.y * topR, false);
            g.setGradientFill (rim);
            g.drawEllipse (circle (topR + capR * 0.010f), juce::jmax (0.8f, capR * 0.022f));
        }
    }

private:
    static constexpr int kTeeth = 36;
    static constexpr int kLeds  = 11;

    /** Tight crenellations: flat-topped teeth with short rounded slopes. */
    static juce::Path crenellated (juce::Point<float> c, float crestR, float phase)
    {
        constexpr int   steps = 720;
        constexpr float depth = 0.075f;   // tooth depth as a fraction of the crest radius
        constexpr float sharp = 2.6f;     // squareness of the teeth

        const float norm = std::tanh (sharp);
        juce::Path p;

        for (int i = 0; i <= steps; ++i)
        {
            const float a = juce::MathConstants<float>::twoPi * (float) i / (float) steps;
            const float u = std::tanh (sharp * std::cos ((float) kTeeth * (a - phase))) / norm;
            const float r = crestR * (1.0f - depth * 0.5f * (1.0f - u));
            const juce::Point<float> pt (c.x + std::cos (a) * r, c.y + std::sin (a) * r);

            if (i == 0) p.startNewSubPath (pt);
            else        p.lineTo (pt);
        }

        p.closeSubPath();
        return p;
    }

    void drawLeds (juce::Graphics& g, juce::Point<float> centre,
                   float ringR, float ledR, float sliderPos,
                   float startAngle, float endAngle,
                   juce::Point<float> dir) const
    {
        // First LED lit at the minimum, all lit at the maximum; the next LED
        // fades in between steps.
        const float level = 1.0f + juce::jlimit (0.0f, 1.0f, sliderPos) * (float) (kLeds - 1);

        const auto lens = ledColour;
        const auto offLens = lens.interpolatedWith (juce::Colour (0xff101010), 0.86f);

        for (int i = 0; i < kLeds; ++i)
        {
            const float a = startAngle + (endAngle - startAngle) * (float) i / (float) (kLeds - 1);
            const auto  c = centre.getPointOnCircumference (ringR, a);
            const float b = juce::jlimit (0.0f, 1.0f, level - (float) i);

            auto disc = [&c] (float r)
            {
                return juce::Rectangle<float> (c.x - r, c.y - r, r * 2.0f, r * 2.0f);
            };

            // Socket: a recess in the bezel, lit on its far side.
            {
                juce::ColourGradient socket (juce::Colours::black,
                                             c.x + dir.x * ledR * 1.25f, c.y + dir.y * ledR * 1.25f,
                                             juce::Colour (0xff2a2a2a),
                                             c.x - dir.x * ledR * 1.25f, c.y - dir.y * ledR * 1.25f, false);
                g.setGradientFill (socket);
                g.fillEllipse (disc (ledR * 1.25f));
            }

            // Unlit lens: a dark dome with a faint tint of the LED colour.
            {
                const auto hot = c + dir * (ledR * 0.40f);
                juce::ColourGradient dome (offLens.brighter (0.35f), hot.x, hot.y,
                                           offLens.darker (0.6f), hot.x + ledR * 1.3f, hot.y, true);
                g.setGradientFill (dome);
                g.fillEllipse (disc (ledR));
            }

            if (b > 0.001f)
            {
                // Glow spilling onto the bezel.
                juce::ColourGradient glow (lens.withAlpha (0.42f * b), c.x, c.y,
                                           lens.withAlpha (0.0f), c.x + ledR * 2.7f, c.y, true);
                glow.addColour (0.35, lens.withAlpha (0.20f * b));
                g.setGradientFill (glow);
                g.fillEllipse (disc (ledR * 2.7f));

                // Lit lens: a hot core fading to the LED colour at the edge.
                juce::ColourGradient lit (lens.interpolatedWith (juce::Colours::white, 0.70f).withAlpha (b),
                                          c.x, c.y,
                                          lens.interpolatedWith (juce::Colours::black, 0.10f).withAlpha (b),
                                          c.x + ledR, c.y, true);
                lit.addColour (0.55, lens.interpolatedWith (juce::Colours::white, 0.25f).withAlpha (b));
                g.setGradientFill (lit);
                g.fillEllipse (disc (ledR));
            }

            // Specular glint on the lens, toward the light.
            {
                const auto s = c + dir * (ledR * 0.45f);
                juce::ColourGradient glint (juce::Colours::white.withAlpha (0.45f), s.x, s.y,
                                            juce::Colours::transparentWhite, s.x + ledR * 0.42f, s.y, true);
                g.setGradientFill (glint);
                g.fillEllipse (disc (ledR));
            }

            g.setColour (juce::Colours::black.withAlpha (0.55f));
            g.drawEllipse (disc (ledR), juce::jmax (0.5f, ledR * 0.08f));
        }
    }

    KnobFinish ledFinish { KnobFinish::white };
    juce::Colour ledColour { getKnobFinishColour (KnobFinish::white) };
};

#pragma once

#include <cmath>

#include "MeterTypes.h"

/**
    Draws one meter into a rectangle.

    Every style reads the same MeterState and MeterOptions, so switching style
    only changes the geometry: the value, the ballistics and the peak hold are
    shared. The renderer never allocates and never touches a Component, which is
    what lets HISE call it straight from a panel's paint routine.
*/
namespace namforge
{

namespace meter_detail
{

/** Colour at a position along the meter, 0 = start of the scale, 1 = end. */
inline juce::Colour rampColour (float position, const MeterOptions& options)
{
    position = juce::jlimit (0.0f, 1.0f, position);

    if (options.mode == MeterMode::Gain || options.mode == MeterMode::Custom)
    {
        if (position < 0.5f)
            return options.low.interpolatedWith (options.mid, position * 2.0f);

        return options.mid.interpolatedWith (options.hot, (position - 0.5f) * 2.0f);
    }

    // Gain reduction and gates have no safe green area: they read amber to red.
    return options.mid.interpolatedWith (options.hot, position);
}

inline juce::Colour dimColour (const juce::Colour& colour)
{
    return colour.withMultipliedSaturation (0.35f).withAlpha (0.28f);
}


/** Cell for one segment, index 0 is the near end (left / bottom). */
inline juce::Rectangle<float> segmentCell (juce::Rectangle<float> area,
                                           int index,
                                           int count,
                                           float spacing,
                                           bool vertical)
{
    const float gap = spacing * 0.5f;

    if (vertical)
    {
        const float h = area.getHeight() / (float) count;
        const float top = area.getBottom() - (float) (index + 1) * h;

        return { area.getX(), top + h * gap, area.getWidth(), h * (1.0f - spacing) };
    }

    const float w = area.getWidth() / (float) count;
    const float left = area.getX() + (float) index * w;

    return { left + w * gap, area.getY(), w * (1.0f - spacing), area.getHeight() };
}

// ---- 3D LEDs (Segmented / Diodes) ------------------------------------------
//
// Light comes from the upper left, like on the knobs. Per LED: one glow (a
// radial gradient for a circle, four stacked rounded rectangles for a segment),
// a bezel, the lens (one gradient fill), a thin edge and one specular highlight.
// That is 4 to 6 draw calls per lit LED and 3 to 4 per unlit one, all vector
// fills, no blur and no image allocation.

inline juce::Colour ledCore (const juce::Colour& colour)
{
    // Same hue and saturation, a little brighter: the core must not turn pastel.
    return colour.withBrightness (juce::jmin (1.0f, colour.getBrightness() * 1.12f + 0.02f));
}

inline juce::Colour ledUnlit (const juce::Colour& colour, float brightness)
{
    return colour.withAlpha (1.0f).withMultipliedSaturation (0.85f).withMultipliedBrightness (brightness);
}

/** Specular spot: a soft white ellipse, one gradient fill. */
inline void fillSpecular (juce::Graphics& g, juce::Point<float> centre, float rx, float ry, float alpha)
{
    juce::ColourGradient gradient (juce::Colours::white.withAlpha (alpha), 0.0f, 0.0f,
                                   juce::Colours::white.withAlpha (0.0f), 1.0f, 0.0f, true);
    gradient.addColour (0.45, juce::Colours::white.withAlpha (alpha * 0.45f));

    juce::FillType fill (gradient);
    fill.transform = juce::AffineTransform::scale (rx, ry).translated (centre.x, centre.y);
    g.setFillType (fill);
    g.fillEllipse (centre.x - rx, centre.y - ry, rx * 2.0f, ry * 2.0f);
}

inline void drawLedGlowRound (juce::Graphics& g, juce::Rectangle<float> circle,
                              const juce::Colour& colour, float strength)
{
    // Degenerate cell (tiny panel): nothing to draw, and the gradient
    // stops below would be NaN.
    if (circle.getWidth() <= 0.5f)
        return;

    const float d = circle.getWidth();
    const float radius = d * 0.5f;
    const float outer = radius + d * (d < 4.0f ? 0.3f : 0.55f);
    const float inner = radius / outer;
    const auto c = circle.getCentre();

    juce::ColourGradient gradient (colour.withAlpha (0.60f * strength), c.x, c.y,
                                   colour.withAlpha (0.0f), c.x + outer, c.y, true);
    gradient.addColour ((double) inner, colour.withAlpha (0.45f * strength));
    gradient.addColour ((double) (inner + (1.0f - inner) * 0.45f), colour.withAlpha (0.16f * strength));

    g.setGradientFill (gradient);
    g.fillEllipse (c.x - outer, c.y - outer, outer * 2.0f, outer * 2.0f);
}

inline void drawLedGlowRect (juce::Graphics& g, juce::Rectangle<float> cell,
                             const juce::Colour& colour, float strength)
{
    // Degenerate cell (tiny panel): nothing to draw, and the gradient
    // stops below would be NaN.
    if (cell.getWidth() <= 0.5f || cell.getHeight() <= 0.5f)
        return;

    const float s = juce::jmin (cell.getWidth(), cell.getHeight());
    const float reach = s * (s < 4.0f ? 0.4f : 0.55f);
    const float corner = juce::jmin (3.0f, s * 0.35f);

    static const float grow[4] = { 1.0f, 0.72f, 0.46f, 0.22f };
    static const float alpha[4] = { 0.05f, 0.07f, 0.10f, 0.13f };

    for (int i = 0; i < 4; ++i)
    {
        g.setColour (colour.withAlpha (alpha[i] * strength));
        g.fillRoundedRectangle (cell.expanded (reach * grow[i]), corner + reach * grow[i]);
    }
}

inline void drawLedRound (juce::Graphics& g, juce::Rectangle<float> circle,
                          const juce::Colour& colour, bool lit)
{
    // Degenerate cell (tiny panel): nothing to draw, and the gradient
    // stops below would be NaN.
    if (circle.getWidth() <= 0.5f)
        return;

    const float d = circle.getWidth();
    const auto c = circle.getCentre();

    g.setColour (juce::Colour (0x88000000));
    g.fillEllipse (circle.expanded (d * 0.05f));

    const juce::Point<float> focus (c.x - d * 0.12f, c.y - d * 0.14f);
    juce::ColourGradient gradient = lit
        ? juce::ColourGradient (ledCore (colour), focus.x, focus.y,
                                colour.darker (0.6f), focus.x + d * 0.78f, focus.y, true)
        : juce::ColourGradient (ledUnlit (colour, 0.55f), focus.x, focus.y,
                                ledUnlit (colour, 0.12f), focus.x + d * 0.78f, focus.y, true);

    gradient.addColour (0.45, lit ? colour : ledUnlit (colour, 0.30f));
    g.setGradientFill (gradient);
    g.fillEllipse (circle);

    const float edge = juce::jmax (0.8f, d * 0.05f);

    if (lit)
        g.setColour (juce::Colour (0x8c000000));
    else
        g.setColour (colour.withAlpha (0.32f));

    g.drawEllipse (circle.reduced (edge * 0.5f), edge);

    if (d >= 4.0f)
        fillSpecular (g, { c.x - d * 0.20f, c.y - d * 0.22f }, d * 0.17f, d * 0.11f, lit ? 0.55f : 0.20f);
}

inline void drawLedRect (juce::Graphics& g, juce::Rectangle<float> cell,
                         const juce::Colour& colour, bool lit,
                         bool flip = false, bool highlight = true)
{
    // Degenerate cell (tiny panel): nothing to draw, and the gradient
    // stops below would be NaN.
    if (cell.getWidth() <= 0.5f || cell.getHeight() <= 0.5f)
        return;

    const float w = cell.getWidth();
    const float h = cell.getHeight();
    const float s = juce::jmin (w, h);
    const bool acrossY = h <= w;   // the lens is shaded along the short axis
    const float corner = juce::jmin (3.0f, s * 0.35f);

    g.setColour (juce::Colour (0x88000000));
    g.fillRoundedRectangle (cell.expanded (juce::jmin (0.75f, s * 0.12f)), corner + 0.5f);

    // `flip` starts the shading on the opposite edge (used by Arc, where the
    // side that faces the light depends on the angle).
    const auto first = cell.getTopLeft();
    const auto second = acrossY ? cell.getBottomLeft() : cell.getTopRight();
    const auto start = flip ? second : first;
    const auto end = flip ? first : second;

    juce::ColourGradient gradient = lit
        ? juce::ColourGradient (colour, start.x, start.y,
                                colour.darker (0.6f), end.x, end.y, false)
        : juce::ColourGradient (ledUnlit (colour, 0.50f), start.x, start.y,
                                ledUnlit (colour, 0.12f), end.x, end.y, false);

    gradient.addColour (0.38, lit ? ledCore (colour) : ledUnlit (colour, 0.34f));
    g.setGradientFill (gradient);
    g.fillRoundedRectangle (cell, corner);

    if (lit)
        g.setColour (juce::Colour (0x8c000000));
    else
        g.setColour (colour.withAlpha (0.32f));

    g.drawRoundedRectangle (cell.reduced (0.5f), corner, 1.0f);

    if (s < 4.0f || !highlight)
        return;

    // Highlight along the upper (or left) edge, nearer the upper-left end.
    const float alpha = lit ? 0.45f : 0.16f;
    juce::Rectangle<float> spot = acrossY
        ? juce::Rectangle<float> (cell.getX() + s * 0.30f, cell.getY() + s * 0.10f, w * 0.50f - s * 0.30f, s * 0.22f)
        : juce::Rectangle<float> (cell.getX() + s * 0.10f, cell.getY() + s * 0.30f, s * 0.22f, h * 0.50f - s * 0.30f);

    if (spot.getWidth() <= 0.5f || spot.getHeight() <= 0.5f)
        return;

    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (alpha), spot.getX(), spot.getY(),
                                             juce::Colours::white.withAlpha (0.0f),
                                             acrossY ? spot.getX() : spot.getRight(),
                                             acrossY ? spot.getBottom() : spot.getY(), false));
    g.fillRoundedRectangle (spot, juce::jmin (spot.getWidth(), spot.getHeight()) * 0.5f);
}

/** How far the glow of one LED reaches past its cell. */
inline float ledGlowReach (juce::Rectangle<float> cell)
{
    const float s = juce::jmin (cell.getWidth(), cell.getHeight());
    return s * (s < 4.0f ? 0.4f : 0.55f);
}

inline void drawSegmentRow3D (juce::Graphics& g,
                              juce::Rectangle<float> area,
                              juce::Rectangle<float> clip,
                              const MeterState& state,
                              const MeterOptions& options,
                              bool round)
{
    const int count = options.getNumSegments();
    const bool vertical = options.orientation == MeterOrientation::Vertical;

    const float valueDb = options.toDecibels (state.value);
    const float peakDb = options.toDecibels (state.peak);
    const int peakIndex = (state.peak > 0.001f && options.peakHold) ? options.getSegmentFor (peakDb) : -1;

    // The glow fades out near the component edge; this only trims what is left of it.
    const juce::Graphics::ScopedSaveState saved (g);
    g.reduceClipRegion (clip.getSmallestIntegerContainer());

    auto cellFor = [&] (int i)
    {
        auto cell = segmentCell (area, i, count, options.getSpacing(), vertical);

        if (round)
        {
            const float diameter = juce::jmin (cell.getWidth(), cell.getHeight());
            cell = cell.withSizeKeepingCentre (diameter, diameter);
        }

        return cell;
    };

    auto isLit = [&] (int i)
    {
        const int fromStart = options.isReversed() ? count - 1 - i : i;
        return valueDb >= options.getSegmentRange (fromStart).getEnd();
    };

    // Glows first, so a neighbour's glow never washes over a lens.
    for (int i = 0; i < count; ++i)
    {
        const bool peak = i == peakIndex;

        if (!isLit (i) && !peak)
            continue;

        const auto colour = rampColour (options.toNormalised (options.getSegmentRange (i).getEnd()), options);
        const auto glow = peak ? ledCore (colour) : colour;
        const float strength = peak ? 1.3f : 1.0f;

        if (round)
            drawLedGlowRound (g, cellFor (i), glow, strength);
        else
            drawLedGlowRect (g, cellFor (i), glow, strength);
    }

    for (int i = 0; i < count; ++i)
    {
        const bool peak = i == peakIndex;
        const bool lit = isLit (i) || peak;
        auto colour = rampColour (options.toNormalised (options.getSegmentRange (i).getEnd()), options);

        if (peak)
            colour = ledCore (colour);

        if (round)
            drawLedRound (g, cellFor (i), colour, lit);
        else
            drawLedRect (g, cellFor (i), colour, lit);
    }
}

inline void drawSegmentRow (juce::Graphics& g,
                            juce::Rectangle<float> area,
                            const MeterState& state,
                            const MeterOptions& options,
                            bool round)
{
    const int count = options.getNumSegments();
    const bool vertical = options.orientation == MeterOrientation::Vertical;

    // Thresholds are dB, so a series with unequal steps lights the way the
    // scale says it should: a segment switches on when the signal reaches its
    // upper edge, not when a fraction of the cells is filled.
    const float valueDb = options.toDecibels (state.value);
    const float peakDb = options.toDecibels (state.peak);
    const int peakIndex = state.peak > 0.001f ? options.getSegmentFor (peakDb) : -1;

    for (int i = 0; i < count; ++i)
    {
        const auto segmentDb = options.getSegmentRange (i);
        const auto colour = rampColour (options.toNormalised (segmentDb.getEnd()), options);

        auto cell = segmentCell (area, i, count, options.getSpacing(), vertical);

        // Reversed meters light from the far end.
        const int fromStart = options.isReversed() ? count - 1 - i : i;
        const bool lit = valueDb >= options.getSegmentRange (fromStart).getEnd();

        if (round)
        {
            const float diameter = juce::jmin (cell.getWidth(), cell.getHeight());
            auto circle = cell.withSizeKeepingCentre (diameter, diameter);

            g.setColour (juce::Colour (0x66000000));
            g.fillEllipse (circle.expanded (diameter * 0.05f));

            if (lit)
            {
                g.setColour (colour.withAlpha (0.20f));
                g.fillEllipse (circle.expanded (diameter * 0.22f));

                g.setColour (colour);
                g.fillEllipse (circle);

                g.setColour (juce::Colours::white.withAlpha (0.45f));
                g.fillEllipse (juce::Rectangle<float> (circle.getX() + diameter * 0.22f,
                                                       circle.getY() + diameter * 0.18f,
                                                       diameter * 0.34f,
                                                       diameter * 0.26f));
            }
            else
            {
                g.setColour (dimColour (colour));
                g.fillEllipse (circle);
            }

            if (i == peakIndex)
            {
                g.setColour (colour.brighter (0.8f).withAlpha (0.9f));
                g.drawEllipse (circle.expanded (diameter * 0.10f), juce::jmax (1.0f, diameter * 0.06f));
            }
        }
        else
        {
            const float corner = juce::jmin (2.5f, cell.getHeight() * 0.25f);
            g.setColour (lit ? colour : dimColour (colour));
            g.fillRoundedRectangle (cell, corner);

            if (i == peakIndex)
            {
                auto marker = cell.withHeight (juce::jmax (2.0f, cell.getHeight() * 0.18f));
                g.setColour (colour.brighter (0.9f));
                g.fillRect (marker);
            }
        }
    }
}

inline void drawBar (juce::Graphics& g,
                     juce::Rectangle<float> area,
                     const MeterState& state,
                     const MeterOptions& options)
{
    const bool vertical = options.orientation == MeterOrientation::Vertical;
    const float corner = juce::jmin (4.0f, juce::jmin (area.getWidth(), area.getHeight()) * 0.25f);

    if (options.trackVisible)
    {
        g.setColour (options.track);
        g.fillRoundedRectangle (area, corner);
    }

    auto litArea = area;

    if (vertical)
    {
        const float h = area.getHeight() * state.value;
        litArea = area.withTop (options.isReversed() ? area.getY() : area.getBottom() - h)
                      .withHeight (h);
    }
    else
    {
        const float w = area.getWidth() * state.value;
        litArea = area.withLeft (options.isReversed() ? area.getRight() - w : area.getX())
                      .withWidth (w);
    }

    if (litArea.getWidth() > 0.5f && litArea.getHeight() > 0.5f)
    {
        // The ramp stays fixed across the whole bar, so the colour under a given
        // point does not move as the level changes.
        const juce::ColourGradient gradient = vertical
            ? juce::ColourGradient (meter_detail::rampColour (1.0f, options), area.getX(), area.getY(),
                                    meter_detail::rampColour (0.0f, options), area.getX(), area.getBottom(), false)
            : juce::ColourGradient (meter_detail::rampColour (0.0f, options), area.getX(), area.getY(),
                                    meter_detail::rampColour (1.0f, options), area.getRight(), area.getY(), false);

        g.setGradientFill (gradient);
        g.fillRoundedRectangle (litArea, corner);

        g.setColour (juce::Colours::white.withAlpha (0.10f));
        g.drawRoundedRectangle (litArea, corner, 1.0f);
    }

    if (state.peak > 0.002f)
    {
        auto marker = area;

        if (vertical)
        {
            const float y = area.getBottom() - area.getHeight() * state.peak;
            marker = juce::Rectangle<float> (area.getX(), y - 1.0f, area.getWidth(), 2.5f);
        }
        else
        {
            const float x = area.getX() + area.getWidth() * state.peak;
            marker = juce::Rectangle<float> (x - 1.0f, area.getY(), 2.5f, area.getHeight());
        }

        g.setColour (rampColour (state.peak, options).brighter (0.9f));
        g.fillRect (marker);
    }
}

struct ArcGeometry
{
    juce::Point<float> centre;
    float radius = 0.0f;
    float startDegrees = 0.0f;

    float angleFor (float position) const noexcept
    {
        return startDegrees + juce::jlimit (0.0f, 1.0f, position) * sweep;
    }

    float sweep = 240.0f;
};

/** Fits a sweep of the given size into the rectangle, centred on the extents. */
inline ArcGeometry computeArc (juce::Rectangle<float> area, float sweepDegrees, bool includePivot = false)
{
    ArcGeometry result;
    result.sweep = juce::jlimit (60.0f, 300.0f, sweepDegrees);
    result.startDegrees = 90.0f + (360.0f - result.sweep) * 0.5f;

    // A needle has to fit its pivot as well. Without this a shallow sweep puts
    // the hub below the panel and the needle pokes out of the component.
    float minX = 0.0f, maxX = 0.0f, minY = 0.0f, maxY = 0.0f;
    bool first = !includePivot;

    for (int i = 0; i <= 48; ++i)
    {
        const float a = juce::degreesToRadians (result.startDegrees + result.sweep * (float) i / 48.0f);
        const float x = std::cos (a);
        const float y = std::sin (a);

        if (first)
        {
            minX = maxX = x;
            minY = maxY = y;
            first = false;
        }
        else
        {
            minX = juce::jmin (minX, x);
            maxX = juce::jmax (maxX, x);
            minY = juce::jmin (minY, y);
            maxY = juce::jmax (maxY, y);
        }
    }

    const float unitWidth = juce::jmax (0.05f, maxX - minX);
    const float unitHeight = juce::jmax (0.05f, maxY - minY);

    result.radius = juce::jmin (area.getWidth() / unitWidth, area.getHeight() / unitHeight) * 0.98f;

    const float unitCentreX = (minX + maxX) * 0.5f;
    const float unitCentreY = (minY + maxY) * 0.5f;

    result.centre = { area.getCentreX() - unitCentreX * result.radius,
                      area.getCentreY() - unitCentreY * result.radius };

    return result;
}

inline juce::Point<float> pointOnArc (const ArcGeometry& arc, float radius, float position)
{
    const float a = juce::degreesToRadians (arc.angleFor (position));

    return { arc.centre.x + std::cos (a) * radius, arc.centre.y + std::sin (a) * radius };
}

/** Chord between two positions. For one segment the chord is a good shortcut
    around Path::addCentredArc, whose angle wrapping differs between JUCE
    versions and produced arcs that ran the wrong way round the circle.
*/
inline void strokeArcSpan (juce::Graphics& g,
                           const ArcGeometry& arc,
                           float radius,
                           float from,
                           float to,
                           float thickness,
                           const juce::Colour& colour)
{
    g.setColour (colour);
    g.drawLine ({ pointOnArc (arc, radius, from), pointOnArc (arc, radius, to) }, thickness);
}

inline void drawArcSegments (juce::Graphics& g,
                             juce::Rectangle<float> area,
                             const MeterState& state,
                             const MeterOptions& options)
{
    const auto arc = computeArc (area, options.getArcDegrees());
    const int count = options.getNumSegments();

    const float valueDb = options.toDecibels (state.value);
    const float peakDb = options.toDecibels (state.peak);
    const int peakIndex = state.peak > 0.001f ? options.getSegmentFor (peakDb) : -1;

    const float thickness = juce::jlimit (3.0f,
                                          juce::jmin (area.getWidth(), area.getHeight()) * 0.22f,
                                          arc.radius * 0.16f);
    const float radius = arc.radius - thickness * 0.5f;
    const float dotSize = juce::jmax (2.5f, thickness * (1.0f - options.getSpacing()));

    for (int i = 0; i < count; ++i)
    {
        const float position = ((float) i + 0.5f) / (float) count;
        const auto point = pointOnArc (arc, radius, position);
        const auto colour = rampColour (options.toNormalised (options.getSegmentRange (i).getEnd()), options);

        const int fromStart = options.isReversed() ? count - 1 - i : i;
        const bool lit = valueDb >= options.getSegmentRange (fromStart).getEnd();

        if (dotSize > 6.0f)
        {
            auto circle = juce::Rectangle<float> (dotSize, dotSize).withCentre (point);

            g.setColour (juce::Colour (0x66000000));
            g.fillEllipse (circle.expanded (1.0f));

            g.setColour (lit ? colour : dimColour (colour));
            g.fillEllipse (circle);
        }
        else
        {
            const float span = (1.0f - options.getSpacing()) / (float) count * 0.5f;

            strokeArcSpan (g, arc, radius, position - span, position + span, thickness,
                           lit ? colour : dimColour (colour));
        }

        if (i == peakIndex && options.peakHold)
        {
            g.setColour (colour.brighter (0.9f));
            g.fillEllipse (juce::Rectangle<float> (thickness * 0.45f, thickness * 0.45f).withCentre (point));
        }
    }
}

/** Arc with 3D LEDs. Dots become domes; the short chord segments of a thin arc
    become lenses rotated to the tangent. The light stays upper-left in panel
    space: the lens is shaded from the side that faces the light and the
    specular is drawn unrotated. Glows come first, then the lenses.
*/
inline void drawArcSegments3D (juce::Graphics& g,
                               juce::Rectangle<float> area,
                               juce::Rectangle<float> clip,
                               const MeterState& state,
                               const MeterOptions& options)
{
    const int count = options.getNumSegments();

    const float valueDb = options.toDecibels (state.value);
    const float peakDb = options.toDecibels (state.peak);
    const int peakIndex = (state.peak > 0.001f && options.peakHold) ? options.getSegmentFor (peakDb) : -1;

    struct Metrics
    {
        ArcGeometry arc;
        float thickness, radius, dotSize;
    };

    auto metricsFor = [&options] (juce::Rectangle<float> a)
    {
        Metrics m;
        m.arc = computeArc (a, options.getArcDegrees());
        m.thickness = juce::jlimit (3.0f, juce::jmin (a.getWidth(), a.getHeight()) * 0.22f, m.arc.radius * 0.16f);
        m.radius = m.arc.radius - m.thickness * 0.5f;
        m.dotSize = juce::jmax (2.5f, m.thickness * (1.0f - options.getSpacing()));
        return m;
    };

    // Reserve room for the glow: it reaches about half an LED past it, and the
    // dots already sit a little inside the arc radius.
    // Dots vs chords is decided on the unrefitted arc, so it matches the flat style.
    auto m = metricsFor (area);
    const bool dots = m.dotSize > 6.0f;
    {
        const float size = dots ? m.dotSize : m.thickness;
        const float reach = size * (size < 4.0f ? 0.4f : 0.55f);
        const float margin = dots ? (m.thickness - m.dotSize) * 0.5f + 1.0f : 1.0f;
        const float pad = juce::jlimit (0.0f, juce::jmin (area.getWidth(), area.getHeight()) * 0.12f, reach - margin);

        if (pad > 0.01f)
            m = metricsFor (area.reduced (pad));
    }

    const juce::Graphics::ScopedSaveState saved (g);
    g.reduceClipRegion (clip.getSmallestIntegerContainer());

    struct Led
    {
        juce::Point<float> centre;
        float length, angle;
        juce::Colour colour;
        bool lit, peak;
    };

    auto ledFor = [&] (int i)
    {
        Led led;
        const float position = ((float) i + 0.5f) / (float) count;
        led.colour = rampColour (options.toNormalised (options.getSegmentRange (i).getEnd()), options);

        const int fromStart = options.isReversed() ? count - 1 - i : i;
        led.peak = i == peakIndex;
        led.lit = valueDb >= options.getSegmentRange (fromStart).getEnd() || led.peak;

        if (led.peak)
            led.colour = ledCore (led.colour);

        if (dots)
        {
            led.centre = pointOnArc (m.arc, m.radius, position);
            led.length = m.dotSize;
            led.angle = 0.0f;
        }
        else
        {
            const float span = (1.0f - options.getSpacing()) / (float) count * 0.5f;
            const auto p1 = pointOnArc (m.arc, m.radius, position - span);
            const auto p2 = pointOnArc (m.arc, m.radius, position + span);

            led.centre = (p1 + p2) * 0.5f;
            led.length = p1.getDistanceFrom (p2);
            led.angle = std::atan2 (p2.y - p1.y, p2.x - p1.x);
        }

        return led;
    };

    for (int i = 0; i < count; ++i)
    {
        const auto led = ledFor (i);

        if (!led.lit)
            continue;

        const float strength = led.peak ? 1.3f : 1.0f;

        if (dots)
        {
            drawLedGlowRound (g, juce::Rectangle<float> (led.length, led.length).withCentre (led.centre),
                              led.colour, strength);
        }
        else
        {
            const juce::Graphics::ScopedSaveState rotated (g);
            g.addTransform (juce::AffineTransform::rotation (led.angle, led.centre.x, led.centre.y));
            drawLedGlowRect (g, juce::Rectangle<float> (led.length, m.thickness).withCentre (led.centre),
                             led.colour, strength);
        }
    }

    for (int i = 0; i < count; ++i)
    {
        const auto led = ledFor (i);

        if (dots)
        {
            drawLedRound (g, juce::Rectangle<float> (led.length, led.length).withCentre (led.centre),
                          led.colour, led.lit);
            continue;
        }

        const bool acrossY = m.thickness <= led.length;
        const float c = std::cos (led.angle);
        const float s = std::sin (led.angle);
        const bool flip = acrossY ? (c - s <= 0.0f) : (c + s <= 0.0f);

        {
            const juce::Graphics::ScopedSaveState rotated (g);
            g.addTransform (juce::AffineTransform::rotation (led.angle, led.centre.x, led.centre.y));
            drawLedRect (g, juce::Rectangle<float> (led.length, m.thickness).withCentre (led.centre),
                         led.colour, led.lit, flip, false);
        }

        if (m.thickness >= 4.0f)
        {
            const float t = m.thickness;
            fillSpecular (g, { led.centre.x - t * 0.12f, led.centre.y - t * 0.14f }, t * 0.26f, t * 0.16f,
                          led.lit ? 0.55f : 0.20f);
        }
    }
}

inline void drawNeedle (juce::Graphics& g,
                        juce::Rectangle<float> area,
                        const MeterState& state,
                        const MeterOptions& options)
{
    const auto arc = computeArc (area, options.getArcDegrees(), true);
    const float radius = arc.radius * 0.94f;
    const auto range = options.getRange();

    const float tickOuter = radius * 0.96f;
    const bool labelTicks = options.showScale && radius >= 46.0f;

    auto pointAt = [&arc, radius] (float position, float scale)
    {
        const float a = juce::degreesToRadians (arc.angleFor (position));
        return juce::Point<float> (arc.centre.x + std::cos (a) * radius * scale,
                                   arc.centre.y + std::sin (a) * radius * scale);
    };

    // Thin scale arc, sampled by hand so the sweep direction is unambiguous.
    {
        juce::Path scale;
        const int steps = juce::jmax (8, (int) (arc.sweep / 6.0f));

        for (int i = 0; i <= steps; ++i)
        {
            const auto p = pointAt ((float) i / (float) steps, 1.0f);

            if (i == 0)
                scale.startNewSubPath (p);
            else
                scale.lineTo (p);
        }

        g.setColour (options.label.withAlpha (0.35f));
        g.strokePath (scale, juce::PathStrokeType (1.0f));

        const float hotStart = options.toNormalised (-6.0f);

        if (hotStart < 0.999f)
        {
            juce::Path hot;
            const int hotSteps = juce::jmax (4, (int) ((1.0f - hotStart) * arc.sweep / 6.0f));

            for (int i = 0; i <= hotSteps; ++i)
            {
                const auto p = pointAt (hotStart + (1.0f - hotStart) * (float) i / (float) hotSteps, 1.0f);

                if (i == 0)
                    hot.startNewSubPath (p);
                else
                    hot.lineTo (p);
            }

            g.setColour (options.hot.withAlpha (0.85f));
            g.strokePath (hot, juce::PathStrokeType (2.5f, juce::PathStrokeType::curved,
                                                     juce::PathStrokeType::rounded));
        }
    }

    // Degree ticks: minor every 1/20 of the sweep, major every 1/4.
    const int tickCount = 20;

    for (int i = 0; i <= tickCount; ++i)
    {
        const float t = (float) i / (float) tickCount;
        const bool major = (i % 5) == 0;
        const float inner = tickOuter - (major ? radius * 0.12f : radius * 0.06f);
        const float a = juce::degreesToRadians (arc.angleFor (t));

        g.setColour (options.label.withAlpha (major ? 0.9f : 0.6f));
        g.drawLine (arc.centre.x + std::cos (a) * inner,
                    arc.centre.y + std::sin (a) * inner,
                    arc.centre.x + std::cos (a) * tickOuter,
                    arc.centre.y + std::sin (a) * tickOuter,
                    major ? 1.4f : 0.8f);
    }

    if (labelTicks)
    {
        g.setFont (9.0f);

        for (int i = 0; i <= tickCount; i += 5)
        {
            const float t = (float) i / (float) tickCount;
            const auto p = pointAt (t, 0.72f);
            const float decibels = range.getStart() + t * range.getLength();
            const auto labelArea = juce::Rectangle<int> (48, 12).withCentre (p.roundToInt());

            g.setColour (decibels > -6.0f ? options.hot : options.label);
            g.drawText (juce::String (juce::roundToInt (decibels)), labelArea,
                        juce::Justification::centred, false);
        }
    }

    const float a = juce::degreesToRadians (arc.angleFor (state.value));
    const float needleLength = radius * 0.86f;
    const float needleWidth = juce::jmax (2.0f, radius * 0.030f);

    g.setColour (options.hot);
    g.drawLine (arc.centre.x + std::cos (a) * radius * 0.10f,
                arc.centre.y + std::sin (a) * radius * 0.10f,
                arc.centre.x + std::cos (a) * needleLength,
                arc.centre.y + std::sin (a) * needleLength,
                needleWidth);

    g.setColour (juce::Colour (0xff303030));
    g.fillEllipse (juce::Rectangle<float> (radius * 0.16f, radius * 0.16f).withCentre (arc.centre));

    g.setColour (options.label.withAlpha (0.5f));
    g.drawEllipse (juce::Rectangle<float> (radius * 0.16f, radius * 0.16f).withCentre (arc.centre), 1.0f);

    if (state.peak > 0.002f)
    {
        const auto p = pointAt (state.peak, 0.90f);

        g.setColour (options.hot.brighter (0.8f));
        g.fillEllipse (juce::Rectangle<float> (needleWidth * 1.6f, needleWidth * 1.6f).withCentre (p));
    }
}

inline void drawScaleTicks (juce::Graphics& g,
                            juce::Rectangle<float> area,
                            const MeterOptions& options)
{
    static const int ticks[] = { 0, -6, -12, -24, -36, -48 };
    const auto range = options.getRange();

    g.setFont (juce::jmax (8.0f, area.getHeight() * 0.11f));

    for (int decibels : ticks)
    {
        if ((float) decibels < range.getStart() - 0.5f || (float) decibels > range.getEnd() + 0.5f)
            continue;

        const float t = (float) options.toNormalised ((float) decibels);

        if (options.orientation == MeterOrientation::Vertical)
        {
            const float y = area.getBottom() - area.getHeight() * t;
            g.setColour (decibels > -6 ? options.hot : options.label);
            g.drawLine (area.getRight() - 4.0f, y, area.getRight(), y, 0.8f);
        }
        else
        {
            const float x = area.getX() + area.getWidth() * t;
            g.setColour (decibels > -6 ? options.hot : options.label);
            g.drawLine (x, area.getY(), x, area.getY() + 4.0f, 0.8f);
        }
    }
}

/** Label step for the Backlit gain reduction scale.

    Prefers the smallest step from {1, 2, 2.5, 3, 4, 5} x 10^n that divides the span
    evenly into 3..7 intervals, so the last label sits at full scale (span 14 -> 2,
    span 18 -> 3). If none does, the smallest step from {1, 2, 2.5, 4, 5, 10} x 10^n
    that gives at most seven labels from 0 to the span.
*/
inline float pickReductionStep (float span)
{
    static const float evenSteps[] = { 1.0f, 2.0f, 2.5f, 3.0f, 4.0f, 5.0f };

    for (float decade = 0.1f; decade < 1.0e6f; decade *= 10.0f)
    {
        for (float base : evenSteps)
        {
            const float step = base * decade;
            const float intervals = span / step;
            const float whole = std::round (intervals);

            if (whole >= 3.0f && whole <= 7.0f && std::abs (intervals - whole) < 1.0e-3f)
                return step;
        }
    }

    static const float steps[] = { 1.0f, 2.0f, 2.5f, 4.0f, 5.0f, 10.0f };

    for (float decade = 0.1f; decade < 1.0e6f; decade *= 10.0f)
    {
        for (float base : steps)
        {
            const float step = base * decade;

            if (std::floor (span / step + 1.0e-4f) + 1.0f <= 7.0f)
                return step;
        }
    }

    return span;
}

/** Analogue VU face: cream card, printed VU scale, a thin black needle.

    The scale follows the real VU law (see vuToPosition): labels, ticks and the
    percentage row are placed by needle position, so 0 VU sits at 70.8 % of the
    sweep and the red 0..+3 band takes the last 29 %. `state.value` is the needle
    deflection (MeterState::pushVintage already applied the law and the
    ballistics). With `options.reverse` the whole face is mirrored left-right by
    position; text is drawn upright. The face colours are constants on purpose.

    options.face picks the printed face. Backlit is a dark face with a cool glow
    from the bottom centre, light ink and tangential numbers. Its Gain / Gate /
    Custom scale is the same VU scale in light ink with a warm red band; its
    GainReduction scale is different: linear dB, 0 at the rest end, full scale =
    the range span, the legend "dB COMPRESSION", no arc line and no minor ticks.

    GainReduction draws the same face without the red band and the + labels:
    0 -1 -2 -3 -5 -7 -10 -20, no percentage row, the needle rests at the 0 mark.
    Gain reduction does not add its own mirroring here, only `reverse` does.
*/
inline void drawVintage (juce::Graphics& g,
                         juce::Rectangle<float> area,
                         const MeterState& state,
                         const MeterOptions& options)
{
    const juce::Colour faceColour (0xffefe3c2);
    const bool backlit = options.face == MeterFace::Backlit;
    const juce::Colour ink (backlit ? 0xffd8dee6 : 0xff1d1a16);
    const juce::Colour red (backlit ? 0xffe0483e : 0xffc4281f);
    const juce::Colour needleColour (backlit ? 0xffd8dee6 : 0xff0f0f0f);
    const juce::Colour legendColour = backlit ? juce::Colour (0xffa3b5c8) : ink.withAlpha (0.9f);

    const bool gr = options.mode == MeterMode::GainReduction;
    const bool linearGr = backlit && gr;
    const bool mirror = options.reverse;
    const bool labels = options.showScale;

    const float sweepDeg = 96.0f;
    const float halfSweep = juce::degreesToRadians (sweepDeg * 0.5f);
    const float zeroPos = vuToPosition (0.0f);

    // ---- face -----------------------------------------------------------
    const float shortSide = juce::jmin (area.getWidth(), area.getHeight());
    const float corner = juce::jlimit (2.0f, 8.0f, shortSide * 0.07f);

    if (backlit)
    {
        g.setColour (juce::Colour (0xff06080b));
        g.fillRoundedRectangle (area, corner);

        // Cool glow rising from the bottom centre, black at the top corners.
        const float reach = std::sqrt (area.getWidth() * area.getWidth() * 0.25f
                                       + area.getHeight() * area.getHeight());
        const float glowY = area.getBottom() + area.getHeight() * 0.04f;

        juce::ColourGradient glow (juce::Colour (0xff8fa8c2), area.getCentreX(), glowY,
                                   juce::Colour (0xff05070a), area.getCentreX() + reach, glowY, true);
        glow.addColour (0.25, juce::Colour (0xff4a5d72));
        glow.addColour (0.58, juce::Colour (0xff1a232d));
        g.setGradientFill (glow);
        g.fillRoundedRectangle (area, corner);
    }
    else
    {
        g.setColour (faceColour);
        g.fillRoundedRectangle (area, corner);

        // Inner vignette: the card is a little darker towards its edges.
        juce::ColourGradient vignette (faceColour.withAlpha (0.0f), area.getCentre(),
                                       juce::Colour (0xff6b4e1c).withAlpha (0.30f),
                                       area.getTopLeft(), true);
        vignette.addColour (0.55, faceColour.withAlpha (0.0f));
        g.setGradientFill (vignette);
        g.fillRoundedRectangle (area, corner);
    }

    g.setColour ((backlit ? juce::Colour (0xff000000) : juce::Colour (0xff2a241d)).withAlpha (0.9f));
    g.drawRoundedRectangle (area.reduced (0.5f), corner, 1.0f);

    // ---- layout ---------------------------------------------------------
    const float margin = juce::jmax (2.0f, shortSide * 0.045f);
    const auto inner = area.reduced (margin);

    // Everything is sized from the scale radius R. The pivot is on the centre
    // line, below the printed scale (usually below the card: the needle emerges
    // from its lower edge), which is what gives a real VU its flat arc.
    struct Metrics
    {
        float radius, font, tickMajor, tickMinor, bandWidth, labelRadius, dotRadius;
    };

    auto metricsFor = [linearGr] (float r)
    {
        Metrics m;
        m.radius = r;
        m.font = juce::jlimit (6.5f, 18.0f, r * 0.09f);
        m.tickMajor = juce::jmax (3.0f, r * 0.060f);

        // The linear reduction scale has few, large numbers and longer ticks.
        if (linearGr)
        {
            m.font = juce::jlimit (7.0f, 26.0f, r * 0.125f);
            m.tickMajor = juce::jmax (3.0f, r * 0.075f);
        }

        m.tickMinor = m.tickMajor * 0.55f;
        m.bandWidth = juce::jmax (2.5f, r * 0.045f);
        m.labelRadius = r + m.tickMajor + m.font * 0.8f;
        m.dotRadius = r * 0.90f;
        return m;
    };

    auto extentsFor = [&] (const Metrics& m, bool percentRow, float& width, float& top, float& bottom)
    {
        const float c = std::cos (halfSweep);
        width = 2.0f * (m.labelRadius * std::sin (halfSweep) + m.font * 1.7f);
        top = m.labelRadius + m.font * 0.6f;
        bottom = percentRow ? (m.dotRadius - m.font * 0.9f) * c - m.font * 0.5f
                            : (m.radius - m.bandWidth) * c;
    };

    auto fit = [&] (bool percentRow)
    {
        // A face needs a radius of about 1.83 x its height, so start from the height bound
        // too; otherwise a very wide panel runs out of iterations before it fits.
        float r = juce::jmin (juce::jmax (inner.getWidth(), inner.getHeight()) * 1.2f,
                              inner.getHeight() * 2.2f);

        for (int i = 0; i < 200 && r > 12.0f; ++i)
        {
            const auto m = metricsFor (r);
            float w, t, b;
            extentsFor (m, percentRow, w, t, b);

            if (w <= inner.getWidth() && (t - b) <= inner.getHeight())
                break;

            r *= 0.985f;
        }

        return metricsFor (r);
    };

    // Small panels drop the percentage row first, then minor ticks, then labels.
    bool percentRow = !gr && labels;
    auto m = fit (percentRow);

    if (percentRow && m.radius < 100.0f)
    {
        percentRow = false;
        m = fit (false);
    }

    const bool minorTicks = m.radius >= 70.0f;
    const bool printLabels = labels && m.radius >= 50.0f;

    {
        float w, t, b;
        extentsFor (m, percentRow, w, t, b);

        const juce::Point<float> pivot (inner.getCentreX(), inner.getCentreY() + (t + b) * 0.5f);

        juce::Path facePath;
        facePath.addRoundedRectangle (area, corner);

        const juce::Graphics::ScopedSaveState saved (g);
        g.reduceClipRegion (facePath);

        // Needle position (0 = rest end) to a point; the mirror happens here.
        auto place = [&] (float position)
        {
            return mirror ? 1.0f - position : position;
        };

        auto pointAt = [&] (float position, float radius)
        {
            const float phi = (place (position) - 0.5f) * 2.0f * halfSweep;
            return juce::Point<float> (pivot.x + std::sin (phi) * radius,
                                       pivot.y - std::cos (phi) * radius);
        };

        // Angle of a position from the vertical, positive clockwise; the mirror
        // is already in it, and text rotated by it stays upright.
        auto phiAt = [&] (float position)
        {
            return (place (position) - 0.5f) * 2.0f * halfSweep;
        };

        auto strokeSpan = [&] (float from, float to, float radius, float thickness, juce::Colour colour)
        {
            juce::Path p;
            const int steps = juce::jmax (4, (int) std::ceil (std::abs (to - from) * sweepDeg / 1.5f));

            for (int i = 0; i <= steps; ++i)
            {
                const auto pt = pointAt (from + (to - from) * (float) i / (float) steps, radius);

                if (i == 0)
                    p.startNewSubPath (pt);
                else
                    p.lineTo (pt);
            }

            g.setColour (colour);
            g.strokePath (p, juce::PathStrokeType (thickness));
        };

        const float line = juce::jmax (1.0f, m.radius * 0.008f);

        // Printed marks: the VU face runs -20..+3, the reduction face 0..-20.
        if (!linearGr)
            strokeSpan (0.0f, zeroPos, m.radius, line, ink);

        if (!gr)
        {
            juce::Path band;
            const int steps = juce::jmax (4, (int) std::ceil ((1.0f - zeroPos) * sweepDeg / 1.5f));

            for (int i = 0; i <= steps; ++i)
            {
                const auto pt = pointAt (zeroPos + (1.0f - zeroPos) * (float) i / (float) steps, m.radius);

                if (i == 0)
                    band.startNewSubPath (pt);
                else
                    band.lineTo (pt);
            }

            for (int i = steps; i >= 0; --i)
                band.lineTo (pointAt (zeroPos + (1.0f - zeroPos) * (float) i / (float) steps,
                                      m.radius - m.bandWidth));

            band.closeSubPath();
            g.setColour (red);
            g.fillPath (band);
        }

        auto tick = [&] (float vu, float length, bool isRed)
        {
            const float position = vuToPosition (vu);
            const auto a = pointAt (position, m.radius);
            const auto b = pointAt (position, m.radius + length);

            g.setColour (isRed ? red : ink);
            g.drawLine ({ a, b }, line * (length > m.tickMinor + 0.01f ? 1.3f : 1.0f));
        };

        auto text = [&] (const juce::String& s, juce::Point<float> centre, float size, juce::Colour colour,
                         float angle = 0.0f)
        {
            g.setFont (size);
            g.setColour (colour);

            if (angle == 0.0f)
            {
                g.drawText (s, juce::Rectangle<float> (size * 4.0f, size * 1.4f).withCentre (centre),
                            juce::Justification::centred, false);
                return;
            }

            const juce::Graphics::ScopedSaveState rotated (g);
            g.addTransform (juce::AffineTransform::rotation (angle, centre.x, centre.y));
            g.drawText (s, juce::Rectangle<float> (size * 4.0f, size * 1.4f).withCentre (centre),
                        juce::Justification::centred, false);
        };

        static const float vuMarks[] = { -20.0f, -10.0f, -7.0f, -5.0f, -3.0f, -2.0f, -1.0f,
                                         0.0f, 1.0f, 2.0f, 3.0f };
        static const float minorMarks[] = { -15.0f, -8.5f, -6.0f, -4.0f, -2.5f, -1.5f, -0.5f,
                                            0.5f, 1.5f, 2.5f };

        if (linearGr)
        {
            // Linear dB scale: 0 at the rest end, the range span at the far end.
            const float span = juce::jmax (1.0f, options.getRange().getLength());
            const float step = pickReductionStep (span);
            const float length = m.tickMajor * 1.4f;

            for (int i = 0; (float) i * step <= span + 1.0e-3f; ++i)
            {
                const float value = (float) i * step;
                const float position = juce::jlimit (0.0f, 1.0f, value / span);
                const auto from = pointAt (position, m.radius);
                const auto to = pointAt (position, m.radius + length);

                g.setColour (ink);
                g.drawLine ({ from, to }, line * 1.3f);

                if (printLabels)
                {
                    const bool whole = std::abs (value - std::round (value)) < 1.0e-3f;
                    const bool tenth = std::abs (value * 10.0f - std::round (value * 10.0f)) < 1.0e-2f;
                    const juce::String s = whole ? juce::String (juce::roundToInt (value))
                                                 : juce::String (value, tenth ? 1 : 2);

                    text (s, pointAt (position, m.labelRadius), m.font, ink, phiAt (position));
                }
            }
        }

        if (minorTicks && !linearGr)
        {
            for (float vu : minorMarks)
            {
                if (gr && vu > 0.0f)
                    continue;

                tick (vu, m.tickMinor, !gr && vu > 0.0f);
            }
        }

        for (float vu : vuMarks)
        {
            if (linearGr || (gr && vu > 0.0f))
                continue;

            const bool isRed = !gr && vu >= 0.0f;
            tick (vu, m.tickMajor, isRed);

            if (printLabels)
            {
                const int whole = juce::roundToInt (vu);
                const juce::String s = whole > 0 ? "+" + juce::String (whole) : juce::String (whole);

                text (s, pointAt (vuToPosition (vu), m.labelRadius), m.font,
                      (!gr && vu > 0.0f) ? red : ink,
                      backlit ? phiAt (vuToPosition (vu)) : 0.0f);
            }
        }

        // Percentage row: linear in needle position, 100 % at 0 VU.
        if (percentRow)
        {
            const float dot = juce::jmax (1.0f, m.radius * 0.011f);

            for (int pct = 0; pct <= 100; pct += 10)
            {
                const auto c = pointAt ((float) pct * 0.01f * zeroPos, m.dotRadius);
                g.setColour (ink);
                g.fillEllipse (juce::Rectangle<float> (dot * 2.0f, dot * 2.0f).withCentre (c));
            }

            for (int pct = 0; pct <= 100; pct += 20)
                text (juce::String (pct), pointAt ((float) pct * 0.01f * zeroPos, m.dotRadius - m.font * 0.9f),
                      m.font * 0.85f, ink,
                      backlit ? phiAt ((float) pct * 0.01f * zeroPos) : 0.0f);
        }

        // Legend, only when it fits on the card without touching the scale.
        if (linearGr)
        {
            // Two lines under the scale: small bold "dB" over "COMPRESSION".
            const float size = m.font * 1.15f;
            const float lineHeight = size * 1.25f;
            const juce::Point<float> where (pivot.x, pivot.y - m.radius * 0.80f);

            const bool fits = m.radius >= 40.0f
                              && where.y + lineHeight <= area.getBottom() - margin * 0.5f
                              && where.y - lineHeight >= area.getY()
                              && size * 8.0f <= inner.getWidth();

            if (fits)
            {
                const juce::Rectangle<float> box (size * 10.0f, lineHeight);

                // Plain line first: setFont keeps the style of the current font.
                g.setColour (legendColour);
                g.setFont (size);
                g.drawText ("COMPRESSION", box.withCentre ({ where.x, where.y + lineHeight * 0.5f }),
                            juce::Justification::centred, false);

                g.setFont (size * 0.85f);
                g.setFont (g.getCurrentFont().boldened());
                g.drawText ("dB", box.withCentre ({ where.x, where.y - lineHeight * 0.5f }),
                            juce::Justification::centred, false);
            }
        }
        else
        {
            const float size = m.font * 1.5f;
            const juce::String legend = gr ? "GR" : "VU";

            juce::Point<float> where;
            bool fits = false;

            if (gr)
            {
                where = pointAt (zeroPos + (1.0f - zeroPos) * 0.5f, m.radius * 0.80f);
                fits = true;
            }
            else
            {
                const float r = percentRow ? m.dotRadius - m.font * 1.5f - size * 0.8f
                                           : m.radius - m.bandWidth - m.font * 0.6f - size * 0.8f;
                where = { pivot.x, pivot.y - r };
                fits = r > 0.0f;
            }

            fits = fits && where.y + size * 0.7f <= area.getBottom() - margin * 0.5f
                        && where.y - size * 0.7f >= area.getY();

            if (fits && m.radius >= 40.0f)
                text (legend, where, size, legendColour);
        }

        // Needle: slim, black, with a small shadow; it ends just past the scale.
        {
            const float length = m.radius + m.tickMajor * 0.4f;
            const auto tip = pointAt (juce::jlimit (0.0f, 1.0f, state.value), length);
            const float width = juce::jmax (1.2f, m.radius * 0.011f);
            const juce::Point<float> shadow (m.radius * 0.012f, m.radius * 0.016f);

            if (backlit)
            {
                // Faint glow around the needle.
                static const float glowWidth[] = { 7.0f, 5.0f, 3.5f, 2.2f };
                static const float glowAlpha[] = { 0.03f, 0.04f, 0.06f, 0.09f };

                for (int i = 0; i < 4; ++i)
                {
                    g.setColour (needleColour.withAlpha (glowAlpha[i]));
                    g.drawLine ({ pivot, tip }, width * glowWidth[i]);
                }
            }

            g.setColour (backlit ? juce::Colour (0x44000000) : juce::Colour (0x33000000));
            g.drawLine ({ pivot + shadow, tip + shadow }, width * 1.6f);

            g.setColour (needleColour);
            g.drawLine ({ pivot, tip }, width);

            const float cap = juce::jmax (3.0f, m.radius * 0.045f);
            g.fillEllipse (juce::Rectangle<float> (cap * 2.0f, cap * 2.0f).withCentre (pivot));
            g.setColour (backlit ? juce::Colour (0xff3a424c) : juce::Colour (0xff6e6a60));
            g.drawEllipse (juce::Rectangle<float> (cap * 2.0f, cap * 2.0f).withCentre (pivot), 1.0f);
        }
    }
}

} // namespace meter_detail

inline void drawMeter (juce::Graphics& g,
                       juce::Rectangle<float> area,
                       const MeterState& state,
                       const MeterOptions& options)
{
    if (!options.isActive() || area.getWidth() < 4.0f || area.getHeight() < 4.0f)
        return;

    auto content = area.reduced (1.0f);

    // Arc and Needle need the whole box for their geometry; the rest reserve a
    // strip for the printed scale.
    if (options.style == MeterStyle::Arc)
    {
        if (options.led3D)
            meter_detail::drawArcSegments3D (g, content, area, state, options);
        else
            meter_detail::drawArcSegments (g, content, state, options);

        return;
    }

    if (options.style == MeterStyle::Needle)
    {
        meter_detail::drawNeedle (g, content, state, options);
        return;
    }

    if (options.style == MeterStyle::Vintage)
    {
        meter_detail::drawVintage (g, content, state, options);
        return;
    }

    if (options.style == MeterStyle::Bar)
    {
        meter_detail::drawBar (g, content, state, options);
        return;
    }

    juce::Rectangle<float> scaleBand;

    if (options.showScale)
    {
        const bool vertical = options.orientation == MeterOrientation::Vertical;
        const float bandSize = juce::jlimit (8.0f, 18.0f, content.getHeight() * 0.16f);
        scaleBand = vertical ? content.removeFromRight (bandSize) : content.removeFromTop (bandSize);
        content.reduce (0.0f, vertical ? 0.0f : 1.0f);
    }

    const float corner = juce::jmin (4.0f, content.getHeight() * 0.25f);

    if (options.trackVisible)
    {
        g.setColour (options.track);
        g.fillRoundedRectangle (content, corner);
    }

    const bool round = options.style == MeterStyle::Diodes;

    if (options.led3D)
    {
        // The glow reaches about half an LED past its cell. Take that from the
        // layout when it does not fit in the margin, but never more than a fifth
        // of the cross size: the rest of the glow fades out before the edge.
        auto row = content.reduced (1.5f);
        const bool vertical = options.orientation == MeterOrientation::Vertical;
        const auto first = meter_detail::segmentCell (row, 0, options.getNumSegments(),
                                                      options.getSpacing(), vertical);
        const float reach = meter_detail::ledGlowReach (first);
        const float pad = juce::jmax (0.0f, juce::jmin (reach, juce::jmin (row.getWidth(), row.getHeight()) * 0.2f)
                                                - 2.5f);

        meter_detail::drawSegmentRow3D (g, row.reduced (pad), area, state, options, round);
    }
    else
    {
        meter_detail::drawSegmentRow (g, content.reduced (1.5f), state, options, round);
    }

    if (options.showScale && !scaleBand.isEmpty())
        meter_detail::drawScaleTicks (g, scaleBand, options);
}

} // namespace namforge

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <cmath>

/**
    Meter description shared by the VST and the HISE designer element.

    A meter is a style (how it is drawn), a mode (what the value means, which
    fixes the direction and the ballistics) and a handful of geometry options.
    Nothing here touches a Component: the same options, state machine and
    renderer are used by the demo VST and by HISE's ScriptPanel, so a designer
    preview and the shipped plugin cannot drift apart.
*/
namespace namforge
{

enum class MeterStyle
{
    None = 0,
    Segmented,   // rectangular LED bars in a row, the classic peak meter
    Diodes,      // round LEDs in a row, the gain-reduction look
    Arc,         // segments laid on an arc, like a knob's travel
    Bar,         // one smooth gradient bar with a peak tick
    Needle,      // printed scale and a moving needle
    Vintage,     // analogue VU meter: cream face, printed VU scale, mechanical needle
    numStyles
};

enum class MeterMode
{
    Gain = 0,       // signal level, green -> amber -> red
    GainReduction,  // amount of reduction, fills from the hot end
    Gate,           // attenuation, no release (a gate is a switch)
    Custom,         // raw 0..1 from the script, no release
    numModes
};

enum class MeterOrientation
{
    Horizontal = 0,
    Vertical,
    numOrientations
};

/** How the segment boundaries are spaced when no explicit series is given. */
enum class MeterScale
{
    Linear = 0, // equal dB steps, the classic LED meter
    Log,        // steps get smaller towards the top, finer resolution near 0 dB
    numScales
};

/** Vintage only: which face is printed on the meter. */
enum class MeterFace
{
    Cream = 0,  // cream card, black ink, red 0..+3 band
    Backlit,    // dark backlit face, light ink; Gain Reduction reads a linear dB scale
    numFaces
};

/** Highest segment count the fixed threshold array can hold. */
static constexpr int maxMeterSegments = 64;

/** Needle position on a real VU face, 0 = rest, 1 = full deflection (+3 VU).

    A VU meter is a voltmeter: the needle deflection is proportional to the
    rectified voltage, not to the decibels. With +3 VU at full scale,
    position(vu) = 10^(vu / 20) / 10^(3 / 20). That puts 0 VU at 70.8 % of the
    sweep, -20 VU at 7.1 % and +3 VU at 100 %, which is why the printed scale
    bunches up on the left and the red 0..+3 band takes the last 30 %.
*/
inline float vuToPosition (float vu) noexcept
{
    return juce::jlimit (0.0f, 1.0f, std::pow (10.0f, (vu - 3.0f) / 20.0f));
}

struct MeterOptions
{
    MeterStyle style = MeterStyle::None;
    MeterMode mode = MeterMode::Gain;
    MeterOrientation orientation = MeterOrientation::Horizontal;

    /** Segment count for Segmented / Diodes / Arc when no series is given. */
    int segments = 30;

    /** Explicit segment boundaries in dB, low to high.

        Setting more than one value overrides `segments`: the array is the
        scale, so a 10-value series gives a 10 segment meter whose steps do not
        have to be equal. This is how a log-ish scale is expressed.
    */
    int numThresholds = 0;
    float thresholdsDb[maxMeterSegments] = {};

    /** Boundary spacing used when `numThresholds` is zero. */
    MeterScale scale = MeterScale::Linear;

    /** Gap between segments as a fraction of one segment, 0..0.9. */
    float spacing = 0.28f;

    /** Total sweep for Arc and Needle, 60..300 degrees. */
    float arcDegrees = 240.0f;

    /** Release ballistics in dB per second across the displayed range. */
    float releaseDbPerSecond = 20.0f;

    /** Vintage only: the dBFS value that reads 0 VU in Gain / Gate mode. */
    float vuReferenceDb = -18.0f;

    /** Vintage only: the printed face. */
    MeterFace face = MeterFace::Cream;

    /** Displayed range. HISE converts the pushed value with these bounds. */
    float rangeMinDb = -60.0f;
    float rangeMaxDb = 0.0f;

    bool peakHold = true;

    /** Dark plate behind the segments. Off by default: on a designed panel the
        meter should sit on the panel's own background, not on a black box.
    */
    bool trackVisible = false;

    /** Segmented / Diodes: domed glass lenses with a specular highlight and a
        glow around the lit ones. Off draws the flat colour blocks.
    */
    bool led3D = true;

    /** Value drawn until the first real one arrives, so the style is visible
        while designing. 0 = stay dark.
    */
    float preview = 0.0f;

    /** Needle numbers and the segmented dB ticks. */
    bool showScale = true;

    /** Flips which end the segments light from, on top of the mode default.

        Gain reduction already fills from the far end; this is an explicit
        override, so `true` mirrors whatever the mode would do.
    */
    bool reverse = false;

    juce::Colour low { 0xff35d06a };
    juce::Colour mid { 0xffe8c84a };
    juce::Colour hot { 0xffe85a4a };
    juce::Colour track { 0xff101010 };
    juce::Colour label { 0xff8a8a8a };

    bool isActive() const noexcept { return style != MeterStyle::None; }

    /** Gain reduction grows from the far end, everything else from the near end;
        `reverse` mirrors that.
    */
    bool isReversed() const noexcept
    {
        return reverse != (mode == MeterMode::GainReduction);
    }

    /** A gate and a raw value are switches, not signals: no release. */
    bool isInstant() const noexcept
    {
        return mode == MeterMode::Gate || mode == MeterMode::Custom;
    }

    /** A single value is allowed too: one segment, one threshold, which makes
        a two state indicator (a gate that lights when it is attenuating).
    */
    bool hasThresholds() const noexcept { return numThresholds > 0; }

    int getNumSegments() const noexcept
    {
        if (hasThresholds())
            return juce::jlimit (1, maxMeterSegments, numThresholds);

        return juce::jlimit (2, 128, segments);
    }

    /** Upper edge of segment `index` in dB. */
    float getThreshold (int index) const noexcept
    {
        const int count = getNumSegments();
        const auto r = getRange();
        index = juce::jlimit (0, count - 1, index);

        if (hasThresholds())
            return juce::jlimit (r.getStart(), r.getEnd(), thresholdsDb[index]);

        float u = (float) (index + 1) / (float) count;

        // Log: the step size shrinks towards the top, so the last few dB get
        // several segments and the noise floor gets one or two.
        if (scale == MeterScale::Log)
            u = 1.0f - (1.0f - u) * (1.0f - u);

        return r.getStart() + u * r.getLength();
    }

    /** dB span covered by one segment. */
    juce::Range<float> getSegmentRange (int index) const noexcept
    {
        const int count = getNumSegments();
        index = juce::jlimit (0, count - 1, index);

        const float lo = index == 0 ? getRange().getStart() : getThreshold (index - 1);
        const float hi = getThreshold (index);

        return { juce::jmin (lo, hi), juce::jmax (lo, hi) };
    }

    /** Segment that a dB value falls into, or -1 below the scale. */
    int getSegmentFor (float decibels) const noexcept
    {
        const int count = getNumSegments();

        for (int i = 0; i < count; ++i)
        {
            if (decibels < getThreshold (i))
                return i;
        }

        return count - 1;
    }

    float getSpacing() const noexcept { return juce::jlimit (0.0f, 0.9f, spacing); }

    float getArcDegrees() const noexcept { return juce::jlimit (60.0f, 300.0f, arcDegrees); }

    juce::Range<float> getRange() const noexcept
    {
        const float lo = rangeMinDb;
        const float hi = juce::jmax (rangeMinDb + 1.0f, rangeMaxDb);
        return { lo, hi };
    }

    /** Vintage: needle deflection 0..1 for a normalised value, before ballistics.

        Gain / Gate: the value is dB through the displayed range, and the needle
        shows `dBFS - vuReferenceDb` VU. GainReduction: the value is a reduction
        amount (0..span of the range, like the other styles), and the needle shows
        minus that many VU, so it rests at the 0 mark and swings towards the low
        end; on the Backlit face the deflection is the reduction / span, linear.
        Custom: the raw 0..1 is the deflection itself.
    */
    float toVintagePosition (float normalised) const noexcept
    {
        normalised = juce::jlimit (0.0f, 1.0f, normalised);

        if (mode == MeterMode::Custom)
            return normalised;

        if (mode == MeterMode::GainReduction)
        {
            // The backlit face prints a linear dB scale, 0..span left to right.
            if (face == MeterFace::Backlit)
                return normalised;

            return vuToPosition (-normalised * juce::jmax (1.0f, getRange().getLength()));
        }

        // The bottom of the range is silence: the needle rests there.
        if (normalised <= 0.0f)
            return 0.0f;

        return vuToPosition (toDecibels (normalised) - vuReferenceDb);
    }

    /** Fraction of the displayed range, so 0 dB is 1.0 on a -60..0 meter. */
    float toNormalised (float decibels) const noexcept
    {
        const auto r = getRange();
        return juce::jlimit (0.0f, 1.0f, (decibels - r.getStart()) / (r.getEnd() - r.getStart()));
    }

    float toDecibels (float normalised) const noexcept
    {
        const auto r = getRange();
        return r.getStart() + juce::jlimit (0.0f, 1.0f, normalised) * (r.getEnd() - r.getStart());
    }
};

/** Attack, release and peak hold. Push a target, then draw the state. */
struct MeterState
{
    float value = 0.0f;
    float peak = 0.0f;
    double peakHoldMs = 0.0;
    double lastMs = 0.0;
    bool started = false;

    /** Vintage only: needle velocity (position units per second) and the
        position the needle is heading for. `value` is the needle position.
    */
    float velocity = 0.0f;
    float needleTarget = 0.0f;

    void reset() noexcept
    {
        value = 0.0f;
        peak = 0.0f;
        peakHoldMs = 0.0;
        lastMs = 0.0;
        started = false;
        velocity = 0.0f;
        needleTarget = 0.0f;
    }

    /** Vintage: true while the needle is still travelling or still has not
        reached its target, so a host knows it has to keep repainting.
    */
    bool isNeedleMoving() const noexcept
    {
        return value != needleTarget || velocity != 0.0f;
    }

    /** newTarget is normalised 0..1. nowMs is a millisecond clock. */
    void push (float newTarget, const MeterOptions& options, double nowMs) noexcept
    {
        newTarget = juce::jlimit (0.0f, 1.0f, newTarget);

        double dt = started ? (nowMs - lastMs) / 1000.0 : 0.0;
        const bool wasStarted = started;
        lastMs = nowMs;
        started = true;

        if (options.style == MeterStyle::Vintage)
        {
            pushVintage (newTarget, options, wasStarted, dt);
            return;
        }

        if (dt < 0.0 || dt > 0.25)
            dt = 1.0 / 60.0;

        const auto range = options.getRange();
        const float spanDb = juce::jmax (1.0f, range.getLength());
        const float fallPerSecond = options.isInstant() ? 1000.0f
                                                        : options.releaseDbPerSecond / spanDb;

        // Instant attack, ballistic release.
        if (newTarget >= value || dt <= 0.0)
            value = newTarget;
        else
            value = juce::jmax (newTarget, value - fallPerSecond * (float) dt);

        if (newTarget >= peak)
        {
            peak = newTarget;
            peakHoldMs = options.peakHold ? 1000.0 : 0.0;
        }
        else if (options.peakHold)
        {
            peakHoldMs -= dt * 1000.0;

            if (peakHoldMs <= 0.0)
                peak = juce::jmax (value, peak - fallPerSecond * (float) dt);
            else
                peak = juce::jmax (value, peak);
        }
        else
        {
            peak = value;
        }
    }

    /** The Vintage needle: a damped mechanical second-order system.

        A VU meter's needle must reach 99 % of a step in 300 ms and overshoot
        by 1 to 1.5 %. For x'' = w^2 (target - x) - 2 z w x':
          overshoot 1.25 %  ->  z = -ln(0.0125) / sqrt(pi^2 + ln(0.0125)^2) = 0.8127
          99 % at 300 ms    ->  w = 13.55 rad/s (solved numerically; the 1 ms
                                semi-implicit Euler below gives 301 ms and 1.16 %)
        The target is held between pushes and the system is integrated in steps
        of at most 1 ms, so the result does not depend on how often the host
        pushes or repaints (30 Hz poll, irregular script timers). The needle
        pins at both ends of the scale like a real one. Release and peak hold
        are not used: the inertia is the ballistics.
    */
    void pushVintage (float newTarget, const MeterOptions& options, bool wasStarted, double dt) noexcept
    {
        constexpr double zeta = 0.8127;
        constexpr double omega = 13.55;
        constexpr double maxStep = 0.001;

        needleTarget = options.toVintagePosition (newTarget);
        peak = 0.0f;
        peakHoldMs = 0.0;

        // The first value is shown where it belongs, like every other style.
        if (!wasStarted)
        {
            value = needleTarget;
            velocity = 0.0f;
            return;
        }

        // A very long gap (hidden panel) is simply a settled needle.
        dt = juce::jlimit (0.0, 1.0, dt);

        double x = (double) value;
        double v = (double) velocity;
        const double target = (double) needleTarget;
        const int steps = dt > 0.0 ? juce::jmax (1, (int) std::ceil (dt / maxStep)) : 0;
        const double h = steps > 0 ? dt / (double) steps : 0.0;

        for (int i = 0; i < steps; ++i)
        {
            v += (omega * omega * (target - x) - 2.0 * zeta * omega * v) * h;
            x += v * h;

            if (x > 1.0)
            {
                x = 1.0;
                v = juce::jmin (v, 0.0);
            }
            else if (x < 0.0)
            {
                x = 0.0;
                v = juce::jmax (v, 0.0);
            }
        }

        // Close enough to be indistinguishable: stop, so repainting can stop too.
        if (std::abs (target - x) < 2.0e-4 && std::abs (v) < 2.0e-3)
        {
            x = target;
            v = 0.0;
        }

        value = (float) x;
        velocity = (float) v;
    }
};

inline juce::StringArray getMeterStyleNames()
{
    return { "None", "Segmented", "Diodes", "Arc", "Bar", "Needle", "Vintage" };
}

inline juce::StringArray getMeterModeNames()
{
    return { "Gain", "GainReduction", "Gate", "Custom" };
}

inline juce::StringArray getMeterOrientationNames()
{
    return { "Horizontal", "Vertical" };
}

inline juce::StringArray getMeterScaleNames()
{
    return { "Linear", "Log" };
}

inline juce::StringArray getMeterFaceNames()
{
    return { "Cream", "Backlit" };
}

inline MeterFace parseMeterFace (const juce::String& name)
{
    const auto names = getMeterFaceNames();
    const int index = names.indexOf (name, true, true);

    if (juce::isPositiveAndBelow (index, (int) MeterFace::numFaces))
        return (MeterFace) index;

    return MeterFace::Cream;
}

inline MeterScale parseMeterScale (const juce::String& name)
{
    const auto names = getMeterScaleNames();
    const int index = names.indexOf (name, true, true);

    if (juce::isPositiveAndBelow (index, (int) MeterScale::numScales))
        return (MeterScale) index;

    return MeterScale::Linear;
}

/** Parses a dB series the way the designer field stores it: numbers separated
    by commas, spaces or newlines. Values are sorted low to high.
*/
inline int parseMeterThresholds (const juce::String& text, float* destination, int maxValues)
{
    if (text.isEmpty())
        return 0;

    auto tokens = juce::StringArray::fromTokens (text, ", \n\t;", "");
    int num = 0;

    for (auto& token : tokens)
    {
        const auto trimmed = token.trim();

        if (trimmed.isEmpty())
            continue;

        if (num >= maxValues)
            break;

        destination[num++] = trimmed.getFloatValue();
    }

    // Insertion sort: the lists are tiny and it keeps this header free of
    // <algorithm> ordering assumptions.
    for (int i = 1; i < num; ++i)
    {
        const float value = destination[i];
        int j = i - 1;

        while (j >= 0 && destination[j] > value)
        {
            destination[j + 1] = destination[j];
            --j;
        }

        destination[j + 1] = value;
    }

    return num;
}

inline MeterStyle parseMeterStyle (const juce::String& name)
{
    const auto names = getMeterStyleNames();
    const int index = names.indexOf (name, true, true);

    if (juce::isPositiveAndBelow (index, (int) MeterStyle::numStyles))
        return (MeterStyle) index;

    return MeterStyle::None;
}

inline MeterMode parseMeterMode (const juce::String& name)
{
    const auto names = getMeterModeNames();
    const int index = names.indexOf (name, true, true);

    if (juce::isPositiveAndBelow (index, (int) MeterMode::numModes))
        return (MeterMode) index;

    return MeterMode::Gain;
}

inline MeterOrientation parseMeterOrientation (const juce::String& name)
{
    return name.startsWithIgnoreCase ("v") ? MeterOrientation::Vertical
                                          : MeterOrientation::Horizontal;
}

} // namespace namforge
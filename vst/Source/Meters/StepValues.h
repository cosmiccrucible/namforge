#pragma once

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

/**
    Discrete value list for a slider (ScriptSlider property "stepValues").

    The knob travel is split evenly across the list: proportion p maps to index
    round(p * (n - 1)) and a value maps to index(nearest list entry) / (n - 1).
    So 1 -> 2 is the same travel as 8 -> 16 for the list "1, 2, 4, 8, 16".

    This header is plain C++ (no JUCE) on purpose. The designer property, the
    script value path, the HiSlider and the host parameter all call these
    functions, so they cannot disagree. Rules that must stay stable (saved host
    automation stores the 0..1 value):
      - the list is sorted ascending, duplicates removed, invalid tokens dropped,
        and capped at maxValues (the lowest maxValues entries are kept)
      - a list is active with 2 or more values, otherwise callers behave as before
      - proportion -> index rounds half up
      - value -> nearest entry, an exact tie goes to the LOWER entry
      - everything is evaluated in double, NaN maps to the first entry

    Steps is a plain fixed-size struct (no heap) so the audio thread can read it
    without allocation or locks. It is replaced as a whole on the message thread.
*/
namespace namforge
{
namespace stepvalues
{

constexpr int maxValues = 128;

struct Steps
{
    int num = 0;       // number of valid entries in values
    int decimals = 0;  // decimals needed to print every entry (0..4)
    double values[maxValues] = {};

    bool isActive() const noexcept { return num >= 2; }
};

inline int getCount (const Steps& s) noexcept
{
    // Read once and clamp: a torn read while the list is being replaced must
    // never index outside the array.
    const int n = s.num;
    return n < 0 ? 0 : (n > maxValues ? maxValues : n);
}

/** Smallest number of decimals (0..4) that prints every entry of the list. */
inline int computeDecimals (const double* values, int n) noexcept
{
    for (int d = 0; d < 4; ++d)
    {
        const double scale = std::pow (10.0, (double) d);
        bool ok = true;

        for (int i = 0; i < n && ok; ++i)
        {
            const double scaled = values[i] * scale;
            ok = std::abs (scaled - std::round (scaled)) < 1.0e-6 * std::max (1.0, std::abs (scaled));
        }

        if (ok)
            return d;
    }

    return 4;
}

/** Locale independent number parser: [+-]digits[.digits][(e|E)[+-]digits], the whole token must match.
    std::strtod would depend on the C locale (a decimal comma changes the result) and the list must parse
    the same on every machine. Up to 15 significant digits with |exponent| <= 22 is exact (one correctly
    rounded multiplication or division), beyond that the result may be off by an ulp, which is irrelevant here.
*/
inline bool parseNumber (const std::string& t, double& result) noexcept
{
    size_t i = 0;
    const size_t len = t.size();
    bool negative = false;

    if (i < len && (t[i] == '+' || t[i] == '-'))
        negative = (t[i++] == '-');

    double mantissa = 0.0;
    int numDigits = 0, fractionDigits = 0;
    bool seenDot = false;

    for (; i < len; ++i)
    {
        const char c = t[i];

        if (c >= '0' && c <= '9')
        {
            ++numDigits;

            if (numDigits <= 15) // digits beyond 15 are dropped (integer part keeps its magnitude below)
            {
                mantissa = mantissa * 10.0 + (double) (c - '0');
                fractionDigits += seenDot ? 1 : 0;
            }
            else if (! seenDot)
                fractionDigits -= 1; // dropped integer digit: scale back up through the exponent
        }
        else if (c == '.' && ! seenDot)
            seenDot = true;
        else
            break;
    }

    if (numDigits == 0)
        return false;

    int exponent = 0;

    if (i < len && (t[i] == 'e' || t[i] == 'E'))
    {
        ++i;
        bool expNegative = false;

        if (i < len && (t[i] == '+' || t[i] == '-'))
            expNegative = (t[i++] == '-');

        int expDigits = 0;

        for (; i < len && t[i] >= '0' && t[i] <= '9'; ++i, ++expDigits)
            exponent = std::min (exponent * 10 + (t[i] - '0'), 10000);

        if (expDigits == 0)
            return false;

        exponent = expNegative ? -exponent : exponent;
    }

    if (i != len)
        return false;

    const int scale10 = exponent - fractionDigits;
    double v = mantissa;

    if (scale10 > 0)
        v *= std::pow (10.0, (double) scale10);
    else if (scale10 < 0)
        v /= std::pow (10.0, (double) -scale10);

    if (! std::isfinite (v))
        return false;

    result = negative ? -v : v;
    return true;
}

/** Parses "1, 2, 4" (separators: comma, semicolon, space, tab, newline). */
inline Steps parse (const std::string& text)
{
    std::vector<double> parsed;
    std::string token;

    auto flush = [&]()
    {
        if (token.empty())
            return;

        double v = 0.0;

        if (parseNumber (token, v))
            parsed.push_back (v);

        token.clear();
    };

    for (char c : text)
    {
        if (c == ',' || c == ';' || c == ' ' || c == '\t' || c == '\n' || c == '\r')
            flush();
        else
            token.push_back (c);
    }

    flush();

    std::sort (parsed.begin(), parsed.end());
    parsed.erase (std::unique (parsed.begin(), parsed.end()), parsed.end());

    if ((int) parsed.size() > maxValues)
        parsed.resize ((size_t) maxValues);

    Steps result;
    result.num = (int) parsed.size();

    for (int i = 0; i < result.num; ++i)
        result.values[i] = parsed[(size_t) i];

    result.decimals = computeDecimals (result.values, result.num);
    return result;
}

/** Index of the entry nearest to v. An exact tie goes to the lower entry. */
inline int nearestIndex (const Steps& s, double v) noexcept
{
    const int n = getCount (s);

    if (n < 2 || std::isnan (v))
        return 0;

    const double* begin = s.values;
    const double* upper = std::lower_bound (begin, begin + n, v);

    if (upper == begin)
        return 0;

    if (upper == begin + n)
        return n - 1;

    const int hi = (int) (upper - begin);
    const int lo = hi - 1;

    return (v - begin[lo]) <= (begin[hi] - v) ? lo : hi;
}

/** Proportion (0..1) -> index. Rounds half up, clamps, NaN gives 0. */
inline int proportionToIndex (double p, int n) noexcept
{
    if (n < 2 || std::isnan (p))
        return 0;

    p = p < 0.0 ? 0.0 : (p > 1.0 ? 1.0 : p);
    const int index = (int) std::floor (p * (double) (n - 1) + 0.5);
    return index < 0 ? 0 : (index > n - 1 ? n - 1 : index);
}

inline double indexToProportion (int index, int n) noexcept
{
    if (n < 2)
        return 0.0;

    index = index < 0 ? 0 : (index > n - 1 ? n - 1 : index);
    return (double) index / (double) (n - 1);
}

inline double proportionToValue (const Steps& s, double p) noexcept
{
    const int n = getCount (s);

    if (n == 0)
        return 0.0;

    return s.values[proportionToIndex (p, n)];
}

inline double valueToProportion (const Steps& s, double v) noexcept
{
    return indexToProportion (nearestIndex (s, v), getCount (s));
}

/** Nearest legal list value. */
inline double snap (const Steps& s, double v) noexcept
{
    const int n = getCount (s);

    if (n == 0)
        return v;

    return s.values[nearestIndex (s, v)];
}

/** Builds a juce::NormalisableRange<T> (passed as RangeType, so this header does not
    include JUCE) whose mapping, snapping and range come from the list. The range
    interval is set to 10^-decimals only so that callers deriving a display precision
    from it get the right one; the lambdas ignore it. The list is shared by the
    three lambdas so copying the range never allocates.
*/
template <typename RangeType>
inline RangeType makeRange (const Steps& steps)
{
    using T = decltype (RangeType().start);

    auto shared = std::make_shared<const Steps> (steps);
    const int n = getCount (steps);

    RangeType r ((T) steps.values[0], (T) steps.values[n - 1],
                 [shared] (T, T, T proportion) { return (T) proportionToValue (*shared, (double) proportion); },
                 [shared] (T, T, T value)      { return (T) valueToProportion (*shared, (double) value); },
                 [shared] (T, T, T value)      { return (T) snap (*shared, (double) value); });

    r.interval = (T) std::pow (10.0, -(double) steps.decimals);
    return r;
}

} // namespace stepvalues
} // namespace namforge

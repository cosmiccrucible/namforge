#pragma once

/*  JUCE 6 / JUCE 8 differences, hidden in one place.

    The widget library compiles against HISE's JUCE 6.1.3 and the VST products'
    JUCE 8.x. Every file in nf_widgets must be identical in both, so anything
    that only exists in one version goes through this header instead of an
    #if in the drawing code.
*/

#include <juce_gui_basics/juce_gui_basics.h>

namespace namforge
{
namespace compat
{
    /** A font of the given height in pixels, bold or regular. JUCE 8 builds
        it from juce::FontOptions; JUCE 6 has no FontOptions and uses the
        old (height, style) constructor. */
    inline juce::Font makeFont (float height, bool bold)
    {
       #if JUCE_MAJOR_VERSION >= 8
        auto options = juce::FontOptions (height);

        if (bold)
            options = options.withStyle ("Bold");

        return juce::Font (options);
       #else
        return juce::Font (height, bold ? juce::Font::bold : juce::Font::plain);
       #endif
    }
}
}

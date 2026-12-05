/*  ===========================================================================

    Renders a knob through the HISE copy of the knob library.

    The designer uses hise-engine/hi_tools/hi_tools/NamForgeKnobs, which is a
    separate copy of the models plus namforge::RotatingLookAndFeel. This bridge
    compiles that copy into NamForgeKnobShot so a knob can be rendered exactly
    the way the designer draws it, without launching HISE.

    It lives in its own translation unit because both copies define the same
    classes; including both in one TU would be a redefinition.

    ===========================================================================
*/

#include <juce_gui_basics/juce_gui_basics.h>

#include "hi_tools/NamForgeKnobs/NamForgeKnobs.h"

juce::LookAndFeel* createEngineKnobLookAndFeel (const juce::String& model,
                                                const juce::String& finish,
                                                const juce::String& metal)
{
    auto laf = namforge::createLookAndFeel (model, finish, metal);

    return laf.release();
}

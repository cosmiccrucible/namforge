/*  ===========================================================================

    Renders a knob through the namforge::createLookAndFeel factory.

    The designer draws through the same factory (NamForgeKnobs.h plus
    namforge::RotatingLookAndFeel). Source/Knobs here is a generated copy of
    cce-shell/modules/nf_widgets, the single source also copied into
    hise-engine, so a knob can be rendered exactly the way the designer draws
    it, without launching HISE.

    It lives in its own translation unit for historical reasons (the factory
    used to come from a separate HISE copy); it could now merge into
    KnobShot.cpp.

    ===========================================================================
*/

#include <juce_gui_basics/juce_gui_basics.h>

#include "Knobs/NamForgeKnobs.h"

juce::LookAndFeel* createEngineKnobLookAndFeel (const juce::String& model,
                                                const juce::String& finish,
                                                const juce::String& metal)
{
    auto laf = namforge::createLookAndFeel (model, finish, metal);

    return laf.release();
}

#pragma once

#include "JapanKnobLookAndFeel.h"

/** Japan Skirted: the fluted black knob on a wide gloss-black flange.

    This is the model recreated from the reference photograph, drawn axially
    for a flat rack or plugin panel.
*/
class JapanSkirtedLookAndFeel : public JapanKnobLookAndFeel
{
public:
    JapanSkirtedLookAndFeel() : JapanKnobLookAndFeel (true) {}
};

#pragma once

#include "BossKnobLookAndFeel.h"

/** Boss Skirted: the fluted black knob on a wide gloss-black flange.

    This is the model recreated from the reference photograph, drawn axially
    for a flat rack or plugin panel.
*/
class BossSkirtedLookAndFeel : public BossKnobLookAndFeel
{
public:
    BossSkirtedLookAndFeel() : BossKnobLookAndFeel (true) {}
};

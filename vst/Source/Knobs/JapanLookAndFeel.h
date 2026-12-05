#pragma once

#include "JapanKnobLookAndFeel.h"

/** Japan: the same fluted body and spun-aluminium cap without the outer skirt.

    The fluted body is the largest diameter, so the knob reads as a compact
    panel-mounted knob. The white position dot moves onto the black body ring
    between the cap and the scalloped edge.
*/
class JapanLookAndFeel : public JapanKnobLookAndFeel
{
public:
    JapanLookAndFeel() : JapanKnobLookAndFeel (false) {}
};

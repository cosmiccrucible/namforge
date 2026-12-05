#pragma once

/** The Japan knob family.

    JapanSkirtedLookAndFeel  - fluted body on a wide gloss-black skirt
    JapanLookAndFeel         - the same body and cap without the skirt
*/

#include <memory>

#include "JapanLookAndFeel.h"
#include "JapanSkirtedLookAndFeel.h"

enum class JapanModel
{
    japan,
    japanSkirted
};

/** Creates one of the named library models in a curated finish. */
inline std::unique_ptr<JapanKnobLookAndFeel> makeJapanLookAndFeel (
    JapanModel model,
    KnobFinish finish = KnobFinish::black,
    KnobMetalFinish metal = KnobMetalFinish::aluminium)
{
    std::unique_ptr<JapanKnobLookAndFeel> result;

    if (model == JapanModel::japan)
        result = std::make_unique<JapanLookAndFeel>();
    else
        result = std::make_unique<JapanSkirtedLookAndFeel>();

    result->setPlasticFinish (finish);
    result->setMetalFinish (metal);
    return result;
}


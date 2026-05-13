#pragma once

#include <Arduino.h>
#include "Config.h"

// Produces an ordered visit plan for a transition.
//   - cellOrder[i] is the i-th cell to fire.
//   - timings[i] in [0..1] is when (normalized) that cell fires.
//   - cells in the same visual "group" share the same timing.
//
// The Animator multiplies timings by transitionDurationMs to schedule writes.
namespace Transitions {

    enum class Type : uint8_t {
        SweepLR = 0,
        SweepRL,
        SweepTB,
        SweepBT,
        DiagTL_BR,
        DiagTR_BL,
        DiagBL_TR,
        DiagBR_TL,
        CenterOut,
        OutToCenter,
        SnakeRowLR,
        SnakeRowRL,
        SnakeColTB,
        SnakeColBT,
        COUNT
    };

    struct Plan {
        uint8_t cellOrder[Config::cellCount];
        float   timings[Config::cellCount];
    };

    void plan(Type type, Plan& out);

    Type        randomType();
    const char* name(Type t);
}

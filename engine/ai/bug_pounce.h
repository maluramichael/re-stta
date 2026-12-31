// State of the royal warrior's pounce (ai/bug_pounce.cpp, game/pounce.h).
#pragma once

#include <cstdint>

#include "core/math.h"

namespace restta::ai {

struct Pounce {
    enum class Phase : uint8_t { Windup, Air, Land };
    Phase phase = Phase::Windup;
    float left = 0.0f;  // s of the wind-up or of the landing clip
    float age = 0.0f;   // s since the wind-up began
    vec3 velocity;
};

}  // namespace restta::ai

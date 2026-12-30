// The time of a mission: everything behind the mission scene counts from its first tick (1), so a mission plays the
// same however long the program ran before it (docs/autopilot/kapitel-1.md, section 19).
#pragma once

#include "core/frame_clock.h"
#include "core/interp.h"

#include <cmath>
#include <cstdint>
#include <optional>

namespace restta {

class MissionClock {
public:
    // The first call sets the start.
    FrameTime from_program(const FrameTime& program) {
        if (!ticks_before_) ticks_before_ = program.tick - 1;
        FrameTime t = program;
        t.tick = program.tick - *ticks_before_;
        // Not a difference of two sums: 1/30 s is no whole number of ms, their rounding depends on the program's tick.
        t.total_ms = static_cast<uint64_t>(std::llround(t.tick * t.seconds * 1000.0));
        return t;
    }

    DrawTime from_program(const DrawTime& program) const {
        DrawTime t = program;
        t.tick = ticks_before_ ? program.tick - *ticks_before_ : 0;
        return t;
    }

private:
    std::optional<uint32_t> ticks_before_;  // ticks of the program before the first one of the mission
};

}  // namespace restta

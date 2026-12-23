// Gemeinsamer Aufbau der Tests der Bug-KI (ai/bug_ai.h): Namen und ein Lauf über n Ticks der Spiel-Uhr.
#pragma once

#include "ai/bug_ai.h"
#include "core/frame_clock.h"
#include "core/random.h"
#include "game/events.h"
#include "game/units/unit.h"

#include <cstdint>

namespace bug_ai_bench {

using restta::FrameClock;
using restta::MsvcRand;
using restta::vec3;
using restta::ai::BugAi;
using restta::game::EventQueue;
using restta::game::units::kNoUnit;
using restta::game::units::OrderKind;
using restta::game::units::Side;
using restta::game::units::Unit;
using restta::game::units::UnitId;
using restta::game::units::UnitKind;
using restta::game::units::UnitList;

// Läuft n Ticks der Spiel-Uhr (30 Hz wie app/tick_runner); tick ist danach der letzte Tick.
struct Runner {
    FrameClock clock;
    EventQueue events;
    uint64_t tick = 0;
    void run(BugAi& ai, UnitList& units, int n) {
        for (int i = 0; i < n; ++i) {
            ++tick;
            events.begin_tick(tick);
            clock.begin_tick(static_cast<double>(tick) / 30.0);
            ai.tick(units, events, clock.time(), tick);
        }
    }
};

}  // namespace bug_ai_bench

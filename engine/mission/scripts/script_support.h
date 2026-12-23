// Small services every mission script needs: the log line, marks for the integration and the links of the path net.
#pragma once

#include "core/log.h"
#include "core/math.h"
#include "game/units/unit.h"
#include "mission/float32.h"
#include "mission/script.h"

#include <cstdint>
#include <string_view>

namespace restta::mission::scripts {

// The game types every mission script names.
using game::EventKind;
using game::GameEvent;
using game::units::kNoUnit;
using game::units::Side;
using game::units::Unit;
using game::units::UnitId;
using game::units::UnitKind;

// Log line like bt_log of the original, without line break.
void logf(ScriptHost& host, const char* fmt, ...) RESTTA_PRINTF(2, 3);

// Fields of a mark (ScriptSignal) besides its text.
struct SignalFields {
    int32_t a = 0;
    int32_t b = 0;
    game::units::UnitId unit = game::units::kNoUnit;
    vec3 pos;
    float value = 0.0f;
};

// Pushes the mark text as GameEvent ScriptSignal.
void signal(ScriptHost& host, std::string_view text, const SignalFields& fields = {});

enum class Links : uint8_t { Open, Blocked };

// Opens or blocks every link of the node with this note (node_flag31_set_by_name_4cf470 / _clear_4cf4c0,
// foreach_node_cb_4d4c10_4d4bd0 / _4d4c70_4d4c30, link_set_dir_488240); without path net or node nothing happens.
void set_node_links(ScriptHost& host, std::string_view note, Links links);

}  // namespace restta::mission::scripts

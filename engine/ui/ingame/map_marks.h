// Marks and clock of the tactical map as the mission scripts set them. The original keeps a list
// (list_entry_add_4f9b40, show 0x4f9c70, hide 0x4f9c90, ping 0x4f9cb0) and a clock (set_view_params_4f9ce0); the
// engine's scripts report the same moments as ScriptSignal, and the table in map_marks.cpp gives each signal the type
// and colour of the original call (docs/engine/tactical-map.md).
#pragma once

#include "core/math.h"
#include "game/events.h"
#include "game/units/unit.h"
#include "render/types.h"

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace restta::ui::ingame {

inline constexpr render::Argb kMapBlue = 0xff289cff;  // idle clock and the C3M7 timer

// Number of the piece in the big map's frame "pointers" and row of the dot colour table 0x587080.
enum class MapIcon : uint8_t {
    Building = 0,
    Vehicle = 1,
    Trooper = 2,
    Bug = 4,
    BugHole = 5,
    Camera = 6,
    Teleporter = 9,
    Waypoint = 10,
    Target = 14,
    Destination = 15,
    Guard = 16,
    Rescue = 17,
    Repair = 18,
};

struct MapMark {
    MapIcon icon = MapIcon::Target;
    render::Argb ping = 0;  // colour of the radar ping around it, 0: none
    vec3 pos;
    game::units::UnitId unit = game::units::kNoUnit;  // follows the unit when it has one
};

// Place of a path node, for marks whose signal carries none.
using NodePosition = std::function<std::optional<vec3>(std::string_view note)>;

class MapMarks {
public:
    // ScriptSignal of a mission script; other events are ignored.
    void on_signal(const game::GameEvent& e, const NodePosition& nodes);
    // The clock and its blinking run on.
    void tick(double seconds);
    void clear() { *this = MapMarks{}; }

    std::vector<MapMark> marks() const;
    std::string clock() const;  // "mm:ss"
    render::Argb clock_colour() const { return colour_; }
    bool clock_visible() const { return !blink_ || phase_ < kBlinkSeconds; }
    // C2M7 "Full Tac Map revealed": the map shows the picture tacmap_<level>_b.
    bool revealed() const { return revealed_; }

private:
    static constexpr double kBlinkSeconds = 0.25;  // 0x55c418
    struct Entry {
        std::string signal;
        int a = 0;
        MapMark mark;
    };
    void hide(const game::GameEvent& e);
    bool clock_signal(const game::GameEvent& e);
    void run_clock(double seconds, render::Argb colour, bool blink);

    std::vector<Entry> entries_;
    double left_ = 0.0;
    double phase_ = 0.0;
    bool running_ = false;
    bool blink_ = false;
    bool revealed_ = false;
    render::Argb colour_ = kMapBlue;
};

}  // namespace restta::ui::ingame

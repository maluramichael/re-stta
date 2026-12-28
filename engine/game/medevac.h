// Medevac of the medic (Ctrl+H) and the time limit of the fallen.
//
// Read in the original (Nvidia build):
//   Offer      slot_flags_collect_4acf70: only types 120 and 121 have bit 7.
//   Button     command_buttons_update_4a98f0 case 7: without a boat left only voice 0x3d, else the next click names the
//              body (mode 0x11).
//   Click      A soldier of the platoon who is dead and not yet evacuated or given up (slot flags 0x28): order 0xf13 to
//              the boat manager, 100 experience for the medic (0x235), flag 8 for the slot, +0xb4 of the slot 0 -> 2,
//              voice 0x3c. Flag 8 holds from the click on: the soldier is back after the mission even if it ends before
//              the boat lands.
//   Supply     retrieval_boat_manager_message_493700: level table +0x98 (LevelEntry::medevacs), one per body.
//   Boat       15000 ms after the order Export/SSE/Med_Evac.SSE plays where the body lies; medevacboat_message_517430
//              takes him in with DoorClose (0x920).
//   Limit      status_code_by_key_496be0 starts 30 s when a soldier has fallen, unit_icons_message_4966e0 runs them
//              down. At 0 the slot gets flag 0x20 and nobody can fetch him any more. At once if no boat is left or no
//              living medic stands on the places 54..56 (slot_has_type_78_79_496f30).
//   Marks      object_overlay_draw_495ea0, see ui/ingame/fallen_view.h.
// DEVIATION: the original carries the body to the boat between PickUp and DoorClose (0.4 s), here he lies until the
// door closes.
#pragma once

#include "core/debug_commands.h"
#include "core/math.h"
#include "game/events.h"
#include "game/units/unit.h"

#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace restta::game {

inline constexpr int32_t kSpecialMedevac = 11;       // ui::ingame::SpecialCommand::Medevac
inline constexpr double kFallenSeconds = 30.0;       // 0x41f00000 in 0x496be0
inline constexpr double kMedevacBoatSeconds = 15.0;  // timer_ms_add_e0_537530(15000)
inline constexpr int32_t kMedevacExperience = 100;
inline constexpr int32_t kMedevacPickupMessage = 0x920;
inline constexpr int32_t kMedevacSequenceBase = 0x0e20000;                           // id of the sequence: base + body
inline constexpr std::string_view kMedevacSequencePath = "Export/SSE/Med_Evac.SSE";  // 0x56b134
inline constexpr int kMedevacVoiceGroup = 6;                                         // level table +0x18, every level
inline constexpr int kMedevacVoiceComing = 0x3c;
inline constexpr int kMedevacVoiceNone = 0x3d;

// Can this type call the boat (120 and 121, the medic)?
constexpr bool calls_medevac(units::TypeId type) {
    return type == 120 || type == 121;
}

enum class Fate : uint8_t {
    Waiting,    // the limit runs
    Evacuated,  // the boat is ordered, he is back after the mission
    Lost,       // limit over, no boat or no medic
};

class MedevacSystem {
public:
    using Voice = std::function<void(int entry)>;  // entry of kMedevacVoiceGroup

    struct Fallen {
        Fate fate = Fate::Waiting;
        double left = kFallenSeconds;
        double boat = -1.0;      // seconds until the boat starts, negative: none on its way
        bool in_flight = false;  // the sequence runs and has not taken him in yet
    };

    // supply: LevelEntry::medevacs. With an active debug registry the constructor registers "medevac".
    explicit MedevacSystem(int supply);
    MedevacSystem(const MedevacSystem&) = delete;
    MedevacSystem& operator=(const MedevacSystem&) = delete;
    MedevacSystem(MedevacSystem&&) = delete;
    MedevacSystem& operator=(MedevacSystem&&) = delete;
    ~MedevacSystem() = default;

    void set_voice(Voice voice) { voice_ = std::move(voice); }
    // How long a fallen soldier waits and how long the boat takes (mods).
    void set_times(double fallen, double boat) { wait_ = fallen, boat_ = boat; }

    // Phase C: takes SpecialCommand events (without a target: the button was pressed with no boat left), runs the
    // limits and the boats, hides who was picked up.
    void tick(units::UnitList& units, EventQueue& events, double seconds);

    int supply() const { return supply_; }
    // Orders the boat for a fallen soldier by the first medic alive (support.medevac of a mod). false: nothing ordered.
    bool call(units::UnitList& units, units::UnitId body);
    const std::map<units::UnitId, Fallen>& fallen() const { return fallen_; }

    void register_debug(debug::Registry& registry);
    std::vector<std::string> debug_lines() const;

private:
    void find_fallen(const units::UnitList& units);
    void read_events(units::UnitList& units, const EventQueue& events);
    bool order(units::UnitList& units, units::UnitId medic, units::UnitId body);
    void pick_up(units::UnitList& units, vec3 at);
    void say(int entry) const {
        if (voice_) voice_(entry);
    }

    int supply_ = 0;
    double wait_ = kFallenSeconds, boat_ = kMedevacBoatSeconds;
    Voice voice_;
    std::map<units::UnitId, Fallen> fallen_;
    uint64_t cursor_ = 0;
    debug::Registration reg_;  // last: signs off before the rest goes
};

}  // namespace restta::game

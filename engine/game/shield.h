// Shield domes of the command suit and the psychic (key Q).
//
// Read in the original (Nvidia build), suit_command_message_40e1c0 and terran_psychic_message_418ed0:
//   Offer      slot_flags_collect_4acf70: types 92 to 95 have bit 11 (PowerShield), 126, 127 and 132 bit 4
//              (ForceShield).
//   Command    command_buttons_update_4a98f0 (modes 0xd and 0x15) sends 0x242(1, 1) and 0x25b(1, 1) to the selection:
//              the suit turns its shield over on 0x242, the psychic on 0x25b.
//   On         hit_message_1c14_408110: dome object PE_DOME (class 0xe2) at the bearer, sound 0x196 (suit) or 0x19d
//              (psychic), loop 0x198. Everybody of the own side within 5.5 m (3D, 0x55c348) gets 0x242(3): flag 0x10
//              and a counter, his orders end. Net object with radius 6.5 in the path net.
//   Protected  message 0x21a answers with the flag, fn_4a5280 then does no damage. Move and attack orders and changes
//   of
//              behaviour are ignored. Shooting goes on.
//   Off        hit_message_1c15_408350: sound 0x197, 0x242(4) to the protected ones, the net object goes. Also when
//              the bearer dies.
//   Energy     both pay, and without a lower limit for switching on; at 0 the shield ends by itself. Command suit
//              (+0x1a8, 0x410c00): types 92 and 93 hold 40 s and are full again after 20 s, types 94 and 95 hold
//              20 s and are full after 10 s. Psychic (0x41b710): 30 s (0x55c3d4), full after 5 s (0x55c3d0).
//
// DEVIATIONS: the dome remembers who it protects and releases exactly those (the original takes whoever stands within
// 5.5 m at that moment). A protected unit that boards, is hidden or is taken over by a script is released at once, so
// no mission can get stuck on it. C3M3 sends Cheng a shield-off at SS1; nothing has switched his shield on by then, so
// there is nothing to wire up.
#pragma once

#include "core/debug_commands.h"
#include "core/math.h"
#include "game/events.h"
#include "game/units/unit.h"

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace restta::game {

inline constexpr int32_t kSpecialForceShield = 8;   // ui::ingame::SpecialCommand::ForceShield
inline constexpr int32_t kSpecialPowerShield = 15;  // ui::ingame::SpecialCommand::PowerShield
inline constexpr float kShieldRadius = 5.5f;        // 30.25 squared, 0x55c348
inline constexpr float kShieldNetRadius = 6.5f;     // 0x40d00000
inline constexpr uint64_t kDomeSteps = 40;  // ticks to build up or fall: 2 of the 80 lower triangles each (0x46e050)
inline constexpr int kPowerShieldOnSound = 0x196;
inline constexpr int kForceShieldOnSound = 0x19d;
inline constexpr int kShieldOffSound = 0x197;
inline constexpr int kShieldLoopSound = 0x198;

enum class ShieldKind : uint8_t { Power, Force };

// The shield of this type, if it has one.
constexpr bool raises_power_shield(units::TypeId type) {
    return type >= 92 && type <= 95;
}
constexpr bool raises_force_shield(units::TypeId type) {
    return type == 126 || type == 127 || type == 132;
}

// How long a full store holds the dome, and how many of those seconds come back per second without it.
struct ShieldStore {
    double seconds;
    double recharge;
};
constexpr ShieldStore shield_store(units::TypeId type) {
    if (raises_force_shield(type)) return {30.0, 6.0};
    return type <= 93 ? ShieldStore{40.0, 2.0} : ShieldStore{20.0, 2.0};
}

class ShieldSystem {
public:
    struct Hooks {
        std::function<void(int effect, vec3 position)> sound;
        // Loop at a place, like MissionAudio::follow_effect: returns the channel, no position ends it.
        std::function<int(int channel, int effect, const vec3* position)> loop;
        // The net object of a dome in the path net; both may stay empty (maps without a path net).
        std::function<uint32_t(vec3 position, float radius)> block;
        std::function<void(uint32_t net)> unblock;
    };
    struct Member {
        units::UnitId id = units::kNoUnit;
        bool scripted = false;  // already under a script when the dome rose
    };
    struct Dome {
        units::UnitId owner = units::kNoUnit;
        ShieldKind kind = ShieldKind::Power;
        vec3 position;
        uint64_t since = 0;    // tick of switching on, or off while falling
        bool falling = false;  // protects nobody any more, only the picture is left
        std::vector<Member> members;
        std::optional<uint32_t> net;
        int channel = -1;
    };

    // With an active debug registry the constructor registers "shields".
    ShieldSystem();
    ShieldSystem(const ShieldSystem&) = delete;
    ShieldSystem& operator=(const ShieldSystem&) = delete;
    ShieldSystem(ShieldSystem&&) = delete;
    ShieldSystem& operator=(ShieldSystem&&) = delete;
    ~ShieldSystem() = default;

    void set_hooks(Hooks hooks) { hooks_ = std::move(hooks); }

    // Phase C: takes SpecialCommand events, runs the energy, drops domes and releases members.
    void tick(units::UnitList& units, const EventQueue& events, double seconds, uint64_t tick);
    bool raised(units::UnitId bearer) const;
    // Seconds of shield the bearer has left.
    double energy(const units::Unit& bearer) const;
    // Takes seconds out of the store for the psychic's shadow and control mind (game/psychic.h): at most to 0, and
    // nothing comes back in this tick.
    void spend(const units::Unit& bearer, double seconds);
    const std::vector<Dome>& domes() const { return domes_; }

    void register_debug(debug::Registry& registry);
    std::vector<std::string> debug_lines() const;

private:
    void take_commands(units::UnitList& units, const EventQueue& events, uint64_t tick);
    // Raises the dome of a living shield bearer, nothing for others; lower drops it.
    void raise(units::UnitList& units, units::UnitId bearer, uint64_t tick);
    void lower(units::UnitList& units, units::UnitId bearer, uint64_t tick);
    void drop(units::UnitList& units, Dome& dome, uint64_t tick);

    std::vector<Dome> domes_;
    struct Energy {
        ShieldStore store;
        double left;
    };
    std::unordered_map<units::UnitId, Energy> energy_;  // bearers that have used their store
    std::vector<units::UnitId> spent_;                  // by spend since the last tick
    Hooks hooks_;
    uint64_t cursor_ = 0;
    debug::Registration reg_;
};

}  // namespace restta::game

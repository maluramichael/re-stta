// Cloak of the MISt (key J).
//
// Read in the original (Nvidia build), terran_mist_message_416810:
//   Offer      slot_flags_collect_4acf70: only types 124 and 125 have bit 10.
//   Command    command_buttons_update_4a98f0 (mode 0x14) sends 0x25d(1, 1) to the selection: every MISt soldier turns
//              his own cloak over. The 0x25c that follows is the shadow of the psychic, the MISt has no case for it.
//   On         sight factor +0x68 = 0 (answer to 0x250), opacity +0x1b8 = 0.17, no ground shadow, sound 0x194.
//   Off        sight factor back to 0.5 (stealth) or 1, opacity 1, sound 0x195.
//   Energy     +0x27c, 30 s: runs down in real time, comes back three times as fast (0x55c3bc, 0x55c340); at 0 the
//              cloak ends by itself. There is no lower limit for switching on.
//   Shooting, taking damage and walking do not end it.
//   Bugs       within_range_43d730 multiplies RANGE with the sight factor, so nobody ever takes a cloaked soldier as a
//              target and dc_target_validate_43d6b0 drops the one who cloaks. Area damage still hits him.
//   Behaviour  0x21e writes the sight factor again without a look at the cloak: whoever changes the behaviour of a
//              cloaked soldier makes him a target, though he still looks cloaked.
//   Look       ramp_timer_update_42a420: the opacity moves by 1 per second.
//   Teleporter tele_reset_list_474fe0 cloaks the MISt on the platform, tele_reset_gate_475130 ends every cloak.
#pragma once

#include "core/debug_commands.h"
#include "core/math.h"
#include "game/events.h"
#include "game/units/unit.h"

#include <cstdint>
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

namespace restta::game {

inline constexpr int32_t kSpecialCloak = 14;           // ui::ingame::SpecialCommand::Cloak
inline constexpr double kCloakSeconds = 30.0;          // 0x55c3bc
inline constexpr double kCloakRecharge = 3.0;          // 0x55c340, seconds of cloak per second
inline constexpr float kCloakOpacity = 0.17f;          // 0x3e2e147b
inline constexpr float kShadowOpacity = 0.4f;          // psychic shadow (game/psychic.h), 0x3ecccccd
inline constexpr double kCloakOpacityPerSecond = 1.0;  // ramp_timer_update_42a420
inline constexpr int kCloakOnSound = 0x194;
inline constexpr int kCloakOffSound = 0x195;

// Can this type cloak (124 and 125, the MISt)?
constexpr bool cloaks(units::TypeId type) {
    return type == 124 || type == 125;
}

class CloakSystem {
public:
    using Sound = std::function<void(int effect, vec3 position)>;

    // With an active debug registry the constructor registers "cloaks".
    CloakSystem();
    CloakSystem(const CloakSystem&) = delete;
    CloakSystem& operator=(const CloakSystem&) = delete;
    CloakSystem(CloakSystem&&) = delete;
    CloakSystem& operator=(CloakSystem&&) = delete;
    ~CloakSystem() = default;

    void set_sound(Sound sound) { sound_ = std::move(sound); }
    // Full energy and seconds of cloak won back per second (mods).
    void set_timing(double seconds, double recharge) { full_ = seconds, recharge_ = recharge; }

    double full() const { return full_; }

    // Cloak of one living MISt soldier on or off; nothing happens for others or if it already is so.
    void set(units::Unit& u, units::Cloak to);
    // Phase C: takes SpecialCommand events, runs the energy and the opacity.
    void tick(units::UnitList& units, const EventQueue& events, double seconds);
    // Seconds of cloak left.
    double energy(units::UnitId id) const;

    void register_debug(debug::Registry& registry);
    std::vector<std::string> debug_lines() const;

private:
    struct State {
        double energy = 0.0;
        units::Behaviour behaviour = units::Behaviour::Normal;  // when the sight factor was written last
        bool on = false;
    };
    void take_commands(units::UnitList& units, const EventQueue& events);
    void advance(units::Unit& u, double seconds);

    std::unordered_map<units::UnitId, State> states_;
    double full_ = kCloakSeconds, recharge_ = kCloakRecharge;
    Sound sound_;
    uint64_t cursor_ = 0;
    debug::Registration reg_;
};

}  // namespace restta::game

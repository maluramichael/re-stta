// Powers of the psychic beside the shield dome (game/shield.h): sense bug, control mind and psychic shadow.
//
// Read in the original (Nvidia build), terran_psychic_message_418ed0:
//   Offer      slot_flags_collect_4acf70: types 126, 127 and 132.
//   Keys       Ctrl+E, K and J (0x727 with b = 2, 3 and 5).
//   Energy     +0x8c, at most the PSI value of the psychic (+0x264), one store for all four powers. A full store holds
//              the dome or the shadow for 30 s and is full again after 5 s; both at once drain twice as fast
//              (0x41b710).
//   Sense      0x25a: sound 0x199, every chameleon bug (15) and bug hole (34) of the other side within 200 m
//              (0x55c3cc) gets 0x22c for (energy - PSI of its type) seconds. Nothing is paid.
//   Control    0x259 and a click on a unit: within 150 m (0x55c3c8), not types 13, 14, 25, 135 to 138, and energy above
//              the PSI value of the target type. A bug (type flag 0x20000) gets 0x231: it fights for the psychic's side
//              for (energy - PSI) seconds, a further control adds its seconds. The psychic pays the PSI value, gets 25
//              experience, sound 0x19c. Anybody else gets 0x277(-1), which only ends the control a brain bug has over a
//              soldier.
//   Shadow     0x25c turns flag 0x800 over, sound 0x19a when it comes on. Every tick the psychic's side within 10 m
//              (0x55c318), he included, gets 0x41a: sight factor 0.01 and opacity 0.4 (list3_add_42a200). At 0 energy
//              and at death it ends.
//
// DEVIATIONS: the controlled bug keeps its side and carries Unit::controlled, so no script counts it as a soldier. The
// flares are one sprite that grows for a second, the controlled bug carries a steady one (the original uses a quad of
// its raster list, 0x491450); size of the icon over a sensed bug hole estimated. A change of behaviour does not end the
// shadow's sight factor. The engine has no camouflage of the chameleon bug yet, so sense shows only bug holes. Control
// mind on a soldier a brain bug holds (ai/bug_hive.cpp) frees him, plays flare and sound and costs nothing.
#pragma once

#include "core/debug_commands.h"
#include "core/math.h"
#include "game/events.h"
#include "game/shield.h"
#include "game/units/attr_table.h"
#include "game/units/unit.h"

#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace restta::game {

inline constexpr int32_t kSpecialSenseBug = 6;       // ui::ingame::SpecialCommand::SenseBug
inline constexpr int32_t kSpecialControlMind = 7;    // ui::ingame::SpecialCommand::ControlMind
inline constexpr int32_t kSpecialPsychicShadow = 9;  // ui::ingame::SpecialCommand::PsychicShadow
inline constexpr float kSenseRange = 200.0f;
inline constexpr float kControlRange = 150.0f;
inline constexpr float kShadowRange = 10.0f;
inline constexpr int kControlExperience = 25;
inline constexpr int kSenseSound = 0x199;
inline constexpr int kShadowSound = 0x19a;
inline constexpr int kControlSound = 0x19c;
inline constexpr units::TypeId kChameleonBugType = 15;
inline constexpr double kFlareSeconds = 1.0;

constexpr bool is_psychic(units::TypeId type) {
    return raises_force_shield(type);
}
// Brain bugs, the tanker and the zombies.
constexpr bool resists_control(units::TypeId type) {
    return type == 13 || type == 14 || type == 25 || (type >= 135 && type <= 138);
}

class PsychicSystem {
public:
    using Sound = std::function<void(int effect, vec3 position)>;
    struct Flare {
        units::UnitId unit = units::kNoUnit;
        double age = 0.0;
    };

    // shields holds the energy of the psychics. With an active debug registry the constructor registers "psychic".
    PsychicSystem(const units::AttrTable& attr, ShieldSystem& shields);
    PsychicSystem(const PsychicSystem&) = delete;
    PsychicSystem& operator=(const PsychicSystem&) = delete;
    PsychicSystem(PsychicSystem&&) = delete;
    PsychicSystem& operator=(PsychicSystem&&) = delete;
    ~PsychicSystem() = default;

    void set_sound(Sound sound) { sound_ = std::move(sound); }
    // Reach of sense, control and shadow in metres (mods).
    void set_ranges(float sense, float control, float shadow) { sense_ = sense, control_ = control, shadow_ = shadow; }

    // Phase C, before the shields: takes SpecialCommand events, runs control, reveal and shadow.
    void tick(units::UnitList& units, const EventQueue& events, double seconds);
    // Energy of a psychic in PSI points.
    double energy(const units::Unit& psychic) const;
    bool shadowing(units::UnitId psychic) const;
    // Seconds left, 0 without.
    double control_left(units::UnitId bug) const;
    double revealed_left(units::UnitId unit) const;
    // Seconds by unit, for the picture.
    const std::map<units::UnitId, double>& revealed() const { return revealed_; }
    const std::map<units::UnitId, double>& controlled() const { return controlled_; }
    const std::vector<Flare>& flares() const { return flares_; }

    void register_debug(debug::Registry& registry);
    std::vector<std::string> debug_lines() const;

private:
    void take_commands(units::UnitList& units, const EventQueue& events);
    void sense(units::UnitList& units, const units::Unit& psychic);
    void control(units::Unit& psychic, units::Unit& target);
    void turn_shadow(const units::Unit& psychic);
    void run_control(units::UnitList& units, double seconds);
    void run_shadow(units::UnitList& units, double seconds);
    void play(int effect, vec3 at) const {
        if (sound_) sound_(effect, at);
    }

    const units::AttrTable& attr_;
    ShieldSystem& shields_;
    float sense_ = kSenseRange, control_ = kControlRange, shadow_ = kShadowRange;
    std::map<units::UnitId, double> controlled_;  // seconds of control left
    std::map<units::UnitId, double> revealed_;    // seconds left
    std::vector<units::UnitId> shadows_;          // psychics whose shadow is on
    std::vector<Flare> flares_;
    Sound sound_;
    uint64_t cursor_ = 0;
    debug::Registration reg_;
};

}  // namespace restta::game

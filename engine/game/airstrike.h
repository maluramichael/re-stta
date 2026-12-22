// Air strike ("airstrike", Ctrl+A): five tactical fighters cross the target and drop 25 bombs.
//
// Read in the original (Nvidia build):
//   Offer      slot_flags_collect_4acf70: bit 13 (0x2000) only for the unit in slot 0 of the strike team (+0x1f4), the
//              lieutenant, and only while HUD flag 0x800 is clear (message 0x738, dispatch_738_then_723_4ae120).
//   Limit      counter_below_field_9c_4f22a0: counter 0x5b8370 below level table +0x9c (LevelEntry::air_strikes); the
//              counter starts at 0 with each mission (0x4edc63) and counts the click, not the hit (0x4f22e0).
//   Order      command_buttons_update_4a98f0, mode 0x1c: sound 0x17c, message 0x276 with the point to the unit, which
//              creates an object of type 143 (class 0xee, 0x428812).
//   Strike     airstrike_message_459ea0, slot_spawn_effects_45aa20 (fighters), slot_effect_spawn_45a880 (bombs),
//              grid_push_from_point_45b060 (hits), values at the constants below.
//   Damage     inflict_damage_4a5280 with row 143 of st_db_attr.txt for every unit whose type has flag 0x400000, own
//              troopers included; distance from the bomb to the unit position plus 2 m.
//
// The fighters come from the map origin side: their direction is the normalised target vector (x, y, 0). That is what
// the original computes, no approach of its own per map.
//
// Assumed: a unit counts as hit within RANGE (the original visits all grid cells of 10 m around that radius and clamps
// the distance, so units a few metres further out take half the damage there). The engine uses the distance like
// ProjectileSystem::explode.
#pragma once

#include "core/debug_commands.h"
#include "core/interp.h"
#include "core/math.h"
#include "core/random.h"
#include "game/events.h"
#include "game/units/unit.h"

#include <array>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace restta::game {

inline constexpr units::TypeId kAirstrikeType = 143;  // 0x8f, class 0xee
inline constexpr int32_t kSpecialAirstrike = 16;      // ui::ingame::SpecialCommand::Airstrike
inline constexpr uint32_t kAirstrikeTargetFlag = 0x400000;

inline constexpr int kAirstrikeFighters = 5;
inline constexpr int kAirstrikeBombsPerFighter = 5;
inline constexpr float kAirstrikeSpeed = 160.0f;        // 0x55c688, m/s
inline constexpr float kAirstrikeApproach = 13.75f;     // 0x55c684, seconds until the first fighter is at the target
inline constexpr float kAirstrikeFlight = 19.375f;      // 0x419b0000, then the fighters disappear
inline constexpr float kAirstrikeHeight = 40.0f;        // 0x55c4c4
inline constexpr float kAirstrikeLookAhead = 30.0f;     // 0x55c3bc
inline constexpr float kAirstrikeClimb = 80.0f;         // 0x55c66c, vz += dt * dt * 80
inline constexpr float kAirstrikeDropInterval = 0.05f;  // 0x55c360
inline constexpr float kAirstrikeGravity = 9.8f;        // bombs fall straight down
inline constexpr float kAirstrikeTargetHeight = 2.0f;   // 0x55c358
inline constexpr float kAirstrikeBlastSize = 7.0f;      // effect 0x1c13, times 1.00 to 1.99
inline constexpr int kAirstrikeCallSound = 0x17c;       // 2D, on the order
inline constexpr int kAirstrikeEngineSound = 0x30a;     // plus rand() % 3, loops at the fighter
inline constexpr std::array<int, 7> kAirstrikeImpactSounds = {0x2bf, 0x2bc, 0x2bd, 0x2be, 0x2e4, 0x2e5, 0x2e6};

// Script switch of the air support (message 0x738): the command disappears from the HUD (on = false) or returns.
void push_air_support(EventQueue& events, bool on);

struct AirstrikeHit {
    units::UnitId target = units::kNoUnit;
    units::UnitId caller = units::kNoUnit;
    vec3 center;  // where the bomb exploded
    float distance = 0.0f;
    vec3 direction{0.0f, 0.0f, 1.0f};
};

class AirstrikeSystem {
public:
    struct Hooks {
        // Ground height, empty outside the map.
        std::function<std::optional<float>(float x, float y)> ground;
        // Surface below a point; without it ground() is used.
        std::function<std::optional<float>(vec3 from)> below;
        // Is the type of the unit a target (attribute flag kAirstrikeTargetFlag)? Without it every unit is one.
        std::function<bool(const units::Unit& unit)> targetable;
        std::function<void(units::UnitList&, EventQueue&, const AirstrikeHit&, uint64_t tick)> damage;
        std::function<void(int effect, std::optional<vec3> position)> sound;
        // Moving loop of a fighter: channel of the last call (-1 at first), returns the new one. No position: stop.
        std::function<int32_t(int32_t channel, int effect, std::optional<vec3> position)> engine_sound;
        std::function<void(vec3 position, float size, uint64_t tick)> explosion;
    };

    struct Fighter {
        vec3 position;
        Interpolated<vec3> draw_position;
        float climb = 0.0f;  // vertical speed
        int sound = kAirstrikeEngineSound;
        int32_t channel = -1;
    };
    struct Bomb {
        vec3 position;
        Interpolated<vec3> draw_position;
        float speed = 0.0f;  // vertical, negative downwards
        float floor = 0.0f;
    };
    struct Strike {
        units::UnitId caller = units::kNoUnit;
        vec3 target;
        vec3 direction;      // horizontal, normalised
        float floor = 0.0f;  // lowest flight height, shared by the five and only rising
        float elapsed = 0.0f;
        double drop_timer = 0.0;
        int drops = 0;  // rounds, one bomb per fighter each
        bool flying = true;
        std::vector<Fighter> fighters;
        std::vector<Bomb> bombs;
    };

    // limit: LevelEntry::air_strikes, range: RANGE of type 143 (20 m). With an active debug registry the constructor
    // registers "airstrikes".
    AirstrikeSystem(MsvcRand& rng, int limit, float range);
    AirstrikeSystem(const AirstrikeSystem&) = delete;
    AirstrikeSystem& operator=(const AirstrikeSystem&) = delete;
    AirstrikeSystem(AirstrikeSystem&&) = delete;
    AirstrikeSystem& operator=(AirstrikeSystem&&) = delete;
    ~AirstrikeSystem() = default;

    void set_hooks(Hooks hooks) { hooks_ = std::move(hooks); }
    void set_enabled(bool on) { enabled_ = on; }
    bool enabled() const { return enabled_; }
    int limit() const { return limit_; }
    int used() const { return used_; }
    int left() const { return used_ < limit_ ? limit_ - used_ : 0; }

    // Does the unit show the command in the HUD (also greyed out)? And can it be pressed?
    bool offered(const units::Unit& unit) const;
    bool ready(const units::Unit& unit) const { return offered(unit) && left() > 0; }

    // Orders a strike on the point. false: the unit cannot call one or none is left.
    bool order(const units::UnitList& units, units::UnitId caller, vec3 target);

    // Phase C: takes SpecialCommand events (a = kSpecialAirstrike; without a unit the selected lieutenant), then moves
    // fighters and bombs.
    void tick(units::UnitList& units, EventQueue& events, float dt, uint64_t tick);

    const std::vector<Strike>& strikes() const { return strikes_; }
    int impacts() const { return impacts_; }
    std::vector<std::string> debug_lines() const;
    void register_debug(debug::Registry& registry);

private:
    struct Step {
        units::UnitList& units;
        EventQueue& events;
        float dt;
        uint64_t tick;
    };

    void take_commands(const units::UnitList& units, EventQueue& events);
    void fly(Strike& s, float dt, uint64_t tick) const;
    void drop(Strike& s, float dt);
    void fall(const Step& step, Strike& s);
    void explode(const Step& step, units::UnitId caller, vec3 at);
    void end_flight(Strike& s) const;
    float floor_below(vec3 from) const;

    MsvcRand& rng_;
    int limit_ = 0;
    float range_ = 0.0f;
    int used_ = 0;
    int impacts_ = 0;
    bool enabled_ = true;
    Hooks hooks_;
    std::vector<Strike> strikes_;
    uint64_t cursor_ = 0;
    debug::Registration reg_;
};

}  // namespace restta::game

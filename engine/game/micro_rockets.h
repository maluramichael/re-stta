// Micro rockets of the Marauder suits: special command Y and a click on a target or on the ground.
//
// Read in the original (Nvidia build):
//   Offer      slot_flags_collect_4acf70: the types 98 to 101 (Marauder 0 and 1). suit_marauder_message_410cf0 gives
//              them the weapon 197 at creation.
//   Order      command_buttons_update_4a98f0 (mode 0x1f): a click on a unit sends 0x27c to the selection, a click on
//   the
//              ground takes the nearest enemy within 5 m and else sends 0x265 with the point. The order is an attack
//              with flag 0x200 (unit_command_update_424f70): walk up to the RANGE of row 170 (150 m), turn, fire one
//              salvo, done.
//   Salvo      turn_to_target_send_23b_424590: 10 rockets from two launchers (Marauder 0), 6 from one (Marauder 1).
//   Supply     mode_value_42e260: NumHarnessClips of row 197, 2 salvos; one pack of ammo 12 per salvo. The ammo dump
//              (unit_refill_in_range_46d0d0, second pass) fills up for the price of a pack. The button shows the salvos
//              left (entry_sum_42e440).
//   Flight     microrocket_message_454b10: all rockets of a salvo run along their own cubic curve from the launcher to
//              the target point, at 70 m/s of the straight distance. A rocket explodes where the world is in its way,
//              the others together at the target.
//   Damage     grid_cb_send_235_repeat_455860: row 197 once per rocket to everything with type flag 0x400000 within
//              RANGE, own troops too. The distance enters as its square root.
//
// DEVIATIONS: the launch points are the rest positions of the locators in the suit models, they do not move with the
// animation. The soldier turns at once. The
// trail is a fading strip instead of effect 0x1313. Units in the flight path do not set a rocket off (assumption: the
// world tree the original tests against holds the map only).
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
#include <string>
#include <unordered_map>
#include <vector>

namespace restta::game {

inline constexpr units::TypeId kMicroRocketType = 197;       // WEAPON_MICROROCKETS, class 0xea
inline constexpr units::TypeId kMicroRocketAmmoType = 12;    // AMMO_MICRO_ROCKET_PACK
inline constexpr units::TypeId kMicroRocketReachType = 170;  // WEAPON_MISSILE_0, its RANGE is the reach of the order
inline constexpr int32_t kSpecialMicroRockets = 18;          // ui::ingame::SpecialCommand::MicroRocket
inline constexpr uint32_t kMicroRocketTargetFlags = 0x400000;

inline constexpr float kMicroRocketSpeed = 70.0f;      // 1 / 0x55c604, m/s of the straight distance
inline constexpr float kMicroRocketOvershoot = 1.05f;  // 0x3f866666, curve parameter of the last step
inline constexpr float kMicroRocketAimLift = 2.0f;     // 0x55c358, above the position of a unit hit
inline constexpr float kMicroRocketSnap = 5.0f;        // ground click: an enemy this close becomes the target
inline constexpr float kMicroRocketBlastSize = 3.0f;   // effect 0x1c13
inline constexpr int kMicroRocketLaunchSound = 0x2e3;  // at the soldier, once per salvo
inline constexpr std::array<int, 3> kMicroRocketBlastSounds = {0x2e4, 0x2e5, 0x2e6};
inline constexpr size_t kMicroRocketTrail = 6;  // positions of the drawn trail

// Rest positions of the launcher locators ("rR" and "rL" of tmar1manims, "r" of tmar2manims): m to the right of the
// soldier, forward and above the ground.
inline constexpr std::array<vec3, 2> kMicroRocketLaunchers0 = {vec3{0.24f, -0.08f, 3.04f}, vec3{-0.26f, -0.08f, 3.04f}};
inline constexpr std::array<vec3, 2> kMicroRocketLaunchers1 = {vec3{0.45f, 0.24f, 2.47f}, vec3{0.45f, 0.24f, 2.47f}};

constexpr bool fires_rockets(units::TypeId type) {
    return type >= 98 && type <= 101;
}

// id_in_set_41f960 (two launchers) and id_in_set_41f9b0 (one).
constexpr int rockets_per_salvo(units::TypeId type) {
    return type <= 99 ? 10 : 6;
}

// Values of the attribute table, the defaults are those of the game.
struct MicroRocketSpecs {
    float reach = 150.0f;        // RANGE of row 170
    int salvos = 2;              // NumHarnessClips of row 197
    float pack_price = 2000.0f;  // ContextSensitiveValue of row 12
    float blast = 10.0f;         // RANGE of row 197
};

struct RocketHit {
    units::UnitId target = units::kNoUnit;
    units::UnitId owner = units::kNoUnit;
    vec3 center;
    float distance = 0.0f;  // square root of the distance, as the original hands it to the damage function
    vec3 direction{0.0f, 0.0f, 1.0f};
};

class MicroRocketSystem {
public:
    struct Hooks {
        // Does the world stop a rocket between these two points? Without it nothing does.
        std::function<bool(vec3 from, vec3 to)> blocked;
        // Is the type of the unit a target (kMicroRocketTargetFlags)? Without it every unit is one.
        std::function<bool(const units::Unit& unit)> targetable;
        std::function<void(units::UnitList&, EventQueue&, const RocketHit&, uint64_t tick)> damage;
        std::function<void(int effect, vec3 position)> sound;
        std::function<void(vec3 position, float size, uint64_t tick)> explosion;
    };
    struct Step {
        units::UnitList& units;
        EventQueue& events;
        double seconds;
        uint64_t tick;
    };

    struct Rocket {
        vec3 start, pull_start, pull_end;  // control points, the fourth is the target of the salvo
        vec3 position;
        Interpolated<vec3> draw_position;
        std::vector<vec3> trail;  // earlier positions, newest first
        bool flying = true;
    };
    struct Salvo {
        units::UnitId owner = units::kNoUnit;
        vec3 target;
        float t = 0.0f;
        float duration = 0.0f;
        std::vector<Rocket> rockets;
    };

    // With an active debug registry the constructor registers "salvos".
    MicroRocketSystem(MsvcRand& rng, const MicroRocketSpecs& specs);
    MicroRocketSystem(const MicroRocketSystem&) = delete;
    MicroRocketSystem& operator=(const MicroRocketSystem&) = delete;
    MicroRocketSystem(MicroRocketSystem&&) = delete;
    MicroRocketSystem& operator=(MicroRocketSystem&&) = delete;
    ~MicroRocketSystem() = default;

    void set_hooks(Hooks hooks) { hooks_ = std::move(hooks); }

    // Salvos the soldier still carries, 0 for everybody without the launchers.
    int left(const units::Unit& soldier) const;
    // Ammo dump: fills the soldier up by whole packs as far as stock pays. Returns the packs, stock falls.
    int refill(units::UnitId soldier, float& stock);
    // Order to fire at a unit, or at the point with target kNoUnit; MovementSystem brings the soldier into reach.
    // Returns how many take it.
    int order(units::UnitList& units, const std::vector<units::UnitId>& actors, vec3 point,
              units::UnitId target = units::kNoUnit);

    // Phase C: takes SpecialCommand events for the selection, fires, moves the rockets and lets them explode.
    void tick(const Step& step);

    const std::vector<Salvo>& salvos() const { return salvos_; }
    std::vector<std::string> debug_lines() const;
    void register_debug(debug::Registry& registry);

private:
    void take_commands(units::UnitList& units, const EventQueue& events);
    void aim(units::Unit& soldier, const Step& step);
    void fire(const units::Unit& soldier, vec3 target);
    float random_step(int range, float scale, float base);
    bool fly(Salvo& salvo, const Step& step);
    void explode(const Salvo& salvo, vec3 at, const Step& step);

    MsvcRand& rng_;
    MicroRocketSpecs specs_;
    Hooks hooks_;
    std::unordered_map<units::UnitId, int> spent_;  // salvos fired and not yet refilled
    std::vector<Salvo> salvos_;
    int explosions_ = 0;
    uint64_t cursor_ = 0;
    uint32_t serial_ = 0;
    debug::Registration reg_;
};

}  // namespace restta::game

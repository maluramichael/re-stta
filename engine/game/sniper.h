// The sniper scope of the MISt soldier: "snipe" (N) opens it, it is no click on a target.
//
// Read in the original (Nvidia build):
//   Offer     slot_flags_collect_4acf70: only types 124 and 125 have bit 8 (Snipe).
//   Open      command_buttons_update_4a98f0 (L_4aa507): selects only this unit, sends 0x275(1, 0) to it, hides HUD and
//             cursor, input state 0xf. terran_mist_message_416810 takes the rifle (type 192) into the hand, drops the
//             orders and keeps the soldier standing (order 0x12), flag 0x8000 blocks other weapons.
//   Input     state_input_messages_47dfe0: raw motion 0x252, wheel 0x254 with 20, keypad + and - held 0x254 with 0,
//   left
//             click 0x275(0, 1) shoots, right click (reset_state_9_47df50) and "cancel" leave.
//   Aim       0x418d20: angle = counts / (500 * zoom), pitch within 60 degrees, yaw within 60 degrees of the body, the
//             rest turns the body.
//   View      message 0x641: eye at the point "h1" of the rifle, looking along the barrel.
//   Zoom      sniper_message_469b30 (0x426, 0x213, 0x254): opens at 1.0 and runs up to 2.25, then 1.0 to 3.8.
//             view_fov_set_46b860: vertical field of view 40 - 10 * zoom degrees.
//   Shot      trace_hit_effect_46a3d0 (0x427): from the point "g", at most every 1 / SPD while the clip has rounds. No
//             chance to miss. An own soldier in the line: nothing happens at all. Damage of row 192, times 3 for a part
//             of the model with "head" in its name.
//   Tracking  obj_track_update_46a700: the crosshair is green over an enemy; after 0.5 s on the same one a box closes
//   in
//             on it and he glows green for 0.5 s.
//   Death     message 0x219 without health left closes the scope.
//
// DEVIATIONS: eye and muzzle are fixed to the firing pose (animation "H1_fire1" of tmistmamanims.pdo), the original
// takes them from the running animation; the keypad zooms per logic tick, the original per frame.
#pragma once

#include "core/debug_commands.h"
#include "core/math.h"
#include "core/random.h"
#include "game/events.h"
#include "game/projectiles.h"
#include "game/sniper_rifle.h"
#include "game/units/unit.h"
#include "game/weapons.h"

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace restta::game {

inline constexpr int32_t kSpecialSnipe = 12;  // ui::ingame::SpecialCommand::Snipe

inline constexpr float kScopeCountsPerRadian = 500.0f;       // 0x55c3c4, times the zoom
inline constexpr float kScopeMaxAngle = 1.0472f;             // 60 degrees
inline constexpr float kScopeMinZoom = 1.0f;                 // 0x55c30c
inline constexpr float kScopeMaxZoom = 3.8f;                 // 0x469b30, case 0x254
inline constexpr float kScopeRunUpZoom = 2.25f;              // 0x55c6e8
inline constexpr float kScopeRunUpPerSecond = 2.5f;          // 0x469b30, case 0x213
inline constexpr float kScopeWheelStep = 0.2f;               // 20 * 0.01
inline constexpr float kScopeKeyStep = 0.1f;                 // per frame, here per tick
inline constexpr float kScopeRange = 500.0f;                 // RANGE of type 192
inline constexpr float kScopeHeadFactor = 3.0f;              // 0x55c340
inline constexpr double kScopeLockSeconds = 0.5;             // steady on the target until the box closes in
inline constexpr double kScopeGlowSeconds = 0.5;             // glow of the target afterwards
inline constexpr float kScopeBoxPerSecond = 0.78125f;        // 500 * 0.0015625, share of the width
inline constexpr float kScopeBoxDownPerSecond = 0.5859375f;  // 375 * 0.0015625, share of the width as well
inline constexpr int kScopeShotSound = 0x2db;                // or the next one
inline constexpr int kScopeCloakedShotSound = 0x2dd;         // the same for a cloaked soldier (0x46a4a3)

// Can this type snipe (124 and 125, the MISt)?
constexpr bool snipes(units::TypeId type) {
    return type == 124 || type == 125;
}

// Vertical field of view in radians.
float scope_fov(float zoom);

// Input of one tick while the scope is open.
struct ScopeInput {
    int dx = 0;  // raw motion of the mouse in counts, right and down positive
    int dy = 0;
    int wheel = 0;  // notches, positive zooms in
    bool zoom_in = false;
    bool zoom_out = false;
    bool shoot = false;
    bool leave = false;
};

class SniperSystem {
public:
    using Sound = std::function<void(int effect, vec3 position)>;

    struct Step {
        units::UnitList& units;
        EventQueue& events;
        double seconds;
        uint64_t tick;
    };

    enum class Crosshair : uint8_t { Idle, Enemy };
    // What the view shows, only valid while the scope is open.
    struct Scope {
        units::UnitId unit = units::kNoUnit;
        float zoom = kScopeMinZoom;
        bool run_up = true;  // zooming in after the opening
        float body = 0.0f;   // heading of the soldier in radians
        float yaw = 0.0f;    // of the rifle, relative to the body, left positive
        float pitch = 0.0f;  // up positive
        Crosshair crosshair = Crosshair::Idle;
        units::UnitId target = units::kNoUnit;
        double steady = 0.0;  // seconds on the same target
        // Box that closes in, as shares of the width from the left (x) and from the top (y); empty while there is none.
        std::optional<vec2> box;
        bool locked = false;  // the box has closed
        double glow = 0.0;    // seconds the target still glows
        vec3 aim;             // where the line of the shot ends
        int restore_slot = 0;
    };

    // scale: size of the soldier's model. With an active debug registry the constructor registers "scope" and "look".
    SniperSystem(WeaponSystem& weapons, ProjectileSystem& projectiles, MsvcRand& rng, float scale);
    SniperSystem(const SniperSystem&) = delete;
    SniperSystem& operator=(const SniperSystem&) = delete;
    SniperSystem(SniperSystem&&) = delete;
    SniperSystem& operator=(SniperSystem&&) = delete;
    ~SniperSystem() = default;

    void set_sound(Sound sound) { sound_ = std::move(sound); }

    // Opens the scope of a MISt soldier who carries the rifle and can act; he becomes the only selected unit.
    bool open(units::UnitList& units, units::UnitId id);
    void close(units::UnitList& units);
    const std::optional<Scope>& scope() const { return scope_; }
    // The open scope, only while scope() has a value.
    const Scope& opened() const { return *scope_; }  // NOLINT(bugprone-unchecked-optional-access)

    // Phase Input: aim and zoom at once, a shot is fired in the tick.
    void steer(units::UnitList& units, const ScopeInput& in, uint64_t tick);
    // Phase C after the weapons: takes SpecialCommand events, runs the zoom up, shoots, follows the target.
    void tick(const Step& step);

    // Place and direction of the eye, empty while the scope is closed.
    struct Eye {
        vec3 position;
        vec3 direction;
    };
    std::optional<Eye> eye(const units::UnitList& units) const;
    SniperRifle::Clip clip(const units::UnitList& units) const;
    // Unit that glows because the box has closed on it.
    units::UnitId glowing() const { return scope_ && scope_->glow > 0.0 ? scope_->target : units::kNoUnit; }

    void register_debug(debug::Registry& registry);
    std::vector<std::string> debug_lines() const;

private:
    struct Hand {                // motion queued by the debug command "look"
        vec2 counts;             // per tick
        std::optional<vec3> at;  // instead: onto this point, corrected every tick because the muzzle turns along
        int ticks = 0;
    };

    // Same, for the helpers that only run while the scope is open.
    Scope& edit() { return *scope_; }  // NOLINT(bugprone-unchecked-optional-access)
    void take_commands(units::UnitList& units, const EventQueue& events);
    void turn(units::Unit& soldier, float dx, float dy, uint64_t tick);
    void change_zoom(float by);
    vec2 hand_motion(const units::Unit& soldier);
    // Motion that brings the line of the shot onto a point, as seen from the muzzle now.
    vec2 counts_to(const units::Unit& soldier, vec3 point) const;
    vec3 muzzle(const units::Unit& soldier) const;
    vec3 direction() const;
    SniperRifle::Hit line(const units::UnitList& units, const units::Unit& soldier) const;
    void shoot(units::Unit& soldier, const Step& step);
    void track(const units::Unit& soldier, const Step& step);
    void close_box(double seconds);
    debug::Outcome look(const debug::Args& args, debug::Output& out);
    // Point of the word "unit:ID", "unit:LABEL" or "X,Y,Z".
    std::optional<vec3> point_of(const std::string& word) const;

    WeaponSystem& weapons_;
    SniperRifle rifle_;
    ProjectileSystem& projectiles_;
    MsvcRand& rng_;
    float scale_ = 1.0f;
    Sound sound_;
    std::optional<Scope> scope_;
    bool shot_wanted_ = false;
    Hand hand_;
    int shots_ = 0;
    int hits_ = 0;
    int heads_ = 0;
    const units::UnitList* last_units_ = nullptr;
    uint64_t cursor_ = 0;
    debug::Registration reg_scope_;
    debug::Registration reg_look_;
};

}  // namespace restta::game

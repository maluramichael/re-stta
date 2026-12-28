// Mines of the Combat Engineer: "Lay mines" (L, click on the ground) and "detonate mines" (D).
//
// Read in the original (Nvidia build):
//   Offer      slot_flags_collect_4acf70: only types 116 and 117 have the bits 6 (LayMines) and 9 (DetonateMines).
//   Lay        command_buttons_update_4a98f0 (state 4), rect_click_apply_47f4d0 sends 0x26f with the point to the
//              selection; terran_combateng_message_40b930 makes it order 0xd, unit_command_update_424f70 walks into the
//              range of the weapon and uses it once. The mine layer (type 169) is in the hands of every engineer.
//   Throw      weapon_mine_message_463580 (0x23c): five mines in a line across the throw, one use every 5 s.
//   Flight     launch_init_4561e0 and message 0x214 of projectile_mine_message_455b60.
//   Contact    0x213 there: an object within half the RANGE of type 82 sets the armed mine off. The list it looks at
//              (grid_visit_cells_497a60, filled per frame in uniman) holds everything whose type has flag 0x400000 or
//              0x20000 and has no filter for the side: own troopers set mines off and take damage as well.
//   Detonate   command_buttons_update_4a98f0, mode 0x13: every mine of the selected engineers gets one timer of 100 to
//              1099 ms (messages 0x427 and 6). Without anybody in contact it reaches everything in its list, that is
//              RANGE plus the size of the target.
//   Damage     inflict_damage_4a5280 with row 82 of st_db_attr.txt, only while the engineer still exists.
//   Supply     unit_refill_in_range_46d0d0 (ammo dump) fills the mine layer like every weapon: need by message 0x261 is
//              NumHarnessClips of row 169 minus the spare magazines (entry_count_by_id_42be30, the loaded one does not
//              count, entry_consume_dispatch_113_42e050 takes it off), each magazine costs ContextSensitiveValue of row
//              3 (200). The HUD shows the mines on the button "Lay mines" (entry_state_collect_42dc10 +0x1c, the
//              loaded magazine included, the most of all selected engineers; ui/ingame/hud.h).
//
// DEVIATIONS: a refill stops at the supply of 100 (the original can end with the loaded magazine plus 10). The engineer
// turns to the point at once (the original turns step by step and throws within 10 degrees);
// closer than 1 m the original steps back first, here he throws in his line of sight.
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
#include <unordered_map>
#include <vector>

namespace restta::game {

inline constexpr units::TypeId kMineType = 82;        // PROJECTILE_MINE_0, class 0xdd
inline constexpr units::TypeId kMineLayerType = 169;  // WEAPON_MINE
inline constexpr units::TypeId kMineAmmoType = 3;     // AMMO_MINE_0
inline constexpr int32_t kSpecialLayMines = 10;       // ui::ingame::SpecialCommand::LayMines
inline constexpr int32_t kSpecialDetonateMines = 13;  // ui::ingame::SpecialCommand::DetonateMines
inline constexpr uint32_t kMineTargetFlags = 0x420000;

inline constexpr float kMineLineWidth = 15.0f;               // 0x55c4e4, shared by the mines of one throw
inline constexpr float kMineScatter = 3.0f;                  // times 0.00 to 0.99 along the throw
inline constexpr float kMineLift = 0.25f;                    // 0x55c418, above the ground
inline constexpr float kMineSecondsPerMeter = 1.0f / 30.0f;  // 0x55c3d4
inline constexpr float kMineHalfGravity = 2.4f;              // 0x55c60c
inline constexpr float kMineContactShare = 0.5f;             // of RANGE
inline constexpr double kMineBlinkSeconds = 2.0;             // 0x55c358
// Sprites without flag bit 22 advance one picture per frame (sprite_anim_step 0x536900), here one per tick.
inline constexpr int kMineBlinkTicks = 8;
inline constexpr int kMineBlastTicks = 16;
inline constexpr int kMineThrowSound = 0x2c1;  // at the engineer, one per mine
inline constexpr int kMineLandSound = 0x2c2;
inline constexpr std::array<int, 3> kMineBlastSounds = {0x2b6, 0x2b7, 0x2b8};

// Can this type lay and detonate mines (116 and 117, the Combat Engineer)?
constexpr bool lays_mines(units::TypeId type) {
    return type == 116 || type == 117;
}

// Distance over the ground at which an engineer throws: range_flag_update_4235f0 wants dist² < RANGE² - 1.
float mine_throw_reach(float range);

// Values of the attribute table, the defaults are those of the game.
struct MineSpecs {
    float throw_range = 30.0f;  // RANGE of the mine layer
    float interval = 5.0f;      // 1 / SPD of the mine layer
    int per_throw = 5;          // -AMMO of the mine layer
    int supply = 100;           // NumHarnessClips (mode_value_42e260) times AMMO of the clip
    float range = 5.0f;         // RANGE of the mine
    int clip = 10;              // AMMO of the clip
    float clip_price = 200.0f;  // ContextSensitiveValue of the clip, paid by the ammo dump
    float line_width = kMineLineWidth;
    float scatter = kMineScatter;
    float trigger = kMineContactShare;  // of range
};

struct MineHit {
    units::UnitId target = units::kNoUnit;
    units::UnitId owner = units::kNoUnit;
    vec3 center;
    float distance = 0.0f;
    vec3 direction{0.0f, 0.0f, 1.0f};
};

class MineSystem {
public:
    struct Hooks {
        // Surface below a point, empty outside the map.
        std::function<std::optional<float>(vec3 from)> below;
        // Is the type of the unit a target (kMineTargetFlags)? Without it every unit is one.
        std::function<bool(const units::Unit& unit)> targetable;
        std::function<void(units::UnitList&, EventQueue&, const MineHit&, uint64_t tick)> damage;
        std::function<void(int effect, vec3 position)> sound;
    };
    struct Step {
        units::UnitList& units;
        EventQueue& events;
        double seconds;
        uint64_t tick;
    };

    struct Mine {
        units::UnitId owner = units::kNoUnit;
        vec3 start;
        vec3 position;
        Interpolated<vec3> draw_position;
        vec3 velocity;
        float duration = 0.0f;
        float elapsed = 0.0f;
        bool armed = false;                  // has landed
        std::optional<double> fuse;          // seconds until it goes off, set by "detonate"
        double blink = 0.0;                  // seconds since the last blink
        std::optional<uint64_t> blink_tick;  // tick of the last blink
    };
    struct Blast {
        vec3 position;
        uint64_t tick = 0;
    };

    // With an active debug registry the constructor registers "minefield".
    MineSystem(MsvcRand& rng, const MineSpecs& specs);
    MineSystem(const MineSystem&) = delete;
    MineSystem& operator=(const MineSystem&) = delete;
    MineSystem(MineSystem&&) = delete;
    MineSystem& operator=(MineSystem&&) = delete;
    ~MineSystem() = default;

    void set_hooks(Hooks hooks) { hooks_ = std::move(hooks); }
    // How a throw spreads and how near a unit sets a mine off (mods).
    void set_shape(float line_width, float scatter, float trigger) {
        specs_.line_width = line_width, specs_.scatter = scatter, specs_.trigger = trigger;
    }

    // Mines the engineer still carries.
    int left(units::UnitId engineer) const;
    // Ammo dump: fills the engineer up by whole magazines as far as stock pays. Returns the magazines, stock falls.
    int refill(units::UnitId engineer, float& stock);
    // Order to lay at the point; MovementSystem brings the engineer into range. Returns how many take it.
    int order_lay(units::UnitList& units, const std::vector<units::UnitId>& actors, vec3 point);
    // Sets the fuse of every mine of these engineers that has none yet. Returns how many.
    int detonate(const units::UnitList& units, const std::vector<units::UnitId>& actors);

    // Phase C: takes SpecialCommand events for the selection, throws, moves mines and lets them explode.
    void tick(const Step& step);

    const std::vector<Mine>& mines() const { return mines_; }
    const std::vector<Blast>& blasts() const { return blasts_; }
    std::vector<std::string> debug_lines() const;
    void register_debug(debug::Registry& registry);

private:
    struct Layer {
        int left = 0;
        double wait = 0.0;  // seconds until the next throw
    };

    void take_commands(units::UnitList& units, const EventQueue& events);
    void work(units::Unit& engineer, const Step& step);
    void throw_line(const units::Unit& engineer, vec3 point);
    void land_or_fly(Mine& mine, const Step& step) const;
    bool goes_off(Mine& mine, const Step& step);
    std::vector<MineHit> reached(const units::UnitList& units, const Mine& mine, float limit) const;
    void explode(const Mine& mine, const std::vector<MineHit>& hits, const Step& step);

    MsvcRand& rng_;
    MineSpecs specs_;
    Hooks hooks_;
    std::unordered_map<units::UnitId, Layer> layers_;
    std::vector<Mine> mines_;
    std::vector<Blast> blasts_;
    int explosions_ = 0;
    uint64_t cursor_ = 0;
    uint32_t serial_ = 0;
    debug::Registration reg_;
};

}  // namespace restta::game

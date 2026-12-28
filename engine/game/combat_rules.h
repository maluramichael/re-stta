// The combat values the original compiles into its code, as one bag a mod can change (tables/combat.ini,
// mods/mod_combat.h). Every default is the constant of the system that uses it, so without a mod nothing changes. What
// is data already (RANGE, AMMO, NumClips, STR ... of units/st_db_attr.txt) stays there.
#pragma once

#include "game/cloak.h"
#include "game/medevac.h"
#include "game/mines.h"
#include "game/nova_bomb.h"
#include "game/psychic.h"
#include "game/specialists.h"
#include "game/units/weapon_mods.h"
#include "game/weapon_table.h"

#include <map>
#include <optional>

namespace restta::game {

// SIZE of an ammo dump plus this many metres refills (0x55c718, unit_refill_in_range_46d0d0).
inline constexpr float kRefillReach = 4.5f;

// Fire rules of one weapon type, instead of those of its class.
struct WeaponRule {
    std::optional<float> min_range;  // metres
    std::optional<float> accuracy;   // fixed hit chance in place of the ACC of the soldier
};

struct CombatRules {
    // Targeting
    float retain_seconds = kTargetRetainSeconds;
    float stealth_engage = 7.5f;      // metres, kStealthEngageSq
    float aggressive_engage = 12.0f;  // metres, kAggressiveEngageSq
    int hit_chance_base = kHitChanceBase;
    float in_range_margin = kInRangeMargin;
    // Abilities
    float heal_per_second = static_cast<float>(kHealPerSecond);
    float repair_per_second = static_cast<float>(kRepairPerSecond);
    float treat_range = kTreatRange;
    double cloak_seconds = kCloakSeconds;
    double cloak_recharge = kCloakRecharge;
    float sense_range = kSenseRange;
    float control_range = kControlRange;
    float shadow_range = kShadowRange;
    double medevac_boat_seconds = kMedevacBoatSeconds;
    double fallen_seconds = kFallenSeconds;
    float nova_radius = kNovaBombRadius;
    // Mines
    float mine_line_width = kMineLineWidth;
    float mine_scatter = kMineScatter;
    float mine_trigger = kMineContactShare;  // share of the RANGE of the mine
    // Resupply
    float refill_reach = kRefillReach;

    std::map<units::TypeId, WeaponRule> weapons;
    units::DamageFactors damage;  // single cells of the damage table, by (source type, target type)
};

}  // namespace restta::game

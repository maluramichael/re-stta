// Schaden der Raketen gegen den Tanker (Typ 25, Panzerung 200, Gesundheit 100) mit den Werten der Installation.
#include "test.h"

#include "game/units/attr_table.h"
#include "game/units/damage.h"
#include "game/units/weapon_mods.h"
#include "weapon_test_support.h"

using namespace restta;
using namespace restta::game;
using namespace restta::game::units;

namespace {

constexpr TypeId kMissileLauncher = 170;
constexpr TypeId kTanker = 25;

// Geschoss der Waffe wie WeaponSystem::fire: erstes Geschoss-Kind des ersten Munitionskinds.
TypeId shell_of(const AttrTable& attr, TypeId weapon) {
    for (const TypeId link : attr[weapon].links)
        if ((attr[link].flags & kFlagAmmo) != 0) {
            for (const TypeId p : attr[link].links)
                if ((attr[p].flags & kFlagProjectile) != 0) return p;
            break;
        }
    return kNoType;
}

}  // namespace

TEST("game: Original Rakete gegen den Tanker") {
    auto [attr, mods] = load_installed_weapon_data();
    const AttrTable& a = attr.value();
    const TypeId shell = shell_of(a, kMissileLauncher);
    REQUIRE(shell != kNoType);
    DamageTarget dst;
    dst.type = kTanker;
    dst.flags = a[kTanker].flags;
    // Sprengkopf (Typ 83, aus der Datei): HP -95, ARM -80, RANGE 7 (Abfall 0.5 / R je Meter), Sofortschaden ohne
    // Teiler SPD; Faktor gegen die Tankerpanzerung 1.
    CHECK_EQ(shell, 83);
    CHECK_NEAR(a[kTanker].stats.arm, 200.0f, 0.0f);
    CHECK_NEAR(a[kTanker].stats.hp, 100.0f, 0.0f);
    DamageHit hit;
    REQUIRE(compute_hit(DamageSource::from_attr(a[shell], {}), dst,
                        {2.0f, nullptr, nullptr, nullptr, mods.value(), 1.0f / 30.0f, {}}, hit));
    CHECK_NEAR(hit.falloff, 1.0f - 0.5f / 7.0f * 2.0f, 1e-5f);
    CHECK_NEAR(hit.d_armor, -80.0f * hit.falloff, 1e-3f);
    CHECK_NEAR(hit.d_health, -95.0f * hit.falloff, 1e-3f);
    // Drei Treffer nahe am Ziel (Abstand 2) tragen die Panzerung 200 ab (3 * 68.6) und schlagen mit dem letzten durch,
    // der vierte tötet: vier Raketen genügen für den Tanker, wenn sie treffen.
    Vitals v{200.0f, 100.0f, 200.0f, 100.0f};
    for (int i = 0; i < 2; ++i) apply_hit(v, hit.d_health, hit.d_armor);
    CHECK_NEAR(v.armor, 200.0f - 2.0f * 80.0f * hit.falloff, 1e-3f);
    CHECK_NEAR(v.health, 100.0f, 1e-3f);
    apply_hit(v, hit.d_health, hit.d_armor);
    CHECK_NEAR(v.armor, 0.0f, 0.0f);
    CHECK(v.health > 0.0f && v.health < 100.0f);
    apply_hit(v, hit.d_health, hit.d_armor);
    CHECK_NEAR(v.health, 0.0f, 0.0f);
}

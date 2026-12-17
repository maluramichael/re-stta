// Schaden je Treffer gegen die Exe (fn_4a5280, 0x4a5340 bis 0x4a53c9): Ohne Sofortschaden (Flag 0x100) teilt die
// Rechnung durch SPD der Quelle, bei SPD 0 mal Bildzeit. Waffenwerte HP und ARM sind damit Schaden je Sekunde, nicht je
// Schuss.
#include "test.h"

#include "game/units/attr_table.h"
#include "game/units/damage.h"
#include "game/units/weapon_mods.h"
#include "weapon_test_support.h"

using namespace restta;
using namespace restta::game;
using namespace restta::game::units;

namespace {

constexpr TypeId kSmartRifle = 190;  // Klasse 0xa0, HP -6, ARM -6, SPD 10, kein Flag 0x100
constexpr TypeId kSpit = 78;         // Speichel des Spuckers, HP -16, ARM -16, Flag 0x100 (Sofortschaden)
constexpr TypeId kSpitbug = 24;
constexpr TypeId kSoldier = 122;

DamageHit hit_of(const AttrTable& a, const WeaponMods& mods, TypeId source, TypeId target, float frame_seconds) {
    DamageTarget dst;
    dst.type = target;
    dst.flags = a[target].flags;
    DamageHit hit;
    REQUIRE(compute_hit(DamageSource::from_attr(a[source], {}), dst, 0.0f, nullptr, nullptr, nullptr, mods,
                        frame_seconds, {}, hit));
    return hit;
}

}  // namespace

TEST("game: Original Gewehrschaden ist HP je Sekunde, Speichel trifft mit vollem HP") {
    auto [attr, mods] = load_installed_weapon_data();
    const AttrTable& a = attr.value();
    CHECK_NEAR(a[kSmartRifle].stats.hp, -6.0f, 0.0f);
    CHECK_NEAR(a[kSmartRifle].stats.spd, 10.0f, 0.0f);
    CHECK((a[kSmartRifle].flags & 0x100u) == 0u);
    CHECK((a[kSpit].flags & 0x100u) != 0u);
    const float m_rifle = mods.value().lookup(kSmartRifle, kSpitbug);
    // Ein Schuss des Gewehrs: 6 * Faktor / 10; bei 10 Schuss je Sekunde (Takt 1 / SPD) also 6 * Faktor je Sekunde.
    const DamageHit rifle = hit_of(a, mods.value(), kSmartRifle, kSpitbug, 1.0f / 30.0f);
    CHECK_NEAR(rifle.d_health, -6.0f * m_rifle / 10.0f, 1e-4f);
    CHECK_NEAR(rifle.d_armor, -6.0f * m_rifle / 10.0f, 1e-4f);
    // Speichel gegen einen Soldaten: Sofortschaden, ohne Teiler.
    const float m_spit = mods.value().lookup(kSpit, kSoldier);
    const DamageHit spit = hit_of(a, mods.value(), kSpit, kSoldier, 1.0f / 30.0f);
    CHECK_NEAR(spit.d_health, -16.0f * m_spit, 1e-4f);
}

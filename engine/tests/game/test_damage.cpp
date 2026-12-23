// Tests für game/units/damage (fn_4a5280, float_pair_step_4a5660, low_health_notify_42c760) mit erfundenen Werten.
#include "test.h"

#include "core/math.h"
#include "core/random.h"
#include "game/units/damage.h"
#include "game/units/weapon_mods.h"

#include <cmath>
#include <limits>

using namespace restta;
using namespace restta::game::units;

namespace {

// Dritter Parameter von apply_hit und Art der Einheit bei low_health.
constexpr bool kNoPartial = true;
constexpr bool kUsesHealth = true;
constexpr bool kUsesArmor = false;

constexpr float kNaN = std::numeric_limits<float>::quiet_NaN();

DamageSource weapon(float range = 10, float speed = 2, uint32_t extra = 0) {
    DamageSource s;
    s.type = 167;
    s.flags = kFlagPlayerItem | kFlagWeapon | extra;
    s.health = -8;
    s.armor = -4;
    s.range = range;
    s.speed = speed;
    s.strength = 3;
    s.position = {0, 0, 0};
    return s;
}

DamageTarget bug(uint32_t flags = kFlagArachnid) {
    DamageTarget t;
    t.type = 15;
    t.flags = flags;
    t.position = {4, 0, 0};
    return t;
}

}  // namespace

TEST("game: Schaden, Abfall auf 0.5 bei voller Reichweite wie fn_4a5280") {
    const WeaponMods mods;  // keine Zeilen und Spalten: Faktor 1
    const DamageSource src = weapon(10, 0, kFlagInstantDamage);
    DamageHit h;
    struct Case {
        float distance, falloff;
        bool clamped;
    };
    for (const Case c : {Case{0, 1, false}, Case{5, 0.75f, false}, Case{10, 0.5f, false}, Case{25, 0.5f, true}}) {
        REQUIRE(compute_hit(src, bug(), {c.distance, nullptr, nullptr, nullptr, mods, 0.1f, {}}, h));
        CHECK_EQ(h.falloff, c.falloff);
        CHECK_EQ(h.range_clamped, c.clamped);
        CHECK_EQ(h.d_health, -8.0f * c.falloff);  // Flag 0x100: nicht geteilt
        CHECK_EQ(h.d_armor, -4.0f * c.falloff);
    }
    // ORIGINAL: !(R > 0): Reichweite 0, negativ oder NaN ergibt f = 1.
    for (const float r : {0.0f, -3.0f, kNaN}) {
        REQUIRE(
            compute_hit(weapon(r, 0, kFlagInstantDamage), bug(), {50, nullptr, nullptr, nullptr, mods, 0.1f, {}}, h));
        CHECK_EQ(h.falloff, 1.0f);
        CHECK(!h.range_clamped);
    }
}

TEST("game: Schaden, SPD als Teiler, sonst Dauerschaden mit Bildzeit") {
    const WeaponMods mods;
    DamageHit h;
    REQUIRE(compute_hit(weapon(10, 2), bug(), {0, nullptr, nullptr, nullptr, mods, 0.5f, {}}, h));
    CHECK_EQ(h.d_health, -4.0f);
    CHECK_EQ(h.d_armor, -2.0f);
    REQUIRE(compute_hit(weapon(10, 0), bug(), {0, nullptr, nullptr, nullptr, mods, 0.25f, {}}, h));
    CHECK_EQ(h.d_health, -2.0f);
    CHECK_EQ(h.d_armor, -1.0f);
    REQUIRE(compute_hit(weapon(10, -1), bug(), {0, nullptr, nullptr, nullptr, mods, 0.25f, {}}, h));
    CHECK_EQ(h.d_health, -2.0f);  // SPD <= 0 ist Dauerschaden
}

TEST("game: Schaden, Faktor aus st_weaponmods, -1 ergibt 1") {
    WeaponMods mods;
    mods.factor[3][7] = 2.5f;
    mods.source_row[167] = 3;
    mods.target_col[15] = 7;
    DamageHit h;
    REQUIRE(compute_hit(weapon(10, 0, kFlagInstantDamage), bug(), {0, nullptr, nullptr, nullptr, mods, 0, {}}, h));
    CHECK_EQ(h.d_health, -20.0f);
    CHECK_EQ(h.d_armor, -10.0f);
    mods.target_col[15] = -1;
    REQUIRE(compute_hit(weapon(10, 0, kFlagInstantDamage), bug(), {0, nullptr, nullptr, nullptr, mods, 0, {}}, h));
    CHECK_EQ(h.d_health, -8.0f);
}

TEST("game: Schaden, Quelle und Ziel, Unverwundbarkeit, Effektbits") {
    const WeaponMods mods;
    DamageHit h;
    DamageSource not_weapon = weapon();
    not_weapon.flags = kFlagPlayerItem;
    CHECK(!compute_hit(not_weapon, bug(), {0, nullptr, nullptr, nullptr, mods, 0, {}}, h));  // Logzeile 0x56bc90
    DamageSource projectile = weapon();
    projectile.flags = kFlagProjectile;
    CHECK(compute_hit(projectile, bug(), {0, nullptr, nullptr, nullptr, mods, 0, {}}, h));
    CHECK(!compute_hit(weapon(), bug(kFlagProjectile), {0, nullptr, nullptr, nullptr, mods, 0, {}}, h));
    // Unverwundbar: Treffer wird gemeldet, aber nicht angewandt.
    REQUIRE(compute_hit(weapon(), bug(kFlagArachnid), {0, nullptr, nullptr, nullptr, mods, 0, {false, true}}, h));
    CHECK(!h.apply);
    REQUIRE(compute_hit(weapon(), bug(kFlagArachnid), {0, nullptr, nullptr, nullptr, mods, 0, {true, false}}, h));
    CHECK(h.apply);
    REQUIRE(compute_hit(weapon(), bug(kFlagTerran), {0, nullptr, nullptr, nullptr, mods, 0, {true, false}}, h));
    CHECK(!h.apply);
    // Nur gemeinsame Bits zählen.
    const uint32_t fx = kFlagFx800 | kFlagFx2000 | kFlagMark400;
    REQUIRE(compute_hit(weapon(10, 2, fx), bug(kFlagArachnid | kFlagFx2000 | kFlagFx1000 | kFlagMark400),
                        {0, nullptr, nullptr, nullptr, mods, 0, {}}, h));
    CHECK_EQ(h.fx_bits, static_cast<uint32_t>(kFlagFx2000));
    CHECK(h.mark400);
    CHECK_EQ(h.source_type, TypeId{167});
    CHECK_EQ(h.source_flags, weapon(10, 2, fx).flags);
}

TEST("game: Schaden, Ort, Richtung, Normale und Rückstoß") {
    const WeaponMods mods;
    DamageHit h;
    // Vorgaben: Ort = Ziel, Richtung = normiert (Ziel - Quelle), Normale (0, 0, 1); Rückstoß = f * STR * Richtung.
    REQUIRE(compute_hit(weapon(10, 2), bug(), {5, nullptr, nullptr, nullptr, mods, 0, {}}, h));
    CHECK(h.at == (vec3{4, 0, 0}));
    CHECK(h.dir == (vec3{1, 0, 0}));
    CHECK(h.normal == (vec3{0, 0, 1}));
    CHECK_NEAR(h.push.x, 0.75 * 3, 1e-6);
    // Angaben werden übernommen, die Richtung dann nicht normiert.
    const vec3 at{1, 2, 3}, dir{0, 2, 0}, n{1, 0, 0};
    REQUIRE(compute_hit(weapon(10, 2), bug(), {0, &at, &dir, &n, mods, 0, {}}, h));
    CHECK(h.at == at);
    CHECK(h.dir == dir);
    CHECK(h.normal == n);
    CHECK(h.push == (vec3{0, 6, 0}));
    // Ort gleich Quelle: Länge 0, Richtung bleibt (0, 0, 0) wie vec3_normalize_53ca50.
    DamageTarget same = bug();
    same.position = {0, 0, 0};
    REQUIRE(compute_hit(weapon(10, 2), same, {0, nullptr, nullptr, nullptr, mods, 0, {}}, h));
    CHECK(h.dir == (vec3{0, 0, 0}));
    CHECK(h.push == (vec3{0, 0, 0}));
}

TEST("game: Panzerung und Gesundheit wie float_pair_step_4a5660") {
    // Panzerung 0: alles auf die Gesundheit.
    Vitals v{0, 10, 0, 0};
    apply_hit(v, -3, -5);
    CHECK_EQ(v.health, 7.0f);
    CHECK_EQ(v.armor, 0.0f);
    // Panzerung reicht: Gesundheit bleibt.
    v = {10, 10, 0, 0};
    apply_hit(v, -3, -4);
    CHECK_EQ(v.armor, 6.0f);
    CHECK_EQ(v.health, 10.0f);
    // Panzerung bricht: voller Schaden auf die Gesundheit.
    v = {2, 10, 0, 0};
    apply_hit(v, -3, -4);
    CHECK_EQ(v.armor, 0.0f);
    CHECK_EQ(v.health, 7.0f);
    // dARM = 0 oder NaN: nichts, auch kein Klemmen.
    v = {2, -1, 0, 0};
    apply_hit(v, -3, 0);
    CHECK_EQ(v.health, -1.0f);
    apply_hit(v, -3, kNaN);
    CHECK_EQ(v.health, -1.0f);
    CHECK_EQ(v.armor, 2.0f);
    // Klemmen auf 0.
    v = {0, 2, 0, 0};
    apply_hit(v, -5, -1);
    CHECK_EQ(v.health, 0.0f);
    // ORIGINAL: Panzerung wächst (dARM > 0): t = -P / dARM ist negativ, Gesundheit ändert sich um t * dHP.
    v = {2, 10, 0, 0};
    apply_hit(v, -4, 1);  // t = -2
    CHECK_EQ(v.armor, 3.0f);
    CHECK_EQ(v.health, 18.0f);
    v = {2, 10, 0, 0};
    apply_hit(v, -4, 1, kNoPartial);  // dritter Parameter des Originals ungleich 0: ohne Anteil
    CHECK_EQ(v.health, 10.0f);
    // ORIGINAL: NaN-Panzerung gilt als !(P > 0), NaN-Gesundheit wird 0.
    v = {kNaN, 5, 0, 0};
    apply_hit(v, -1, -1);
    CHECK_EQ(v.health, 4.0f);
    CHECK_EQ(v.armor, 0.0f);
    v = {0, kNaN, 0, 0};
    apply_hit(v, -1, -1);
    CHECK_EQ(v.health, 0.0f);
}

TEST("game: wenig Leben ab 0.2 wie low_health_notify_42c760 (NaN zählt)") {
    CHECK(!low_health(Vitals{2, 0, 10, 0}, kUsesArmor));  // 0.2 ist nicht wenig
    CHECK(low_health(Vitals{1.9f, 0, 10, 0}, kUsesArmor));
    CHECK(!low_health(Vitals{0, 5, 0, 10}, kUsesHealth));
    CHECK(low_health(Vitals{0, 1, 10, 10}, kUsesHealth));
    CHECK(low_health(Vitals{0, 0, 0, 0}, kUsesArmor));   // ORIGINAL: 0 / 0 = NaN meldet sofort
    CHECK(!low_health(Vitals{1, 0, 0, 0}, kUsesArmor));  // 1 / 0 = unendlich
    CHECK(low_health_uses_health(96));
    CHECK(low_health_uses_health(123));
    CHECK(low_health_uses_health(213));
    CHECK(!low_health_uses_health(98));
    CHECK(!low_health_uses_health(15));
    CHECK(!low_health_uses_health(129));
}

TEST("game: Meldungen nach einem Treffer, einmal wenig Leben, 10 Prozent Schmerz") {
    MsvcRand rng(1);
    bool reported = false;
    // Erste Unterschreitung: 8 ohne Zufall.
    CHECK_EQ(low_health_step(reported, {Vitals{1, 0, 10, 0}, 98, -5}, rng), kNotifyLowHealth);
    CHECK(reported);
    CHECK_EQ(rng.state(), 1u);
    // Danach Schmerz mit rand() % 100 < 10; ohne negativen Schaden kein rand().
    CHECK_EQ(low_health_step(reported, {Vitals{1, 0, 10, 0}, 98, 0}, rng), 0u);
    CHECK_EQ(rng.state(), 1u);
    MsvcRand ref(1);
    int pain = 0;
    for (int i = 0; i < 1000; ++i) {
        const bool want = ref.next() % 100 < 10;
        const uint32_t got = low_health_step(reported, {Vitals{1, 0, 10, 0}, 98, -1}, rng);
        CHECK_EQ(got, want ? kNotifyPain : 0u);
        pain += got ? 1 : 0;
    }
    CHECK(pain > 50 && pain < 150);
    // NaN-Schaden zählt als negativ (!(d >= 0)).
    MsvcRand r2(1);
    low_health_step(reported, {Vitals{}, 98, kNaN}, r2);
    CHECK(r2.state() != 1u);
}

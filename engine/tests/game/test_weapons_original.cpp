// Gefecht am Original ausgerichtet (Paket w10-gefecht-original): Schaden mit Panzerung (fn_4a5280,
// float_pair_step_4a5660), Angriffstakt der Bugs (approach_target_435c10 und die Animationsereignisse), Niederschlag
// (0x413930 Nachricht 0x219), Zucken der Bugs (msg_335_handle_43db70), Sicht gegen die Modelle (fn_4a6340), Anhalten
// (dispatch_by_mode64_429e90) und Magazine (mode_value_42e260). Zahlen aus st_db_attr.txt der Installation.
#include "test.h"

#include "core/files.h"
#include "game/events.h"
#include "game/pop_signals.h"
#include "game/projectiles.h"
#include "game/units/attr_table.h"
#include "game/units/damage.h"
#include "game/units/hit_volume.h"
#include "game/units/type_catalog.h"
#include "game/units/weapon_mods.h"
#include "game/weapon_table.h"
#include "game/weapons.h"
#include "weapon_test_support.h"

#include <cmath>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

using namespace restta;
using namespace restta::game;
using namespace restta::game::units;

namespace {

constexpr TypeId kSoldier = 122;
constexpr TypeId kRifle = 190;
constexpr TypeId kBullets = 7;
constexpr TypeId kWarrior = 26;
constexpr TypeId kWarriorClaw = 148;
constexpr TypeId kRoyalClaw = 147;
constexpr TypeId kHopper = 19;
constexpr TypeId kHopperClaw = 145;
constexpr TypeId kRhinoClaw = 146;
constexpr TypeId kSpitter = 17;
constexpr TypeId kSpitWeapon = 155;
constexpr TypeId kSpit = 78;
constexpr TypeId kBughole = 34;
constexpr float kBodyRadius = 1.1f;  // Hüllkreis eines Soldaten (SIZE 1,1 aus st_db_attr)

// Werte einer Klaue.
struct ClawStats {
    float hp = 0.0f;
    float arm = 0.0f;
    float range = 0.0f;
    float spd = 0.0f;
    uint32_t flags = 0;
};

void claw(AttrTable& t, TypeId id, const ClawStats& stats) {
    AttrRecord& c = attr_row(t, id);
    c.flags = stats.flags;
    c.stats.hp = stats.hp;
    c.stats.arm = stats.arm;
    c.stats.range = stats.range;
    c.stats.spd = stats.spd;
    c.stats.size = 1.2f;
    c.stats.ammo = -1;
}

// Werte und Typflags wie st_db_attr.txt (nur die Bits, die hier wirken: 0x8 Waffe, 0x80 Geschoss, 0x100 sofort,
// 0x200 wirft um, 0x400 stößt zurück).
AttrTable make_attr() {
    AttrTable t;
    AttrRecord& mi = attr_row(t, kSoldier);
    mi.stats.acc = 100;
    mi.stats.range = 80;
    mi.stats.size = 1.1f;
    mi.stats.hp = 50;
    mi.flags = kFlagTerran | 0x200 | kFlagMark400;
    AttrRecord& sr = attr_row(t, kRifle);
    sr.flags = kFlagPlayerItem | kFlagWeapon | 0x200;
    sr.stats.hp = -6;
    sr.stats.arm = -6;
    sr.stats.range = 30;
    sr.stats.spd = 10;
    sr.stats.ammo = -1;
    sr.links = {kBullets};
    AttrRecord& bullets = attr_row(t, kBullets);
    bullets.flags = kFlagAmmo;
    bullets.stats.ammo = 150;
    for (const TypeId bug : {kWarrior, kHopper, kSpitter}) {
        AttrRecord& r = attr_row(t, bug);
        r.flags = kFlagArachnid | 0x200 | kFlagMark400;
        r.stats.hp = 40;
        r.stats.size = 1.4f;
    }
    t.rows[kWarrior].links = {kWarriorClaw};
    t.rows[kHopper].links = {kHopperClaw};
    t.rows[kSpitter].links = {kSpitWeapon};
    claw(t, kWarriorClaw, {-8, -8, 2, 0.5f, kFlagWeapon | 0x200});
    claw(t, kRoyalClaw, {-20, -20, 3, 1, kFlagWeapon | 0x200});
    claw(t, kHopperClaw, {-35, -10, 2, 2, kFlagWeapon | kFlagInstantDamage | 0x200});
    claw(t, kRhinoClaw, {-30, -30, 2.5f, 5, kFlagWeapon | 0x200 | kFlagMark400});
    claw(t, kSpitWeapon, {0, 0, 30, 0, kFlagWeapon | kFlagInstantDamage | 0x200});
    AttrRecord& spit = attr_row(t, kSpit);
    spit.flags = kFlagProjectile | kFlagInstantDamage | 0x200;
    spit.stats.hp = -16;
    spit.stats.arm = -16;
    spit.stats.range = 4;
    attr_row(t, kBughole).stats.hp = 150;
    return t;
}

// Körper mit einer Wand quer zur Blickrichtung des Modells: 1 m nach jeder Seite, 2 m hoch.
class WallBodies final : public UnitBodies {
public:
    WallBodies() {
        mesh_.triangles = {{{-1, 0, 0}, {1, 0, 0}, {1, 0, 2}}, {{-1, 0, 0}, {1, 0, 2}, {-1, 0, 2}}};
        mesh_.lo = {-1, 0, 0};
        mesh_.hi = {1, 0, 2};
    }
    const HitMesh* mesh(const Unit&) override {
        ++lookups_;
        return &mesh_;
    }
    float reach(const Unit&) override { return 1.0f; }
    int lookups() const { return lookups_; }
    std::optional<float> clip_seconds(const Unit&, std::string_view clip) override {
        if (clip == "H1_bodyhitF") return 0.5f;
        return std::nullopt;
    }

private:
    HitMesh mesh_;
    int lookups_ = 0;
};

struct Fight {
    AttrTable attr;
    WeaponMods mods;
    TypeCatalog catalog{type_table()};
    MsvcRand rng{1};
    std::optional<float> wall_x;  // senkrechte Wand der Welt bei x
    ProjectileSystem proj;
    WeaponSystem weapons;
    UnitList units;
    EventQueue events;
    FrameClock clock;
    uint64_t tick = 0;

    explicit Fight(AttrTable a = make_attr(), WeaponMods m = {})
        : attr(std::move(a)),
          mods(std::move(m)),
          proj(attr, mods),
          weapons({catalog, attr, mods, rng, proj}, [this](vec3 from, vec3 to) -> std::optional<float> {
              if (!wall_x || (from.x - *wall_x) * (to.x - *wall_x) > 0.0f) return std::nullopt;
              return length(to - from) * (*wall_x - from.x) / (to.x - from.x);
          }) {}

    UnitId add(const UnitSpec& spec) { return units.add(make_unit(spec)); }
    UnitId soldier(vec3 pos, float health = 50.0f) {
        const UnitId id = add({kSoldier, UnitKind::Soldier, Side::Human, pos, health, kBodyRadius});
        const TypeId list[] = {kRifle};
        weapons.equip(*units.find(id), list);
        return id;
    }
    // Bug mit Blick nach -x (zum Soldaten links von ihm), von der KI unbewegt.
    UnitId bug(TypeId type, vec3 pos, float health = 40.0f) {
        const UnitId id = add({type, UnitKind::Bug, Side::Computer, pos, health, 1.4f});
        weapons.equip(*units.find(id));
        at(id).yaw = 3.14159265f;
        return id;
    }
    Unit& at(UnitId id) { return *units.find(id); }
    // Ein Treffer der Waffe weapon von by, ohne Geschoss und Takt.
    void hit(UnitId by, TypeId weapon, UnitId target) {
        proj.apply_damage(units, events, weapon, by, at(by).position, at(target), 0.0f, at(target).position, {1, 0, 0},
                          1.0f / 30.0f, tick);
    }
    void step(int n = 1) {
        for (int i = 0; i < n; ++i) {
            ++tick;
            events.begin_tick(tick);
            clock.begin_tick(static_cast<double>(tick) / 30.0);
            proj.tick(units, events, clock.time(), tick);
            weapons.tick(units, events, clock.time(), tick);
        }
    }
    // Ticks, bis die Bedingung nicht mehr gilt (höchstens 300).
    template <class F>
    int ticks_while(F&& cond) {
        int n = 0;
        while (n < 300 && cond()) {
            step();
            ++n;
        }
        return n;
    }
};

}  // namespace

// (1) Schaden mit Panzerung

TEST("game: Original Panzerung trägt die Treffer, bis sie aufgebraucht ist") {
    Fight f;
    const UnitId s = f.soldier({0, 0, 0});
    // Panzerung aus dem Werteblock des Soldaten (Nachricht 0x233), sonst ARM der Attributzeile.
    f.proj.set_combat_values([&](const Unit& u) -> std::optional<CombatValues> {
        if (u.id != s) return std::nullopt;
        return CombatValues{100.0f, 80.0f, 40.0f, 1.1f};
    });
    const UnitId b = f.bug(kWarrior, {4, 0, 0});
    // Klaue des Kriegers: ohne Typflag 0x100 und SPD 0,5 je Treffer HP und ARM -8 / 0,5 = -16 (0x4a5280).
    f.hit(b, kWarriorClaw, s);
    CHECK_NEAR(f.at(s).health, 50.0f, 0.0f);
    CHECK_NEAR(f.proj.vitals(f.at(s)).armor, 24.0f, 1e-4f);
    f.hit(b, kWarriorClaw, s);
    CHECK_NEAR(f.at(s).health, 50.0f, 0.0f);
    CHECK_NEAR(f.proj.vitals(f.at(s)).armor, 8.0f, 1e-4f);
    // float_pair_step_4a5660: Bricht die Panzerung, geht der ganze Gesundheitsschaden durch.
    f.hit(b, kWarriorClaw, s);
    CHECK_NEAR(f.proj.vitals(f.at(s)).armor, 0.0f, 0.0f);
    CHECK_NEAR(f.at(s).health, 34.0f, 1e-4f);
    // Klaue des Hoppers mit 0x100: Werte ungeteilt.
    f.hit(b, kHopperClaw, s);
    CHECK(!f.at(s).alive());
}

TEST("game: Original Schaden mit den Werten der Installation") {
    auto [attr, mods] = load_installed_weapon_data();
    const AttrTable& a = attr.value();
    // Die Typflags, an denen Niederschlag, Rückstoß und die Teilung durch SPD hängen.
    CHECK((a[kWarriorClaw].flags & (kFlagKnockdown | kFlagNoKnockdown | kFlagInstantDamage)) == kFlagKnockdown);
    CHECK((a[kHopperClaw].flags & kFlagInstantDamage) != 0);
    CHECK((a[kHopperClaw].flags & kFlagKnockdown) != 0);
    CHECK((a[kRhinoClaw].flags & kFlagMark400) != 0);
    CHECK((a[kSoldier].flags & kFlagMark400) != 0);
    CHECK((a[kSpit].flags & (kFlagProjectile | kFlagInstantDamage | kFlagKnockdown)) ==
          (kFlagProjectile | kFlagInstantDamage | kFlagKnockdown));
    // Gesundheitsschaden je Treffer gegen den Soldaten, mit dem Faktor aus ST_WeaponMods.
    struct Case {
        TypeId weapon;
        float health;
        float armor;
    };
    const Case cases[] = {{kWarriorClaw, -16.0f, -16.0f},
                          {kRoyalClaw, -20.0f, -20.0f},
                          {kHopperClaw, -35.0f, -10.0f},
                          {kSpit, -16.0f, -16.0f}};
    for (const Case& c : cases) {
        const float m = mods.value().lookup(c.weapon, kSoldier);
        DamageHit hit;
        DamageTarget dst;
        dst.type = kSoldier;
        dst.flags = a[kSoldier].flags;
        REQUIRE(compute_hit(DamageSource::from_attr(a[c.weapon], {}), dst,
                            {0.0f, nullptr, nullptr, nullptr, mods.value(), 1.0f / 30.0f, {}}, hit));
        CHECK_NEAR(hit.d_health, m * c.health, 1e-4f);
        CHECK_NEAR(hit.d_armor, m * c.armor, 1e-4f);
    }
    // Die Waffenwerte der Bugs kommen aus der Datei: Krieger 26 -> Klaue 148, Spucker 17 -> 155, Reichweite 30.
    CHECK_NEAR(a[kSpitWeapon].stats.range, 30.0f, 0.0f);
    CHECK_NEAR(a[kSpit].stats.range, 4.0f, 0.0f);
}

// (2) Angriffstakt

TEST("game: Original Angriffstakt der Bugs aus den Animationen") {
    // Länge in 1/4800 s und Bild des Ereignisses 0x21b je Klasse (game/weapon_table.cpp).
    const BugTiming* warrior = bug_timing(kWarriorClaw);
    REQUIRE(warrior != nullptr);
    CHECK_NEAR(swing_seconds(*warrior, 0.5f), 2.0f, 0.0f);  // 1 / SPD (0x44bc94)
    CHECK_NEAR(warrior->pause_seconds, 0.8f, 1e-6f);        // "attackpause" 3840
    const BugTiming* rhino = bug_timing(kRhinoClaw);
    REQUIRE(rhino != nullptr);
    CHECK_NEAR(swing_seconds(*rhino, 5.0f), 6240.0f / 4800.0f, 1e-6f);
    CHECK_NEAR(rhino->hit_fraction, 25.0f / 39.0f, 1e-6f);
    const BugTiming* spitter = bug_timing(kSpitWeapon);
    REQUIRE(spitter != nullptr);
    CHECK_NEAR(swing_seconds(*spitter, 0.0f), 4160.0f / 4800.0f / 1.3f, 1e-6f);
    CHECK_NEAR(spitter->hit_fraction, 14.0f / 26.0f, 1e-6f);
    const BugTiming* plasma = bug_timing(153);
    REQUIRE(plasma != nullptr);
    CHECK_NEAR(swing_seconds(*plasma, 5.0f), 49280.0f / 4800.0f, 1e-5f);
    CHECK(bug_timing(kRifle) == nullptr);
    for (const BugTiming& t : bug_timing_table()) {
        CHECK(t.hit_fraction >= 0.0f);
        CHECK(t.hit_fraction < 1.0f);
        CHECK(t.hits >= 1);
    }
}

TEST("game: Original Königskrieger schlägt alle 1,8 s, der fliegende Hopper nur auf Meldung der AI") {
    {
        Fight f;
        const UnitId s = f.soldier({0, 0, 0}, 500.0f);
        f.attr.rows[kWarrior].links = {kRoyalClaw};
        const UnitId b = f.bug(kWarrior, {4, 0, 0});
        f.at(b).target = s;
        f.step(1);
        CHECK_NEAR(f.weapons.runtime(b, 0)->interval, 1.0f + 0.8f, 1e-5f);
        f.step(180);  // 6 s: Treffer nach 0,33, 2,13, 3,93 und 5,73 s
        CHECK_EQ(f.weapons.counters().melee, 4u);
    }
    // In der Luft schlägt der Hopper nicht nach eigenem Takt: der Flug meldet den Treffer (0x21b, bug-flight.md).
    Fight f;
    const UnitId s = f.soldier({0, 0, 0}, 500.0f);
    const UnitId h = f.bug(kHopper, {4, 0, 0});
    f.at(h).target = s;
    f.at(h).airborne = true;
    f.step(60);
    CHECK_EQ(f.weapons.counters().melee, 0u);
    f.at(h).strike = s;
    f.step(1);
    CHECK_EQ(f.weapons.counters().melee, 1u);
    CHECK_NEAR(f.at(s).health, 465.0f, 1e-3f);
}

TEST("game: Original Spucker spuckt im Bogen mit Vorhalt und trifft alles im Umkreis") {
    // circle_solve_out3_4a5df0: waagerecht 13 m/s zum stehenden Ziel, Steigen dz / t + 4,9 t; gefallen wird mit 9.
    const vec3 v = spit_velocity({0, 0, 1}, {26, 0, 1}, {});
    CHECK_NEAR(v.x, 13.0f, 1e-4f);
    CHECK_NEAR(v.z, 9.8f, 1e-4f);
    // Ein Ziel, das quer läuft, wird dort getroffen, wo es dann ist.
    const vec3 lead = spit_velocity({0, 0, 0}, {12, 0, 0}, {0, 5, 0});
    CHECK_NEAR(std::sqrt(lead.x * lead.x + lead.y * lead.y), 13.0f, 1e-3f);
    CHECK_NEAR(lead.y, 5.0f, 1e-3f);

    Fight f;
    const UnitId s = f.soldier({0, 0, 0}, 100.0f);
    const UnitId mate = f.soldier({0, 3, 0}, 100.0f);
    const UnitId far_id = f.soldier({0, 9, 0}, 100.0f);
    const UnitId b = f.bug(kSpitter, {20, 0, 0});
    f.at(b).target = s;
    const TypeId none[] = {kNoType};
    for (const UnitId id : {s, mate, far_id}) f.weapons.equip(f.at(id), none);  // sie schießen nicht zurück
    f.step(12);                                                                 // Ereignis nach 0,36 s
    REQUIRE(f.proj.projectiles().size() == 1u);
    CHECK(f.proj.projectiles()[0].flight == ProjectileFlight::Spit);
    CHECK_EQ(f.proj.projectiles()[0].type, kSpit);
    f.step(60);
    CHECK(f.at(s).health < 100.0f);
    CHECK(f.at(mate).health < 100.0f);  // 3 m neben dem Aufschlag, RANGE 4
    CHECK_NEAR(f.at(far_id).health, 100.0f, 0.0f);
}

TEST("game: Original Spucker springt zwischen zwei Spucken seitwärts") {
    // Angriff 4160 / 4800 / 1,3 = 0,667 s, danach mindestens ein Sprung je Seite (2560 / 4800 / 1,3 = 0,41 s), im
    // Mittel drei je Seite (rand() % 3 == 1 am Ende jedes Sprungs): Takt im Mittel 3,1 s.
    Fight f;
    const UnitId s = f.soldier({0, 0, 0}, 100000.0f);
    const UnitId b = f.bug(kSpitter, {20, 0, 0});
    f.at(b).target = s;
    const TypeId none[] = {kNoType};
    f.weapons.equip(f.at(s), none);
    f.attr.rows[kSpit].flags = kFlagProjectile | kFlagInstantDamage;  // ohne Niederschlag
    f.step(1);
    const float cycle = f.weapons.runtime(b, 0)->interval;
    const float hop = 2560.0f / 4800.0f / 1.3f;
    CHECK(cycle >= 4160.0f / 4800.0f / 1.3f + 2.0f * hop - 1e-4f);
    const float hops = (cycle - 4160.0f / 4800.0f / 1.3f) / hop;
    CHECK_NEAR(hops, std::round(hops), 1e-3f);
    f.step(30 * 120);
    CHECK(f.at(b).weapons[0].shots >= 28u);  // 120 s / 3,1 s = 39
    CHECK(f.at(b).weapons[0].shots <= 52u);
}

// (3) Niederschlag und Zucken

TEST("game: Original ein Klauentreffer wirft den Soldaten um, bis die Animation endet") {
    Fight f;
    const UnitId s = f.soldier({0, 0, 0}, 200.0f);
    const UnitId b = f.bug(kWarrior, {20, 0, 0}, 1000.0f);
    f.step(2);
    CHECK(f.at(s).weapons[0].shots > 0u);
    f.hit(b, kWarriorClaw, s);
    f.step(1);
    CHECK(f.weapons.down(s));
    CHECK(f.weapons.halted(s));
    CHECK(f.at(s).anim == UnitAnim::Hit);
    const uint32_t shots = f.at(s).weapons[0].shots;
    // Weiterer Schaden gilt, wirft aber nicht neu um.
    f.step(10);
    f.hit(b, kWarriorClaw, s);
    CHECK_NEAR(f.at(s).health, 168.0f, 1e-4f);
    // "H1_bodyhitF" 5280 / 4800 = 1,1 s = 33 Ticks ab dem Treffer.
    uint32_t lying = shots;
    const int rest = f.ticks_while([&] {
        if (f.weapons.down(s)) lying = f.at(s).weapons[0].shots;
        return f.weapons.down(s);
    });
    CHECK(rest >= 21);
    CHECK(rest <= 23);
    CHECK_EQ(lying, shots);  // liegend kein Schuss
    f.step(2);
    CHECK(f.at(s).weapons[0].shots > shots);
    CHECK_EQ(f.weapons.counters().knockdowns, 1u);
}

TEST("game: Original schwere Treffer, Quellen ohne Niederschlag") {
    Fight f;
    const UnitId s = f.soldier({0, 0, 0}, 1000.0f);
    const UnitId b = f.bug(kWarrior, {20, 0, 0});
    // Ohne Typflag 0x200 oder mit 0x800 fällt niemand.
    f.attr.rows[kWarriorClaw].flags = kFlagWeapon;
    f.hit(b, kWarriorClaw, s);
    f.step(1);
    CHECK(!f.weapons.down(s));
    f.attr.rows[kWarriorClaw].flags = kFlagWeapon | kFlagKnockdown | kFlagNoKnockdown;
    f.hit(b, kWarriorClaw, s);
    f.step(1);
    CHECK(!f.weapons.down(s));
    // Mehr als 50 Gesundheitsschaden (0x55c3a4): "knockedover" 10880 / 4800 = 2,27 s.
    f.attr.rows[kHopperClaw].stats.hp = -60;
    f.hit(b, kHopperClaw, s);
    f.step(1);
    REQUIRE(f.weapons.down(s));
    const int ticks = f.ticks_while([&] { return f.weapons.down(s); });
    CHECK(ticks >= 66);
    CHECK(ticks <= 68);
    // Mit Modellen gilt die Länge der Animation des Modells.
    f.weapons.set_bodies(std::make_shared<WallBodies>());
    f.attr.rows[kHopperClaw].stats.hp = -35;
    f.hit(b, kHopperClaw, s);
    f.step(1);
    const int model = f.ticks_while([&] { return f.weapons.down(s); });
    CHECK(model >= 13);
    CHECK(model <= 15);  // 0,5 s
}

TEST("game: Original Bugs zucken ab 10 Schaden je 200 ms, Rückstoßquellen sofort") {
    Fight f;
    const UnitId s = f.soldier({0, 0, 0}, 500.0f);
    const UnitId b = f.bug(kWarrior, {4, 0, 0}, 1000.0f);
    const TypeId none[] = {kNoType};
    f.weapons.equip(f.at(s), none);
    f.at(b).target = s;
    f.step(60);  // mehr als 1,5 s seit der letzten Reaktion
    CHECK_EQ(f.weapons.counters().flinches, 0u);
    // Ein Gewehr macht 6 / SPD 10 = 0,6 je Treffer: auch jeden Tick einer erreicht keine 10 je Fenster.
    for (int i = 0; i < 20; ++i) {
        f.hit(s, kRifle, b);
        f.step(1);
    }
    CHECK_EQ(f.weapons.counters().flinches, 0u);
    // 16 je Treffer: Mit dem ersten Treffer nach einem vollen Fenster zuckt er ("wounded" 2080 / 4800 s = 13 Ticks).
    int hits = 0;
    while (hits < 20 && f.weapons.counters().flinches == 0) {
        f.hit(s, kWarriorClaw, b);
        f.step(1);
        ++hits;
    }
    CHECK_EQ(f.weapons.counters().flinches, 1u);
    CHECK(hits >= 2);
    CHECK(hits <= 8);
    CHECK(f.weapons.halted(b));
    const int ticks = f.ticks_while([&] { return f.at(b).anim == UnitAnim::Hit; });
    CHECK(ticks >= 11);
    CHECK(ticks <= 14);
    // Quelle und Ziel mit 0x400: sofort zurückgestoßen ("knockedback" 2720 / 4800 / 0,6 s), der Angriff bricht ab.
    f.step(90);
    f.ticks_while([&] { return !f.weapons.halted(b); });  // mitten in einem neuen Angriff
    const uint32_t melee = static_cast<uint32_t>(f.weapons.counters().melee);
    f.hit(s, kRhinoClaw, b);
    f.step(1);
    CHECK_EQ(f.weapons.counters().flinches, 2u);
    f.step(20);
    CHECK_EQ(f.weapons.counters().melee, melee);
}

// (4) Sicht

TEST("game: sight check looks up no mesh for units away from the line") {
    Fight f;
    const UnitId s = f.soldier({0, 0, 0});
    const UnitId b = f.bug(kWarrior, {20, 0, 0}, 1000.0f);
    const UnitId mate = f.add({kSoldier, UnitKind::Soldier, Side::Human, {5, 5, 0}, 50.0f, kBodyRadius});
    const auto bodies = std::make_shared<WallBodies>();
    f.weapons.set_bodies(bodies);
    f.at(mate).yaw = 0.0f;  // the wall lies along world y, across the line
    const WeaponSystem::Sightline line{{0, 0, 1}, {20, 0, 1}, s, b};
    CHECK(!f.weapons.sight_blocked(f.units, line));
    CHECK_EQ(bodies->lookups(), 0);
    f.at(mate).position = {5, 0.9f, 0};
    CHECK(f.weapons.sight_blocked(f.units, line));
    CHECK_EQ(bodies->lookups(), 1);
}

TEST("game: Original Sicht gegen die Dreiecke der Modelle") {
    Fight f;
    const UnitId s = f.soldier({0, 0, 0});
    const UnitId b = f.bug(kWarrior, {20, 0, 0}, 1000.0f);
    const UnitId mate = f.add({kSoldier, UnitKind::Soldier, Side::Human, {5, 0.6f, 0}, 50.0f, kBodyRadius});
    // Ersatz ohne Modelle: Rumpfzylinder 0,3 m, bei 0,6 m Abstand zur Linie frei.
    f.step(3);
    CHECK(f.at(s).weapons[0].shots > 0u);
    // Mit Modellen zählen die Dreiecke: Die Wand des Kameraden (1 m nach jeder Seite, quer zu seinem Blick) verdeckt.
    f.weapons.set_bodies(std::make_shared<WallBodies>());
    f.at(mate).yaw = 0.0f;  // Modellachse x zeigt nach Welt y
    const uint32_t before = f.at(s).weapons[0].shots;
    f.step(10);
    CHECK_EQ(f.at(s).weapons[0].shots, before);
    CHECK((f.weapons.runtime(s, 0)->last_check & FireNoSight) != 0);
    // Gedreht liegt dieselbe Wand längs zur Linie und lässt vorbei.
    f.at(mate).yaw = 1.5707963f;
    f.step(3);
    CHECK(f.at(s).weapons[0].shots > before);
    CHECK(f.at(b).health < 1000.0f);
}

// Engineer and medic carry no weapon: the knockdown has to run out for them as well (RST-5645).
TEST("game: a knocked down soldier without a weapon gets up again") {
    Fight f;
    const UnitId s = f.add({kSoldier, UnitKind::Soldier, Side::Human, {0, 0, 0}, 500.0f, kBodyRadius});
    const UnitId b = f.bug(kWarrior, {10, 0, 0}, 1000.0f);
    f.at(b).flags |= UnitScripted;
    f.hit(b, kWarriorClaw, s);
    f.step(1);
    REQUIRE(f.weapons.down(s));
    f.ticks_while([&] { return f.weapons.down(s); });
    CHECK(!f.weapons.down(s));
    CHECK(!f.weapons.halted(s));
    CHECK(f.at(s).anim != UnitAnim::Hit);
}

// (5) und (6) Anhalten

TEST("game: Original Anhalten nur mit freier Sicht, ein neuer Befehl hebt es auf") {
    Fight f;
    const UnitId s = f.soldier({0, 0, 0}, 500.0f);
    const UnitId b = f.bug(kWarrior, {10, 0, 0}, 1000.0f);
    f.at(s).behaviour = Behaviour::Normal;
    f.at(s).order.kind = OrderKind::Move;
    f.at(s).order.point = {-100, 0, 0};
    f.at(s).order.serial = 1;
    f.step(1);
    // Hinter einer Wand getroffen: Er läuft weiter.
    f.wall_x = 5.0f;
    f.attr.rows[kWarriorClaw].flags = kFlagWeapon;  // ohne Niederschlag
    f.hit(b, kWarriorClaw, s);
    f.step(2);
    CHECK(!f.weapons.halted(s));
    CHECK(f.at(s).state != UnitState::Attacking);
    // Mit Sicht bleibt er stehen und schießt.
    f.wall_x.reset();
    f.step(2);
    CHECK(f.weapons.halted(s));
    CHECK(f.at(s).state == UnitState::Attacking);
    // Neuer Befehl (OrderIssued mit neuer Seriennummer, im Original Nachricht 0x266: +0x6c = 0): Er lässt sich
    // abziehen.
    f.at(s).order.serial = 2;
    f.step(1);
    CHECK(!f.weapons.halted(s));
    f.step(10);
    CHECK(!f.weapons.halted(s));
    // Erst ein neuer Treffer hält ihn wieder an.
    f.hit(b, kWarriorClaw, s);
    f.step(1);
    CHECK(f.weapons.halted(s));
}

TEST("game: Original Strukturen halten an wie jedes Ziel") {
    Fight f;
    const UnitId s = f.soldier({0, 0, 0});
    const UnitId hole = f.add({kBughole, UnitKind::Structure, Side::Computer, {10, 0, 0}, 150.0f, 5.0f});
    f.at(s).behaviour = Behaviour::Aggressive;  // Angriffslust: jedes Ziel unter 12 m (0x429e90)
    f.at(s).order.kind = OrderKind::Move;
    f.at(s).order.point = {-100, 0, 0};
    f.step(2);
    CHECK(f.weapons.halted(s));
    // Ist die Struktur weg, läuft er weiter.
    f.at(hole).flags |= UnitDead;
    f.step(2);
    CHECK(!f.weapons.halted(s));
}

TEST("game: Original C1M1A verkleinert die Klappziele, an denen der Soldat anhält") {
    // c1m1a_find_special_units_4e81b0: 0x242 mit 0,065 an die blauen Klappziele (Typ 42). Mit dem Faktor 0,1 aus
    // ST_WeaponMods braucht die Smart Rifle so rund 44 statt 667 Treffer, ein angehaltener Soldat kommt also weiter.
    Fight f;
    AttrRecord& blue = attr_row(f.attr, 42);
    blue.stats.hp = 40;
    const UnitId t = f.add({42, UnitKind::Structure, Side::Computer, {10, 0, 0}, 40.0f, kBodyRadius});
    GameEvent scale;
    scale.kind = EventKind::ScriptSignal;
    scale.text = std::string(kSignalPopTarget242);
    scale.a = 42;
    scale.value = 0.065f;
    f.events.begin_tick(f.tick);
    f.events.push(std::move(scale));
    f.step(1);
    CHECK_NEAR(f.at(t).health, 2.6f, 1e-4f);
    CHECK_NEAR(f.at(t).max_health, 2.6f, 1e-4f);
    const UnitId s = f.soldier({0, 0, 0});
    f.at(s).behaviour = Behaviour::Aggressive;
    f.at(s).order.kind = OrderKind::Move;
    f.at(s).order.point = {-100, 0, 0};
    f.step(2);
    CHECK(f.weapons.halted(s));
    // 0,6 je Treffer ohne Faktor aus ST_WeaponMods (hier leer, also 1): fünf Treffer.
    f.step(60);
    CHECK(!f.at(t).alive());
    CHECK(!f.weapons.halted(s));
}

// (8) Magazine

TEST("game: Original Magazine ohne Angabe, Anzüge und Pioniere mit Geschirr") {
    Fight f;
    // mode_value_42e260: ohne NumClips 5 Magazine, mit Kampfgeschirr oder id_class_41fae0 ohne Angabe 10.
    CHECK_EQ(f.weapons.make_weapon(kRifle).ammo, 5 * 150);
    CHECK_EQ(f.weapons.make_weapon(kRifle, kWithHarness).ammo, 10 * 150);
    for (const int32_t t : {0x5c, 0x5f, 0x62, 0x65, 0x68, 0x6b, 0x74, 0x75}) CHECK(carries_harness_clips(t));
    for (const int32_t t : {0x5b, 0x60, 0x66, 0x6c, 0x73, static_cast<int32_t>(kSoldier)})
        CHECK(!carries_harness_clips(t));
    attr_row(f.attr, 0x62).flags = kFlagTerran;
    const UnitId marauder = f.add({0x62, UnitKind::Soldier, Side::Human, {0, 0, 0}, 50.0f, kBodyRadius});
    const TypeId list[] = {kRifle};
    f.weapons.equip(f.at(marauder), list);
    CHECK_EQ(f.at(marauder).weapons[0].ammo, 10 * 150);
}

// (9) Flammenwerfer (Klasse 0xa2, #3251)

TEST("game: Original Flammenwerfer verbraucht 4 Munition je Sekunde und schlägt 15 Gesundheit je Sekunde ab") {
    auto [attr, mods] = load_installed_weapon_data();
    const AttrTable& a = attr.value();
    // Werte aus st_db_attr.txt: Typ 158 HP -15, ARM -5, RANGE 20, SPD 0, AMMO -4, 5 Magazine zu 100 (Munition Typ 1).
    constexpr TypeId kFlame = 158;
    CHECK_NEAR(a[kFlame].stats.hp, -15.0f, 0.0f);
    CHECK_NEAR(a[kFlame].stats.spd, 0.0f, 0.0f);
    CHECK_NEAR(a[kFlame].stats.ammo, -4.0f, 0.0f);
    CHECK_NEAR(a[kFlame].stats.range, 20.0f, 0.0f);
    Fight f(a, mods.value());
    const UnitId s = f.add({kSoldier, UnitKind::Soldier, Side::Human, {0, 0, 0}, 50.0f, kBodyRadius});
    const TypeId list[] = {kFlame};
    f.weapons.equip(f.at(s), list);
    CHECK_EQ(f.at(s).weapons[0].ammo, 500);
    CHECK_NEAR(f.at(s).weapons[0].min_range, 1.5f, 0.0f);
    const WeaponRuntime* rt = f.weapons.runtime(s, 0);
    REQUIRE(rt != nullptr);
    CHECK_NEAR(rt->interval, 0.0f, 0.0f);  // kein Takt (Argumente 10 und 11 fest 1.0 und 0)
    const UnitId bug = f.add({kWarrior, UnitKind::Bug, Side::Computer, {10, 0, 0}, 1000.0f, 1.4f});
    f.at(s).yaw = 0.0f;
    f.step(90);  // 3 s
    // Treffsicherheit des Soldaten aus der Datei: ein Fehlwurf (0x80) bucht beim Flammenwerfer nichts (0x45f7a0 nimmt
    // nur Ergebnis 0), also verbrauchen nur die Treffer: 4 je Sekunde (Bildzeit mal AMMO), nicht 4 je Schuss.
    const uint64_t n = f.at(s).weapons[0].shots;
    CHECK(n > 30u && n <= 90u);
    const float dt = 1.0f / 30.0f;
    CHECK_NEAR(f.weapons.runtime(s, 0)->ammo, 500.0f - static_cast<float>(n) * 4.0f * dt, 1e-2f);
    // Krieger (Typ 26): Panzerung 30 trägt die Treffer (ARM -5 mal Faktor je Sekunde), die Gesundheit bleibt.
    const float m = mods.value().lookup(kFlame, kWarrior);
    const Vitals v = f.proj.vitals(f.at(bug));
    REQUIRE(30.0f - static_cast<float>(n) * 5.0f * m * dt > 0.0f);
    CHECK_NEAR(v.armor, 30.0f - static_cast<float>(n) * 5.0f * m * dt, 1e-2f);
    CHECK_NEAR(v.health, 1000.0f, 1e-3f);
    // Schneehügel (Typ 30, 150 Gesundheit, Panzerung 0): ein Treffer je Bild schlägt HP mal Faktor durch Bildzeit ab,
    // also 10 s Feuer (40 Munition) für einen Hügel statt der 125 Schuss zu 4 des Fallbacks.
    const UnitId mound = f.add({30, UnitKind::Structure, Side::Computer, {10, 6, 0}, 150.0f, 4.0f});
    f.hit(s, kFlame, mound);
    const float m30 = mods.value().lookup(kFlame, 30);
    CHECK_NEAR(150.0f - f.at(mound).health, 15.0f * m30 / 30.0f, 1e-3f);
}

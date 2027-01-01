// Tests für game/projectiles: Geschossflug in Ticks, Treffer auf Einheitenkreise und die Welt (Strahltest-Attrappe),
// Schaden nach Tabelle, Tod mit UnitKilled und killer, Zeichnen, gleiche Saat gleiche Treffer. Erfundene Werte.
#include "test.h"

#include "core/interp.h"
#include "game/events.h"
#include "game/projectiles.h"
#include "game/units/attr_table.h"
#include "game/units/type_catalog.h"
#include "game/units/weapon_mods.h"
#include "game/weapons.h"
#include "mission/mission_result.h"
#include "render/scene_sink.h"
#include "world/camera.h"

#include <cmath>
#include <vector>

using namespace restta;
using namespace restta::game;
using namespace restta::game::units;

namespace {

constexpr TypeId kShell = 80;   // Geschoss mit Flag 0x80 (Granate)
constexpr TypeId kBlast = 83;   // Geschoss mit Umkreis (RANGE 10)
constexpr TypeId kRifle = 190;  // Waffe (Flag 0x8)
constexpr TypeId kBug = 26;
constexpr TypeId kSoldier = 122;

AttrRecord& row(AttrTable& t, TypeId id) {
    t.present[static_cast<size_t>(id)] = true;
    AttrRecord& r = t.rows[static_cast<size_t>(id)];
    r.id = id;
    return r;
}

AttrTable make_attr() {
    AttrTable t;
    AttrRecord& s = row(t, kShell);
    s.flags = kFlagProjectile | kFlagInstantDamage;
    s.stats.hp = -20;
    s.stats.arm = -10;
    s.stats.range = 0;
    AttrRecord& b = row(t, kBlast);
    b.flags = kFlagProjectile | kFlagInstantDamage;
    b.stats.hp = -40;
    b.stats.arm = 0;
    b.stats.range = 10;
    AttrRecord& r = row(t, kRifle);
    r.flags = kFlagPlayerItem | kFlagWeapon;
    r.stats.hp = -6;
    r.stats.arm = -6;
    r.stats.range = 30;
    r.stats.spd = 10;
    r.stats.ammo = -1;
    r.num_clips = 5;
    r.links = {7};
    AttrRecord& ammo = row(t, 7);
    ammo.flags = kFlagAmmo | kFlagProjectile;
    ammo.stats.ammo = 150;
    AttrRecord& bug = row(t, kBug);
    bug.flags = kFlagArachnid;
    bug.stats.arm = 30;
    bug.stats.hp = 35;
    AttrRecord& mi = row(t, kSoldier);
    mi.flags = kFlagTerran;
    mi.stats.acc = 20;  // 60 % Treffer
    mi.stats.range = 80;
    return t;
}

struct Fixture {
    AttrTable attr = make_attr();
    WeaponMods mods;
    ProjectileSystem proj{attr, mods};
    UnitList units;
    EventQueue events;
    FrameTime time;
    uint64_t tick = 0;
    std::vector<GameEvent> log;
    uint64_t cursor = 0;

    UnitId add(TypeId type, Side side, vec3 pos, float health = 100.0f) {
        Unit u;
        u.type = type;
        u.kind = type == kBug ? UnitKind::Bug : UnitKind::Soldier;
        u.side = side;
        u.health = health;
        u.max_health = health;
        u.place(pos, 0.0f);
        return units.add(std::move(u));
    }
    Unit& at(UnitId id) { return *units.find(id); }
    void step(int n = 1) {
        for (int i = 0; i < n; ++i) {
            ++tick;
            events.begin_tick(tick);
            proj.tick(units, events, time, tick);
            events.read(cursor, [this](const GameEvent& e) { log.push_back(e); });
        }
    }
    const GameEvent* first(EventKind k) const {
        for (const GameEvent& e : log)
            if (e.kind == k) return &e;
        return nullptr;
    }
    static LaunchParams shot(vec3 from, vec3 velocity, UnitId owner = kNoUnit) {
        LaunchParams p;
        p.type = kShell;
        p.weapon = kRifle;
        p.owner = owner;
        p.from = from;
        p.velocity = velocity;
        p.lifetime = 5.0f;
        return p;
    }
};

}  // namespace

TEST("game: Geschosse fliegen in Ticks mit Zwischenbildern") {
    Fixture f;
    f.proj.launch(f.shot({0, 0, 1}, {30, 0, 0}), f.tick);
    REQUIRE(f.proj.projectiles().size() == 1u);
    f.step(10);
    REQUIRE(f.proj.projectiles().size() == 1u);
    const Projectile& p = f.proj.projectiles()[0];
    // 30 m/s, 10 Ticks zu 1/30 s: 10 m.
    CHECK_NEAR(p.position.x, 10.0f, 1e-3f);
    CHECK_NEAR(p.age, 10.0f / 30.0f, 1e-5f);
    // Zwischenbild: halbe Strecke zwischen Tick 9 und 10.
    DrawTime dt;
    dt.tick = f.tick;
    dt.alpha = 0.5f;
    CHECK_NEAR(p.draw_position.at(dt).x, 9.5f, 1e-3f);
    // Schwerkraft zieht nach unten.
    Fixture g;
    LaunchParams lp = g.shot({0, 0, 10}, {10, 0, 0});
    lp.gravity = 9.0f;
    g.proj.launch(lp, g.tick);
    g.step(30);
    REQUIRE(g.proj.projectiles().size() == 1u);
    CHECK(g.proj.projectiles()[0].position.z < 10.0f - 4.0f);
    // Lebensdauer: zerfällt ohne Treffer.
    Fixture h;
    LaunchParams lh = h.shot({0, 0, 1}, {1, 0, 0});
    lh.lifetime = 0.5f;
    h.proj.launch(lh, h.tick);
    h.step(16);
    CHECK_EQ(h.proj.projectiles().size(), 0u);
    CHECK_EQ(h.proj.counters().expired, 1u);
}

TEST("game: Geschoss trifft einen Einheitenkreis") {
    Fixture f;
    const UnitId shooter = f.add(kSoldier, Side::Human, {0, 0, 0});
    const UnitId bug = f.add(kBug, Side::Computer, {5, 0, 0});
    f.at(bug).radius = 0.5f;
    f.proj.launch(f.shot({0.6f, 0, 1}, {30, 0, 0}, shooter), f.tick);
    f.step(10);
    CHECK_EQ(f.proj.projectiles().size(), 0u);
    const GameEvent* hit = f.first(EventKind::ProjectileHit);
    REQUIRE(hit != nullptr);
    CHECK_EQ(hit->unit, shooter);
    CHECK_EQ(hit->other, bug);
    CHECK_NEAR(hit->pos.x, 4.4f, 1e-3f);  // Rand des Kreises: 5 - (0.5 + 0.1)
    CHECK_EQ(f.proj.counters().projectile_hits, 1u);
    // Der Schütze selbst wird nicht getroffen (Start in seinem Kreis).
    CHECK_NEAR(f.at(shooter).health, 100.0f, 0.0f);
    // Über den Kopf hinweg: kein Treffer (Höhe 2 m).
    Fixture g;
    g.add(kBug, Side::Computer, {5, 0, 0});
    g.proj.launch(g.shot({0, 0, 3}, {30, 0, 0}), g.tick);
    g.step(10);
    CHECK(g.first(EventKind::ProjectileHit) == nullptr);
}

TEST("game: Geschoss trifft die Wand (Strahltest)") {
    Fixture f;
    // Wand bei x = 3.
    f.proj.set_ray_test([](vec3 a, vec3 b) -> std::optional<float> {
        if ((a.x - 3.0f) * (b.x - 3.0f) > 0.0f) return std::nullopt;
        return length(b - a) * (3.0f - a.x) / (b.x - a.x);
    });
    const UnitId bug = f.add(kBug, Side::Computer, {5, 0, 0});
    f.proj.launch(f.shot({0, 0, 1}, {30, 0, 0}), f.tick);
    f.step(10);
    const GameEvent* hit = f.first(EventKind::ProjectileHit);
    REQUIRE(hit != nullptr);
    CHECK_EQ(hit->other, kNoUnit);
    CHECK_NEAR(hit->pos.x, 3.0f, 1e-3f);
    CHECK_EQ(f.proj.counters().world_hits, 1u);
    CHECK_NEAR(f.at(bug).health, 100.0f, 0.0f);  // hinter der Wand
    CHECK(f.first(EventKind::UnitDamaged) == nullptr);
}

TEST("game: Schaden nach Tabelle mit Panzerung") {
    Fixture f;
    // st_weaponmods: Zeile 0 für die Waffe, Spalte 0 für den Bug, Faktor 2.
    f.mods.source_row[kRifle] = 0;
    f.mods.target_col[kBug] = 0;
    f.mods.factor[0][0] = 2.0f;
    const UnitId shooter = f.add(kSoldier, Side::Human, {0, 0, 0});
    const UnitId bug = f.add(kBug, Side::Computer, {5, 0, 0}, 35.0f);
    Unit& b = f.at(bug);
    // Panzerung aus der Attributzeile (ARM 30): erst Panzerung, Gesundheit erst, wenn sie fällt
    // (float_pair_step_4a5660).
    CHECK_NEAR(f.proj.vitals(b).armor, 30.0f, 0.0f);
    const DamageResult r = f.proj.apply_damage(f.units, f.events, kRifle, shooter, {0, 0, 1}, b, 0.0f, b.position,
                                               {1, 0, 0}, 1.0f / 30.0f, f.tick);
    CHECK(r.applied);
    CHECK_NEAR(r.d_health, 2.0f * -6.0f / 10.0f, 1e-6f);  // m * HP / SPD
    CHECK_NEAR(r.d_armor, -1.2f, 1e-6f);
    CHECK_NEAR(f.proj.vitals(b).armor, 28.8f, 1e-5f);
    CHECK_NEAR(b.health, 35.0f, 0.0f);
    f.step(1);
    const GameEvent* d = f.first(EventKind::UnitDamaged);
    REQUIRE(d != nullptr);
    CHECK_EQ(d->unit, bug);
    CHECK_EQ(d->other, shooter);
    CHECK_NEAR(d->value, 1.2f, 1e-5f);
    // Werte aus der Funktion des Aufrufers (Soldaten aus dem Zug) statt der Attributzeile.
    f.proj.set_combat_values([](const Unit& u) -> std::optional<CombatValues> {
        if (u.type != kSoldier) return std::nullopt;
        CombatValues v;
        v.armor = 5.0f;
        return v;
    });
    const UnitId other = f.add(kSoldier, Side::Human, {9, 0, 0});
    CHECK_NEAR(f.proj.vitals(f.at(other)).armor, 5.0f, 0.0f);
    // Unverwundbar (Skript): kein Schaden.
    f.at(bug).flags |= UnitInvulnerable;
    const DamageResult n = f.proj.apply_damage(f.units, f.events, kRifle, shooter, {}, f.at(bug), 0.0f, {}, {1, 0, 0},
                                               1.0f / 30.0f, f.tick);
    CHECK(!n.applied);
    // Quelle ohne Flag 0x88 (fn_4a5280: Logzeile 0x56bc90): kein Schaden.
    f.at(bug).flags &= ~static_cast<uint32_t>(UnitInvulnerable);
    const DamageResult z =
        f.proj.apply_damage(f.units, f.events, kBug, shooter, {}, f.at(bug), 0.0f, {}, {1, 0, 0}, 1.0f / 30.0f, f.tick);
    CHECK(!z.applied);
}

// Found by a planted defect: without the factors on armour damage all unit tests and the smoke sims stayed green.
TEST("game: damage taken and dealt factors of mods scale health and armour damage") {
    Fixture f;
    f.mods.source_row[kRifle] = 0;
    f.mods.target_col[kBug] = 0;
    f.mods.factor[0][0] = 2.0f;
    const UnitId shooter = f.add(kSoldier, Side::Human, {0, 0, 0});
    const UnitId bug = f.add(kBug, Side::Computer, {5, 0, 0}, 35.0f);
    f.at(bug).factors.by_stat[static_cast<size_t>(UnitStat::DamageTaken)].factor = 0.5f;
    f.at(shooter).factors.by_stat[static_cast<size_t>(UnitStat::DamageDealt)].factor = 0.25f;
    Unit& b = f.at(bug);
    const DamageResult r = f.proj.apply_damage(f.units, f.events, kRifle, shooter, {0, 0, 1}, b, 0.0f, b.position,
                                               {1, 0, 0}, 1.0f / 30.0f, f.tick);
    CHECK(r.applied);
    // Without factors -1.2 each (test above), times 0.5 taken and 0.25 dealt.
    CHECK_NEAR(r.d_health, -1.2f * 0.125f, 1e-6f);
    CHECK_NEAR(r.d_armor, -1.2f * 0.125f, 1e-6f);
    CHECK_NEAR(f.proj.vitals(b).armor, 30.0f - 0.15f, 1e-5f);
}

TEST("game: Tod mit UnitKilled und killer") {
    Fixture f;
    const UnitId shooter = f.add(kSoldier, Side::Human, {0, 0, 0});
    const UnitId soldier = f.add(kSoldier, Side::Computer, {5, 0, 0}, 15.0f);  // ARM 0
    f.proj.launch(f.shot({0, 0, 1}, {30, 0, 0}, shooter), f.tick);
    f.step(10);
    const Unit& v = f.at(soldier);
    CHECK(!v.alive());
    CHECK_EQ(v.killer, shooter);
    CHECK(v.state == UnitState::Dying);
    CHECK_EQ(v.anim, UnitAnim::Die);
    CHECK_NEAR(v.health, 0.0f, 0.0f);  // auf 0 geklemmt
    const GameEvent* k = f.first(EventKind::UnitKilled);
    REQUIRE(k != nullptr);
    CHECK_EQ(k->unit, soldier);
    CHECK_EQ(k->other, shooter);
    CHECK_EQ(k->a, kSoldier);
    CHECK_EQ(f.proj.counters().kills, 1u);
    // Tote bleiben in der Liste bis zum Aufräumen, nach kDyingTicks Dead.
    CHECK(f.units.find(soldier) != nullptr);
    f.step(static_cast<int>(ProjectileSystem::kDyingTicks));
    CHECK(f.at(soldier).state == UnitState::Dead);
    CHECK_EQ(f.at(soldier).anim, UnitAnim::Dead);
    // Tote nehmen keinen Schaden mehr und werden nicht mehr getroffen.
    const DamageResult r = f.proj.apply_damage(f.units, f.events, kShell, shooter, {}, f.at(soldier), 0.0f, {},
                                               {1, 0, 0}, 1.0f / 30.0f, f.tick);
    CHECK(!r.applied);
    CHECK_EQ(f.proj.counters().kills, 1u);
}

TEST("game: Geschoss mit Umkreis trifft mehrere mit Abfall") {
    Fixture f;
    const UnitId a = f.add(kSoldier, Side::Computer, {5, 0, 0}, 100.0f);
    const UnitId b = f.add(kSoldier, Side::Computer, {5, 6, 0}, 100.0f);
    const UnitId c = f.add(kSoldier, Side::Computer, {5, 20, 0}, 100.0f);
    LaunchParams p = f.shot({0, 0, 1}, {30, 0, 0});
    p.type = kBlast;
    f.proj.launch(p, f.tick);
    f.step(10);
    // Direkt getroffen: Abstand 0, voller Schaden 40 (Flag 0x100: nicht geteilt).
    CHECK_NEAR(f.at(a).health, 60.0f, 1e-3f);
    // Im Umkreis: f = 1 - 0.5 * Abstand / RANGE (fn_4a5280).
    const float d = std::sqrt(0.6f * 0.6f + 6.0f * 6.0f);  // Mitte (5, 6, 1) zum Einschlag (4.4, 0, 1)
    CHECK_NEAR(f.at(b).health, 100.0f - 40.0f * (1.0f - 0.5f * d / 10.0f), 1e-2f);
    CHECK_NEAR(f.at(c).health, 100.0f, 0.0f);
}

TEST("game: Geschosse und Schussbilder zeichnen") {
    Fixture f;
    f.proj.launch(f.shot({0, 0, 1}, {30, 0, 0}), f.tick);
    f.proj.add_visual({ShotVisualKind::Tracer, {0, 0, 1}, {10, 0, 1}, 1, 1});
    f.proj.add_visual({ShotVisualKind::MuzzleFlash, {0, 0, 1}, {0, 0, 1}, 1, 1});
    f.proj.set_texture_lookup(
        [](std::string_view path) -> render::TextureId { return path == "sprites/effects/muzzlf03.ppm" ? 7u : 0u; });
    f.step(1);
    const world::CameraView view;  // Einheitsmatrix: Welt gleich Sichtraum
    render::RecordingSceneSink sink;
    DrawTime t;
    t.tick = f.tick;
    t.alpha = 1.0f;
    f.proj.draw(sink, view, t);
    REQUIRE(sink.polygons.size() == 3u);  // Geschoss, Leuchtspur, Mündungsfeuer
    for (const auto& p : sink.polygons) {
        CHECK(p.kind == render::PolyKind::Additive);
        CHECK_EQ(p.vertices.size(), 4u);
    }
    CHECK_EQ(sink.polygons[2].texture, 7u);
    // Das Geschoss liegt bei x = 1 (30 m/s, ein Tick).
    float cx = 0;
    for (const auto& v : sink.polygons[0].vertices) cx += v.pos.x / 4.0f;
    CHECK_NEAR(cx, 1.0f, 1e-3f);
    // Einen Tick später sind die Schussbilder weg.
    f.step(1);
    render::RecordingSceneSink later;
    t.tick = f.tick;
    f.proj.draw(later, view, t);
    CHECK_EQ(later.polygons.size(), 1u);
}

TEST("game: gleiche Saat ergibt gleiche Treffer") {
    // Smart Rifle mit ACC 20 (60 % Treffer): Folge der Prüfergebnisse und Schaden je Tick.
    auto run = [](uint32_t seed) {
        const AttrTable attr = make_attr();
        const WeaponMods mods;
        const TypeCatalog catalog(type_table());
        MsvcRand rng(seed);
        ProjectileSystem proj(attr, mods);
        WeaponSystem ws({catalog, attr, mods, rng, proj});
        UnitList units;
        EventQueue events;
        const FrameTime time;
        Unit s;
        s.type = kSoldier;
        s.side = Side::Human;
        s.health = 100;
        s.place({0, 0, 0}, 0.0f);
        const UnitId sid = units.add(s);
        const TypeId w[] = {kRifle};
        ws.equip(*units.find(sid), w);
        Unit b;
        b.type = kBug;
        b.kind = UnitKind::Bug;
        b.side = Side::Computer;
        b.health = 1000;
        b.max_health = 1000;
        b.place({10, 0, 0}, 0.0f);
        const UnitId bid = units.add(b);
        std::vector<uint32_t> checks;
        std::vector<float> health;
        for (uint64_t t = 1; t <= 90; ++t) {
            events.begin_tick(t);
            proj.tick(units, events, time, t);
            ws.tick(units, events, time, t);
            checks.push_back(ws.runtime(sid, 0)->last_check);
            health.push_back(units.find(bid)->health);
        }
        return std::make_pair(checks, health);
    };
    const auto a = run(1234);
    const auto b = run(1234);
    const auto c = run(99);
    CHECK(a.first == b.first);
    CHECK(a.second == b.second);
    CHECK(a.first != c.first);
    // Mit 60 % Trefferwahrscheinlichkeit gibt es Treffer und Fehlschüsse.
    int hits = 0, misses = 0;
    for (const uint32_t x : a.first) {
        hits += x == 0;
        misses += x == FireMissed;
    }
    CHECK(hits > 0);
    CHECK(misses > 0);
}

TEST("game: Gutschrift je Abschuss: Erfahrung nach Opfertyp, Wanzenloch eigens, Sonderwaffen (0x42df10)") {
    Fixture f;
    constexpr TypeId kBrain = 0xd;
    row(f.attr, kBug).stats.arm = 0;
    row(f.attr, kBug).experience_value = 40;
    row(f.attr, kBrain).experience_value = 90;
    row(f.attr, kBugholeType).experience_value = 7;
    for (const TypeId weapon : {TypeId{0xc0}, TypeId{0xc6}}) {
        AttrRecord& w = row(f.attr, weapon);
        w.flags = kFlagPlayerItem | kFlagWeapon;
        w.stats.hp = -100;
        w.stats.spd = 1;
    }
    const UnitId shooter = f.add(kSoldier, Side::Human, {0, 0, 0});
    f.at(shooter).platoon_slot = 36;
    auto kill = [&](TypeId source, TypeId victim, Side side = Side::Computer) {
        const UnitId v = f.add(victim, side, {5, 0, 0}, 0.1f);
        const DamageResult r = f.proj.apply_damage(f.units, f.events, source, shooter, {0, 0, 1}, f.at(v), 0.0f,
                                                   f.at(v).position, {1, 0, 0}, 1.0f, f.tick);
        CHECK(r.killed);
    };
    kill(kShell, kBug);
    CHECK_EQ(f.at(shooter).credit.experience, 40);
    kill(kShell, kBugholeType);
    CHECK_EQ(f.at(shooter).credit.bugholes, 1);
    CHECK_EQ(f.at(shooter).credit.experience, 47);
    kill(0xc0, kBrain);  // fest 250
    CHECK_EQ(f.at(shooter).credit.experience, 297);
    kill(0xc6, kBug);  // ein Zehntel
    CHECK_EQ(f.at(shooter).credit.experience, 301);
    kill(kShell, kBug, Side::Human);
    CHECK_EQ(f.at(shooter).credit.experience, 301);
    constexpr bool kTraining = false;
    const mission::MissionResult r = mission::make_mission_result(f.units, {}, kTraining);
    REQUIRE(r.soldiers.size() == 1u);
    CHECK_EQ(r.soldiers[0].kills, 3);  // das Wanzenloch ist kein Abschuss
    CHECK_EQ(r.soldiers[0].bugholes, 1);
    CHECK_EQ(r.soldiers[0].experience, 301);
}

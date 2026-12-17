// Tests für game/weapons und game/weapon_table: Ausrüsten, Takt, Reichweite, Modi, Nahkampf, Klappziele, Debug-Befehl,
// Werte gegen die Exe. Erfundene Attributzeilen, außer in den Datentests (RESTTA_DATA).
#include "test.h"

#include "core/debug_commands.h"
#include "core/files.h"
#include "exe_image.h"
#include "game/events.h"
#include "game/projectiles.h"
#include "game/units/attr_table.h"
#include "game/units/type_catalog.h"
#include "game/units/weapon_mods.h"
#include "game/weapon_table.h"
#include "game/weapons.h"
#include "weapon_test_support.h"

#include <cmath>
#include <cstring>
#include <initializer_list>
#include <string>
#include <vector>

using namespace restta;
using namespace restta::game;
using namespace restta::game::units;

namespace {

AttrRecord& row(AttrTable& t, TypeId id) {
    t.present[static_cast<size_t>(id)] = true;
    AttrRecord& r = t.rows[static_cast<size_t>(id)];
    r.id = id;
    return r;
}

// Erfundene Werte nach dem Muster von st_db_attr.txt (Typen und Klassen wie im Typkatalog der Exe).
AttrTable make_attr() {
    AttrTable t;
    AttrRecord& mi = row(t, 122);  // Soldat
    mi.stats.acc = 100;            // trifft immer: 100 + 40 >= rand() % 100 + 1
    mi.stats.range = 80;
    mi.stats.size = 1.1f;
    mi.stats.hp = 50;
    mi.flags = kFlagTerran;
    AttrRecord& sr = row(t, 190);  // Smart Rifle, Klasse 0xa0
    sr.flags = kFlagPlayerItem | kFlagWeapon;
    sr.stats.hp = -6;
    sr.stats.arm = -6;
    sr.stats.range = 30;
    sr.stats.spd = 10;
    sr.stats.ammo = -1;
    sr.num_clips = 5;
    sr.num_harness_clips = 10;
    sr.links = {7};
    AttrRecord& bullet = row(t, 7);
    bullet.flags = kFlagAmmo | kFlagProjectile;
    bullet.stats.ammo = 150;
    AttrRecord& lr = row(t, 167);  // Leichtgewehr, Klasse 0x9c
    lr.flags = kFlagPlayerItem | kFlagWeapon;
    lr.stats.hp = -7.5f;
    lr.stats.arm = -5;
    lr.stats.range = 30;
    lr.stats.spd = 0;
    lr.stats.ammo = -5;
    lr.num_clips = 5;
    lr.links = {0};
    AttrRecord& revolver = row(t, 185);  // Revolver, Klasse 0xa1, mit Magazin wie das Leichtgewehr
    revolver.flags = kFlagPlayerItem | kFlagWeapon;
    revolver.stats.hp = -10;
    revolver.stats.range = 20;
    revolver.stats.spd = 1;
    revolver.stats.ammo = -1;
    revolver.num_clips = 1;
    revolver.links = {0};
    AttrRecord& cell = row(t, 0);
    cell.flags = kFlagAmmo;
    cell.stats.ammo = 75;
    AttrRecord& flame = row(t, 158);  // Flammenwerfer, Klasse 0xa2 (Werte wie st_db_attr.txt)
    flame.flags = kFlagPlayerItem | kFlagWeapon;
    flame.stats.hp = -15;
    flame.stats.arm = -5;
    flame.stats.range = 20;
    flame.stats.spd = 0;
    flame.stats.ammo = -4;
    flame.num_clips = 5;
    flame.links = {1};
    AttrRecord& tank = row(t, 1);
    tank.flags = kFlagAmmo;
    tank.stats.ammo = 100;
    AttrRecord& tanker =
        row(t, 25);  // Tanker (Typ 25, Klasse 0x97) mit seiner Flamme 193, Klasse 0xa4 (Werte wie st_db_attr.txt)
    tanker.flags = kFlagArachnid;
    tanker.stats.range = 50;
    tanker.links = {193};
    AttrRecord& breath = row(t, 193);
    breath.flags = kFlagWeapon;
    breath.stats.hp = -17.5f;
    breath.stats.arm = -15;
    breath.stats.range = 50;
    AttrRecord& warrior = row(t, 26);
    warrior.flags = kFlagArachnid;
    warrior.stats.hp = 35;
    warrior.stats.range = 50;
    warrior.stats.size = 1.4f;
    warrior.links = {148};
    AttrRecord& claw = row(t, 148);  // Klaue, Klasse 0xa6
    claw.flags = kFlagWeapon;
    claw.stats.hp = -8;
    claw.stats.arm = -8;
    claw.stats.range = 2;
    claw.stats.spd = 0.5f;
    claw.stats.size = 1.2f;
    claw.stats.ammo = -1;
    AttrRecord& worker = row(t, 27);
    worker.flags = kFlagArachnid;
    worker.stats.hp = 10;
    worker.stats.size = 0.61f;
    AttrRecord& red = row(t, 44);  // Klappziel rot, Klasse 0xf7
    red.stats.hp = 40;
    AttrRecord& gl = row(t, 160);  // Granatwerfer, Klasse 0x9b
    gl.flags = kFlagPlayerItem | kFlagWeapon;
    gl.stats.range = 80;
    gl.stats.spd = 1;
    gl.stats.ammo = -1;
    gl.num_clips = 2;
    gl.links = {2};
    AttrRecord& gammo = row(t, 2);
    gammo.flags = kFlagAmmo;
    gammo.stats.ammo = 4;
    gammo.links = {80};
    AttrRecord& grenade = row(t, 80);
    grenade.flags = kFlagProjectile | kFlagInstantDamage;
    grenade.stats.hp = -50;
    grenade.stats.arm = -30;
    grenade.stats.range = 15;  // Umkreis wie st_db_attr (seit Welle 8 explodiert die Granate am Zielpunkt)
    grenade.stats.spd = 40;
    return t;
}

struct Fixture {
    AttrTable attr = make_attr();
    WeaponMods mods;
    TypeCatalog catalog{type_table()};
    MsvcRand rng{1};
    ProjectileSystem proj{attr, mods};
    WeaponSystem weapons{catalog, attr, mods, rng, proj};
    UnitList units;
    EventQueue events;
    FrameTime time;
    uint64_t tick = 0;
    std::vector<GameEvent> log;  // alle Ereignisse in Reihenfolge
    uint64_t cursor = 0;

    explicit Fixture(uint32_t seed = 1) { rng.seed(seed); }

    UnitId add(TypeId type, UnitKind kind, Side side, vec3 pos, float health = 100.0f) {
        return units.add(make_unit({type, kind, side, pos, health}));
    }
    Unit& at(UnitId id) { return *units.find(id); }
    void step(int n = 1) {
        for (int i = 0; i < n; ++i) {
            ++tick;
            events.begin_tick(tick);
            proj.tick(units, events, time, tick);     // Phase A
            weapons.tick(units, events, time, tick);  // Phase C
            events.read(cursor, [this](const GameEvent& e) { log.push_back(e); });
        }
    }
    int count(EventKind k) const {
        int n = 0;
        for (const GameEvent& e : log) n += e.kind == k;
        return n;
    }
    std::vector<uint64_t> fire_ticks() const {
        std::vector<uint64_t> out;
        for (const GameEvent& e : log)
            if (e.kind == EventKind::WeaponFired) out.push_back(e.tick);
        return out;
    }
};

UnitId add_soldier(Fixture& f, vec3 pos, TypeId weapon = 190) {
    const UnitId id = f.add(122, UnitKind::Soldier, Side::Human, pos);
    const TypeId w[] = {weapon};
    f.weapons.equip(f.at(id), w);
    return id;
}

}  // namespace

// ---------------------------------------------------------------- Ausrüsten

TEST("game: Waffen ausrüsten aus Typ, Verweis und Ausrüstung") {
    Fixture f;
    // Katalog +0x10: Typ 122 hat die Smart Rifle 190 als Vorgabe.
    const UnitId s = f.add(122, UnitKind::Soldier, Side::Human, {0, 0, 0});
    CHECK_EQ(f.weapons.equip(f.at(s)), 1);
    const WeaponState& w = f.at(s).weapons[0];
    CHECK_EQ(w.type, 190);
    CHECK_NEAR(w.range, 30.0f, 1e-6f);
    CHECK_NEAR(w.min_range, 1.5f, 1e-6f);  // 0x3fc00000 bei 0x4693a5
    CHECK_EQ(w.ammo, 750);                 // 5 Magazine zu 150
    CHECK_EQ(f.at(s).weapons[1].type, kNoType);
    const WeaponRuntime* rt = f.weapons.runtime(s, 0);
    REQUIRE(rt != nullptr);
    CHECK_NEAR(rt->interval, 0.1f, 1e-7f);  // 1 / SPD
    // Kampfgeschirr: NumHarnessClips.
    CHECK_EQ(f.weapons.make_weapon(190, true).ammo, 1500);
    // Bug: Verweis mit Flag 0x8 (Klaue), unbegrenzt.
    const UnitId b = f.add(26, UnitKind::Bug, Side::Computer, {5, 0, 0});
    CHECK_EQ(f.weapons.equip(f.at(b)), 1);
    CHECK_EQ(f.at(b).weapons[0].type, 148);
    CHECK_EQ(f.at(b).weapons[0].ammo, -1);
    // Ohne Waffe: Arbeiter-Bug, Klappziel.
    const UnitId worker = f.add(27, UnitKind::Bug, Side::Computer, {6, 0, 0});
    CHECK_EQ(f.weapons.equip(f.at(worker)), 0);
    const UnitId target = f.add(44, UnitKind::Structure, Side::Computer, {7, 0, 0});
    CHECK_EQ(f.weapons.equip(f.at(target)), 0);
    // Ausrüstung aus dem Zug: Leichtgewehr, Strahl mit Takt SPD = 0.
    const TypeId lr[] = {167, kNoType};
    CHECK_EQ(f.weapons.equip(f.at(s), lr), 1);
    CHECK_EQ(f.at(s).weapons[0].type, 167);
    CHECK_NEAR(f.at(s).weapons[0].min_range, 1.25f, 1e-6f);
    CHECK_EQ(f.at(s).weapons[0].ammo, 375);
    CHECK_NEAR(f.weapons.runtime(s, 0)->interval, 0.0f, 0.0f);
    CHECK_NEAR(f.weapons.attack_range(f.at(s)), 28.0f, 1e-6f);  // RANGE - 2
}

TEST("game: Waffen ausrüsten mit Daten für die Soldatentypen des Trainings") {
    auto [attr, mods] = load_installed_weapon_data();
    const TypeCatalog catalog(type_table());
    MsvcRand rng(1);
    ProjectileSystem proj(attr.value(), mods.value());
    WeaponSystem ws(catalog, attr.value(), mods.value(), rng, proj);
    struct Want {
        TypeId unit;
        TypeId weapon;
        int32_t ammo;
        float interval;
        float min_range;
    };
    // training.plt: ein Soldat Typ 122 mit Smart Rifle 190. 123 (weiblich) trägt laut Katalog das Leichtgewehr 167,
    // 211 bis 213 die Smart Rifle. Munition = NumClips mal AMMO der Munition (190: 7 mit 150, 167: 0 mit 75).
    const Want want[] = {
        {122, 190, 750, 0.1f, 1.5f}, {123, 167, 375, 0.0f, 1.25f}, {211, 190, 750, 0.1f, 1.5f},
        {212, 190, 750, 0.1f, 1.5f}, {213, 190, 750, 0.1f, 1.5f},
    };
    UnitList units;
    for (const Want& wnt : want) {
        Unit u;
        u.type = wnt.unit;
        const UnitId id = units.add(u);
        Unit& x = *units.find(id);
        CHECK_EQ(ws.equip(x), 1);
        CHECK_EQ(x.weapons[0].type, wnt.weapon);
        CHECK_NEAR(x.weapons[0].range, 30.0f, 1e-5f);
        CHECK_NEAR(x.weapons[0].min_range, wnt.min_range, 1e-6f);
        CHECK_EQ(x.weapons[0].ammo, wnt.ammo);
        CHECK_NEAR(ws.runtime(id, 0)->interval, wnt.interval, 1e-6f);
    }
    // Zug: Unit36 in training.plt trägt Typ 122 und ST_UNIT_TYPE_WEAPON_SMARTRIFLE_0 im ersten Waffenplatz.
    Unit cadet;
    cadet.type = 122;
    const UnitId c = units.add(cadet);
    const TypeId eq[] = {190, kNoType};
    CHECK_EQ(ws.equip(*units.find(c), eq), 1);
    CHECK_EQ(units.find(c)->weapons[0].type, 190);
    // Bugs: Krieger 26 mit Klaue 148, Arbeiter 27 ohne Waffe; Klappziele ohne Waffe.
    for (const TypeId t : std::initializer_list<TypeId>{26, 27, 42, 44}) {
        Unit u;
        u.type = t;
        const UnitId id = units.add(u);
        CHECK_EQ(ws.equip(*units.find(id)), t == 26 ? 1 : 0);
    }
    // Schaden der Smart Rifle auf das rote Klappziel nach st_weaponmods: Faktor 2 (Zeile 32, Spalte 50).
    CHECK_NEAR(mods.value().lookup(190, 44), 2.0f, 1e-6f);
    CHECK_NEAR(mods.value().lookup(167, 42), 2.0f, 1e-6f);
}

// ---------------------------------------------------------------- Takt und Reichweite

TEST("game: Waffen Schuss im Takt der Waffe") {
    Fixture f;
    const UnitId s = add_soldier(f, {0, 0, 0});
    const UnitId b = f.add(26, UnitKind::Bug, Side::Computer, {10, 0, 0}, 1000.0f);
    f.step(30);
    // 1 / SPD = 0.1 s. Zeit seit dem Schuss als float in Schritten von (float)(1/30): nach dem dritten Tick ist sie
    // 0.1000000052, das ist nicht kleiner als 0.1f, also feuert die Waffe jeden dritten Tick; der erste Tick feuert
    // sofort (beim Anlegen steht die Zeit auf dem Takt).
    const std::vector<uint64_t> ticks = f.fire_ticks();
    REQUIRE(ticks.size() >= 2);
    CHECK_EQ(ticks.front(), 1u);
    for (size_t i = 1; i < ticks.size(); ++i) CHECK_EQ(ticks[i] - ticks[i - 1], 3u);
    CHECK_EQ(ticks.size(), 10u);
    CHECK_EQ(f.at(s).weapons[0].shots, 10u);
    CHECK_EQ(f.at(s).weapons[0].ammo, 740);
    CHECK_EQ(f.at(s).target, b);
    // Schaden je Schuss: HP -6 durch SPD 10 (fn_4a5280), Faktor 1 ohne Tabelle.
    CHECK_NEAR(f.at(b).health, 1000.0f - 10 * 0.6f, 1e-3f);
    CHECK_EQ(f.count(EventKind::UnitDamaged), 10);
    CHECK_EQ(f.at(s).anim, UnitAnim::Fire);
    CHECK(f.at(s).state == UnitState::Attacking);
    // Abklingzeit in Ticks für HUD und Debug.
    f.step(1);  // Tick 31 feuert (28 + 3)
    CHECK_EQ(f.at(s).weapons[0].cooldown_ticks, 3);
    f.step(1);
    CHECK_EQ(f.at(s).weapons[0].cooldown_ticks, 2);
}

TEST("game: Waffen Strahl des Leichtgewehrs mit Dauerschaden") {
    Fixture f;
    const UnitId s = add_soldier(f, {0, 0, 0}, 167);
    const UnitId b = f.add(26, UnitKind::Bug, Side::Computer, {10, 0, 0}, 1000.0f);
    f.step(30);
    // Takt SPD = 0: jeder Tick; Schaden HP -7.5 mal Bildzeit (SPD 0, ohne Flag 0x100), Munition 5 je Sekunde.
    CHECK_EQ(f.at(s).weapons[0].shots, 30u);
    const float dt = static_cast<float>(1.0 / 30.0);
    CHECK_NEAR(f.at(b).health, 1000.0f - 30 * 7.5f * dt, 1e-3f);
    CHECK_EQ(f.at(s).weapons[0].ammo, 370);  // 375 - 30 * 5 / 30
    // Je Treffer ein Strahl für einen Tick (zweiter Zufallszug für das Zittern).
    REQUIRE(!f.proj.visuals().empty());
    CHECK(f.proj.visuals().back().kind == ShotVisualKind::Beam);
}

TEST("game: Waffen Kettenkanone und Schrotflinte: Mindestabstand 1,5 wie die Smart Rifle (#3858)") {
    const Fixture f;
    for (const TypeId t : std::initializer_list<TypeId>{
             156, 157, 188, 189}) {  // CHAINCANNON_0/1 (Klasse 0x9e), SHOTGUN_0/1 (Klasse 0xed)
        CHECK_NEAR(f.weapons.make_weapon(t).min_range, 1.5f, 0.0f);  // 0x3fc00000 bei 0x45e0f7 bzw. 0x46845f
    }
}

TEST("game: Waffen Leichtkanone: Mindestabstand 1,5 wie die Smart Rifle (#3858)") {
    const Fixture f;
    for (const TypeId t : std::initializer_list<TypeId>{165, 166}) {  // LIGHTCANNON_0/1 (Klasse 0x9d)
        CHECK_NEAR(f.weapons.make_weapon(t).min_range, 1.5f, 0.0f);   // 0x3fc00000 bei 0x462440
    }
}

TEST("game: Waffen Plasmakanone: Mindestabstand 1,5 wie die Smart Rifle (#3858)") {
    const Fixture f;
    for (const TypeId t : std::initializer_list<TypeId>{176, 177}) {  // PLASMACANNON_0/1 (Klasse 0x9f)
        CHECK_NEAR(f.weapons.make_weapon(t).min_range, 1.5f, 0.0f);   // 0x3fc00000 bei 0x465831
    }
}

TEST("game: Waffen Plasmagewehr: Mindestabstand 1,5 wie die Smart Rifle (#3858)") {
    const Fixture f;
    for (const TypeId t : std::initializer_list<TypeId>{178, 179}) {  // PLASMAGUN_0/1 (Klasse 0xda)
        CHECK_NEAR(f.weapons.make_weapon(t).min_range, 1.5f, 0.0f);   // 0x3fc00000 bei 0x466338
    }
}

TEST("game: Waffen Revolver ohne Munitionsverbrauch, Mindestabstand 1,0 (#3858)") {
    Fixture f;
    const UnitId s = add_soldier(f, {0, 0, 0}, 185);
    const UnitId b = f.add(26, UnitKind::Bug, Side::Computer, {10, 0, 0}, 1000.0f);
    CHECK_EQ(f.at(s).weapons[0].ammo, -1);
    CHECK_NEAR(f.at(s).weapons[0].min_range, 1.0f, 0.0f);
    f.step(90);
    CHECK(f.at(s).weapons[0].shots > 0u);
    CHECK_EQ(f.at(s).weapons[0].ammo, -1);
    f.at(b).place({0.8f, 0, 0.2f}, 0.0f);
    f.at(b).height = 2.0f;
    const uint64_t shots = f.at(s).weapons[0].shots;
    f.step(60);
    CHECK_EQ(f.at(s).weapons[0].shots, shots);
    CHECK((f.weapons.runtime(s, 0)->last_check & FireTooClose) != 0);
}

TEST("game: Waffen Flammenwerfer ohne Takt, Munition je Sekunde, Mindestabstand 1,5") {
    Fixture f;
    const UnitId s = add_soldier(f, {0, 0, 0}, 158);
    const UnitId b = f.add(26, UnitKind::Bug, Side::Computer, {10, 0, 0}, 1000.0f);
    CHECK_EQ(f.at(s).weapons[0].ammo, 500);
    CHECK_NEAR(f.at(s).weapons[0].min_range, 1.5f, 0.0f);  // 0x3fc00000 bei 0x45fbb0
    CHECK_NEAR(f.weapons.runtime(s, 0)->interval, 0.0f, 0.0f);
    f.step(30);
    // Jeder Tick ein Schuss; AMMO -4 je Sekunde mal Bildzeit (0x45f7a0: frame_seconds_avg), nicht 4 je Schuss.
    CHECK_EQ(f.at(s).weapons[0].shots, 30u);
    CHECK_EQ(f.at(s).weapons[0].ammo, 496);
    const float dt = static_cast<float>(1.0 / 30.0);
    CHECK_NEAR(f.at(b).health, 1000.0f - 30 * 15.0f * dt, 1e-3f);
    // Zu nah (Abstand unter 1,5 m): kein Schuss.
    f.at(b).place({1.0f, 0, 0.2f}, 0.0f);
    f.at(b).height = 2.0f;
    const uint64_t shots = f.at(s).weapons[0].shots;
    f.step(5);
    CHECK_EQ(f.at(s).weapons[0].shots, shots);
    CHECK((f.weapons.runtime(s, 0)->last_check & FireTooClose) != 0);
}

TEST("game: Waffen Flamme des Tankers: bis RANGE mal 0,5, ohne Wurf, Kegel und Mindestabstand (#3858)") {
    Fixture f;
    const UnitId t = f.add(25, UnitKind::Bug, Side::Computer, {0, 0, 0});
    CHECK_EQ(f.weapons.equip(f.at(t)), 1);
    CHECK_NEAR(f.at(t).weapons[0].range, 25.0f, 0.0f);  // 50 * 0x55c308
    CHECK_NEAR(f.at(t).weapons[0].min_range, 0.0f, 0.0f);
    const UnitId s = f.add(122, UnitKind::Soldier, Side::Human, {30, 0, 0}, 1000.0f);
    f.at(t).order.kind = OrderKind::Attack;  // Bugs wählen ihr Ziel sonst in der KI (ai/bug_ai)
    f.at(t).order.target = s;
    f.step(30);
    CHECK_EQ(f.at(t).weapons[0].shots, 0u);
    CHECK_EQ(f.at(s).health, 1000.0f);
    // Unter 25 m: jeder Tick ein Treffer, HP -17.5 je Sekunde; auch aus nächster Nähe.
    f.at(s).place({1.0f, 0, 0}, 0.0f);
    // Erst hebt er 0,3 s den Kopf (9 Ticks).
    f.step(9);
    CHECK_EQ(f.at(t).weapons[0].shots, 0u);
    f.step(21);
    CHECK_EQ(f.at(t).weapons[0].shots, 21u);
    const float dt = static_cast<float>(1.0 / 30.0);
    CHECK_NEAR(f.at(s).health, 1000.0f - 21 * 17.5f * dt, 1e-3f);
    // Außer Reichweite senkt er den Kopf und steht so lange; ist das Ziel vorher zurück, flammt er sofort.
    f.at(s).place({30.0f, 0, 0}, 0.0f);
    f.step(10);
    CHECK(f.weapons.halted(t));
    f.at(s).place({1.0f, 0, 0}, 0.0f);
    f.step(1);
    CHECK_EQ(f.at(t).weapons[0].shots, 22u);
    // Nach 0,91 s ist der Kopf unten: wieder 0,3 s Vorlauf.
    f.at(s).place({30.0f, 0, 0}, 0.0f);
    f.step(30);
    CHECK(!f.weapons.halted(t));
    f.at(s).place({1.0f, 0, 0}, 0.0f);
    f.step(9);
    CHECK_EQ(f.at(t).weapons[0].shots, 22u);
    f.step(1);
    CHECK_EQ(f.at(t).weapons[0].shots, 23u);
}

TEST("game: Waffen Flamme trifft alle Gegner am Strahl, keinen Kameraden (#3858)") {
    Fixture f;
    const UnitId t = f.add(25, UnitKind::Bug, Side::Computer, {0, 0, 0});
    CHECK_EQ(f.weapons.equip(f.at(t)), 1);
    const UnitId aim = f.add(122, UnitKind::Soldier, Side::Human, {10, 0, 0}, 1000.0f);
    const UnitId beside = f.add(122, UnitKind::Soldier, Side::Human, {6, 2.5f, 0}, 1000.0f);  // neben dem Strahl
    const UnitId wide = f.add(122, UnitKind::Soldier, Side::Human, {10, 4.0f, 0}, 1000.0f);   // außerhalb von Radius 3
    const UnitId bug = f.add(25, UnitKind::Bug, Side::Computer, {5, 2.0f, 0}, 1000.0f);
    f.at(t).order.kind = OrderKind::Attack;
    f.at(t).order.target = aim;
    f.step(10);
    CHECK(f.at(aim).health < 1000.0f);
    CHECK_EQ(f.at(beside).health, f.at(aim).health);
    CHECK_EQ(f.at(wide).health, 1000.0f);
    CHECK_EQ(f.at(bug).health, 1000.0f);
}

TEST("game: Waffen außer Reichweite und zu nah kein Schuss") {
    Fixture f;
    const UnitId s = add_soldier(f, {0, 0, 0});
    const UnitId far = f.add(26, UnitKind::Bug, Side::Computer, {40, 0, 0});
    f.step(10);
    // Erfasst (RANGE des Soldaten 80), aber außer Reichweite der Waffe (30): Bit 4, kein Schuss.
    CHECK_EQ(f.at(s).target, far);
    CHECK_EQ(f.count(EventKind::WeaponFired), 0);
    REQUIRE(f.weapons.runtime(s, 0) != nullptr);
    CHECK((f.weapons.runtime(s, 0)->last_check & FireOutOfRange) != 0);
    CHECK_EQ(f.at(s).weapons[0].ammo, 750);
    // Zu nah: Mindestabstand 1.5 m der Smart Rifle (Abstand Mündung zum Zielpunkt).
    f.at(far).place({1.0f, 0, 0.2f}, 0.0f);
    f.at(far).height = 2.0f;
    f.step(5);
    CHECK_EQ(f.count(EventKind::WeaponFired), 0);
    CHECK((f.weapons.runtime(s, 0)->last_check & FireTooClose) != 0);
    // Außerhalb der Erfassung (RANGE 80): kein Ziel.
    f.at(far).place({100.0f, 0, 0}, 0.0f);
    f.step(1);
    CHECK_EQ(f.at(s).target, kNoUnit);
}

TEST("game: Waffen Sichtlinie über den Strahltest") {
    Fixture f;
    // Wand bei x = 5 für alle Strecken, die sie kreuzen.
    f.weapons.set_ray_test([](vec3 a, vec3 b) -> std::optional<float> {
        if ((a.x - 5.0f) * (b.x - 5.0f) > 0.0f) return std::nullopt;
        return length(b - a) * (5.0f - a.x) / (b.x - a.x);
    });
    const UnitId s = add_soldier(f, {0, 0, 0});
    f.add(26, UnitKind::Bug, Side::Computer, {10, 0, 0});
    f.step(5);
    CHECK_EQ(f.count(EventKind::WeaponFired), 0);
    CHECK((f.weapons.runtime(s, 0)->last_check & FireNoSight) != 0);
    // Eine Einheit dazwischen versperrt die Sicht ebenso (fn_4a6340, Kugelbaum).
    Fixture g;
    add_soldier(g, {0, 0, 0});
    g.add(26, UnitKind::Bug, Side::Computer, {10, 0, 0});
    g.add(122, UnitKind::Soldier, Side::Human, {5, 0, 0});
    g.step(3);
    CHECK_EQ(g.count(EventKind::WeaponFired), 0);
}

TEST("game: Waffen Sichtlinie auf den Schneehügel: sein Kartenobjekt versperrt nicht (fn_4a6340)") {
    Fixture f;
    // Die Welt (Kartenobjekt des Hügels) versperrt bei x = 5; der Hügel (Typ 30, Klasse 0xeb) übergeht sein eigenes.
    f.weapons.set_ray_test([](vec3 a, vec3 b) -> std::optional<float> {
        if ((a.x - 5.0f) * (b.x - 5.0f) > 0.0f) return std::nullopt;
        return length(b - a) * (5.0f - a.x) / (b.x - a.x);
    });
    f.weapons.set_own_ray_test([](vec3, vec3, std::string_view cls, vec3) -> std::optional<float> {
        CHECK(cls == "Snow Mound");
        return std::nullopt;
    });
    const UnitId s = add_soldier(f, {0, 0, 0}, 158);  // nur die Flammenwerfer 0x9e/0x9f dürfen auf Typ 0x1e feuern
    const UnitId m = f.add(30, UnitKind::Structure, Side::Computer, {10, 0, 0}, 150.0f);
    f.at(s).order.kind = OrderKind::Attack;
    f.at(s).order.target = m;
    f.step(5);
    CHECK_EQ(f.at(s).target, m);
    CHECK((f.weapons.runtime(s, 0)->last_check & FireNoSight) == 0);
    CHECK(f.count(EventKind::WeaponFired) > 0);
}

TEST("game: Waffen Fehlschuss setzt die Abklingzeit nicht zurück (ORIGINAL)") {
    Fixture f;
    f.attr.rows[122].stats.acc = -40;  // trunc(-40) + 40 = 0 < rand() % 100 + 1: jeder Wurf verfehlt
    const UnitId s = add_soldier(f, {0, 0, 0});
    const UnitId b = f.add(26, UnitKind::Bug, Side::Computer, {10, 0, 0});
    f.step(30);
    // Ohne Rücksetzen der Zeit feuert die Waffe nach dem ersten Fehlschuss in jedem Tick wieder.
    CHECK_EQ(f.at(s).weapons[0].shots, 30u);
    CHECK_EQ(f.weapons.counters().misses, 30u);
    CHECK_EQ(f.at(s).weapons[0].ammo, 720);  // Munition auch beim Fehlschuss
    CHECK_NEAR(f.at(b).health, 100.0f, 0.0f);
    CHECK_EQ(f.count(EventKind::UnitDamaged), 0);
    CHECK_EQ(f.weapons.runtime(s, 0)->last_check, static_cast<uint32_t>(FireMissed));
}

TEST("game: Waffen ohne Munition kein Schuss") {
    Fixture f;
    f.attr.rows[7].stats.ammo = 0;  // leere Magazine (ohne NumClips gälten 5 Magazine, mode_value_42e260)
    const UnitId s = add_soldier(f, {0, 0, 0});
    f.add(26, UnitKind::Bug, Side::Computer, {10, 0, 0});
    CHECK_EQ(f.at(s).weapons[0].ammo, 0);
    f.step(3);
    CHECK_EQ(f.count(EventKind::WeaponFired), 0);
    CHECK((f.weapons.runtime(s, 0)->last_check & FireNoAmmo) != 0);
}

// ---------------------------------------------------------------- Modi und Aufträge

TEST("game: Waffen Verhaltensmodi") {
    CHECK_EQ(original_mode(Behaviour::Stealth), 0);
    CHECK_EQ(original_mode(Behaviour::Normal), 1);
    CHECK_EQ(original_mode(Behaviour::Aggressive), 2);
    CHECK_EQ(original_mode(Behaviour::Berserk), 3);

    // Ohne Auftrag: Tarnung und Normal lassen den Arbeiter-Bug (27) aus, Angriffslust und Berserker nicht.
    for (const Behaviour m : {Behaviour::Stealth, Behaviour::Normal, Behaviour::Aggressive, Behaviour::Berserk}) {
        Fixture f;
        const UnitId s = add_soldier(f, {0, 0, 0});
        f.at(s).behaviour = m;
        f.add(27, UnitKind::Bug, Side::Computer, {10, 0, 0});
        f.step(3);
        const bool fires = m == Behaviour::Aggressive || m == Behaviour::Berserk;
        CHECK_EQ(f.count(EventKind::WeaponFired) > 0, fires);
    }

    // Unterwegs (Auftrag Move, dispatch_by_mode64_429e90): Tarnung bis 7.5 m, Angriffslust bis 12 m, Normal weiter.
    struct Case {
        Behaviour mode;
        float dist;
        bool fires;
    };
    const Case cases[] = {
        {Behaviour::Stealth, 7.0f, true},      {Behaviour::Stealth, 8.0f, false}, {Behaviour::Aggressive, 11.0f, true},
        {Behaviour::Aggressive, 13.0f, false}, {Behaviour::Normal, 20.0f, true},  {Behaviour::Berserk, 20.0f, true},
    };
    for (const Case& c : cases) {
        Fixture f;
        const UnitId s = add_soldier(f, {0, 0, 0});
        Unit& u = f.at(s);
        u.behaviour = c.mode;
        u.order.kind = OrderKind::Move;
        u.order.point = {c.dist, 50, 0};
        u.yaw = 0.0f;  // Blick nach +x zum Gegner (unterwegs dreht die Waffe die Einheit nicht)
        f.add(26, UnitKind::Bug, Side::Computer, {c.dist, 0, 0});
        f.step(2);
        CHECK_EQ(f.count(EventKind::WeaponFired) > 0, c.fires);
    }

    // Getarnte Gegner erfasst eine Einheit nur bis zur halben RANGE (Antwort 0x250 = 0.5): 50 m > 80 * 0.5.
    Fixture g;
    const UnitId s = add_soldier(g, {0, 0, 0});
    const UnitId enemy = g.add(122, UnitKind::Soldier, Side::Computer, {50, 0, 0});
    g.at(enemy).behaviour = Behaviour::Stealth;
    g.step(1);
    CHECK_EQ(g.at(s).target, kNoUnit);
    g.at(enemy).behaviour = Behaviour::Normal;
    g.step(1);
    CHECK_EQ(g.at(s).target, enemy);
}

TEST("game: Waffen Auftrag Attack") {
    Fixture f;
    const UnitId s = add_soldier(f, {0, 0, 0});
    const UnitId worker = f.add(27, UnitKind::Bug, Side::Computer, {10, 0, 0}, 1.0f);
    Unit& u = f.at(s);
    u.behaviour = Behaviour::Stealth;  // ohne Auftrag kein Ziel (Typ 27) ...
    f.step(2);
    CHECK_EQ(f.count(EventKind::WeaponFired), 0);
    u.order.kind = OrderKind::Attack;  // ... mit Auftrag schon
    u.order.target = worker;
    f.step(30);
    CHECK(!f.at(worker).alive());
    CHECK_EQ(f.at(worker).killer, s);
    CHECK_EQ(f.count(EventKind::UnitKilled), 1);
    // Ziel tot: Auftrag beendet (unit_command_update_424f70 Fall 1, entry_pop_last_49afd0).
    CHECK(f.at(s).order.kind == OrderKind::None);
    CHECK_EQ(f.at(s).target, kNoUnit);
    // Eigene Partei ist kein Ziel, auch nicht mit Auftrag.
    const UnitId friend_id = f.add(122, UnitKind::Soldier, Side::Human, {10, 5, 0});
    f.at(s).order.kind = OrderKind::Attack;
    f.at(s).order.target = friend_id;
    const int before = f.count(EventKind::WeaponFired);
    f.step(5);
    CHECK_EQ(f.count(EventKind::WeaponFired), before);
}

// ---------------------------------------------------------------- Nahkampf

TEST("game: Waffen Nahkampf der Bugs") {
    Fixture f;
    const UnitId bug = f.add(26, UnitKind::Bug, Side::Computer, {0, 0, 0}, 35.0f);
    f.weapons.equip(f.at(bug));
    const UnitId soldier = f.add(122, UnitKind::Soldier, Side::Human, {4.0f, 0, 0}, 50.0f);
    Unit& b = f.at(bug);
    b.order.kind = OrderKind::Attack;
    b.order.target = soldier;
    // Takt des Kriegers (0x44bc94, anim_event_44fad0): Angriffsanimation 1 / SPD = 2 s plus "attackpause" 3840 / 4800
    // s, der Treffer bei Bild 7 von 23 bzw. 9 von 26 (hier das Mittel, 0,65 s nach Beginn).
    CHECK_NEAR(f.weapons.runtime(bug, 0)->interval, 2.0f + 3840.0f / 4800.0f, 1e-6f);
    f.step(19);
    CHECK_EQ(f.weapons.counters().melee, 0u);
    CHECK(f.weapons.halted(bug));  // während des Angriffs steht er (Bit 0x2000)
    f.step(2);
    // Reichweite SIZE 1.2 + RANGE 2 + SIZE des Ziels 1.1 = 4.3 m; Schaden HP -8 durch SPD 0.5 = 16, ohne Wurf.
    CHECK_EQ(f.weapons.counters().melee, 1u);
    CHECK_NEAR(f.at(soldier).health, 34.0f, 1e-4f);
    CHECK_EQ(f.count(EventKind::WeaponFired), 1);
    CHECK_EQ(f.proj.projectiles().size(), 0u);  // kein Geschoss
    f.step(83);                                 // Tick 104: noch vor dem Treffer des zweiten Angriffs
    CHECK_EQ(f.weapons.counters().melee, 1u);
    f.step(2);
    CHECK_EQ(f.weapons.counters().melee, 2u);
    // Außer Reichweite: kein neuer Angriff.
    f.at(soldier).place({5.0f, 0, 0}, 0.0f);
    f.step(120);
    CHECK_EQ(f.weapons.counters().melee, 2u);
    CHECK((f.weapons.runtime(bug, 0)->last_check & FireOutOfRange) != 0);
    // Bugs suchen ihr Ziel nicht selbst (KI): ohne Auftrag und ohne target kein Schlag.
    f.at(soldier).place({3.0f, 0, 0}, 0.0f);
    f.at(bug).order.kind = OrderKind::None;
    f.at(bug).target = kNoUnit;
    f.step(90);
    CHECK_EQ(f.weapons.counters().melee, 2u);
    // Mit Ziel der KI schon.
    f.at(bug).target = soldier;
    f.step(22);
    CHECK_EQ(f.weapons.counters().melee, 3u);
}

// ---------------------------------------------------------------- Klappziele

TEST("game: Waffen Klappziele aufklappen, treffen, zählen") {
    Fixture f;
    const UnitId s = add_soldier(f, {0, 0, 0});
    const UnitId t1 = f.add(44, UnitKind::Structure, Side::Computer, {10, 0, 0}, 40.0f);
    const UnitId t2 = f.add(44, UnitKind::Structure, Side::Computer, {10, 8, 0}, 40.0f);
    // Wie C1M1A beim Anlegen: Aufklappen bei Nähe sperren (0x241 mit 0).
    CHECK_EQ(f.weapons.enable_targets(f.units, 44, false), 2);
    f.step(3);
    CHECK(!f.weapons.target_raised(t1));
    CHECK_EQ(f.count(EventKind::WeaponFired), 0);  // abgeklappt: kein Ziel
    CHECK_EQ(f.at(t1).anim, UnitAnim::Special);
    // 0x23b mit 1 (Ereignis 0x1000000 des Skripts): aufklappen.
    CHECK_EQ(f.weapons.raise_targets(f.units, 44, true, f.tick), 2);
    CHECK(f.weapons.target_raised(t1));
    CHECK_EQ(f.at(t1).anim, UnitAnim::Idle);
    f.step(420);
    // Beide fallen (Smart Rifle, Faktor 1 ohne Tabelle: 0.6 je Treffer, 40 HP).
    CHECK(!f.at(t1).alive());
    CHECK(!f.at(t2).alive());
    CHECK_EQ(f.count(EventKind::UnitKilled), 2);
    for (const GameEvent& e : f.log)
        if (e.kind == EventKind::UnitKilled) {
            CHECK_EQ(e.a, 44);
            CHECK_EQ(e.other, s);
        }
    CHECK(!f.weapons.target_raised(t1));
    // Steuerung über Marken des Skripts (ScriptSignal, a = Typ, b = 0/1), gelesen im nächsten Tick.
    const UnitId t3 = f.add(44, UnitKind::Structure, Side::Computer, {10, -8, 0}, 40.0f);
    GameEvent lock;  // ohne Sperre klappte t3 auf, weil der Soldat näher als 30 m steht
    lock.kind = EventKind::ScriptSignal;
    lock.text = std::string(kSignalPopEnable);
    lock.a = 44;
    lock.b = 0;
    f.events.push(lock);
    f.step(1);
    CHECK(!f.weapons.target_raised(t3));
    GameEvent up;
    up.kind = EventKind::ScriptSignal;
    up.text = std::string(kSignalPopRaise);
    up.a = 44;
    up.b = 1;
    f.events.push(up);
    f.step(1);
    CHECK(f.weapons.target_raised(t3));
    // Passende Waffe: kein Signal 0x932.
    for (const GameEvent& e : f.log) CHECK(!(e.kind == EventKind::ScriptSignal && e.a == 0x932));
}

TEST("game: Waffen Klappziele bei Nähe und nach 30 Sekunden") {
    Fixture f;
    const UnitId t = f.add(44, UnitKind::Structure, Side::Computer, {0, 0, 0}, 40.0f);
    const UnitId s = f.add(122, UnitKind::Soldier, Side::Human, {40, 0, 0});  // ohne Waffe
    f.step(2);
    CHECK(!f.weapons.target_raised(t));
    f.at(s).behaviour = Behaviour::Stealth;  // getarnt: Antwort 0x255 ist 0, das Ziel bleibt unten
    f.at(s).place({20, 0, 0}, 0.0f);         // 20² = 400 <= 900
    f.step(2);
    CHECK(!f.weapons.target_raised(t));
    f.at(s).behaviour = Behaviour::Normal;  // ein Terraner in der Nähe, nicht getarnt
    f.step(1);
    CHECK(f.weapons.target_raised(t));
    f.at(s).place({40, 0, 0}, 0.0f);
    f.step(890);  // knapp unter 30 s: noch oben
    CHECK(f.weapons.target_raised(t));
    f.step(20);  // 0x55c3bc = 30 s ohne Nähe: abgeklappt
    CHECK(!f.weapons.target_raised(t));
    // Gesperrt (0x241 mit 0): keine Reaktion auf Nähe.
    f.weapons.enable_targets(f.units, 44, false);
    f.at(s).place({5, 0, 0}, 0.0f);
    f.step(3);
    CHECK(!f.weapons.target_raised(t));
}

TEST("game: Waffen Klappziel meldet falsche Waffe") {
    Fixture f;
    f.attr.rows[122].stats.acc = 100;
    const UnitId s = f.add(122, UnitKind::Soldier, Side::Human, {0, 0, 0});
    const TypeId gl[] = {160};
    f.weapons.equip(f.at(s), gl);
    const UnitId t = f.add(44, UnitKind::Structure, Side::Computer, {20, 0, 0}, 40.0f);
    f.at(t).height = 3.0f;  // Zielpunkt 2.5 m über der Lage (0x24d) liegt im Zylinder
    f.weapons.enable_targets(f.units, 44, false);
    f.weapons.raise_targets(f.units, 44, true, f.tick);
    f.at(s).order.kind = OrderKind::Attack;  // Granaten nur auf Befehl (first_entry_type_in_set_42cfa0)
    f.at(s).order.target = t;
    f.step(30);  // Granate fliegt 40 m/s, trifft nach rund 0.5 s
    bool wrong = false;
    for (const GameEvent& e : f.log)
        if (e.kind == EventKind::ScriptSignal && e.text == kSignalPopWrongWeapon && e.unit == t) wrong = true;
    CHECK(wrong);
    CHECK(!f.at(t).alive());  // 50 Schaden sofort (Flag 0x100) gegen 40 HP
}

// ---------------------------------------------------------------- Debug-Schnittstelle

TEST("game: Waffen Debug-Befehl weapons") {
    debug::Registry reg;  // vor den angemeldeten Objekten: sie melden sich beim Zerstören ab
    Fixture f;
    f.weapons.register_debug(reg);
    const UnitId s = add_soldier(f, {0, 0, 0});
    f.at(s).label = "Cadet";
    f.add(26, UnitKind::Bug, Side::Computer, {10, 0, 0}, 1000.0f);
    f.step(4);
    const debug::Handler* h = reg.find("weapons");
    REQUIRE(h != nullptr);
    debug::Output out;
    const debug::Args args;
    const debug::Outcome o = (*h)(args, out);
    CHECK(o.kind() == debug::Outcome::Kind::Done);
    const std::vector<std::string>& lines = out.lines();
    auto has = [&](const char* s) {
        for (const std::string& l : lines)
            if (l.find(s) != std::string::npos) return true;
        return false;
    };
    CHECK(has("einheit 1 Cadet platz 0: waffe 190 ST_UNIT_TYPE_WEAPON_SMARTRIFLE_0"));
    CHECK(has("reichweite 30.0 min 1.50 takt 0.100"));
    CHECK(has("schüsse 2"));
    CHECK(has("ziel 2"));
    CHECK(has("bewaffnet: 1"));
    CHECK(has("geschosse: 0"));
    CHECK(has("treffer: 2"));
    CHECK(has("tote: 0"));
}

// ---------------------------------------------------------------- Werte gegen die Exe

TEST("game: Waffenklassen und Einzelwerte gegen die Exe") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    auto f32 = [&](uint32_t va) {
        auto b = exe.bytes(va, 4);
        float v = -12345.0f;
        if (b.size() == 4) std::memcpy(&v, b.data(), 4);
        return v;
    };
    auto f64 = [&](uint32_t va) {
        auto b = exe.bytes(va, 8);
        double v = -12345.0;
        if (b.size() == 8) std::memcpy(&v, b.data(), 8);
        return v;
    };
    for (const WeaponClassEntry& e : weapon_class_table()) {
        if (e.min_range_at) CHECK_EQ(f32(e.min_range_at), e.min_range);
        if (e.cone_at) {
            if (e.cone_double)
                CHECK_NEAR(f64(e.cone_at), static_cast<double>(e.cone_cos), 1e-7);
            else
                CHECK_EQ(f32(e.cone_at), e.cone_cos);
        }
        if (e.fixed_accuracy_at) CHECK_EQ(f32(e.fixed_accuracy_at), e.fixed_accuracy);
        // Die Nachrichtenfunktion beginnt dort (erste Bytes wie im Nachbau: SUB ESP bzw. MOV EAX,[ESP+4]).
        CHECK(exe.bytes(e.handler, 1).size() == 1);
    }
    // Typkatalog: Klassen der Waffen und Klappziele, wie weapon_class sie erwartet.
    const TypeCatalog cat(type_table());
    CHECK_EQ(cat.entry(167)->class_id, 0x9c);
    CHECK_EQ(cat.entry(185)->class_id, 0xa1);
    CHECK_EQ(cat.entry(190)->class_id, 0xa0);
    CHECK_EQ(cat.entry(160)->class_id, 0x9b);
    CHECK_EQ(cat.entry(148)->class_id, 0xa6);
    CHECK_EQ(cat.entry(156)->class_id, 0x9e);
    CHECK_EQ(cat.entry(157)->class_id, 0x9e);
    CHECK_EQ(cat.entry(165)->class_id, 0x9d);
    CHECK_EQ(cat.entry(166)->class_id, 0x9d);
    CHECK_EQ(cat.entry(176)->class_id, 0x9f);
    CHECK_EQ(cat.entry(177)->class_id, 0x9f);
    CHECK_EQ(cat.entry(178)->class_id, 0xda);
    CHECK_EQ(cat.entry(179)->class_id, 0xda);
    CHECK_EQ(cat.entry(188)->class_id, 0xed);
    CHECK_EQ(cat.entry(189)->class_id, 0xed);
    CHECK_EQ(cat.entry(158)->class_id, 0xa2);
    CHECK_EQ(cat.entry(159)->class_id, 0xa2);
    for (int t = 42; t <= 44; ++t) CHECK_EQ(cat.entry(t)->class_id, kPopTargetClass);
    for (const WeaponConstant& c : weapon_constants()) {
        switch (c.kind) {
            case ConstantKind::F32:
                CHECK_EQ(static_cast<double>(f32(c.address)), c.value);
                break;
            case ConstantKind::F64:
                CHECK_EQ(f64(c.address), c.value);
                break;
            case ConstantKind::U8: {
                auto b = exe.bytes(c.address, 1);
                REQUIRE(b.size() == 1);
                CHECK_EQ(static_cast<double>(b[0]), c.value);
                break;
            }
            case ConstantKind::U32:
                CHECK_EQ(static_cast<double>(exe.u32(c.address)), c.value);
                break;
        }
    }
    // Seit Welle 8: Fanggewehr, Netz, Plasma-Bug und Granate.
    CHECK_EQ(cat.entry(186)->class_id, 0xd8);
    CHECK_EQ(cat.entry(187)->class_id, 0xd8);
    CHECK_EQ(cat.entry(89)->class_id, 0xd9);
    CHECK_EQ(cat.entry(153)->class_id, 0xac);
    CHECK_EQ(cat.entry(76)->class_id, 0xad);
    CHECK_EQ(cat.entry(80)->class_id, 0xb0);
    CHECK_EQ(cat.entry(40)->class_id, 0xba);  // Fangschiff ST_UNIT_TYPE_PE_CAPTURESHIP (entry_ba_message_50de30)
    CHECK_EQ(exe.cstring(0x56b0c0), std::string(kCaptureSequencePath));
    CHECK_EQ(exe.cstring(0x589e54), std::string(kCapturePickupCommand));
    CHECK_EQ(exe.u32(0x589de0), 0x589e54u);  // Paar (Name, Index) der Befehlstabelle 0x589dc8
}

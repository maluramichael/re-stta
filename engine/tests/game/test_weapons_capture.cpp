// Tests für das Fanggerät (seit Welle 8, w8-waffen): Fanggewehr (Klasse 0xd8), Netz (Klasse 0xd9), gefangener Bug,
// Abholen über die Sequenz des Fangschiffs (Klasse 0xba), Zielwahl nach Waffe (cmd_allowed_for_type_429d40) und der
// Debug-Befehl. Erfundene Attributzeilen, außer im Datentest (RESTTA_DATA).
#include "test.h"

#include "core/debug_commands.h"
#include "core/files.h"
#include "game/events.h"
#include "game/projectiles.h"
#include "game/units/attr_table.h"
#include "game/units/type_catalog.h"
#include "game/units/weapon_mods.h"
#include "game/weapon_table.h"
#include "game/weapons.h"
#include "weapon_test_support.h"

#include <string>
#include <vector>

using namespace restta;
using namespace restta::game;
using namespace restta::game::units;

namespace {

constexpr TypeId kSoldier = 122;
constexpr TypeId kCaptureGun = 186;  // ST_UNIT_TYPE_WEAPON_SPECIMENCAPTURE_0, Klasse 0xd8
constexpr TypeId kCaptureAmmo = 11;  // ST_UNIT_TYPE_AMMO_SPECIAL
constexpr TypeId kNet = 89;          // ST_UNIT_TYPE_PROJECTILE_CAPTURE_0, Klasse 0xd9
constexpr TypeId kHopper = 0x13;     // ST_UNIT_TYPE_BUG_HOPPER
constexpr TypeId kHopperClaw = 145;  // ST_UNIT_TYPE_WEAPON_BUG_CLAW_HOPPER, Klasse 0xa6
constexpr TypeId kRifle = 190;       // Smart Rifle, Klasse 0xa0
constexpr TypeId kBughole = 34;      // ST_UNIT_TYPE_PE_BUGHOLE
constexpr TypeId kPlasmaBug = 21;    // ST_UNIT_TYPE_BUG_PLASMA (nicht fangbar)

AttrRecord& row(AttrTable& t, TypeId id) {
    t.present[static_cast<size_t>(id)] = true;
    AttrRecord& r = t.rows[static_cast<size_t>(id)];
    r.id = id;
    return r;
}

AttrTable make_attr() {
    AttrTable t;
    AttrRecord& mi = row(t, kSoldier);
    mi.stats.acc = 20;
    mi.stats.range = 80;
    mi.stats.size = 1.1f;
    mi.stats.hp = 50;
    mi.flags = kFlagTerran;
    AttrRecord& gun = row(t, kCaptureGun);
    gun.flags = kFlagPlayerItem | kFlagWeapon;
    gun.stats.range = 80;
    gun.stats.spd = 0.2f;  // Takt 1 / SPD = 5 s
    gun.stats.ammo = -1;
    gun.num_clips = 5;
    gun.links = {kCaptureAmmo};
    AttrRecord& ammo = row(t, kCaptureAmmo);
    ammo.flags = kFlagAmmo;
    ammo.stats.ammo = 2;
    ammo.links = {kNet, 90};
    AttrRecord& net = row(t, kNet);
    net.flags = kFlagProjectile;
    net.stats.hp = 1000;  // Gesundheit des Netzes, verliert 1 % je Sekunde: 100 s
    net.stats.spd = 30;   // Flug mit 2 · SPD = 60 m/s
    AttrRecord& hop = row(t, kHopper);
    hop.flags = kFlagArachnid;
    hop.stats.hp = 40;
    hop.stats.range = 80;
    hop.stats.size = 1.25f;
    hop.links = {kHopperClaw};
    AttrRecord& claw = row(t, kHopperClaw);
    claw.flags = kFlagWeapon;
    claw.stats.hp = -8;
    claw.stats.arm = -8;
    claw.stats.range = 2;
    claw.stats.spd = 0.5f;
    claw.stats.size = 1.2f;
    AttrRecord& sr = row(t, kRifle);
    sr.flags = kFlagPlayerItem | kFlagWeapon;
    sr.stats.hp = -6;
    sr.stats.arm = -6;
    sr.stats.range = 30;
    sr.stats.spd = 10;
    sr.stats.ammo = -1;
    sr.num_clips = 5;
    sr.links = {7};
    AttrRecord& bullet = row(t, 7);
    bullet.flags = kFlagAmmo;
    bullet.stats.ammo = 150;
    AttrRecord& hole = row(t, kBughole);
    hole.stats.hp = 150;
    AttrRecord& plasma = row(t, kPlasmaBug);
    plasma.flags = kFlagArachnid;
    plasma.stats.hp = 300;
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
    std::vector<GameEvent> log;
    uint64_t cursor = 0;

    UnitId add(TypeId type, UnitKind kind, Side side, vec3 pos, float health = 100.0f) {
        return units.add(make_unit({type, kind, side, pos, health}));
    }
    UnitId soldier(vec3 pos, TypeId weapon) {
        const UnitId id = add(kSoldier, UnitKind::Soldier, Side::Human, pos);
        const TypeId w[] = {weapon};
        weapons.equip(*units.find(id), w);
        return id;
    }
    Unit& at(UnitId id) { return *units.find(id); }
    // Das Fanggewehr ist eine Sonderwaffe: Es schießt nur auf einen Befehl, einen Schuss je Befehl.
    void attack(UnitId who, UnitId target) {
        Unit& u = at(who);
        u.order.kind = OrderKind::Attack;
        u.order.target = target;
    }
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
    const GameEvent* first(EventKind k) const {
        for (const GameEvent& e : log)
            if (e.kind == k) return &e;
        return nullptr;
    }
    // Bis BugCaptured, höchstens n Ticks.
    bool step_until_captured(int n) {
        for (int i = 0; i < n; ++i) {
            step();
            if (first(EventKind::BugCaptured)) return true;
        }
        return false;
    }
};

}  // namespace

TEST("game: Fang Fanggewehr fängt einen Hopper (BugCaptured)") {
    Fixture f;
    const UnitId s = f.soldier({0, 0, 0}, kCaptureGun);
    const UnitId h = f.add(kHopper, UnitKind::Bug, Side::Computer, {20, 0, 0}, 40.0f);
    f.weapons.equip(f.at(h));
    // Takt 1 / SPD = 5 s, Mindestabstand 3 m (0x46bcef), feste Treffsicherheit 100 (0x46bcea).
    REQUIRE(f.weapons.runtime(s, 0) != nullptr);
    CHECK_NEAR(f.weapons.runtime(s, 0)->interval, 5.0f, 1e-5f);
    CHECK_NEAR(f.at(s).weapons[0].min_range, 3.0f, 0.0f);
    CHECK_EQ(f.at(s).weapons[0].ammo, 10);  // 5 Magazine zu AMMO 2
    f.attack(s, h);
    f.step(1);
    // Erster Tick: Schuss, das Netz (erstes Kind der Munition, Typ 89) fliegt.
    CHECK_EQ(f.count(EventKind::WeaponFired), 1);
    REQUIRE(f.proj.projectiles().size() == 1u);
    CHECK(f.proj.projectiles()[0].flight == ProjectileFlight::Homing);
    CHECK_EQ(f.proj.projectiles()[0].type, kNet);
    CHECK_NEAR(f.proj.projectiles()[0].speed, 60.0f, 1e-4f);
    CHECK_EQ(f.at(s).weapons[0].ammo, 9);
    CHECK(f.at(s).order.kind == OrderKind::None);  // ein Schuss je Befehl
    REQUIRE(f.step_until_captured(30));
    const GameEvent* c = f.first(EventKind::BugCaptured);
    CHECK_EQ(c->unit, h);
    CHECK_EQ(c->other, s);
    CHECK_EQ(c->a, kHopper);  // 0x91d mit Typ 0x13
    CHECK(f.weapons.captured(h));
    CHECK(f.at(h).alive());
    CHECK(f.at(h).has(UnitScripted));
    // Das Netz macht keinen Schaden (0x4526a0 ruft fn_4a5280 nicht).
    CHECK_EQ(f.count(EventKind::UnitDamaged), 0);
    CHECK_NEAR(f.at(h).health, 40.0f, 0.0f);
    // Das Netz hängt am Bug und folgt ihm.
    REQUIRE(f.proj.projectiles().size() == 1u);
    CHECK_EQ(f.proj.projectiles()[0].holds, h);
    f.at(h).place({21, 1, 0}, 0.0f);
    f.step(1);
    CHECK_NEAR(f.proj.projectiles()[0].position.x, 21.0f, 1e-5f);
    // Ein gefangener Bug ist kein Ziel mehr (cmd_allowed_for_type_429d40): kein zweites Netz, kein Ziel.
    f.step(300);
    CHECK_EQ(f.weapons.counters().nets, 1u);
    CHECK_EQ(f.at(s).target, kNoUnit);
    CHECK_EQ(f.count(EventKind::BugCaptured), 1);
}

TEST("game: Fang gefangener Bug greift nicht an") {
    Fixture f;
    const UnitId s = f.soldier({0, 0, 0}, kCaptureGun);
    const UnitId h = f.add(kHopper, UnitKind::Bug, Side::Computer, {15, 0, 0}, 40.0f);
    f.weapons.equip(f.at(h));
    f.attack(s, h);
    REQUIRE(f.step_until_captured(30));
    // Ein Soldat direkt neben dem gefangenen Bug, der Bug hat ihn als Ziel (KI) und einen Befehl.
    const UnitId v = f.add(kSoldier, UnitKind::Soldier, Side::Human, {17, 0, 0}, 50.0f);
    Unit& bug = f.at(h);
    bug.target = v;
    bug.order.kind = OrderKind::Attack;
    bug.order.target = v;
    bug.velocity = {3, 0, 0};
    const uint64_t melee = f.weapons.counters().melee;
    f.step(60);
    CHECK_EQ(f.weapons.counters().melee, melee);
    CHECK_NEAR(f.at(v).health, 50.0f, 0.0f);
    CHECK(f.at(h).order.kind == OrderKind::None);
    CHECK_EQ(f.at(h).target, kNoUnit);
    CHECK_NEAR(length(f.at(h).velocity), 0.0f, 0.0f);
    (void)s;
    // Gegenprobe: ein freier Hopper schlägt zu.
    Fixture g;
    const UnitId h2 = g.add(kHopper, UnitKind::Bug, Side::Computer, {0, 0, 0}, 40.0f);
    g.weapons.equip(g.at(h2));
    const UnitId v2 = g.add(kSoldier, UnitKind::Soldier, Side::Human, {2, 0, 0}, 50.0f);
    g.at(h2).target = v2;
    g.step(1);
    CHECK_EQ(g.weapons.counters().melee, 1u);
    CHECK(g.at(v2).health < 50.0f);
}

TEST("game: Fang Abholen über die Sequenz des Fangschiffs (CaptureCollected)") {
    Fixture f;
    const UnitId s = f.soldier({0, 0, 0}, kCaptureGun);
    const UnitId h = f.add(kHopper, UnitKind::Bug, Side::Computer, {20, 0, 0}, 40.0f);
    f.attack(s, h);
    REQUIRE(f.step_until_captured(30));
    // Ohne Fang keine Anforderung.
    CHECK_EQ(f.weapons.request_pickup(f.units, f.events, s), 0);
    CHECK_EQ(f.at(s).credit.captured, 0);  // der Netztreffer allein zählt nicht
    // Anforderung wie entry_e1_message_493700 auf 0xf13: SequenceStart mit dem Bug als Darsteller.
    const int32_t seq = f.weapons.request_pickup(f.units, f.events, h);
    CHECK_EQ(seq, WeaponSystem::kCaptureSequenceBase + static_cast<int32_t>(h));
    CHECK_EQ(f.weapons.request_pickup(f.units, f.events, h), 0);  // schon angefordert
    // Mit der Anforderung ein Gefangener und 40 Erfahrung für den Hopper (0x453770).
    CHECK_EQ(f.at(s).credit.captured, 1);
    CHECK_EQ(f.at(s).credit.experience, 40);
    f.step(1);
    const GameEvent* st = f.first(EventKind::SequenceStart);
    REQUIRE(st != nullptr);
    CHECK_EQ(st->text, std::string(kCaptureSequencePath));
    CHECK_EQ(st->a, seq);
    CHECK_EQ(st->unit, h);
    CHECK_EQ(f.proj.capture_of(h)->pickup_requested, true);
    // Andere Befehle der Sequenz holen nichts ab.
    GameEvent fly;
    fly.kind = EventKind::SequenceMessage;
    fly.text = "CapShipFly";
    f.events.push(fly);
    f.step(1);
    CHECK_EQ(f.count(EventKind::CaptureCollected), 0);
    // Befehl 3 "CapShipPickUpBug" (specimen_capture.sse, Schlüssel 53120): 0x91f, der Bug verschwindet.
    GameEvent pick;
    pick.kind = EventKind::SequenceMessage;
    pick.text = "CapShipPickUpBug";
    pick.b = seq;
    f.events.push(pick);
    f.step(1);
    const GameEvent* col = f.first(EventKind::CaptureCollected);
    REQUIRE(col != nullptr);
    CHECK_EQ(col->unit, h);
    CHECK_EQ(col->a, kHopper);
    CHECK_EQ(col->b, 1);
    CHECK_EQ(f.at(s).credit.captured, 1);  // einmal je Netz
    CHECK(f.at(h).has(UnitHidden));
    CHECK(!f.weapons.captured(h));
    CHECK(f.proj.capture_of(h)->collected);
    CHECK_EQ(f.proj.projectiles().size(), 0u);  // Netz weg
    CHECK_EQ(f.weapons.counters().collected, 1u);
    // Ein zweiter Befehl holt nichts mehr.
    f.events.push(pick);
    f.step(1);
    CHECK_EQ(f.count(EventKind::CaptureCollected), 1);
    CHECK_EQ(f.weapons.request_pickup(f.units, f.events, h), 0);
}

TEST("game: Fang Abholen über die Nummer 0x91f und über einen Befehl auf den Bug") {
    Fixture f;
    const UnitId s = f.soldier({0, 0, 0}, kCaptureGun);
    const UnitId h = f.add(kHopper, UnitKind::Bug, Side::Computer, {20, 0, 0}, 40.0f);
    f.attack(s, h);
    REQUIRE(f.step_until_captured(30));
    // Befehl Attack des Spielers auf den gefangenen Bug: Anforderung (vermutet HUD Modus 9), der Befehl entfällt.
    f.at(s).order.kind = OrderKind::Attack;
    f.at(s).order.target = h;
    f.step(1);
    CHECK_EQ(f.count(EventKind::SequenceStart), 1);
    CHECK(f.at(s).order.kind == OrderKind::None);
    CHECK_EQ(f.weapons.counters().pickups, 1u);
    // Abspieler meldet die Nachricht des Schiffs mit der Nummer des Originals, ohne Kennung: ältester Fang.
    GameEvent m;
    m.kind = EventKind::SequenceMessage;
    m.a = kCapturePickupMessage;
    f.events.push(m);
    f.step(1);
    CHECK_EQ(f.count(EventKind::CaptureCollected), 1);
    // Sequenz endet ohne Abholen: wieder anforderbar.
    Fixture g;
    const UnitId gunner2 = g.soldier({0, 0, 0}, kCaptureGun);
    const UnitId h2 = g.add(kHopper, UnitKind::Bug, Side::Computer, {20, 0, 0}, 40.0f);
    g.attack(gunner2, h2);
    REQUIRE(g.step_until_captured(30));
    const int32_t seq = g.weapons.request_pickup(g.units, g.events, h2);
    GameEvent end;
    end.kind = EventKind::SequenceEnded;
    end.a = seq;
    g.events.push(end);
    g.step(1);
    CHECK(!g.proj.capture_of(h2)->pickup_requested);
    CHECK_EQ(g.weapons.request_pickup(g.units, g.events, h2), seq);
}

TEST("game: Fang Netz vergeht nach 100 s, dann kein Abholen") {
    Fixture f;
    const UnitId gunner = f.soldier({0, 0, 0}, kCaptureGun);
    const UnitId h = f.add(kHopper, UnitKind::Bug, Side::Computer, {20, 0, 0}, 40.0f);
    f.attack(gunner, h);
    REQUIRE(f.step_until_captured(30));
    // Gesundheit 1000, Verlust HP · 0.01 = 10 je Sekunde (0x452814): nach 100 s weg.
    f.step(29 * 100);
    CHECK(f.proj.capture_of(h)->net_alive);
    f.step(4 * 30);  // 2900 + 120 Ticks > 3000 (100 s)
    CHECK(!f.proj.capture_of(h)->net_alive);
    CHECK_EQ(f.proj.projectiles().size(), 0u);
    // Der Bug bleibt gefangen (+0xe4 bleibt im Original gesetzt), das Fangschiff findet kein Netz (0x91e, 0x91f mit 0).
    CHECK(f.weapons.captured(h));
    CHECK_EQ(f.weapons.request_pickup(f.units, f.events, h), 0);
    CHECK(!f.proj.collect(f.units, f.events, h, f.tick));
}

TEST("game: Fang Zielwahl nach Waffe (cmd_allowed_for_type_429d40)") {
    // Fanggewehr: nur die Bugs 0xd, 0xf, 0x10 bis 0x14, 0x17, 0x18, 0x1a bis 0x1c.
    for (int32_t t = 0; t < kTypeCount; ++t) {
        const bool want =
            t == 0xd || t == 0xf || (t >= 0x10 && t <= 0x14) || t == 0x17 || t == 0x18 || (t >= 0x1a && t <= 0x1c);
        CHECK_EQ(weapon_may_target(0xba, t, false), want);
        CHECK_EQ(weapon_may_target(0xbb, t, false), want);
        CHECK_EQ(capturable_bug_type(t), want);
    }
    // Gefangene sind für keine Waffe Ziel.
    CHECK(!weapon_may_target(kRifle, kHopper, true));
    CHECK(!weapon_may_target(0xba, kHopper, true));
    // Übrige Waffen: alles außer 0x1e; 0x9e und 0x9f auch 0x1e; Wanzenloch 0x22 für alle außer Fanggewehr und 200.
    CHECK(weapon_may_target(kRifle, kBughole, false));
    CHECK(weapon_may_target(160, kBughole, false));
    CHECK(!weapon_may_target(kRifle, 0x1e, false));
    CHECK(weapon_may_target(0x9e, 0x1e, false));
    CHECK(weapon_may_target(0x9f, 0x1e, false));
    CHECK(!weapon_may_target(0xa0, 0x1e, false));
    CHECK(!weapon_may_target(0xba, kBughole, false));
    CHECK(!weapon_may_target(200, kBughole, false));
    CHECK(!weapon_may_target(200, 0x35, false));  // Kulisse
    CHECK(weapon_may_target(200, kHopper, false));
    // Im Lauf: Fanggewehr feuert nicht auf Wanzenloch und Plasma-Bug.
    Fixture f;
    const UnitId s = f.soldier({0, 0, 0}, kCaptureGun);
    f.add(kBughole, UnitKind::Structure, Side::Computer, {10, 0, 0}, 150.0f);
    f.add(kPlasmaBug, UnitKind::Bug, Side::Computer, {12, 5, 0}, 300.0f);
    f.step(30);
    CHECK_EQ(f.count(EventKind::WeaponFired), 0);
    CHECK_EQ(f.at(s).target, kNoUnit);
}

TEST("game: Fang Debug-Befehl weapons zeigt den Fangzustand") {
    debug::Registry reg;  // vor den angemeldeten Objekten: sie melden sich beim Zerstören ab
    Fixture f;
    f.weapons.register_debug(reg);
    const UnitId s = f.soldier({0, 0, 0}, kCaptureGun);
    const UnitId h = f.add(kHopper, UnitKind::Bug, Side::Computer, {20, 0, 0}, 40.0f);
    f.attack(s, h);
    REQUIRE(f.step_until_captured(30));
    const debug::Handler* hd = reg.find("weapons");
    REQUIRE(hd != nullptr);
    auto lines = [&]() {
        debug::Output out;
        const debug::Args args;
        (*hd)(args, out);
        return out.lines();
    };
    auto has = [](const std::vector<std::string>& ls, const std::string& s) {
        for (const std::string& l : ls)
            if (l.find(s) != std::string::npos) return true;
        return false;
    };
    const std::vector<std::string> a = lines();
    CHECK(has(a, "fang " + std::to_string(h) + " typ 19 schütze " + std::to_string(s) + " netz 1 hält rest"));
    CHECK(has(a, "zustand gefangen"));
    CHECK(has(a, "netze: 1"));
    CHECK(has(a, "gefangen: 1"));
    CHECK(has(a, "abgeholt: 0"));
    f.weapons.request_pickup(f.units, f.events, h);
    CHECK(has(lines(), "zustand angefordert"));
    GameEvent pick;
    pick.kind = EventKind::SequenceMessage;
    pick.text = "capshippickupbug";  // ohne Groß-/Kleinschreibung
    f.events.push(pick);
    f.step(1);
    const std::vector<std::string> b = lines();
    CHECK(has(b, "zustand abgeholt"));
    CHECK(has(b, "abgeholt: 1"));
}

TEST("game: Fang mit den Werten der Installation") {
    auto [attr, mods] = load_installed_weapon_data();
    const TypeCatalog catalog(type_table());
    MsvcRand rng(1);
    ProjectileSystem proj(attr.value(), mods.value());
    WeaponSystem ws(catalog, attr.value(), mods.value(), rng, proj);
    UnitList units;
    EventQueue events;
    const FrameTime time;
    Unit s;
    s.type = 122;
    s.side = Side::Human;
    s.health = 50;
    s.max_health = 50;
    s.place({0, 0, 0}, 0.0f);
    const UnitId sid = units.add(s);
    const TypeId w[] = {kCaptureGun};
    REQUIRE(ws.equip(*units.find(sid), w) == 1);
    // st_db_attr: 186 SPD 0.2 (Takt 5 s), RANGE 80, Munition 11 mit Netz 89 (SPD 30, HP 1000).
    CHECK_NEAR(ws.runtime(sid, 0)->interval, 5.0f, 1e-5f);
    CHECK_NEAR(units.find(sid)->weapons[0].range, 80.0f, 1e-5f);
    CHECK_EQ(catalog.entry(kCaptureGun)->class_id, 0xd8);
    Unit b;
    b.type = kHopper;
    b.kind = UnitKind::Bug;
    b.side = Side::Computer;
    b.health = 40;
    b.max_health = 40;
    b.place({25, 0, 0}, 0.0f);
    const UnitId bid = units.add(b);
    ws.equip(*units.find(bid));
    units.find(sid)->order.kind = OrderKind::Attack;
    units.find(sid)->order.target = bid;
    std::vector<GameEvent> log;
    uint64_t cursor = 0;
    for (uint64_t t = 1; t <= 60; ++t) {
        events.begin_tick(t);
        proj.tick(units, events, time, t);
        ws.tick(units, events, time, t);
        events.read(cursor, [&](const GameEvent& e) { log.push_back(e); });
    }
    const GameEvent* cap = nullptr;
    for (const GameEvent& e : log)
        if (e.kind == EventKind::BugCaptured) cap = &e;
    REQUIRE(cap != nullptr);
    CHECK_EQ(cap->unit, bid);
    CHECK_EQ(cap->a, kHopper);
    CHECK(ws.captured(bid));
    CHECK_NEAR(units.find(bid)->health, 40.0f, 0.0f);
}

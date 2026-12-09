// Wanzenlöcher (mission/bugholes.h): Vorgaben aus Level und Datei, Zeitgeber in ms, Grenzen (totalbugs, Höchstzahl des
// Levels), Moduswechsel, Ausbruch dynamischer Löcher, Zählung beim Tod der Kinder (ORIGINAL), Typverteilung
// (ABWEICHUNG bei Summe 0), Zerstören, Uber-Notiz, Debug; mit RESTTA_DATA alle Löcher der 25 Einsätze.
#include "test.h"

#include "core/debug_commands.h"
#include "core/files.h"
#include "core/frame_clock.h"
#include "core/random.h"
#include "game/events.h"
#include "game/units/unit.h"
#include "mission/bughole_file.h"
#include "mission/bugholes.h"
#include "mission/level_table.h"
#include "nav/nav_file.h"
#include "nav/nav_mesh.h"
#include "world/terrain_file.h"

#include <cstdio>
#include <map>
#include <string>
#include <vector>

namespace {

using restta::FrameClock;
using restta::MsvcRand;
using restta::vec3;
using restta::game::EventKind;
using restta::game::EventQueue;
using restta::game::units::kNoType;
using restta::game::units::kNoUnit;
using restta::game::units::Side;
using restta::game::units::Unit;
using restta::game::units::UnitId;
using restta::game::units::UnitKind;
using restta::game::units::UnitList;
using restta::mission::Bughole;
using restta::mission::Bugholes;
using restta::mission::BugholeSite;
using restta::mission::HoleKind;
using restta::mission::HoleMode;
using restta::mission::HoleState;
using restta::mission::LevelEntry;

LevelEntry test_level() {
    LevelEntry l;
    l.name = "TEST";
    l.bughole_workers = 2;     // +0xac
    l.bughole_centrebugs = 3;  // +0xb0: Mitte 3 - 1 = 2
    l.unknown_b4 = 1;          // Zahl im Modus alarmiert
    l.timer_b8_ms = 1000;      // passiv
    l.timer_bc_ms = 500;       // alarmiert
    l.total_bugs = -1;
    l.unknown_c4 = 100;  // Höchstzahl lebender Bugs
    l.view_distance = 500.0f;
    return l;
}

UnitId add_hole_unit(UnitList& units, vec3 pos) {
    Unit u;
    u.kind = UnitKind::Structure;
    u.type = restta::mission::kBugholeUnitType;
    u.side = Side::Computer;
    u.place(pos, 0.0f);
    return units.add(u);
}

UnitId add_soldier(UnitList& units, vec3 pos) {
    Unit u;
    u.kind = UnitKind::Soldier;
    u.type = 0x5a;
    u.side = Side::Human;
    u.place(pos, 0.0f);
    return units.add(u);
}

BugholeSite site(vec3 pos, bool feature) {
    BugholeSite s;
    s.position = pos;
    s.direction_node = vec3{pos.x + 10.0f, pos.y, pos.z};
    s.feature = feature;
    s.note = "1_1";
    return s;
}

restta::mission::BugholeFile file_of(const char* text) {
    auto r = restta::mission::parse_bughole(text);
    REQUIRE(r.ok());
    return r.take();
}

struct Runner {
    FrameClock clock;
    EventQueue events;
    uint64_t tick = 0;
    std::vector<restta::game::GameEvent> spawned;
    void run(Bugholes& holes, UnitList& units, int n) {
        for (int i = 0; i < n; ++i) {
            ++tick;
            events.begin_tick(tick);
            clock.begin_tick(static_cast<double>(tick) / 30.0);
            holes.tick(units, events, clock.time(), tick);
            for (const auto& e : events.events())
                if (e.kind == EventKind::BugSpawned && e.tick == tick) spawned.push_back(e);
        }
    }
};

// Wegnetz, Karte und bh-Dateien eines Einsatzes aus RESTTA_DATA, wie die Engine sie an create gibt.
struct MissionNet {
    restta::nav::NavMesh mesh;
    restta::world::MapFile map;
    std::vector<restta::mission::MissionBughole> files;
    int nodes = 0;  // Typ-9-Knoten mit Bit 24
};

MissionNet load_mission_net(const restta::files::FileSystem& fs, std::string_view name) {
    MissionNet net;
    auto nf = restta::nav::load_nav_file(fs, name);
    REQUIRE(nf.ok());
    auto mesh = restta::nav::NavMesh::build(*nf);
    REQUIRE(mesh.ok());
    net.mesh = mesh.take();
    for (const auto& n : net.mesh.nodes()) {
        if (n.type() != restta::nav::kTypeBughole || !(n.flags & restta::mission::kNodeBughole)) continue;
        ++net.nodes;
        restta::Diagnostics fd;
        auto f = restta::mission::load_bughole(fs, name, n.note, &fd);
        if (!f) continue;
        restta::mission::MissionBughole mb;
        mb.note = n.note;
        mb.file = f.take();
        net.files.push_back(std::move(mb));
    }
    auto map = restta::world::load_map_file(fs, name);
    REQUIRE(map.ok());
    net.map = map.take();
    return net;
}

restta::game::GameEvent control_event(int32_t id, int32_t what, float value = 0.0f, vec3 pos = {}) {
    restta::game::GameEvent e;
    e.kind = EventKind::BugholeControl;
    e.a = id;
    e.b = what;
    e.value = value;
    e.pos = pos;
    return e;
}

restta::game::GameEvent mark_event(const char* text, int32_t a, int32_t b = 0, float value = 0.0f) {
    restta::game::GameEvent e;
    e.kind = EventKind::ScriptSignal;
    e.text = text;
    e.a = a;
    e.b = b;
    e.value = value;
    return e;
}

// Ein dynamisches Loch bzw. Feature-Loch mit der bh-Datei text an der Stelle x.
UnitId add_hole(Bugholes& holes, UnitList& units, float x, const char* text, bool feature = false) {
    const auto file = file_of(text);
    const UnitId u = add_hole_unit(units, {x, 0, 0});
    holes.add(*units.find(u), site({x, 0, 0}, feature), &file, test_level());
    return u;
}

bool invulnerable(const UnitList& units, UnitId u) {
    return units.find(u)->has(restta::game::units::UnitInvulnerable);
}

}  // namespace

TEST("mission: Wanzenloch Vorgaben aus dem Level (bughole_init_43cba0)") {
    UnitList units;
    MsvcRand rand(1);
    Bugholes holes(rand, {});
    const LevelEntry lvl = test_level();
    restta::Diagnostics diag;
    const UnitId fu = add_hole_unit(units, {0, 0, 0});
    const Bughole& f = holes.add(*units.find(fu), site({0, 0, 0}, true), nullptr, lvl, &diag);
    CHECK(f.kind == HoleKind::Feature);
    CHECK(f.state == HoleState::Open);
    CHECK_NEAR(f.radius, 150.0, 0.0);
    CHECK_EQ(f.num_workers, 2);  // nur Feature-Löcher mit Richtung bekommen +0xac
    CHECK_EQ(f.centre_bugs, 2);
    CHECK_EQ(f.centre_room, 2);
    CHECK_EQ(f.mode_count[0], 0);
    CHECK_EQ(f.mode_count[1], 1);
    CHECK_EQ(f.mode_count[2], 0);
    CHECK_EQ(f.mode_time_ms[0], 1000);
    CHECK_EQ(f.mode_time_ms[1], 500);
    CHECK_EQ(f.mode_time_ms[2], 20000);
    CHECK_EQ(f.weights[13], 100);
    CHECK_EQ(f.weight_sum, 100);
    CHECK_EQ(f.total_left, -1);
    CHECK_NEAR(f.threshold, 1.0, 0.0);
    CHECK((f.flags & restta::mission::kHoleFar) != 0);  // Spieler gilt zuerst als fern
    CHECK(f.spawn_timer);
    CHECK_EQ(f.spawn_left_ms, 1000u);
    CHECK_NEAR(f.direction.x, 1.0, 1e-6);
    CHECK_EQ(holes.bug_limit(), 100);
    CHECK(diag.empty());

    const UnitId du = add_hole_unit(units, {100, 0, 0});
    const Bughole& d = holes.add(*units.find(du), site({100, 0, 0}, false), nullptr, lvl, &diag);
    CHECK(d.kind == HoleKind::Dynamic);
    CHECK(d.state == HoleState::Closed);
    CHECK_NEAR(d.radius, 60.0, 0.0);
    CHECK_EQ(d.num_workers, 0);
    CHECK((d.flags & restta::mission::kHoleFar) == 0);

    // Ohne Richtungsknoten: Hopper-Loch, Diagnose 0x5645b8, Richtung nach oben, keine Region.
    BugholeSite s = site({200, 0, 0}, true);
    s.direction_node.reset();
    const UnitId hu = add_hole_unit(units, {200, 0, 0});
    const Bughole& h = holes.add(*units.find(hu), s, nullptr, lvl, &diag);
    CHECK((h.flags & restta::mission::kHoleNoDirection) != 0);
    CHECK_EQ(h.num_workers, 0);
    CHECK(!h.in_region);
    CHECK_NEAR(h.direction.z, 1.0, 0.0);
    REQUIRE(diag.size() == 1);
    CHECK_EQ(diag[0].code, std::string("bughole.no_direction"));
}

TEST("mission: Wanzenloch Werte aus der Datei überschreiben die Vorgaben") {
    UnitList units;
    MsvcRand rand(1);
    Bugholes holes(rand, {});
    const LevelEntry lvl = test_level();
    const auto file = file_of(
        "passive = 3 2500\r\nalert = 5 800\r\nbug_type = hopper 25\r\nbug_type = warrior 75\r\ntotalbugs = 4\r\n"
        "startmode = 1\r\nid = 7\r\nthreshold = 2.5\r\nnum_workers = 3\r\ncentrebugs = 6\r\ndormant\r\n");
    const UnitId u = add_hole_unit(units, {0, 0, 0});
    const Bughole& h = holes.add(*units.find(u), site({0, 0, 0}, false), &file, lvl);
    CHECK_EQ(h.mode_count[0], 3);
    CHECK_EQ(h.mode_count[1], 5);
    CHECK_EQ(h.mode_time_ms[0], 2500);
    CHECK_EQ(h.mode_time_ms[1], 800);
    CHECK_EQ(h.weights[6], 25);
    CHECK_EQ(h.weights[13], 75);
    CHECK_EQ(h.weight_sum, 100);
    CHECK_EQ(h.total_left, 4);
    CHECK(h.mode == HoleMode::Alert);
    CHECK_EQ(h.spawn_left_ms, 800u);  // Zeitgeber mit der Zeit des Startmodus
    CHECK_EQ(h.id, 7);
    CHECK_NEAR(h.threshold, 2.5, 1e-6);
    CHECK_EQ(h.num_workers, 3);
    CHECK_EQ(h.centre_bugs, 6);
    CHECK_EQ(h.centre_room, 6);
    CHECK(h.dormant());

    // bug_type = larva trifft keinen Namen: Verteilung leer (0x34a), Summe 0.
    const auto larva = file_of("bug_type = larva 100\n");
    const UnitId u2 = add_hole_unit(units, {50, 0, 0});
    const Bughole& h2 = holes.add(*units.find(u2), site({50, 0, 0}, false), &larva, lvl);
    CHECK_EQ(h2.weight_sum, 0);
}

TEST("mission: Wanzenloch Bezeichner spawning_point, erupted, Käfig nach Zustand") {
    UnitList units;
    MsvcRand rand(1);
    Bugholes holes(rand, {});
    const LevelEntry lvl = test_level();
    restta::Diagnostics diag;
    const auto sp = file_of("spawning_point\nnum_workers = 4\n");
    const UnitId a = add_hole_unit(units, {0, 0, 0});
    const Bughole& p = holes.add(*units.find(a), site({0, 0, 0}, false), &sp, lvl, &diag);
    CHECK(p.kind == HoleKind::SpawningPoint);
    CHECK(p.state == HoleState::Open);
    CHECK_EQ(p.num_workers, 0);
    CHECK(diag.empty());
    // Feature-Loch kann kein Erzeugungspunkt werden (0x564380), Käfig nur am dynamischen Loch.
    const auto bad = file_of("spawning_point\ncage\n");
    const UnitId b = add_hole_unit(units, {50, 0, 0});
    const Bughole& f = holes.add(*units.find(b), site({50, 0, 0}, true), &bad, lvl, &diag);
    CHECK(f.kind == HoleKind::Feature);
    CHECK_EQ(diag.size(), 2u);
    // erupted: dynamisches Loch sofort offen (erupt_start_43afc0(p, 0, 1)).
    const auto er = file_of("erupted\ntraining_cage\ntraining_cage\n");
    diag.clear();
    const UnitId c = add_hole_unit(units, {100, 0, 0});
    const Bughole& e = holes.add(*units.find(c), site({100, 0, 0}, false), &er, lvl, &diag);
    CHECK(e.state == HoleState::Open);
    CHECK((e.flags & restta::mission::kHoleTrainingCage) != 0);
    REQUIRE(diag.size() == 1);  // zweiter training_cage
    CHECK_EQ(diag[0].code, std::string("bughole.designator"));
}

TEST("mission: Wanzenloch Zeitgeber in ms erzeugt im Takt des Modus") {
    UnitList units;
    MsvcRand rand(1);
    restta::mission::BugholeParams params;
    params.camera_point = [] { return std::optional<vec3>(vec3{0, 0, 0}); };  // Spieler nah
    Bugholes holes(rand, {}, params);
    const LevelEntry lvl = test_level();
    const UnitId u = add_hole_unit(units, {0, 0, 0});
    holes.add(*units.find(u), site({0, 0, 0}, true), nullptr, lvl);
    Runner r;
    // 1000 ms bei 30 Ticks je Sekunde: total_ms 33, 67, 100 ... erreicht 1000 in Tick 30 (Regel wie MsTimers).
    r.run(holes, units, 29);
    CHECK(r.spawned.empty());
    CHECK((holes.holes()[0].flags & restta::mission::kHoleFar) == 0);  // Nähe sofort geprüft, Spieler nah
    r.run(holes, units, 1);
    REQUIRE(r.spawned.size() == 1);
    const auto& e = r.spawned[0];
    CHECK_EQ(e.tick, 30u);
    CHECK_EQ(e.other, u);
    CHECK_EQ(e.a, 0x1a);  // warrior 100 %
    const Unit* bug = units.find(e.unit);
    REQUIRE(bug != nullptr);
    CHECK(bug->kind == UnitKind::Bug);
    CHECK_EQ(bug->owner, u);
    const float d = restta::game::units::distance_xy(bug->position, {0, 0, 0});
    CHECK(d >= 10.0f && d <= 15.0f);  // spawn_pos_random_439940: 10 + rand * 5
    CHECK_EQ(holes.alive_bugs(), 1);
    CHECK_EQ(holes.holes()[0].centre_alive, 1);
    r.run(holes, units, 30);
    CHECK_EQ(r.spawned.size(), 2u);
    CHECK_EQ(r.spawned[1].tick, 60u);
    // Mitte voll (2), Modus passiv ohne Zahl: der dritte ist ein Arbeiter (0x1b), zählt nicht global.
    r.run(holes, units, 30);
    REQUIRE(r.spawned.size() == 3);
    CHECK_EQ(r.spawned[2].a, 0x1b);
    CHECK_EQ(holes.alive_bugs(), 2);
    CHECK_EQ(holes.holes()[0].workers_alive, 1);
    r.run(holes, units, 60);
    CHECK_EQ(r.spawned.size(), 4u);  // zweiter Arbeiter, dann ist alles voll
    r.run(holes, units, 90);
    CHECK_EQ(r.spawned.size(), 4u);
}

TEST("mission: Wanzenloch Spieler fern: nur Arbeiter") {
    UnitList units;
    MsvcRand rand(1);
    Bugholes holes(rand, {});  // ohne Kamera und ohne Menschen: fern
    const LevelEntry lvl = test_level();
    const UnitId u = add_hole_unit(units, {0, 0, 0});
    holes.add(*units.find(u), site({0, 0, 0}, true), nullptr, lvl);
    Runner r;
    r.run(holes, units, 30);
    REQUIRE(r.spawned.size() == 1);
    CHECK_EQ(r.spawned[0].a, 0x1b);
    // Ein Soldat in 100 + 150 m: nah, ab jetzt Krieger.
    add_soldier(units, {240, 0, 0});
    r.run(holes, units, 30);
    REQUIRE(r.spawned.size() == 2);
    CHECK_EQ(r.spawned[1].a, 0x1a);
}

TEST("mission: Wanzenloch Grenzen totalbugs und Höchstzahl des Levels") {
    UnitList units;
    MsvcRand rand(1);
    Bugholes holes(rand, {});
    LevelEntry lvl = test_level();
    lvl.bughole_workers = 0;
    lvl.bughole_centrebugs = 11;  // Mitte 10
    lvl.total_bugs = 2;
    lvl.timer_b8_ms = 100;
    const UnitId u = add_hole_unit(units, {0, 0, 0});
    holes.add(*units.find(u), site({0, 0, 0}, false), nullptr, lvl);
    // Dynamisch und zu: der Zeitgeber erzeugt nichts.
    Runner r;
    r.run(holes, units, 30);
    CHECK(r.spawned.empty());
    // Skript öffnet über 0x341: nach Regel erzeugen geht auch am geschlossenen Loch.
    CHECK(holes.spawn(u, kNoType, units, r.events));
    CHECK(holes.spawn(u, kNoType, units, r.events));
    CHECK_EQ(holes.holes()[0].total_left, 0);
    CHECK(!holes.spawn(u, kNoType, units, r.events));  // totalbugs erreicht, keine Arbeiter
    CHECK_EQ(holes.alive_bugs(), 2);

    // Höchstzahl lebender Bugs aller Löcher (Level +0xc4 nach 0x5b8520).
    UnitList units2;
    MsvcRand rand2(1);
    Bugholes holes2(rand2, {});
    LevelEntry l2 = test_level();
    l2.unknown_c4 = 1;
    l2.bughole_centrebugs = 11;
    const UnitId a = add_hole_unit(units2, {0, 0, 0});
    const UnitId b = add_hole_unit(units2, {100, 0, 0});
    holes2.add(*units2.find(a), site({0, 0, 0}, false), nullptr, l2);
    holes2.add(*units2.find(b), site({100, 0, 0}, false), nullptr, l2);
    EventQueue ev;
    CHECK(holes2.spawn(a, kNoType, units2, ev));
    CHECK(!holes2.spawn(b, kNoType, units2, ev));
    CHECK(!holes2.spawn(a, 0x13, units2, ev));  // auch mit Typ (global_5b851c_below_limit zuerst)
    // Tod des Kindes gibt den Platz frei.
    units2.find(holes2.holes()[0].children[0].unit)->flags |= restta::game::units::UnitDead;
    Runner r2;
    r2.run(holes2, units2, 1);
    CHECK_EQ(holes2.alive_bugs(), 0);
    CHECK(holes2.spawn(b, kNoType, units2, ev));

    // Ohne Höchstzahl (Trainings C1M1A bis C1M1B: +0xc4 = 0) erzeugt kein Loch.
    UnitList units3;
    MsvcRand rand3(1);
    Bugholes holes3(rand3, {});
    LevelEntry l3 = test_level();
    l3.unknown_c4 = 0;
    const UnitId c = add_hole_unit(units3, {0, 0, 0});
    holes3.add(*units3.find(c), site({0, 0, 0}, false), nullptr, l3);
    CHECK(!holes3.spawn(c, kNoType, units3, ev));
}

TEST("mission: Wanzenloch Tod der Kinder zählt zuerst den Modus ab (ORIGINAL)") {
    UnitList units;
    MsvcRand rand(1);
    Bugholes holes(rand, {});
    LevelEntry lvl = test_level();
    lvl.bughole_centrebugs = 2;  // Mitte 1
    const auto file = file_of("passive = 5 1000\n");
    const UnitId u = add_hole_unit(units, {0, 0, 0});
    holes.add(*units.find(u), site({0, 0, 0}, false), &file, lvl);
    EventQueue ev;
    CHECK(holes.spawn(u, kNoType, units, ev));  // Mitte
    CHECK(holes.spawn(u, kNoType, units, ev));  // Modus
    const Bughole& h = holes.holes()[0];
    CHECK_EQ(h.centre_alive, 1);
    CHECK_EQ(h.mode_alive, 1);
    const UnitId first = h.children[0].unit;
    units.find(first)->flags |= restta::game::units::UnitDead;
    Runner r;
    r.run(holes, units, 1);
    // Der tote Bug kam in die Mitte, abgezogen wird aber vom Modus (L_43a80c).
    CHECK_EQ(h.centre_alive, 1);
    CHECK_EQ(h.mode_alive, 0);
    CHECK_EQ(holes.alive_bugs(), 1);
    CHECK_EQ(h.children.size(), 1u);
    // Entfernte Einheit zählt wie eine tote.
    units.remove(h.children[0].unit);
    r.run(holes, units, 1);
    CHECK_EQ(h.centre_alive, 0);
    CHECK(h.children.empty());
    CHECK_EQ(holes.alive_bugs(), 0);
}

TEST("mission: Wanzenloch Moduswechsel passiv, alarmiert, speziell") {
    UnitList units;
    MsvcRand rand(1);
    restta::mission::BugholeParams params;
    params.camera_point = [] { return std::optional<vec3>(vec3{0, 0, 0}); };
    Bugholes holes(rand, {}, params);
    const LevelEntry lvl = test_level();
    const UnitId u = add_hole_unit(units, {0, 0, 0});
    holes.add(*units.find(u), site({0, 0, 0}, true), nullptr, lvl);
    Runner r;
    r.run(holes, units, 5);
    const Bughole& h = holes.holes()[0];
    CHECK(h.mode == HoleMode::Passive);
    // Gegner in der Zone (25 m): alarmiert, Zeitgeber neu mit 500 ms (timer_slot_sync_43b400).
    const UnitId s = add_soldier(units, {20, 0, 0});
    r.run(holes, units, 1);
    CHECK(h.mode == HoleMode::Alert);
    CHECK(h.zone_alert);
    CHECK_EQ(h.spawn_left_ms, 500u);
    // Gegner weg: die Zone bleibt 40 s alarmiert (tree_time_update_43f270), dann wieder passiv mit 1000 ms.
    units.find(s)->position = {60, 0, 0};
    r.run(holes, units, 39 * 30);
    CHECK(h.mode == HoleMode::Alert);
    CHECK(h.zone_alert);
    r.run(holes, units, 2 * 30);
    CHECK(h.mode == HoleMode::Passive);
    CHECK(!h.zone_alert);
    // Skript setzt speziell (0x353); die Zone schaltet speziell nicht zurück.
    CHECK(holes.set_mode(u, HoleMode::Special));
    CHECK_EQ(h.spawn_left_ms, 20000u);
    units.find(s)->position = {10, 0, 0};
    r.run(holes, units, 3);
    CHECK(h.mode == HoleMode::Special);
}

TEST("mission: Wanzenloch Skriptmarke 0x353 setzt den Modus der Löcher mit der Datei-id") {
    UnitList units;
    MsvcRand rand(1);
    Bugholes holes(rand, {});
    const LevelEntry lvl = test_level();
    // Wie bh_3.txt von C1M2: Startmodus speziell ("special = 0 0" lässt die Zeit der Vorgabe, 20000 ms).
    const auto three = file_of("id = 3\nstartmode = 2\nspecial = 0 0\n");
    const UnitId a = add_hole_unit(units, {0, 0, 0});
    holes.add(*units.find(a), site({0, 0, 0}, true), &three, lvl);
    const UnitId b = add_hole_unit(units, {500, 0, 0});
    holes.add(*units.find(b), site({500, 0, 0}, true), nullptr, lvl);
    CHECK(holes.find(a)->mode == HoleMode::Special);
    CHECK_EQ(holes.find(a)->spawn_left_ms, 20000u);
    Runner r;
    r.run(holes, units, 3);
    restta::game::GameEvent e;
    e.kind = EventKind::ScriptSignal;
    e.text = std::string(restta::mission::kSignalBugholeMode);
    e.a = 3;
    e.b = static_cast<int32_t>(HoleMode::Alert);
    r.events.push(e);
    r.run(holes, units, 1);
    // Ohne Gegner in der Zone fällt "alarmiert" im selben Tick auf passiv zurück (timer_slot_sync_43b400): Das Loch ist
    // nicht mehr speziell, der Zeitgeber läuft mit der Zeit des passiven Modus; das andere Loch bleibt unberührt.
    CHECK(holes.find(a)->mode == HoleMode::Passive);
    CHECK_EQ(holes.find(a)->spawn_left_ms, 1000u);
    CHECK(holes.find(b)->mode == HoleMode::Passive);
    CHECK_EQ(holes.set_mode_by_id(3, HoleMode::Special), 1);
    CHECK_EQ(holes.set_mode_by_id(7, HoleMode::Special), 0);
    CHECK(holes.destroy(a));
    CHECK_EQ(holes.set_mode_by_id(3, HoleMode::Alert), 0);
}

TEST("mission: Wanzenloch dynamisch bricht nach Alarm aus und erzeugt die Welle") {
    UnitList units;
    MsvcRand rand(1);
    Bugholes holes(rand, {});
    const LevelEntry lvl = test_level();
    const auto file = file_of("passive = 6 1000\n");
    const UnitId u = add_hole_unit(units, {0, 0, 0});
    holes.add(*units.find(u), site({0, 0, 0}, false), &file, lvl);
    // Soldat in 30 m (außerhalb der Zone, im Radius 60): Einfluss 2 * (1 - 900/3600) + 1 = 2,5 > Schwelle 1.
    add_soldier(units, {30, 0, 0});
    Runner r;
    r.run(holes, units, 59);
    const Bughole& h = holes.holes()[0];
    CHECK(h.state == HoleState::Closed);
    r.run(holes, units, 1);  // 2000 ms in Tick 60
    CHECK_NEAR(h.influence, 2.5, 1e-5);
    CHECK_NEAR(h.alarm, 2.5, 1e-5);
    CHECK(h.state == HoleState::Erupting);
    CHECK(r.spawned.empty());
    // Ausbruch dauert erupt_seconds (3 s, ABWEICHUNG), dann offen und limit_scale_439c20:
    // trunc(2,5 * 0,125 * (6 + Mitte 2)) = 2 Bugs auf einmal.
    r.run(holes, units, 95);
    CHECK(h.state == HoleState::Open);
    CHECK_EQ(h.burst, 2);
    CHECK(r.spawned.size() >= 2u);
    CHECK_EQ(r.spawned[0].tick, r.spawned[1].tick);

    // Schlafend (dormant): kein Einfluss, kein Ausbruch; wecken (0x344): speziell und Ausbruch.
    UnitList units2;
    MsvcRand rand2(1);
    Bugholes holes2(rand2, {});
    const auto sleepy = file_of("dormant\n");
    const UnitId v = add_hole_unit(units2, {0, 0, 0});
    holes2.add(*units2.find(v), site({0, 0, 0}, false), &sleepy, lvl);
    add_soldier(units2, {5, 0, 0});
    Runner r2;
    r2.run(holes2, units2, 90);
    CHECK(holes2.holes()[0].state == HoleState::Closed);
    CHECK_NEAR(holes2.holes()[0].alarm, 0.0, 0.0);
    CHECK(holes2.wake(v));
    CHECK(holes2.holes()[0].mode == HoleMode::Special);
    CHECK(holes2.holes()[0].state == HoleState::Erupting);
    CHECK(!holes2.holes()[0].dormant());

    // Treffer (UnitDamaged auf das Loch): Einfluss + 5 beim nächsten Zeitgeber, auch ohne Gegner im Radius.
    UnitList units3;
    MsvcRand rand3(1);
    Bugholes holes3(rand3, {});
    const UnitId w = add_hole_unit(units3, {0, 0, 0});
    holes3.add(*units3.find(w), site({0, 0, 0}, false), nullptr, lvl);
    Runner r3;
    r3.run(holes3, units3, 10);
    r3.events.push(EventKind::UnitDamaged, w);
    r3.run(holes3, units3, 50);
    CHECK_NEAR(holes3.holes()[0].influence, 5.0, 0.0);
    CHECK(holes3.holes()[0].state == HoleState::Erupting);
}

TEST("mission: Wanzenloch Alarm hält 40 s und fällt dann mit 0,2 je s") {
    UnitList units;
    MsvcRand rand(1);
    Bugholes holes(rand, {});
    const LevelEntry lvl = test_level();
    const auto file = file_of("threshold = 100\n");  // nie ausbrechen
    const UnitId u = add_hole_unit(units, {0, 0, 0});
    holes.add(*units.find(u), site({0, 0, 0}, false), &file, lvl);
    const UnitId s = add_soldier(units, {0, 0, 0});  // Mitte: 2 + 1 = 3
    Runner r;
    r.run(holes, units, 60);
    const Bughole& h = holes.holes()[0];
    CHECK_NEAR(h.alarm, 3.0, 1e-6);
    units.remove(s);  // Einfluss ab dem nächsten Zeitgeber 0
    r.run(holes, units, 30 * 39);
    CHECK_NEAR(h.alarm, 3.0, 1e-6);  // noch in der Haltezeit
    r.run(holes, units, 30 * 6);
    CHECK(h.alarm < 3.0f);
    CHECK(h.alarm > 1.5f);
    r.run(holes, units, 30 * 20);
    CHECK_NEAR(h.alarm, 0.0, 0.0);  // nicht unter den Einfluss (0)
}

TEST("mission: Typverteilung wie weighted_pick_439bd0, Summe 0 ergibt warrior (ABWEICHUNG)") {
    using restta::mission::pick_bug_type;
    std::array<int32_t, 15> w{};
    MsvcRand rand(9);
    CHECK_EQ(pick_bug_type(w, 0, rand), 0x1a);
    CHECK_EQ(rand.state(), 9u);  // ohne Zug (das Original teilt durch 0)
    w[13] = 100;
    CHECK_EQ(pick_bug_type(w, 100, rand), 0x1a);  // warrior: 13 + 0xd
    w = {};
    w[14] = 10;
    CHECK_EQ(pick_bug_type(w, 10, rand), 0x1c);  // psycho_worker: 0x1b wird 0x1c
    w = {};
    w[0] = 50;
    w[6] = 50;
    MsvcRand a(123), b(123);
    int brains = 0, hoppers = 0;
    for (int i = 0; i < 200; ++i) {
        const int expect = b.next() % 100 < 50 ? 0xd : 0x13;
        const int got = pick_bug_type(w, 100, a);
        CHECK_EQ(got, expect);
        (got == 0xd ? brains : hoppers) += 1;
    }
    CHECK(brains > 50 && hoppers > 50);
}

TEST("mission: Wanzenloch zerstört erzeugt nicht mehr") {
    UnitList units;
    MsvcRand rand(1);
    restta::mission::BugholeParams params;
    params.camera_point = [] { return std::optional<vec3>(vec3{0, 0, 0}); };
    Bugholes holes(rand, {}, params);
    const LevelEntry lvl = test_level();
    const UnitId u = add_hole_unit(units, {0, 0, 0});
    const UnitId v = add_hole_unit(units, {500, 0, 0});
    holes.add(*units.find(u), site({0, 0, 0}, true), nullptr, lvl);
    holes.add(*units.find(v), site({500, 0, 0}, true), nullptr, lvl);
    Runner r;
    r.run(holes, units, 30);
    CHECK_EQ(r.spawned.size(), 2u);
    // Waffen töten das Loch (UnitDead), das Skript zerstört das zweite (0x348).
    units.find(u)->flags |= restta::game::units::UnitDead;
    CHECK(holes.destroy(v));
    r.run(holes, units, 120);
    CHECK_EQ(r.spawned.size(), 2u);
    CHECK(holes.holes()[0].state == HoleState::Destroyed);
    CHECK(holes.holes()[1].state == HoleState::Destroyed);
    CHECK(!holes.spawn(u, kNoType, units, r.events));

    // Gesundheit zählt nur beim Treffer (Nachricht 0x219, L_43a473), nicht in jedem Bild.
    const UnitId w = add_hole_unit(units, {900, 0, 0});
    holes.add(*units.find(w), site({900, 0, 0}, false), nullptr, lvl);
    units.find(w)->health = 0.0f;
    r.run(holes, units, 5);
    CHECK(holes.holes()[2].state == HoleState::Closed);
    r.events.push(EventKind::UnitDamaged, w);
    r.run(holes, units, 1);
    CHECK(holes.holes()[2].state == HoleState::Destroyed);
}

TEST("mission: Uber-Notiz und Anlegen aus dem Wegnetz (misscont_spawn_uber_bugholes_4f1330)") {
    using restta::mission::parse_uber_note;
    CHECK_EQ(*parse_uber_note("1 3 2"), 3);
    CHECK_EQ(*parse_uber_note(" 4 2 7"), 2);
    CHECK(!parse_uber_note("1 3").has_value());
    CHECK(!parse_uber_note("B_1").has_value());

    // Netz: Loch 1 (Typ 9, Bit 24) mit Richtungsknoten 2 (Typ 9 ohne Bit 24); Uber-Knoten 3 (Bits 24 und 26, Notiz
    // "0 2 0") mit drei Nachbarn ohne Bit 26; Knoten 7 mit Bits 24 und 26 und kaputter Notiz.
    restta::nav::NavFile nf;
    const auto node = [&](int32_t id, uint32_t flags, vec3 pos, std::string note, const std::vector<int32_t>& links) {
        restta::nav::FileNode n;
        n.id = id;
        n.flags = flags;
        n.pos = pos;
        n.radius = 1.0f;
        n.note = std::move(note);
        for (int32_t to : links) {
            restta::nav::FileLink l;
            l.from = id;
            l.to = to;
            l.weight = 1.0f;
            n.links.push_back(l);
        }
        nf.nodes.push_back(n);
    };
    const uint32_t t9 = 9u << 16;
    node(1, t9 | 0x1000000u, {0, 0, 0}, "1_1", {2});
    node(2, t9, {0, 10, 0}, "", {1});
    node(3, t9 | 0x5000000u, {100, 0, 0}, "0 2 0", {4, 5, 6});
    node(4, 1u << 16, {110, 0, 0}, "", {3});
    node(5, 1u << 16, {100, 10, 0}, "", {3});
    node(6, 1u << 16, {90, 0, 0}, "", {3});
    node(7, t9 | 0x5000000u, {200, 0, 0}, "B_1", {});
    restta::Diagnostics nd;
    auto mesh = restta::nav::NavMesh::build(nf, &nd);
    REQUIRE(mesh.ok());

    std::vector<restta::mission::MissionBughole> files(1);
    files[0].note = "1_1";
    files[0].file = file_of("id = 11\n");
    UnitList units;
    MsvcRand rand(5);
    Bugholes holes(rand, {});
    EventQueue ev;
    restta::Diagnostics diag;
    const int n = holes.create(*mesh, files, test_level(), units, &ev, &diag);
    CHECK_EQ(n, 3);
    REQUIRE(holes.holes().size() == 3);
    CHECK_EQ(holes.holes()[0].id, 11);
    CHECK_NEAR(holes.holes()[0].direction.y, 1.0, 1e-6);
    CHECK_EQ(units.find(holes.holes()[0].unit)->label, std::string("1_1"));
    CHECK_EQ(units.find(holes.holes()[0].unit)->type, restta::mission::kBugholeUnitType);
    CHECK(units.find(holes.holes()[0].unit)->side == Side::Computer);
    // ORIGINAL: beide Uber-Löcher am Uber-Knoten selbst, zwei Züge aus dem Zufall.
    CHECK_NEAR(units.find(holes.holes()[1].unit)->position.x, 100.0, 0.0);
    CHECK_NEAR(units.find(holes.holes()[2].unit)->position.x, 100.0, 0.0);
    MsvcRand check(5);
    check.next();
    check.next();
    CHECK_EQ(rand.state(), check.state());
    std::map<std::string, int> codes;
    for (const auto& d : diag) ++codes[d.code];
    CHECK_EQ(codes["misscont.uber_note"], 1);
    CHECK_EQ(codes["bughole.no_file"], 2);  // Uber-Löcher ohne Datei "bh_0 2 0.txt"
    CHECK_EQ(codes["bughole.outside"], 1);  // Loch 1 ohne Region (Netz ohne Regionen)
    CHECK_EQ(codes["bughole.no_direction"], 2);
    int created = 0;
    for (const auto& e : ev.events()) created += e.kind == EventKind::UnitCreated;
    CHECK_EQ(created, 3);

    // Ein zweites Bugholes übernimmt die vorhandenen Einheiten (anderes System hat sie angelegt).
    MsvcRand rand2(5);
    Bugholes again(rand2, {});
    EventQueue ev2;
    CHECK_EQ(again.create(*mesh, files, test_level(), units, &ev2, nullptr), 3);
    CHECK_EQ(units.size(), 3u);
    CHECK(ev2.events().empty());
    CHECK_EQ(again.holes()[0].unit, holes.holes()[0].unit);
}

TEST("mission: Debug-Befehl bugs mit KI und Wanzenlöchern") {
    UnitList units;
    MsvcRand rand(1);
    restta::ai::BugAi ai(rand);
    Bugholes holes(rand, {});
    holes.set_ai(&ai);
    const LevelEntry lvl = test_level();
    const UnitId u = add_hole_unit(units, {0, 0, 0});
    holes.add(*units.find(u), site({0, 0, 0}, false), nullptr, lvl);
    EventQueue ev;
    CHECK(holes.spawn(u, kNoType, units, ev));
    FrameClock clock;
    clock.begin_tick(1.0 / 30.0);
    ai.tick(units, ev, clock.time(), 1);
    restta::debug::Registry reg;
    const restta::debug::Registration keep = holes.register_debug(reg);
    const restta::debug::Handler* fn = reg.find("bugs");
    REQUIRE(fn != nullptr);
    restta::debug::Output out;
    (*fn)(restta::debug::Args{}, out);
    REQUIRE(out.lines().size() == 4);
    CHECK_EQ(out.lines()[0], std::string("bugs_ki: 1"));
    CHECK(out.lines()[1].rfind("bug: id=", 0) == 0);
    CHECK_EQ(out.lines()[2], std::string("wanzenlöcher: 1 lebend=1 grenze=100"));
    const std::string want = "loch: id=" + std::to_string(u) + " notiz=1_1 nr=0 art=dynamisch zustand=zu modus=passiv";
    CHECK(out.lines()[3].rfind(want, 0) == 0);
    CHECK(out.lines()[3].find("zeitgeber=1000ms") != std::string::npos);
    CHECK(out.lines()[3].find("mitte=1/2") != std::string::npos);
    CHECK(out.lines()[3].find("übrig=-1") != std::string::npos);
}

TEST("mission: alle Wanzenlöcher der 25 Einsätze werden aus ihren bh-Dateien angelegt") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const restta::files::FileSystem fs(dir);
    int total = 0, with_file = 0, missions = 0;
    std::map<std::string, int> codes;
    std::map<int, int> kinds;
    std::vector<std::string> details;
    int zero_weights = 0, guessed_features = 0;
    for (const LevelEntry& lvl : restta::mission::level_table()) {
        const MissionNet net = load_mission_net(fs, lvl.name);
        const int nodes = net.nodes;
        const auto& files = net.files;
        restta::mission::BugholeParams params;
        params.is_feature = restta::mission::bughole_feature_check(net.map);
        for (const auto& n : net.mesh.nodes())
            if (n.type() == restta::nav::kTypeBughole && (n.flags & restta::mission::kNodeBughole) &&
                n.objects.size() >= 2)
                ++guessed_features;
        UnitList units;
        MsvcRand rand(1);
        Bugholes holes(rand, {}, params);
        EventQueue ev;
        restta::Diagnostics diag;
        const int made = holes.create(net.mesh, files, lvl, units, &ev, &diag);
        CHECK_EQ(made, nodes);
        CHECK_EQ(static_cast<int>(holes.holes().size()), nodes);
        CHECK_EQ(holes.bug_limit(), lvl.unknown_c4);
        for (const auto& d : diag) {
            ++codes[d.code];
            if (d.code == "bughole.designator" || d.code == "bughole.outside")
                details.push_back(std::string(lvl.name) + ": " + d.text);
        }
        for (const Bughole& h : holes.holes()) {
            ++kinds[static_cast<int>(h.kind)];
            if (h.weight_sum == 0) details.push_back(std::string(lvl.name) + ": Verteilung leer bei " + h.note);
            zero_weights += h.weight_sum == 0;
        }
        total += made;
        with_file += static_cast<int>(files.size());
        ++missions;
        // Einen Soldaten neben jedes Loch und 20 s laufen lassen: keine Grenze überschritten.
        for (const Bughole& h : holes.holes()) add_soldier(units, {h.position.x + 5.0f, h.position.y, h.position.z});
        Runner r;
        r.run(holes, units, 600);
        CHECK(holes.alive_bugs() <= holes.bug_limit());
        for (const Bughole& h : holes.holes()) {
            CHECK(static_cast<int>(h.children.size()) <= restta::mission::kBugholeMaxChildren);
            CHECK(h.centre_alive <= h.centre_room);
        }
        if (lvl.unknown_c4 == 0) CHECK(r.spawned.empty());
    }
    CHECK_EQ(missions, 25);
    CHECK_EQ(total, 318);      // Typ-9-Knoten mit Bit 24 in allen 25 Wegnetzen (Zählung 3.12.)
    CHECK_EQ(with_file, 318);  // jeder hat seine bh-Datei
    CHECK_EQ(codes["bughole.no_file"], 0);
    CHECK_EQ(codes["misscont.uber_note"], 0);
    std::printf("    Wanzenlöcher: %d (feature %d, dynamisch %d, erzeugungspunkt %d); Diagnosen:", total, kinds[0],
                kinds[1], kinds[2]);
    for (const auto& [c, n] : codes) std::printf(" %s=%d", c.c_str(), n);
    std::printf("; Verteilung leer: %d; Feature nach Faustregel: %d\n", zero_weights, guessed_features);
    for (const std::string& d : details) std::printf("    %s\n", d.c_str());
    // Mit der Karte (Klassen "Bug Hole" und "BugHoleClosed") ist jeder Bezeichner im passenden Zustand; die Faustregel
    // "zwei F-Objekte" hält die beiden Eiersäcke (Klasse "Egg Fall", einer davon C3M2 1_1) fälschlich für
    // Feature-Löcher.
    CHECK_EQ(codes["bughole.designator"], 0);
    CHECK_EQ(kinds[0], 106);
    CHECK_EQ(guessed_features, 108);
}

TEST("mission: BugholeControl Modus an alle Löcher der Datei-id (Nachricht 0x353)") {
    UnitList units;
    MsvcRand rand(1);
    Bugholes holes(rand, {});
    // Dynamisch und zu: der Modus bleibt stehen, bis das Skript ihn ändert (die Zone wirkt nur am offenen Loch).
    const UnitId a = add_hole(holes, units, 0, "id = 3\n");
    const UnitId b = add_hole(holes, units, 500, "id = 3\n");
    const UnitId c = add_hole(holes, units, 1000, "");  // ohne Zeile: Datei-id 0
    Runner r;
    r.run(holes, units, 3);
    for (const HoleMode mode : {HoleMode::Special, HoleMode::Alert, HoleMode::Passive}) {
        r.events.push(control_event(3, static_cast<int32_t>(mode)));
        r.run(holes, units, 1);
        CHECK(holes.find(a)->mode == mode);
        CHECK(holes.find(b)->mode == mode);
        CHECK(holes.find(c)->mode == HoleMode::Passive);
    }
    CHECK_EQ(holes.control(0, static_cast<int32_t>(HoleMode::Special), 0.0f, {}, units, r.events), 1);
    CHECK(holes.find(c)->mode == HoleMode::Special);
    CHECK_EQ(holes.control(3, restta::mission::kHoleMsgMode, 1.0f, {}, units, r.events), 2);
    CHECK(holes.find(a)->mode == HoleMode::Alert);
    CHECK_EQ(holes.control(3, restta::mission::kHoleMsgMode, 3.0f, {}, units, r.events), 0);  // kein Modus 3
    CHECK_EQ(holes.control(3, 0x34e, 0.0f, {}, units, r.events), 0);                          // keine Nachricht
    CHECK_EQ(holes.control(9, restta::mission::kHoleMsgWake, 0.0f, {}, units, r.events), 0);  // keine solche Datei
    // Nur ein Loch der Datei-id: das zuletzt angelegte (C2M1) bzw. das erste nicht zerstörte (C3M1).
    CHECK_EQ(holes.control(3, restta::mission::kHoleOnlyLast | 2, 0.0f, {}, units, r.events), 1);
    CHECK(holes.find(a)->mode == HoleMode::Alert);
    CHECK(holes.find(b)->mode == HoleMode::Special);
    CHECK(holes.destroy(a));  // zerstörte Löcher zählen nicht
    CHECK_EQ(holes.control(3, restta::mission::kHoleOnlyFirst | 2, 0.0f, {}, units, r.events), 1);
    CHECK(holes.find(b)->mode == HoleMode::Special);

    restta::debug::Registry reg;
    const restta::debug::Registration keep = holes.register_debug(reg);
    restta::debug::Output out;
    (*reg.find("bugs"))(restta::debug::Args{}, out);
    CHECK_EQ(out.lines().back(), std::string("steuerung: anzahl=10 zuletzt=0x10002 id=3 löcher=1"));
}

TEST("mission: BugholeControl aktiv, inaktiv, wecken, schlafen, Takt, Zahl, erzeugen, Abbau") {
    namespace m = restta::mission;
    UnitList units;
    MsvcRand rand(1);
    Bugholes holes(rand, {});
    const UnitId a = add_hole(holes, units, 0, "id = 2\ndormant\nactivated = false\n");
    Runner r;
    const Bughole& h = *holes.find(a);
    CHECK(!h.active());
    CHECK(h.dormant());
    // 0x358 mit 0 (C1M4): wach, aber weder Modus noch Ausbruch.
    r.events.push(control_event(2, m::kHoleMsgDormant, 0.0f));
    r.run(holes, units, 1);
    CHECK(!h.dormant());
    CHECK(h.mode == HoleMode::Passive);
    CHECK(h.state == HoleState::Closed);
    r.events.push(control_event(2, m::kHoleMsgDormant, 1.0f));
    r.events.push(control_event(2, m::kHoleMsgActivate));
    r.run(holes, units, 1);
    CHECK(h.dormant());
    CHECK(h.active());
    // 0x346 und 0x345 setzen Zahl und Takt des Modus speziell, 0x344 weckt: speziell, Ausbruch, neuer Takt.
    r.events.push(control_event(2, m::kHoleMsgCount, 20.0f));
    r.events.push(control_event(2, m::kHoleMsgTime, 1000.0f));
    r.events.push(control_event(2, m::kHoleMsgWake));
    r.run(holes, units, 1);
    CHECK(!h.dormant());
    CHECK(h.mode == HoleMode::Special);
    CHECK(h.state == HoleState::Erupting);
    CHECK_EQ(h.mode_count[2], 20);
    CHECK_EQ(h.mode_time_ms[2], 1000);
    CHECK(h.spawn_left_ms <= 1000u);
    r.events.push(control_event(2, m::kHoleMsgTime, 250.0f));  // im laufenden Modus: Zeitgeber neu
    r.run(holes, units, 1);
    CHECK(h.spawn_left_ms <= 250u);
    // 0x341 mit Typ (C2M4: Krieger), ohne Typ nach den Regeln.
    const size_t before = r.spawned.size();
    r.events.push(control_event(2, m::kHoleMsgSpawn, 0x13));
    r.run(holes, units, 1);
    REQUIRE(r.spawned.size() == before + 1);
    CHECK_EQ(r.spawned.back().a, 0x13);
    r.events.push(control_event(2, m::kHoleMsgDeactivate));
    r.run(holes, units, 1);
    CHECK(!h.active());
    r.events.push(control_event(2, m::kHoleMsgDestroy));
    r.run(holes, units, 1);
    CHECK(h.state == HoleState::Destroyed);
}

TEST("mission: BugholeControl unverwundbar (0x35b) und Schutz nach 0x21a") {
    namespace m = restta::mission;
    UnitList units;
    MsvcRand rand(1);
    Bugholes holes(rand, {});
    const UnitId a = add_hole(holes, units, 0, "id = 2\n", true);  // Feature: offen und verwundbar
    CHECK(!invulnerable(units, a));
    CHECK(!m::hole_immune(*holes.find(a)));
    Runner r;
    r.events.push(control_event(2, m::kHoleMsgImmune, 1.0f));
    r.run(holes, units, 1);
    CHECK(invulnerable(units, a));
    CHECK(m::hole_immune(*holes.find(a)));
    r.events.push(control_event(2, m::kHoleMsgImmune, 0.0f));
    r.run(holes, units, 1);
    CHECK(!invulnerable(units, a));
    // Ein Schutz, den ein Skript an der Einheit setzt, bleibt stehen.
    units.find(a)->flags |= restta::game::units::UnitInvulnerable;
    r.run(holes, units, 2);
    CHECK(invulnerable(units, a));

    // Erzeugungspunkt: unsichtbar, nicht wählbar, geschützt. Königin: geschützt. Zu ohne Schalter: verwundbar.
    const UnitId s = add_hole(holes, units, 100, "spawning_point\n");
    const UnitId q = add_hole(holes, units, 200, "queen\n");
    const UnitId d = add_hole(holes, units, 300, "");
    CHECK(units.find(s)->has(restta::game::units::UnitHidden));
    CHECK(units.find(s)->has(restta::game::units::UnitNoSelect));
    CHECK(invulnerable(units, s));
    CHECK(invulnerable(units, q));
    CHECK(!units.find(q)->has(restta::game::units::UnitHidden));
    CHECK(!invulnerable(units, d));
    CHECK(m::hole_immune(*holes.find(d)));  // das Original nähme hier keinen Schaden (ABWEICHUNG der Vorgabe)

    // Mit shield_closed wie im Original: geschützt, solange das Loch nicht offen ist.
    UnitList units2;
    MsvcRand rand2(1);
    m::BugholeParams params;
    params.shield_closed = true;
    Bugholes closed(rand2, {}, params);
    const UnitId c = add_hole(closed, units2, 0, "id = 1\n");
    CHECK(invulnerable(units2, c));
    Runner r2;
    r2.events.push(control_event(1, m::kHoleMsgWake));
    r2.run(closed, units2, 30);
    CHECK(closed.find(c)->state == HoleState::Erupting);
    CHECK(invulnerable(units2, c));
    r2.run(closed, units2, 90);
    CHECK(closed.find(c)->state == HoleState::Open);
    CHECK(!invulnerable(units2, c));
}

TEST("mission: Tanker-Loch bringt beim Ausbruch einen Tanker mit, 0x35e schickt ihn los (fn_43c3a0)") {
    namespace m = restta::mission;
    UnitList units;
    MsvcRand rand(1);
    Bugholes holes(rand, {});
    const UnitId a = add_hole(holes, units, 0, "id = 11\ntanker_hole\ndormant\n");
    Runner r;
    r.run(holes, units, 5);
    CHECK_EQ(holes.find(a)->tanker, kNoUnit);
    r.events.push(control_event(11, m::kHoleMsgWake));
    r.run(holes, units, 1);
    const Bughole& h = *holes.find(a);
    REQUIRE(h.tanker != kNoUnit);
    const Unit* t = units.find(h.tanker);
    REQUIRE(t != nullptr);
    CHECK_EQ(t->type, m::kTankerBugType);
    CHECK_EQ(t->owner, a);
    CHECK_NEAR(t->position.x, 16.0, 1e-5);  // Loch + Richtung (1, 0, 0) * 16
    CHECK_EQ(h.centre_alive, 1);            // Kind wie jeder andere Bug (0x34d)
    CHECK_EQ(holes.alive_bugs(), 1);
    REQUIRE(r.spawned.size() == 1);
    CHECK_EQ(r.spawned[0].unit, h.tanker);
    r.events.push(control_event(11, m::kHoleMsgWake));  // offen bzw. ausbrechend: kein zweiter
    r.run(holes, units, 200);
    int tankers = 0;
    units.for_each([&](const Unit& u) { tankers += u.type == m::kTankerBugType; });
    CHECK_EQ(tankers, 1);

    r.events.push(control_event(11, m::kHoleMsgTankerTo, 0.0f, {40, 7, 0}));
    r.run(holes, units, 1);
    const Unit* moved = units.find(h.tanker);
    CHECK(moved->order.kind == restta::game::units::OrderKind::Move);
    CHECK_NEAR(moved->order.point.y, 7.0, 0.0);

    // Ohne den Schalter bleibt es beim doppelten Abstand der Bugs.
    UnitList units2;
    MsvcRand rand2(1);
    m::BugholeParams params;
    params.tanker_bug = false;
    Bugholes off(rand2, {}, params);
    const UnitId b = add_hole(off, units2, 0, "id = 1\ntanker_hole\nerupted\n");
    Runner r2;
    r2.run(off, units2, 2);
    CHECK_EQ(off.find(b)->tanker, kNoUnit);
}

TEST("mission: Marken je Level wirken wie BugholeControl (bis zur Integration von Welle 10)") {
    namespace m = restta::mission;
    const auto sleeping = [](Bugholes& holes, UnitList& units, float x, int id) {
        const std::string text = "id = " + std::to_string(id) + "\ndormant\nactivated = false\n";
        return add_hole(holes, units, x, text.c_str());
    };
    UnitList units;
    MsvcRand rand(1);
    Bugholes holes(rand, {});
    const UnitId two = sleeping(holes, units, 0, 2);
    const UnitId two_b = sleeping(holes, units, 100, 2);
    const UnitId three = sleeping(holes, units, 200, 3);
    const UnitId four = sleeping(holes, units, 300, 4);
    const UnitId none = add_hole(holes, units, 400, "");
    Runner r;
    const auto send = [&](const char* text, int32_t a, int32_t b = 0, float value = 0.0f) {
        r.events.push(mark_event(text, a, b, value));
        r.run(holes, units, 1);
    };
    send("c1m4_bugholes", 0x358, 2);  // a = Nachricht, b = Datei-id; 0x358 mit 0
    CHECK(!holes.find(two)->dormant());
    CHECK(!holes.find(two_b)->dormant());
    CHECK(holes.find(three)->dormant());
    send("c1m5_bugholes", 0x35b, 2, 1.0f);
    CHECK(invulnerable(units, two));
    CHECK(invulnerable(units, two_b));
    send("c1m5_bugholes", 0x344, 3);
    send("c1m5_bugholes", 0x342, 3);
    CHECK(holes.find(three)->active());
    CHECK(holes.find(three)->mode == HoleMode::Special);
    CHECK(holes.find(three)->state == HoleState::Erupting);
    // C1M6: a = Datei-id mit b = 1 wecken und aktivieren, id 4 dazu ein Tanker am Loch (0x113 Typ 0x19).
    send("c1m6_bugholes", 4, 1);
    CHECK(holes.find(four)->active());
    CHECK(holes.find(four)->state == HoleState::Erupting);
    int tankers = 0;
    units.for_each([&](const Unit& u) {
        if (u.type != m::kTankerBugType) return;
        ++tankers;
        CHECK_NEAR(u.position.x, 300.0, 0.0);
        CHECK_NEAR(std::cos(u.yaw), -1.0, 1e-5);  // Blick zum Ursprung der Karte (ORIGINAL)
        CHECK_EQ(u.owner, kNoUnit);
    });
    CHECK_EQ(tankers, 1);
    // a = 0, b = 2: 0x35c an die Löcher 0 und 1, ihre Bugs laufen zurück.
    CHECK(holes.spawn(none, 0x1a, units, r.events));
    const UnitId bug = holes.find(none)->children[0].unit;
    send("c1m6_bugholes", 0, 2);
    CHECK(units.find(bug)->order.kind == restta::game::units::OrderKind::Move);
    CHECK_NEAR(units.find(bug)->order.point.x, 400.0, 0.0);

    // C2: a = Datei-id, b = Nachricht; C2M1 kennt je Datei-id nur ein Loch (das zuletzt angelegte). C2M7: nur die
    // Nachricht, Datei-id 2.
    send("c2m1_bughole", 2, 0x342);
    CHECK(!holes.find(two)->active());
    CHECK(holes.find(two_b)->active());
    send("c2m3_bughole", 2, 0x342);
    CHECK(holes.find(two)->active());
    send("c2m3_bughole", 2, 0x343);
    CHECK(!holes.find(two_b)->active());
    send("c2m3_bughole", 2, 0x342);
    send("c2m4_bughole", 2, 0x344);
    CHECK(holes.find(two)->mode == HoleMode::Special);
    holes.set_mode_by_id(2, HoleMode::Passive);
    send("c2m7_bughole", 0x344);
    CHECK(holes.find(two)->mode == HoleMode::Special);
    // C3M1: a = Nachricht, b = Datei-id, nur das erste Loch.
    send("c2m3_bughole", 2, 0x343);
    send("c3m1_bugholes", 0x342, 2);
    CHECK(holes.find(two)->active());
    CHECK(!holes.find(two_b)->active());
    // C3M2: nur die Nachricht an das Loch ohne Zeile "id".
    send("c3m2_bugholes", 0x343);
    CHECK(!holes.find(none)->active());
    // Fremde Marken bleiben ohne Wirkung.
    send("c2m1_door", 2, 0x343);
    CHECK(holes.find(two)->active());
}

TEST("mission: Marken an ein einzelnes Loch (c3m3_hole) und an eines der Consort-Löcher (c3m4_consort_spawn)") {
    namespace m = restta::mission;
    UnitList units;
    MsvcRand rand(1);
    Bugholes holes(rand, {});
    const UnitId student = add_hole(holes, units, 0, "id = 2\ndormant\nactivated = false\n");
    const UnitId other = add_hole(holes, units, 100, "id = 2\ndormant\nactivated = false\n");
    Runner r;
    const auto single = [&](UnitId hole, int32_t a, int32_t b = 0, float value = 0.0f) {
        auto e = mark_event("c3m3_hole", a, b, value);
        e.unit = hole;
        r.events.push(std::move(e));
        r.run(holes, units, 1);
    };
    // Neue Datei-id: die Welle an die id 2 geht danach an dem Loch vorbei.
    single(student, 0, 5);
    CHECK_EQ(holes.find(student)->id, 5);
    r.events.push(control_event(2, m::kHoleMsgActivate));
    r.run(holes, units, 1);
    CHECK(!holes.find(student)->active());
    CHECK(holes.find(other)->active());
    single(student, m::kHoleMsgActivate);
    CHECK(holes.find(student)->active());
    CHECK(!holes.find(student)->dormant());
    CHECK(holes.find(student)->mode == HoleMode::Special);
    const size_t before = r.spawned.size();
    single(student, m::kHoleMsgSpawn, 2, 0x1a);
    REQUIRE(r.spawned.size() == before + 2);
    CHECK_EQ(r.spawned.back().a, 0x1a);
    CHECK_EQ(r.spawned.back().other, student);

    // Consort: nur eines der höchstens drei ersten Löcher mit der Datei-id 5.
    const UnitId five = add_hole(holes, units, 200, "id = 5\n");
    const UnitId six = add_hole(holes, units, 300, "id = 5\n");
    const UnitId fourth = add_hole(holes, units, 400, "id = 5\n");
    const size_t spawned = r.spawned.size();
    for (int i = 0; i < 12; ++i) {
        r.events.push(mark_event("c3m4_consort_spawn", 0));
        r.run(holes, units, 1);
    }
    REQUIRE(r.spawned.size() == spawned + 12);
    for (size_t i = spawned; i < r.spawned.size(); ++i) {
        CHECK_EQ(r.spawned[i].a, static_cast<int32_t>(m::kConsortBugType));
        CHECK(r.spawned[i].other == student || r.spawned[i].other == five || r.spawned[i].other == six);
    }
    CHECK_EQ(holes.find(fourth)->spawned, 0);
}

TEST("mission: C1M2 Datei-id 3 ist ein Loch, bh_sample.txt keins (fünf Löcher)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const restta::files::FileSystem fs(dir);
    const MissionNet net = load_mission_net(fs, "C1M2");
    CHECK_EQ(net.nodes, 5);  // "5 Bugholes": bh_sample.txt hat keinen Knoten (13.57 d)
    const LevelEntry* lvl = nullptr;
    for (const LevelEntry& l : restta::mission::level_table())
        if (l.name == "C1M2") lvl = &l;
    REQUIRE(lvl != nullptr);
    restta::mission::BugholeParams params;
    params.is_feature = restta::mission::bughole_feature_check(net.map);
    UnitList units;
    MsvcRand rand(1);
    Bugholes holes(rand, {}, params);
    CHECK_EQ(holes.create(net.mesh, net.files, *lvl, units, nullptr, nullptr), 5);
    const Bughole* three = nullptr;
    for (const Bughole& h : holes.holes()) {
        CHECK(h.id == 0 || h.id == 3);
        if (h.id == 3) three = &h;
    }
    REQUIRE(three != nullptr);
    CHECK_EQ(three->note, std::string("3"));
    CHECK(three->mode == HoleMode::Special);
    Runner r;
    CHECK_EQ(holes.control(3, 1, 0.0f, {}, units, r.events), 1);  // computer_state3_send_353_4b2d30
    CHECK(three->mode == HoleMode::Alert);
}

TEST("mission: C2M1 Löcher nach Datei-id, Erzeugungspunkte und Tanker-Welle") {
    namespace m = restta::mission;
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const restta::files::FileSystem fs(dir);
    const MissionNet net = load_mission_net(fs, "C2M1");
    const LevelEntry* lvl = nullptr;
    for (const LevelEntry& l : restta::mission::level_table())
        if (l.name == "C2M1") lvl = &l;
    REQUIRE(lvl != nullptr);
    m::BugholeParams params;
    params.is_feature = m::bughole_feature_check(net.map);
    UnitList units;
    MsvcRand rand(1);
    Bugholes holes(rand, {}, params);
    // 19 Knoten, 13 bh-Dateien: mehrere Knoten teilen sich T_1, 2_2, 4_1 und 5_1; für 2_1 (id 5) gibt es keinen
    // Knoten, die Nachrichten an die Datei-id 5 treffen niemanden.
    CHECK_EQ(holes.create(net.mesh, net.files, *lvl, units, nullptr, nullptr), 19);
    std::map<int, int> by_id;
    for (const Bughole& h : holes.holes()) ++by_id[h.id];
    const std::map<int, int> expected{{0, 3}, {1, 1}, {2, 1}, {3, 1},  {4, 1},  {6, 2},
                                      {7, 1}, {8, 1}, {9, 1}, {10, 3}, {11, 1}, {12, 3}};
    CHECK(by_id == expected);
    for (const Bughole& h : holes.holes()) {
        const bool point = h.id >= 1 && h.id <= 4;  // bh_1_1 bis bh_1_4
        CHECK((h.kind == HoleKind::SpawningPoint) == point);
        CHECK(units.find(h.unit)->has(restta::game::units::UnitHidden) == point);
    }
    // Create des Skripts: 1 bis 4 aus; third_wave: 10 bis 12 wecken und aktivieren.
    Runner r;
    for (int id = 1; id <= 4; ++id) r.events.push(control_event(id, m::kHoleMsgDeactivate));
    r.run(holes, units, 1);
    for (const Bughole& h : holes.holes())
        if (h.kind == HoleKind::SpawningPoint) CHECK(!h.active());
    for (int id = 10; id <= 12; ++id) {
        r.events.push(control_event(id, m::kHoleMsgWake));
        r.events.push(control_event(id, m::kHoleMsgActivate));
    }
    r.run(holes, units, 1);
    const Bughole* tanker_hole = nullptr;
    for (const Bughole& h : holes.holes())
        if (h.id == 11) tanker_hole = &h;
    REQUIRE(tanker_hole != nullptr);
    CHECK(restta::files::iequals(tanker_hole->note, "t_2"));
    REQUIRE(tanker_hole->tanker != kNoUnit);
    CHECK_EQ(units.find(tanker_hole->tanker)->type, m::kTankerBugType);
    const restta::nav::NodeIndex ss13 = net.mesh.find_by_note("SS13");
    REQUIRE(ss13 != restta::nav::kNoIndex);
    r.events.push(control_event(11, m::kHoleMsgTankerTo, 0.0f, net.mesh.nodes()[ss13].pos));
    r.run(holes, units, 1);
    CHECK(units.find(tanker_hole->tanker)->order.kind == restta::game::units::OrderKind::Move);
}

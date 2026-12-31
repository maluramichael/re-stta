// Wanzenlöcher (mission/bugholes.h): Vorgaben aus Level und Datei, Zeitgeber in ms, Grenzen (totalbugs, Höchstzahl des
// Levels), Moduswechsel, Ausbruch dynamischer Löcher, Zählung beim Tod der Kinder (ORIGINAL), Typverteilung
// (ABWEICHUNG bei Summe 0), Zerstören, Uber-Notiz, Debug; mit RESTTA_DATA alle Löcher der 25 Einsätze (Steuerung durch
// Skripte: test_bugholes_control.cpp).
#include "test.h"

#include "test_bugholes_support.h"

#include <functional>

namespace {

// Kamera im Ursprung: der Spieler ist nah an Löchern dort.
restta::mission::BugholeParams player_near() {
    restta::mission::BugholeParams params;
    params.camera_point = [] { return std::optional<vec3>(vec3{0, 0, 0}); };
    return params;
}

Unit soldier_at(float x, const std::function<void(Unit&)>& change = {}) {
    Unit u;
    u.kind = UnitKind::Soldier;
    u.type = 0x5a;
    u.side = Side::Human;
    u.place({x, 0, 0}, 0.0f);
    if (change) change(u);
    return u;
}

// Influence on a dynamic hole at the origin (radius 60) after its first period.
float influence_of(const std::vector<Unit>& around) {
    UnitList units;
    MsvcRand rand(1);
    Bugholes holes(rand, {});
    add_hole(holes, units, 0.0f, "passive = 6 1000\n");
    for (const Unit& u : around) units.add(u);
    Runner r;
    r.run(holes, units, 60);
    return holes.holes()[0].influence;
}

// Netz: Loch 1 (Typ 9, Bit 24) mit Richtungsknoten 2 (Typ 9 ohne Bit 24); Uber-Knoten 3 (Bits 24 und 26, Notiz
// "0 2 0") mit drei Nachbarn ohne Bit 26; Knoten 7 mit Bits 24 und 26 und kaputter Notiz.
restta::nav::NavMesh uber_net() {
    restta::nav::NavFile nf;
    const auto node = [&](int32_t id, uint32_t flags, vec3 pos, std::string note, const std::vector<int32_t>& links) {
        restta::nav::FileNode n;
        n.id = id;
        n.flags = flags;
        n.pos = pos;
        n.radius = 1.0f;
        n.note = std::move(note);
        for (const int32_t to : links) {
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
    return mesh.take();
}

// Was alle Löcher der Einsätze zusammen ergeben.
struct HoleCensus {
    int total = 0, with_file = 0, missions = 0;
    std::map<std::string, int> codes;
    std::map<int, int> kinds;
    std::vector<std::string> details;
    int zero_weights = 0, guessed_features = 0;

    // Diagnosen, Arten und leere Verteilungen eines Einsatzes zählen.
    void count(const LevelEntry& lvl, const restta::Diagnostics& diag, const Bugholes& holes) {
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
    }
    void add_mission(const restta::files::FileSystem& fs, const LevelEntry& lvl) {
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
        const int made = holes.create(net.mesh, files, lvl, {units, &ev, &diag});
        CHECK_EQ(made, nodes);
        CHECK_EQ(static_cast<int>(holes.holes().size()), nodes);
        CHECK_EQ(holes.bug_limit(), lvl.unknown_c4);
        count(lvl, diag, holes);
        total += made;
        with_file += static_cast<int>(files.size());
        ++missions;
        run_with_soldiers(holes, units, lvl);
    }
    // Einen Soldaten neben jedes Loch und 20 s laufen lassen: keine Grenze überschritten.
    static void run_with_soldiers(Bugholes& holes, UnitList& units, const LevelEntry& lvl) {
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
};

}  // namespace

TEST("mission: Wanzenloch Vorgaben aus dem Level (bughole_init_43cba0)") {
    UnitList units;
    MsvcRand rand(1);
    Bugholes holes(rand, {});
    const LevelEntry lvl = test_level();
    restta::Diagnostics diag;
    const UnitId fu = add_hole_unit(units, {0, 0, 0});
    const Bughole& f = holes.add(*units.find(fu), site({0, 0, 0}, kFeature), nullptr, {lvl, &diag});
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
    const Bughole& d = holes.add(*units.find(du), site({100, 0, 0}, kDynamic), nullptr, {lvl, &diag});
    CHECK(d.kind == HoleKind::Dynamic);
    CHECK(d.state == HoleState::Closed);
    CHECK_NEAR(d.radius, 60.0, 0.0);
    CHECK_EQ(d.num_workers, 0);
    CHECK((d.flags & restta::mission::kHoleFar) == 0);

    // Ohne Richtungsknoten: Hopper-Loch, Diagnose 0x5645b8, Richtung nach oben, keine Region.
    BugholeSite s = site({200, 0, 0}, kFeature);
    s.direction_node.reset();
    const UnitId hu = add_hole_unit(units, {200, 0, 0});
    const Bughole& h = holes.add(*units.find(hu), s, nullptr, {lvl, &diag});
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
    const Bughole& h = holes.add(*units.find(u), site({0, 0, 0}, kDynamic), &file, {lvl});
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
    const Bughole& h2 = holes.add(*units.find(u2), site({50, 0, 0}, kDynamic), &larva, {lvl});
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
    const Bughole& p = holes.add(*units.find(a), site({0, 0, 0}, kDynamic), &sp, {lvl, &diag});
    CHECK(p.kind == HoleKind::SpawningPoint);
    CHECK(p.state == HoleState::Open);
    CHECK_EQ(p.num_workers, 0);
    CHECK(diag.empty());
    // Feature-Loch kann kein Erzeugungspunkt werden (0x564380), Käfig nur am dynamischen Loch.
    const auto bad = file_of("spawning_point\ncage\n");
    const UnitId b = add_hole_unit(units, {50, 0, 0});
    const Bughole& f = holes.add(*units.find(b), site({50, 0, 0}, kFeature), &bad, {lvl, &diag});
    CHECK(f.kind == HoleKind::Feature);
    CHECK_EQ(diag.size(), 2u);
    // erupted: dynamisches Loch sofort offen (erupt_start_43afc0(p, 0, 1)).
    const auto er = file_of("erupted\ntraining_cage\ntraining_cage\n");
    diag.clear();
    const UnitId c = add_hole_unit(units, {100, 0, 0});
    const Bughole& e = holes.add(*units.find(c), site({100, 0, 0}, kDynamic), &er, {lvl, &diag});
    CHECK(e.state == HoleState::Open);
    CHECK((e.flags & restta::mission::kHoleTrainingCage) != 0);
    REQUIRE(diag.size() == 1);  // zweiter training_cage
    CHECK_EQ(diag[0].code, std::string("bughole.designator"));
}

TEST("mission: Wanzenloch Zeitgeber in ms erzeugt im Takt des Modus") {
    UnitList units;
    MsvcRand rand(1);
    Bugholes holes(rand, {}, player_near());
    const LevelEntry lvl = test_level();
    const UnitId u = add_hole_unit(units, {0, 0, 0});
    holes.add(*units.find(u), site({0, 0, 0}, kFeature), nullptr, {lvl});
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
    holes.add(*units.find(u), site({0, 0, 0}, kFeature), nullptr, {lvl});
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
    holes.add(*units.find(u), site({0, 0, 0}, kDynamic), nullptr, {lvl});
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
    holes2.add(*units2.find(a), site({0, 0, 0}, kDynamic), nullptr, {l2});
    holes2.add(*units2.find(b), site({100, 0, 0}, kDynamic), nullptr, {l2});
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
    holes3.add(*units3.find(c), site({0, 0, 0}, kDynamic), nullptr, {l3});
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
    holes.add(*units.find(u), site({0, 0, 0}, kDynamic), &file, {lvl});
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
    Bugholes holes(rand, {}, player_near());
    const LevelEntry lvl = test_level();
    const UnitId u = add_hole_unit(units, {0, 0, 0});
    holes.add(*units.find(u), site({0, 0, 0}, kFeature), nullptr, {lvl});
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

TEST("mission: Wanzenloch Nachricht 0x353 setzt den Modus der Löcher mit der Datei-id") {
    UnitList units;
    MsvcRand rand(1);
    Bugholes holes(rand, {});
    const LevelEntry lvl = test_level();
    // Wie bh_3.txt von C1M2: Startmodus speziell ("special = 0 0" lässt die Zeit der Vorgabe, 20000 ms).
    const auto three = file_of("id = 3\nstartmode = 2\nspecial = 0 0\n");
    const UnitId a = add_hole_unit(units, {0, 0, 0});
    holes.add(*units.find(a), site({0, 0, 0}, kFeature), &three, {lvl});
    const UnitId b = add_hole_unit(units, {500, 0, 0});
    holes.add(*units.find(b), site({500, 0, 0}, kFeature), nullptr, {lvl});
    CHECK(holes.find(a)->mode == HoleMode::Special);
    CHECK_EQ(holes.find(a)->spawn_left_ms, 20000u);
    Runner r;
    r.run(holes, units, 3);
    r.events.push(control_event(3, static_cast<int32_t>(HoleMode::Alert)));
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
    holes.add(*units.find(u), site({0, 0, 0}, kDynamic), &file, {lvl});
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
    holes2.add(*units2.find(v), site({0, 0, 0}, kDynamic), &sleepy, {lvl});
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
    holes3.add(*units3.find(w), site({0, 0, 0}, kDynamic), nullptr, {lvl});
    Runner r3;
    r3.run(holes3, units3, 10);
    r3.events.push(EventKind::UnitDamaged, w);
    r3.run(holes3, units3, 50);
    CHECK_NEAR(holes3.holes()[0].influence, 5.0, 0.0);
    CHECK(holes3.holes()[0].state == HoleState::Erupting);
}

TEST("mission: Wanzenloch a cloaked soldier adds nothing to the influence (0x434b00)") {
    // ORIGINAL: the first unit in the radius still adds its 1, which does not pass the threshold 1.
    const float alone = influence_of({soldier_at(30.0f, [](Unit& u) { u.cloaked = u.unseen = true; })});
    CHECK_NEAR(alone, 1.0, 1e-5);
    const float second =
        influence_of({soldier_at(30.0f), soldier_at(30.0f, [](Unit& u) { u.cloaked = u.unseen = true; })});
    CHECK_NEAR(second, 2.5, 1e-5);
}

TEST("mission: Wanzenloch a soldier in stealth counts half (0x434b00)") {
    const auto stealth = [](Unit& u) { u.behaviour = restta::game::units::Behaviour::Stealth; };
    CHECK_NEAR(influence_of({soldier_at(30.0f, stealth)}), 1.75, 1e-5);
    CHECK_NEAR(influence_of({soldier_at(30.0f), soldier_at(30.0f, stealth)}), 3.25, 1e-5);
}

TEST("mission: Wanzenloch a normal soldier counts fully, more with his mass (0x434b00)") {
    CHECK_NEAR(influence_of({soldier_at(30.0f)}), 2.5, 1e-5);
    CHECK_NEAR(influence_of({soldier_at(30.0f, [](Unit& u) { u.mass = 200.0f; })}), 2.8, 1e-5);
}

TEST("mission: Wanzenloch turrets and actors out of the grid do not wake it (flags 0x400000, 0x10040c8)") {
    CHECK_NEAR(influence_of({soldier_at(30.0f, [](Unit& u) { u.kind = UnitKind::Vehicle; })}), 0.0, 0.0);
    CHECK_NEAR(influence_of({soldier_at(30.0f, [](Unit& u) { u.flags |= restta::game::units::UnitPassable; })}), 0.0,
               0.0);
}

TEST("mission: Wanzenloch Alarm hält 40 s und fällt dann mit 0,2 je s") {
    UnitList units;
    MsvcRand rand(1);
    Bugholes holes(rand, {});
    const LevelEntry lvl = test_level();
    const auto file = file_of("threshold = 100\n");  // nie ausbrechen
    const UnitId u = add_hole_unit(units, {0, 0, 0});
    holes.add(*units.find(u), site({0, 0, 0}, kDynamic), &file, {lvl});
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
    Bugholes holes(rand, {}, player_near());
    const LevelEntry lvl = test_level();
    const UnitId u = add_hole_unit(units, {0, 0, 0});
    const UnitId v = add_hole_unit(units, {500, 0, 0});
    holes.add(*units.find(u), site({0, 0, 0}, kFeature), nullptr, {lvl});
    holes.add(*units.find(v), site({500, 0, 0}, kFeature), nullptr, {lvl});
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
    holes.add(*units.find(w), site({900, 0, 0}, kDynamic), nullptr, {lvl});
    units.find(w)->health = 0.0f;
    r.run(holes, units, 5);
    CHECK(holes.holes()[2].state == HoleState::Closed);
    r.events.push(EventKind::UnitDamaged, w);
    r.run(holes, units, 1);
    CHECK(holes.holes()[2].state == HoleState::Destroyed);
}

TEST("mission: Wanzenloch nerve gas seals the hole: dead, one UnitKilled with b = 1, no more bugs") {
    UnitList units;
    MsvcRand rand(1);
    Bugholes holes(rand, {}, player_near());
    const LevelEntry lvl = test_level();
    const UnitId u = add_hole_unit(units, {0, 0, 0});
    holes.add(*units.find(u), site({0, 0, 0}, kFeature), nullptr, {lvl});
    const UnitId thrower = add_soldier(units, {20, 0, 0});
    Runner r;
    r.run(holes, units, 30);
    CHECK_EQ(r.spawned.size(), 1u);
    CHECK_EQ(holes.open_holes().size(), 1u);
    CHECK_EQ(holes.nearest_hole({20, 0, 0}), u);

    r.events.begin_tick(++r.tick);
    Bugholes::seal(u, thrower, units, r.events);
    const Unit& dead = *units.find(u);
    CHECK(dead.has(restta::game::units::UnitDead));
    CHECK_EQ(dead.health, 0.0f);
    CHECK(dead.state == restta::game::units::UnitState::Dead);
    CHECK_EQ(dead.killer, thrower);
    int kills = 0;
    for (const auto& e : r.events.events()) {
        if (e.kind != EventKind::UnitKilled) continue;
        ++kills;
        CHECK_EQ(e.unit, u);
        CHECK_EQ(e.other, thrower);
        CHECK_EQ(e.a, static_cast<int32_t>(restta::mission::kBugholeUnitType));
        CHECK_EQ(e.b, 1);
    }
    CHECK_EQ(kills, 1);

    r.run(holes, units, 120);
    CHECK_EQ(r.spawned.size(), 1u);
    CHECK(holes.holes()[0].state == HoleState::Destroyed);
    CHECK(holes.open_holes().empty());
}

TEST("mission: Uber-Notiz und Anlegen aus dem Wegnetz (misscont_spawn_uber_bugholes_4f1330)") {
    using restta::mission::parse_uber_note;
    CHECK_EQ(*parse_uber_note("1 3 2"), 3);
    CHECK_EQ(*parse_uber_note(" 4 2 7"), 2);
    CHECK(!parse_uber_note("1 3").has_value());
    CHECK(!parse_uber_note("B_1").has_value());

    const restta::nav::NavMesh mesh = uber_net();

    std::vector<restta::mission::MissionBughole> files(1);
    files[0].note = "1_1";
    files[0].file = file_of("id = 11\n");
    UnitList units;
    MsvcRand rand(5);
    Bugholes holes(rand, {});
    EventQueue ev;
    restta::Diagnostics diag;
    const int n = holes.create(mesh, files, test_level(), {units, &ev, &diag});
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
    CHECK_EQ(again.create(mesh, files, test_level(), {units, &ev2, nullptr}), 3);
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
    holes.add(*units.find(u), site({0, 0, 0}, kDynamic), nullptr, {lvl});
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
    HoleCensus census;
    for (const LevelEntry& lvl : restta::mission::level_table()) census.add_mission(fs, lvl);
    CHECK_EQ(census.missions, 25);
    CHECK_EQ(census.total, 318);      // Typ-9-Knoten mit Bit 24 in allen 25 Wegnetzen (Zählung 3.12.)
    CHECK_EQ(census.with_file, 318);  // jeder hat seine bh-Datei
    CHECK_EQ(census.codes["bughole.no_file"], 0);
    CHECK_EQ(census.codes["misscont.uber_note"], 0);
    std::printf("    Wanzenlöcher: %d (feature %d, dynamisch %d, erzeugungspunkt %d); Diagnosen:", census.total,
                census.kinds[0], census.kinds[1], census.kinds[2]);
    for (const auto& [c, n] : census.codes) std::printf(" %s=%d", c.c_str(), n);
    std::printf("; Verteilung leer: %d; Feature nach Faustregel: %d\n", census.zero_weights, census.guessed_features);
    for (const std::string& d : census.details) std::printf("    %s\n", d.c_str());
    // Mit der Karte (Klassen "Bug Hole" und "BugHoleClosed") ist jeder Bezeichner im passenden Zustand; die Faustregel
    // "zwei F-Objekte" hält die beiden Eiersäcke (Klasse "Egg Fall", einer davon C3M2 1_1) fälschlich für
    // Feature-Löcher.
    CHECK_EQ(census.codes["bughole.designator"], 0);
    CHECK_EQ(census.kinds[0], 106);
    CHECK_EQ(census.guessed_features, 108);
}

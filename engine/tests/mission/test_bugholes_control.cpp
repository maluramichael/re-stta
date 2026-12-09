// Steuerung der Wanzenlöcher durch Missionsskripte (mission/bugholes.h, EventKind::BugholeControl und die Marken):
// Modus, Aktivieren, Wecken, Schutz, Tanker, Marken je Level, Löcher nach Datei-id.
#include "test.h"

#include "test_bugholes_support.h"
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
    CHECK_EQ(holes.control(0, {static_cast<int32_t>(HoleMode::Special), 0.0f, {}}, units, r.events), 1);
    CHECK(holes.find(c)->mode == HoleMode::Special);
    CHECK_EQ(holes.control(3, {restta::mission::kHoleMsgMode, 1.0f, {}}, units, r.events), 2);
    CHECK(holes.find(a)->mode == HoleMode::Alert);
    CHECK_EQ(holes.control(3, {restta::mission::kHoleMsgMode, 3.0f, {}}, units, r.events), 0);  // kein Modus 3
    CHECK_EQ(holes.control(3, {0x34e, 0.0f, {}}, units, r.events), 0);                          // keine Nachricht
    CHECK_EQ(holes.control(9, {restta::mission::kHoleMsgWake, 0.0f, {}}, units, r.events), 0);  // keine solche Datei
    // Nur ein Loch der Datei-id: das zuletzt angelegte (C2M1) bzw. das erste nicht zerstörte (C3M1).
    CHECK_EQ(holes.control(3, {restta::mission::kHoleOnlyLast | 2, 0.0f, {}}, units, r.events), 1);
    CHECK(holes.find(a)->mode == HoleMode::Alert);
    CHECK(holes.find(b)->mode == HoleMode::Special);
    CHECK(holes.destroy(a));  // zerstörte Löcher zählen nicht
    CHECK_EQ(holes.control(3, {restta::mission::kHoleOnlyFirst | 2, 0.0f, {}}, units, r.events), 1);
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
    const UnitId a = add_feature_hole(holes, units, 0, "id = 2\n");  // Feature: offen und verwundbar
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

namespace {

// Fünf Löcher (Datei-id 2 zweimal, 3, 4 und eines ohne id), die schlafen; send schickt eine Marke und lässt einen Tick
// laufen.
struct MarkRig {
    UnitList units;
    MsvcRand rand{1};
    Bugholes holes{rand, {}};
    Runner r;
    UnitId two = kNoUnit, two_b = kNoUnit, three = kNoUnit, four = kNoUnit, none = kNoUnit;

    MarkRig() {
        two = sleeping(0, 2);
        two_b = sleeping(100, 2);
        three = sleeping(200, 3);
        four = sleeping(300, 4);
        none = add_hole(holes, units, 400, "");
    }
    UnitId sleeping(float x, int id) {
        const std::string text = "id = " + std::to_string(id) + "\ndormant\nactivated = false\n";
        return add_hole(holes, units, x, text.c_str());
    }
    void send(const char* text, int32_t a, int32_t b = 0, float value = 0.0f) {
        r.events.push(mark_event(text, a, b, value));
        r.run(holes, units, 1);
    }
};

}  // namespace

TEST("mission: Marken je Level von C1 wirken wie BugholeControl (bis zur Integration von Welle 10)") {
    namespace m = restta::mission;
    MarkRig g;
    g.send("c1m4_bugholes", 0x358, 2);  // a = Nachricht, b = Datei-id; 0x358 mit 0
    CHECK(!g.holes.find(g.two)->dormant());
    CHECK(!g.holes.find(g.two_b)->dormant());
    CHECK(g.holes.find(g.three)->dormant());
    g.send("c1m5_bugholes", 0x35b, 2, 1.0f);
    CHECK(invulnerable(g.units, g.two));
    CHECK(invulnerable(g.units, g.two_b));
    g.send("c1m5_bugholes", 0x344, 3);
    g.send("c1m5_bugholes", 0x342, 3);
    CHECK(g.holes.find(g.three)->active());
    CHECK(g.holes.find(g.three)->mode == HoleMode::Special);
    CHECK(g.holes.find(g.three)->state == HoleState::Erupting);
    // C1M6: a = Datei-id mit b = 1 wecken und aktivieren, id 4 dazu ein Tanker am Loch (0x113 Typ 0x19).
    g.send("c1m6_bugholes", 4, 1);
    CHECK(g.holes.find(g.four)->active());
    CHECK(g.holes.find(g.four)->state == HoleState::Erupting);
    int tankers = 0;
    g.units.for_each([&](const Unit& u) {
        if (u.type != m::kTankerBugType) return;
        ++tankers;
        CHECK_NEAR(u.position.x, 300.0, 0.0);
        CHECK_NEAR(std::cos(u.yaw), -1.0, 1e-5);  // Blick zum Ursprung der Karte (ORIGINAL)
        CHECK_EQ(u.owner, kNoUnit);
    });
    CHECK_EQ(tankers, 1);
    // a = 0, b = 2: 0x35c an die Löcher 0 und 1, ihre Bugs laufen zurück.
    CHECK(g.holes.spawn(g.none, 0x1a, g.units, g.r.events));
    const UnitId bug = g.holes.find(g.none)->children[0].unit;
    g.send("c1m6_bugholes", 0, 2);
    CHECK(g.units.find(bug)->order.kind == restta::game::units::OrderKind::Move);
    CHECK_NEAR(g.units.find(bug)->order.point.x, 400.0, 0.0);
}

TEST("mission: Marken je Level von C2 und C3 wirken wie BugholeControl (bis zur Integration von Welle 10)") {
    MarkRig g;
    // C2: a = Datei-id, b = Nachricht; C2M1 kennt je Datei-id nur ein Loch (das zuletzt angelegte). C2M7: nur die
    // Nachricht, Datei-id 2.
    g.send("c2m1_bughole", 2, 0x342);
    CHECK(!g.holes.find(g.two)->active());
    CHECK(g.holes.find(g.two_b)->active());
    g.send("c2m3_bughole", 2, 0x342);
    CHECK(g.holes.find(g.two)->active());
    g.send("c2m3_bughole", 2, 0x343);
    CHECK(!g.holes.find(g.two_b)->active());
    g.send("c2m3_bughole", 2, 0x342);
    g.send("c2m4_bughole", 2, 0x344);
    CHECK(g.holes.find(g.two)->mode == HoleMode::Special);
    g.holes.set_mode_by_id(2, HoleMode::Passive);
    g.send("c2m7_bughole", 0x344);
    CHECK(g.holes.find(g.two)->mode == HoleMode::Special);
    // C3M1: a = Nachricht, b = Datei-id, nur das erste Loch.
    g.send("c2m3_bughole", 2, 0x343);
    g.send("c3m1_bugholes", 0x342, 2);
    CHECK(g.holes.find(g.two)->active());
    CHECK(!g.holes.find(g.two_b)->active());
    // C3M2: nur die Nachricht an das Loch ohne Zeile "id".
    g.send("c3m2_bugholes", 0x343);
    CHECK(!g.holes.find(g.none)->active());
    // Fremde Marken bleiben ohne Wirkung.
    g.send("c2m1_door", 2, 0x343);
    CHECK(g.holes.find(g.two)->active());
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
    CHECK_EQ(holes.control(3, {1, 0.0f, {}}, units, r.events), 1);  // computer_state3_send_353_4b2d30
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

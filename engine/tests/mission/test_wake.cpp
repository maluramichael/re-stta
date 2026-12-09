// Wecken schlafender Einheiten (mission/wake.h, Entscheidung 13.75): Regel von unit_order_step_41fce0 (10 m in 3D,
// gleiche Partei), keine doppelte Meldung, DormantActivity, Lagen wie in C1M3 und C3M4; Datentest zu 0x55c318 und den
// Schläfern der Datendateien.
#include "exe_image.h"
#include "test.h"

#include "core/files.h"
#include "mission/mission_files.h"
#include "mission/scripts/c1m7.h"
#include "mission/wake.h"

#include <map>
#include <string>
#include <vector>

using namespace restta;
using game::EventKind;
using game::units::Side;
using game::units::Unit;
using game::units::UnitId;
using game::units::UnitKind;
using mission::WakeRules;
using mission::WakeSystem;

namespace {

// Einsatz ohne alles außer Einheiten und Ereignissen; je run ein Tick wie in Phase A.
struct Field {
    game::units::UnitList units;
    game::EventQueue events;
    WakeSystem wake;
    uint64_t tick = 100;
    uint64_t cursor = 0;
    std::vector<game::GameEvent> awake;

    explicit Field(WakeRules rules = {}) : wake(rules) {}

    UnitId add(vec3 pos, uint32_t flags = 0, Side side = Side::Human, UnitKind kind = UnitKind::Soldier) {
        Unit u;
        u.side = side;
        u.kind = kind;
        u.flags = flags;
        u.place(pos, 0.0f);
        return units.add(u);
    }
    UnitId sleeper(vec3 pos, uint32_t more = 0) { return add(pos, game::units::UnitAsleep | more); }
    UnitId trooper(vec3 pos) { return add(pos, game::units::UnitStrikeTeam); }
    Unit& unit(UnitId id) {
        Unit* u = units.find(id);
        REQUIRE(u != nullptr);
        return *u;
    }
    bool asleep(UnitId id) { return unit(id).has(game::units::UnitAsleep); }
    void move(UnitId id, vec3 pos) { unit(id).place(pos, 0.0f); }
    void activity(UnitId id, int32_t value) {
        events.push(EventKind::UnitControl, id, game::units::kNoUnit, mission::kUnitControlDormantActivity, value);
    }

    int run(int ticks = 1) {
        int woken = 0;
        for (int i = 0; i < ticks; ++i) {
            events.begin_tick(++tick);
            woken += wake.update(units, events, tick);
            events.read(cursor, [&](const game::GameEvent& e) {
                if (e.kind == EventKind::UnitAwake) awake.push_back(e);
            });
        }
        return woken;
    }
};

}  // namespace

TEST("mission: Wecken bei höchstens 10 m, Meldung mit Wecker, Flag fällt") {
    CHECK_EQ(WakeRules{}.distance_sq, 100.0f);
    CHECK(!WakeRules{}.planar);
    CHECK(!WakeRules{}.strike_team_only);

    Field f;
    const UnitId sleeper = f.sleeper({100.0f, 100.0f, 5.0f});
    const UnitId team = f.trooper({110.01f, 100.0f, 5.0f});
    CHECK_EQ(f.run(), 0);
    CHECK(f.asleep(sleeper));

    f.move(team, {110.0f, 100.0f, 5.0f});  // genau 10 m: höchstens, nicht kleiner (0x41fd81)
    CHECK_EQ(f.run(), 1);
    CHECK(!f.asleep(sleeper));
    REQUIRE(f.awake.size() == 1);
    CHECK_EQ(f.awake[0].unit, sleeper);
    CHECK_EQ(f.awake[0].other, team);
}

TEST("mission: Wecken misst in 3D, planar nur in der Ebene") {
    // 8 m daneben und 7 m höher: in der Ebene nah, im Raum 10,6 m.
    Field f;
    const UnitId sleeper = f.sleeper({0.0f, 0.0f, 0.0f});
    f.trooper({8.0f, 0.0f, 7.0f});
    CHECK_EQ(f.run(), 0);
    CHECK(f.asleep(sleeper));

    WakeRules flat;
    flat.planar = true;
    Field g(flat);
    const UnitId other = g.sleeper({0.0f, 0.0f, 0.0f});
    g.trooper({8.0f, 0.0f, 7.0f});
    CHECK_EQ(g.run(), 1);
    CHECK(!g.asleep(other));
}

TEST("mission: Wecken nicht durch Bugs, Tote, Schlafende, Verborgene oder Objekte") {
    Field f;
    const UnitId sleeper = f.sleeper({0.0f, 0.0f, 0.0f});
    f.add({1.0f, 0.0f, 0.0f}, 0, Side::Computer, UnitKind::Bug);
    f.add({0.0f, 1.0f, 0.0f}, game::units::UnitDead | game::units::UnitStrikeTeam);
    f.add({0.0f, 2.0f, 0.0f}, game::units::UnitHidden | game::units::UnitStrikeTeam);
    f.add({0.0f, 3.0f, 0.0f}, 0, Side::Human, UnitKind::Object);
    f.sleeper({2.0f, 2.0f, 0.0f});
    CHECK_EQ(f.run(5), 0);
    CHECK(f.asleep(sleeper));
    CHECK(f.awake.empty());
}

TEST("mission: Wecken durch Fahrzeuge und andere Menschen derselben Partei") {
    Field f;
    const UnitId a = f.sleeper({0.0f, 0.0f, 0.0f});
    const UnitId b = f.sleeper({100.0f, 0.0f, 0.0f});
    const UnitId truck = f.add({3.0f, 0.0f, 0.0f}, 0, Side::Human, UnitKind::Vehicle);
    const UnitId civilian = f.add({103.0f, 0.0f, 0.0f});
    CHECK_EQ(f.run(), 2);
    REQUIRE(f.awake.size() == 2);
    CHECK_EQ(f.awake[0].unit, a);
    CHECK_EQ(f.awake[0].other, truck);
    CHECK_EQ(f.awake[1].unit, b);
    CHECK_EQ(f.awake[1].other, civilian);
}

TEST("mission: Wecken mit strike_team_only nur durch das Strike-Team") {
    WakeRules rules;
    rules.strike_team_only = true;
    Field f(rules);
    const UnitId sleeper = f.sleeper({0.0f, 0.0f, 0.0f});
    f.add({2.0f, 0.0f, 0.0f});
    CHECK_EQ(f.run(), 0);
    f.trooper({4.0f, 0.0f, 0.0f});
    CHECK_EQ(f.run(), 1);
    CHECK(!f.asleep(sleeper));
}

TEST("mission: Wecken meldet je Einheit nur einmal") {
    Field f;
    const UnitId sleeper = f.sleeper({0.0f, 0.0f, 0.0f});
    f.trooper({2.0f, 0.0f, 0.0f});
    f.trooper({0.0f, 2.0f, 0.0f});
    CHECK_EQ(f.run(30), 1);
    REQUIRE(f.awake.size() == 1);
    CHECK_EQ(f.awake[0].unit, sleeper);
    // Legt ein Skript die Einheit erneut schlafen (0x225 mit 1), weckt die Nähe sie wieder.
    f.unit(sleeper).flags |= game::units::UnitAsleep;
    CHECK_EQ(f.run(3), 1);
    CHECK_EQ(f.awake.size(), size_t{2});
}

TEST("mission: Wecken lässt gehaltene Schläfer, Bugs und Fahrzeuge liegen") {
    // So führen die Skripte Einheiten: Sigma 5 geschützt (C1M7), Zombies verborgen und unverwundbar (C3M1),
    // Techniker gelenkt (C3M3), Hopper als schlafende Bugs (C2M7).
    Field f;
    const std::vector<UnitId> held = {
        f.sleeper({0.0f, 0.0f, 0.0f}, game::units::UnitInvulnerable),
        f.sleeper({1.0f, 0.0f, 0.0f}, game::units::UnitHidden),
        f.sleeper({2.0f, 0.0f, 0.0f}, game::units::UnitScripted),
        f.add({3.0f, 0.0f, 0.0f}, game::units::UnitAsleep, Side::Human, UnitKind::Bug),
        f.add({4.0f, 0.0f, 0.0f}, game::units::UnitAsleep, Side::Human, UnitKind::Vehicle),
        f.add({5.0f, 0.0f, 0.0f}, game::units::UnitAsleep | game::units::UnitDead),
    };
    f.trooper({2.0f, 2.0f, 0.0f});
    CHECK_EQ(f.run(3), 0);
    for (const UnitId id : held) CHECK(f.asleep(id));
}

TEST("mission: Wecken beachtet DormantActivity aus UnitControl 0x226") {
    Field f;
    const UnitId sleeper = f.sleeper({0.0f, 0.0f, 0.0f});
    f.trooper({2.0f, 0.0f, 0.0f});
    f.activity(sleeper, 1);  // vor dem ersten Tick, wie beim Laden
    CHECK_EQ(f.run(5), 0);
    CHECK(f.asleep(sleeper));

    // Andere Steuerblöcke und fremde Kennungen ändern nichts.
    f.events.push(EventKind::UnitControl, sleeper, game::units::kNoUnit, game::kUnitControlCostClass, 0);
    f.events.push(EventKind::UnitControl, UnitId{4000000}, game::units::kNoUnit, mission::kUnitControlDormantActivity,
                  0);
    CHECK_EQ(f.run(2), 0);

    f.activity(sleeper, 0);
    CHECK_EQ(f.run(), 1);
    CHECK(!f.asleep(sleeper));
}

TEST("mission: Wecken lässt DeSilva wie in C1M7 liegen, auch mit der alten Marke") {
    Field f;
    const UnitId desilva = f.sleeper({0.0f, 0.0f, 0.0f});
    f.trooper({2.0f, 0.0f, 0.0f});
    game::GameEvent e;
    e.kind = EventKind::ScriptSignal;
    e.text = std::string(mission::scripts::kSignalC1m7UnitMessage);
    e.unit = desilva;
    e.a = mission::kUnitControlDormantActivity;
    e.b = 1;
    f.events.push(e);
    CHECK_EQ(f.run(3), 0);
    CHECK(f.asleep(desilva));
}

TEST("mission: Wecken wie in C1M3: Verwundete einzeln, Geweckte im Strike-Team wecken weiter") {
    // Lagen von Corporal und Medic (c1m3_table.cpp) und zwei dicht liegende Verwundete.
    Field f;
    const UnitId corporal = f.sleeper({518.9f, 449.9f, 14.8f});
    const UnitId medic = f.sleeper({508.3f, 469.6f, 14.5f});
    const UnitId near_a = f.sleeper({559.0f, 432.5f, 14.3f});
    const UnitId near_b = f.sleeper({552.0f, 432.5f, 14.3f});
    const UnitId team = f.trooper({600.0f, 600.0f, 14.0f});
    CHECK_EQ(f.run(10), 0);  // zwei Schlafende 7 m auseinander wecken sich nicht

    f.move(team, {520.0f, 450.0f, 14.7f});
    CHECK_EQ(f.run(), 1);
    CHECK(!f.asleep(corporal));
    CHECK(f.asleep(medic));

    f.move(team, {565.0f, 432.5f, 14.3f});  // 6 m neben near_a, 13 m neben near_b
    CHECK_EQ(f.run(), 1);
    CHECK(!f.asleep(near_a));
    CHECK(f.asleep(near_b));
    CHECK_EQ(f.run(3), 0);  // noch nicht im Strike-Team

    f.unit(near_a).flags |= game::units::UnitStrikeTeam;  // on_awake des Skripts
    CHECK_EQ(f.run(), 1);
    CHECK(!f.asleep(near_b));
    REQUIRE(f.awake.size() == 3);
    CHECK_EQ(f.awake.back().other, near_a);
}

TEST("mission: Wecken wie in C3M4: Cheng erst nach dem Ausstieg, nicht durch seine Begleiter") {
    constexpr uint32_t kAboard =
        game::units::UnitHidden | game::units::UnitAsleep | game::units::UnitNoSelect | game::units::UnitInvulnerable;
    Field f;
    const UnitId cheng = f.add({0.0f, 0.0f, 0.0f}, kAboard);
    const UnitId escort = f.sleeper({2.0f, 0.0f, 0.0f}, game::units::UnitHidden);
    const UnitId team = f.trooper({4.0f, 0.0f, 0.0f});
    CHECK_EQ(f.run(5), 0);  // an Bord weckt ihn niemand

    // Ausstieg: Cheng sichtbar, er schläft noch; Befehl an die Begleiter (Skript löscht UnitAsleep).
    f.move(team, {50.0f, 0.0f, 0.0f});
    f.unit(cheng).flags &= ~(kAboard & ~static_cast<uint32_t>(game::units::UnitAsleep));
    f.unit(escort).flags &= ~static_cast<uint32_t>(game::units::UnitHidden | game::units::UnitAsleep);
    CHECK_EQ(f.run(5), 0);  // Begleiter 2 m daneben (Original: Ignorierliste 0x227)
    CHECK(f.asleep(cheng));

    f.move(team, {9.0f, 0.0f, 0.0f});
    CHECK_EQ(f.run(5), 1);
    CHECK(!f.asleep(cheng));
    REQUIRE(f.awake.size() == 1);
    CHECK_EQ(f.awake[0].unit, cheng);
    CHECK_EQ(f.awake[0].other, team);
}

TEST("mission: Weckabstand gegen die Exe (0x55c318)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    CHECK_EQ(exe.f32(0x55c318), WakeRules{}.distance_sq);
}

namespace {

// Je Einsatzordner: Datendateien mit SetDormant, davon mit DormantActivity ungleich 0. Auch die, die erst ein Skript
// liest (C1M3 nennt seine Verwundeten nicht in der Platzierung).
void count_sleepers_in(const files::FileSystem& fs, const std::string& m, std::pair<int, int>& n) {
    for (const std::string& name : fs.list("missions/" + m)) {
        const auto text = fs.read_text("missions/" + m + "/" + name);
        if (!text || text->find("SetDormant") == std::string::npos) continue;  // nur Datendateien haben die Zeile
        const auto data = mission::parse_unit_data(*text);
        REQUIRE(data.ok());
        if (!data->dormant.value_or(false)) continue;
        ++n.first;
        if (data->dormant_activity.value_or(0) != 0) ++n.second;
    }
}

std::map<std::string, std::pair<int, int>> count_sleepers(const files::FileSystem& fs) {
    std::map<std::string, std::pair<int, int>> sleepers;
    for (const std::string& m : fs.list("missions")) {
        std::pair<int, int> n{0, 0};
        count_sleepers_in(fs, m, n);
        if (n.first > 0) sleepers[m] = n;
    }
    return sleepers;
}

}  // namespace

TEST("mission: Schläfer der Datendateien: DormantActivity nur wo Skripte wecken") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    const auto sleepers = count_sleepers(fs);
    CHECK_EQ(sleepers.size(), size_t{8});  // C1M3, C1M7, C2M4, C2M6, C2M7, C3M1, C3M3, C3M4
    int free_levels = 0;
    for (const auto& [name, n] : sleepers) {
        // C1M3 (Verwundete) und C3M1 (Zombies der Partei Computer) schlafen ohne DormantActivity, alle anderen mit.
        const bool by_proximity = files::iequals(name, "c1m3") || files::iequals(name, "c3m1");
        CHECK_EQ(n.second, by_proximity ? 0 : n.first);
        if (by_proximity) ++free_levels;
    }
    CHECK_EQ(free_levels, 2);
}

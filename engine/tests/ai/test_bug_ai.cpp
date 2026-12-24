// KI der Bugs (ai/bug_ai.h): Zielwahl wie target_find_nearest_423260, Zustände wie target_state_step_4361e0,
// Aufträge Move und Attack, Haltezeit, Arbeiter, schlafende und gelenkte Bugs, gleiche Saat gleicher Ablauf, Debug.
#include "test.h"

#include "ai/bug_ai.h"
#include "bug_ai_bench.h"
#include "core/debug_commands.h"
#include "core/random.h"
#include "game/events.h"
#include "game/units/unit.h"

#include <string>
#include <vector>

namespace {

using namespace bug_ai_bench;
using restta::ai::BugAiState;
using restta::game::EventKind;

constexpr bool kModeAbove1 = false;  // excluded_target_type: Modus über 1 (mode_le_1 falsch)

UnitId add_bug(UnitList& units, vec3 pos, int16_t type = 0x1a, float weapon_range = 2.0f) {
    Unit u;
    u.kind = UnitKind::Bug;
    u.type = type;
    u.side = Side::Computer;
    u.radius = 0.5f;
    u.max_speed = 5.0f;
    if (weapon_range > 0.0f) {
        u.weapons[0].type = 0x70;  // irgendein Waffentyp; die Werte setzt im Spiel game::WeaponSystem
        u.weapons[0].range = weapon_range;
    }
    u.place(pos, 0.0f);
    return units.add(u);
}

UnitId add_soldier(UnitList& units, vec3 pos, int16_t type = 0x5a) {
    Unit u;
    u.kind = UnitKind::Soldier;
    u.type = type;
    u.side = Side::Human;
    u.radius = 0.5f;
    u.place(pos, 0.0f);
    return units.add(u);
}

struct SeedTrace {
    std::vector<std::string> orders;
    uint32_t state = 0;
};

// Wanderaufträge "ausführen" (die Bewegung fehlt hier): Ziel erreicht, Auftrag None.
void complete_moves(UnitList& units, int k) {
    units.for_each([&](Unit& u) {
        if (u.kind == UnitKind::Bug && u.order.kind == OrderKind::Move && k % 7 == 0) {
            u.position = u.order.point;
            u.order.kind = OrderKind::None;
        }
    });
}

// Aufträge des letzten Ticks als Text: Einheit, Art, Zielpunkt in Hundertsteln.
void record_orders(const Runner& r, const UnitList& units, std::vector<std::string>& orders) {
    for (const auto& e : r.events.events())
        if (e.kind == EventKind::OrderIssued && e.tick == r.tick) {
            const Unit* u = units.find(e.unit);
            orders.push_back(std::to_string(e.unit) + ":" + std::to_string(e.a) + ":" +
                             std::to_string(static_cast<int>(u->order.point.x * 100)) + "," +
                             std::to_string(static_cast<int>(u->order.point.y * 100)));
        }
}

SeedTrace run_seed(uint32_t seed) {
    UnitList units;
    MsvcRand rand(seed);
    BugAi ai(rand);
    for (int i = 0; i < 4; ++i) add_bug(units, {static_cast<float>(i) * 30.0f, 0, 0});
    const UnitId s = add_soldier(units, {200, 200, 0});
    Runner r;
    SeedTrace t;
    for (int k = 0; k < 400; ++k) {
        r.run(ai, units, 1);
        complete_moves(units, k);
        if (k == 200) units.find(s)->position = {35, 5, 0};  // ein Soldat kommt in Sicht
        record_orders(r, units, t.orders);
    }
    t.state = rand.state();
    return t;
}

}  // namespace

TEST("ai: a cloaked soldier is no target, drops out of a running attack and is not chased for his shots") {
    UnitList units;
    MsvcRand rand(1);
    BugAi ai(rand);
    const UnitId bug = add_bug(units, {0, 0, 0});
    const UnitId mist = add_soldier(units, {1.5f, 0, 0}, 0x7c);
    Runner r;
    r.run(ai, units, 1);
    CHECK_EQ(units.find(bug)->order.target, mist);
    units.find(mist)->unseen = true;
    r.run(ai, units, 1);
    CHECK_EQ(units.find(bug)->target, kNoUnit);
    CHECK(units.find(bug)->order.kind != OrderKind::Attack);
    const UnitId friend_id = add_soldier(units, {0, 5, 0});  // the next one takes his place
    r.run(ai, units, 10);
    CHECK_EQ(units.find(bug)->target, friend_id);
    units.find(friend_id)->unseen = true;
    units.find(bug)->last_attacker = mist;
    units.find(bug)->last_hit_tick = r.tick;
    r.run(ai, units, 10);
    CHECK_EQ(units.find(bug)->target, kNoUnit);
    units.find(mist)->unseen = false;
    r.run(ai, units, 10);
    CHECK_EQ(units.find(bug)->target, mist);
}

TEST("ai: a soldier in stealth is seen at half range only, searching, running and shooting") {
    UnitList units;
    MsvcRand rand(1);
    BugAi ai(rand);
    const UnitId bug = add_bug(units, {0, 0, 0});  // sight 15 m, alarm range 50 m
    const UnitId s = add_soldier(units, {8, 0, 0});
    units.find(s)->behaviour = restta::game::units::Behaviour::Stealth;
    Runner r;
    r.run(ai, units, 1);
    CHECK_EQ(units.find(bug)->target, kNoUnit);
    units.find(s)->position = {7, 0, 0};
    r.run(ai, units, 10);
    CHECK_EQ(units.find(bug)->target, s);
    units.find(s)->position = {8, 0, 0};  // the running target is checked the same way
    r.run(ai, units, 10);
    CHECK_EQ(units.find(bug)->target, kNoUnit);
    auto shot_from = [&](float x) {
        units.find(s)->position = {x, 0, 0};
        units.find(bug)->last_attacker = s;
        units.find(bug)->last_hit_tick = r.tick;
        r.run(ai, units, 10);
        return units.find(bug)->target;
    };
    CHECK_EQ(shot_from(30), kNoUnit);
    CHECK_EQ(shot_from(20), s);
}

TEST("ai: Bug wählt die nächste Einheit der anderen Partei in Reichweite und bekommt Attack") {
    UnitList units;
    MsvcRand rand(1);
    BugAi ai(rand);
    const UnitId bug = add_bug(units, {0, 0, 0});
    add_soldier(units, {1.8f, 0, 0});                         // weiter weg
    const UnitId near_id = add_soldier(units, {0, 1.5f, 0});  // am nächsten
    add_soldier(units, {20, 0, 0});                           // außerhalb der Sicht (15 m)
    add_bug(units, {0.5f, 0, 0});                             // eigene Partei
    Runner r;
    r.run(ai, units, 1);
    const Unit* u = units.find(bug);
    CHECK(u->order.kind == OrderKind::Attack);
    CHECK_EQ(u->order.target, near_id);
    CHECK_EQ(u->target, near_id);
    const restta::ai::BugBrain* b = ai.brain(bug);
    REQUIRE(b != nullptr);
    CHECK(b->state == BugAiState::Attack);
    CHECK_NEAR(b->target_dist, 1.5, 1e-5);
    CHECK_NEAR(b->retain, 0.4, 1e-6);  // Haltezeit eines neuen Ziels (0x3ecccccd)
    // Ereignis OrderIssued wie apply_command.
    int issued = 0;
    for (const auto& e : r.events.events())
        if (e.kind == EventKind::OrderIssued && e.unit == bug) {
            ++issued;
            CHECK_EQ(e.a, static_cast<int32_t>(OrderKind::Attack));
            CHECK_EQ(e.other, near_id);
            CHECK_EQ(static_cast<uint32_t>(e.b), u->order.serial);
        }
    CHECK_EQ(issued, 1);
    CHECK(u->order.serial > 0x80000000u);  // eigener Bereich der KI
    // Weitere Ticks ohne Änderung erteilen keinen neuen Auftrag (die Bewegung baut sonst die Route neu).
    const uint32_t serial = u->order.serial;
    r.run(ai, units, 10);
    CHECK_EQ(u->order.serial, serial);
}

TEST("ai: Bug außer Reichweite der Waffe läuft zum Ziel, dann Attack") {
    UnitList units;
    MsvcRand rand(1);
    BugAi ai(rand);
    const UnitId bug = add_bug(units, {0, 0, 0});
    const UnitId s = add_soldier(units, {10, 0, 0});
    Runner r;
    r.run(ai, units, 1);
    Unit* u = units.find(bug);
    // 10 m: in Sicht (15 m), unter 30 m (900, 0x55c438) also Zustand 4; außerhalb der Waffe: Weg zum Ziel.
    CHECK(ai.brain(bug)->state == BugAiState::Attack);
    CHECK(u->order.kind == OrderKind::Move);
    CHECK_NEAR(u->order.point.x, 10.0, 1e-6);
    CHECK_EQ(u->target, s);
    // Die Bewegung (anderes Paket) bringt ihn heran; hier von Hand.
    u->position = {8.5f, 0, 0};
    r.run(ai, units, 1);
    CHECK(u->order.kind == OrderKind::Attack);
    CHECK_EQ(u->order.target, s);
}

TEST("ai: Zustand 2 annähern über 30 m, Warten nahe dran, dann angreifen") {
    UnitList units;
    MsvcRand rand(1);
    restta::ai::BugAiParams p;
    p.sight_range = 100.0f;  // größere Sicht, damit ein Ziel über 30 m entsteht
    BugAi ai(rand, nullptr, {}, p);
    const UnitId bug = add_bug(units, {0, 0, 0});
    const UnitId s = add_soldier(units, {40, 0, 0});
    Runner r;
    r.run(ai, units, 1);
    Unit* u = units.find(bug);
    CHECK(ai.brain(bug)->state == BugAiState::Approach);
    CHECK(u->order.kind == OrderKind::Move);
    // Unter Radius + Radius + 10 (0x55c3ec) wartet der Bug (im Original Satz nach vorn).
    u->position = {30.5f, 0, 0};
    r.run(ai, units, 1);
    CHECK(ai.brain(bug)->state == BugAiState::Wait);
    CHECK(u->order.kind == OrderKind::Move);
    // In Reichweite der Waffe: neu wählen, angreifen.
    u->position = {38.5f, 0, 0};
    r.run(ai, units, 1);
    CHECK(ai.brain(bug)->state == BugAiState::Attack);
    CHECK(u->order.kind == OrderKind::Attack);
    CHECK_EQ(u->order.target, s);
}

TEST("ai: ohne Gegner kein Angriff") {
    UnitList units;
    MsvcRand rand(7);
    restta::ai::BugAiParams p;
    p.wander = false;
    BugAi ai(rand, nullptr, {}, p);
    const UnitId bug = add_bug(units, {0, 0, 0});
    add_bug(units, {1, 0, 0});
    add_soldier(units, {16, 0, 0});  // außerhalb der Sicht
    Runner r;
    r.run(ai, units, 60);
    const Unit* u = units.find(bug);
    CHECK(u->order.kind == OrderKind::None);
    CHECK_EQ(u->target, kNoUnit);
    CHECK(ai.brain(bug)->state == BugAiState::Idle);
    for (const auto& e : r.events.events()) CHECK(e.kind != EventKind::OrderIssued);
}

TEST("ai: Ziel verloren beendet den eigenen Angriff mit Stop") {
    UnitList units;
    MsvcRand rand(7);
    restta::ai::BugAiParams p;
    p.wander = false;
    BugAi ai(rand, nullptr, {}, p);
    const UnitId bug = add_bug(units, {0, 0, 0});
    const UnitId s = add_soldier(units, {1, 0, 0});
    Runner r;
    r.run(ai, units, 1);
    Unit* u = units.find(bug);
    CHECK(u->order.kind == OrderKind::Attack);
    units.find(s)->flags |= restta::game::units::UnitDead;
    r.run(ai, units, 1);
    CHECK(u->order.kind == OrderKind::Stop);
    CHECK_EQ(u->target, kNoUnit);
}

TEST("ai: Haltezeit 0,4 s hält das Ziel, danach gewinnt das nächste") {
    UnitList units;
    MsvcRand rand(3);
    BugAi ai(rand);
    const UnitId bug = add_bug(units, {0, 0, 0}, 0x1a, 1.0f);
    const UnitId a = add_soldier(units, {0.9f, 0, 0});
    const UnitId b = add_soldier(units, {5, 0, 0});
    Runner r;
    r.run(ai, units, 1);
    CHECK_EQ(units.find(bug)->target, a);
    // b kommt näher als a. Die nächste Zielwahl (200 ms = 6 Ticks) liegt noch in der Haltezeit von 0,4 s: a bleibt.
    units.find(b)->position = {0.6f, 0, 0};
    r.run(ai, units, 7);
    CHECK_EQ(units.find(bug)->target, a);
    // Nach Ablauf der Haltezeit (12 Ticks) wählt die nächste Zielwahl das nächste Ziel.
    r.run(ai, units, 12);
    CHECK_EQ(units.find(bug)->target, b);
}

TEST("ai: ausgeschlossene Zieltypen wie target_find_nearest_423260") {
    using restta::ai::excluded_target_type;
    CHECK(excluded_target_type(0x1d));
    CHECK(excluded_target_type(0x1e));
    CHECK(excluded_target_type(0x2d));
    CHECK(!excluded_target_type(0x1f));
    CHECK(!excluded_target_type(0x2c));
    for (int t = 0x33; t <= 0x36; ++t) CHECK(excluded_target_type(static_cast<int16_t>(t)));
    CHECK(!excluded_target_type(0x37));
    CHECK(!excluded_target_type(0x38));
    for (int t = 0x39; t <= 0x3b; ++t) CHECK(excluded_target_type(static_cast<int16_t>(t)));
    CHECK(excluded_target_type(0x10));
    CHECK(excluded_target_type(0x1b));
    CHECK(!excluded_target_type(0x10, kModeAbove1));
    CHECK(!excluded_target_type(0x1b, kModeAbove1));

    UnitList units;
    const UnitId bug = add_bug(units, {0, 0, 0});
    add_soldier(units, {1, 0, 0}, 0x2d);
    const UnitId ok = add_soldier(units, {2, 0, 0}, 0x5a);
    float d2 = 0;
    const auto t = restta::ai::find_target(units, *units.find(bug), {15.0f, kNoUnit, false}, &d2);
    REQUIRE(t.has_value());
    CHECK_EQ(*t, ok);
    CHECK_NEAR(d2, 4.0, 1e-6);
    // Sichtlinie als Funktion: verdeckt heißt kein Ziel.
    const restta::ai::LineOfSight blocked = [](const Unit&, const Unit&) { return false; };
    const auto none = restta::ai::find_target(units, *units.find(bug), {15.0f, kNoUnit, false, &blocked}, &d2);
    CHECK(!none.has_value());
    CHECK_NEAR(d2, 1e17, 1e10);
}

TEST("ai: ein Consort der Arena nimmt den eigenen Consort als Ziel, sonst keiner") {
    UnitList units;
    const UnitId a = add_bug(units, {0, 0, 0}, restta::game::units::kConsortType);
    const UnitId b = add_bug(units, {10, 0, 0}, restta::game::units::kConsortType);
    add_bug(units, {1, 0, 0});  // gleiche Partei, kein Consort
    float d2 = 0;
    CHECK(!restta::ai::find_target(units, *units.find(a), {15.0f, kNoUnit, false}, &d2).has_value());
    units.find(a)->targets_consorts = true;
    const auto t = restta::ai::find_target(units, *units.find(a), {15.0f, kNoUnit, false}, &d2);
    REQUIRE(t.has_value());
    CHECK_EQ(*t, b);
}

TEST("ai: schlafende und Skript-Bugs bleiben stehen") {
    UnitList units;
    MsvcRand rand(5);
    BugAi ai(rand);
    const UnitId asleep = add_bug(units, {0, 0, 0});
    const UnitId scripted = add_bug(units, {0, 3, 0});
    units.find(asleep)->flags |= restta::game::units::UnitAsleep;
    units.find(scripted)->flags |= restta::game::units::UnitScripted;
    add_soldier(units, {1, 0, 0});
    Runner r;
    r.run(ai, units, 90);
    CHECK(units.find(asleep)->order.kind == OrderKind::None);
    CHECK(units.find(scripted)->order.kind == OrderKind::None);
    CHECK_EQ(units.find(asleep)->target, kNoUnit);
    CHECK(ai.brain(asleep) == nullptr);
    CHECK(ai.brain(scripted) == nullptr);
    CHECK_EQ(rand.state(), 5u);  // kein Zug aus dem Zufall
    // Wach: greift an.
    units.find(asleep)->flags &= ~static_cast<uint32_t>(restta::game::units::UnitAsleep);
    r.run(ai, units, 1);
    CHECK(units.find(asleep)->order.kind == OrderKind::Attack);
}

TEST("ai: Arbeiter-Bug kämpft nicht und bleibt stehen (C1M1A Käfig)") {
    UnitList units;
    MsvcRand rand(5);
    BugAi ai(rand);
    const UnitId worker = add_bug(units, {0, 0, 0}, restta::ai::kWorkerBugType, 0.0f);
    add_soldier(units, {1, 0, 0});
    Runner r;
    r.run(ai, units, 120);
    CHECK(units.find(worker)->order.kind == OrderKind::None);
    CHECK_EQ(units.find(worker)->target, kNoUnit);
    REQUIRE(ai.brain(worker) != nullptr);
    CHECK(ai.brain(worker)->state == BugAiState::Idle);
}

TEST("ai: gleiche Saat gleicher Ablauf, andere Saat anderer") {
    const SeedTrace a = run_seed(42), b = run_seed(42), c = run_seed(43);
    CHECK(a.orders.size() > 8);
    CHECK(a.orders == b.orders);
    CHECK_EQ(a.state, b.state);
    CHECK(a.state != 42u);  // der Ablauf hat gezogen
    CHECK(a.orders != c.orders);
}

TEST("ai: configure speichert die Werte der Bug-Datendatei") {
    UnitList units;
    MsvcRand rand(1);
    BugAi ai(rand);
    const UnitId bug = add_bug(units, {0, 0, 0});
    restta::ai::BugSettings s;
    s.state = 2;
    s.groups = {4, 10};
    s.aggression = 3;
    ai.configure(*units.find(bug), s);
    const restta::ai::BugBrain* b = ai.brain(bug);
    REQUIRE(b != nullptr);
    CHECK(b->configured);
    CHECK_EQ(*b->settings.state, 2);
    CHECK_EQ(b->settings.groups.back(), 10);
    CHECK_EQ(*b->settings.aggression, 3);
}

TEST("ai: Debug-Befehl bugs listet Zustand, Ziel, Abstand und Auftrag") {
    UnitList units;
    MsvcRand rand(1);
    BugAi ai(rand);
    const UnitId bug = add_bug(units, {0, 0, 0});
    const UnitId s = add_soldier(units, {1, 0, 0});
    Runner r;
    r.run(ai, units, 1);
    restta::debug::Registry reg;
    const restta::debug::Registration h = ai.register_debug(reg);
    const restta::debug::Handler* fn = reg.find("bugs");
    REQUIRE(fn != nullptr);
    restta::debug::Output out;
    const restta::debug::Outcome o = (*fn)(restta::debug::Args{}, out);
    CHECK(o.kind() == restta::debug::Outcome::Kind::Done);
    REQUIRE(out.lines().size() == 2);
    CHECK_EQ(out.lines()[0], std::string("bugs_ki: 1"));
    const std::string want =
        "bug: id=" + std::to_string(bug) + " typ=26 ki=greift_an ziel=" + std::to_string(s) + " abstand=1.00";
    CHECK(out.lines()[1].rfind(want, 0) == 0);
    CHECK(out.lines()[1].find("auftrag=Attack") != std::string::npos);
}

TEST("ai: a rhino charges a target farther than 30 m until it is within both sizes + 10 m") {
    UnitList units;
    MsvcRand rand(1);
    restta::ai::BugAiParams p;
    p.sight_range = 100.0f;
    BugAi ai(rand, nullptr, {}, p);
    const UnitId rhino = add_bug(units, {0, 0, 0}, 0x16);
    const UnitId other = add_bug(units, {0, 100, 0});
    add_soldier(units, {40, 0, 0});
    add_soldier(units, {40, 100, 0});
    Runner r;
    r.run(ai, units, 1);
    CHECK(units.find(rhino)->charging);
    CHECK(!units.find(other)->charging);  // only the rhino has a charge weapon
    units.find(rhino)->position = {30.5f, 0, 0};
    r.run(ai, units, 1);
    CHECK(!units.find(rhino)->charging);
    CHECK(ai.brain(rhino)->state == BugAiState::Attack);
}

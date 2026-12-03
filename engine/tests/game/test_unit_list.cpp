// Tests der eingefrorenen Header der Welle 6, die nur aus Header bestehen: game/units/unit.h (UnitList),
// game/events.h (EventQueue) und mission/commands.h (apply_command). Vorbereitung Welle 6.
#include "../test.h"

#include "game/events.h"
#include "game/units/unit.h"
#include "mission/commands.h"

#include <string>
#include <vector>

using namespace restta;
using namespace restta::game::units;

namespace {

Unit make(Side side, vec3 p, std::string label = {}) {
    Unit u;
    u.side = side;
    u.label = std::move(label);
    u.place(p, 0.0f);
    return u;
}

}  // namespace

TEST("game: UnitList vergibt Kennungen nie doppelt, find, remove, find_label") {
    UnitList list;
    const UnitId a = list.add(make(Side::Human, {1, 0, 0}, "Reid"));
    const UnitId b = list.add(make(Side::Computer, {5, 0, 0}));
    CHECK_EQ(a, 1u);
    CHECK_EQ(b, 2u);
    CHECK_EQ(list.size(), size_t{2});
    REQUIRE(list.find(a) != nullptr);
    CHECK_EQ(list.find(a)->id, a);
    CHECK(list.find(kNoUnit) == nullptr);
    CHECK(list.find(99) == nullptr);
    REQUIRE(list.find_label("REID") != nullptr);
    CHECK_EQ(list.find_label("reid")->id, a);
    // Zeiger bleiben über add gültig (std::deque).
    Unit* pa = list.find(a);
    for (int i = 0; i < 1000; ++i) list.add(make(Side::Computer, {0, 0, 0}));
    CHECK(pa == list.find(a));
    CHECK(list.remove(b));
    CHECK(!list.remove(b));
    CHECK(list.find(b) == nullptr);
    // Nach remove wird die Kennung nicht wieder vergeben.
    const UnitId c = list.add(make(Side::Human, {0, 0, 0}));
    CHECK(c != b);
    CHECK_EQ(c, list.id_limit() - 1);
}

TEST("game: UnitList for_each besucht keine im Lauf angelegten Einheiten") {
    UnitList list;
    list.add(make(Side::Human, {0, 0, 0}));
    list.add(make(Side::Human, {0, 0, 0}));
    int visited = 0;
    list.for_each([&](Unit& u) {
        ++visited;
        if (u.id == 1) list.add(make(Side::Computer, {0, 0, 0}));
        if (u.id == 1) list.remove(2);
    });
    CHECK_EQ(visited, 1);
    CHECK_EQ(list.size(), size_t{2});
}

TEST("game: UnitList Nähe in der Ebene, Parteien, Tote, Auswahl") {
    UnitList list;
    const UnitId h1 = list.add(make(Side::Human, {0, 0, 0}));
    const UnitId h2 = list.add(make(Side::Human, {3, 4, 100}));  // Abstand in der Ebene 5, Höhe zählt nicht
    const UnitId c1 = list.add(make(Side::Computer, {1, 0, 0}));
    CHECK_EQ(list.within_xy({0, 0, 0}, 5.0f).size(), size_t{3});
    CHECK_EQ(list.within_xy({0, 0, 0}, 4.9f).size(), size_t{2});
    CHECK_EQ(list.within_xy({0, 0, 0}, 5.0f, side_mask(Side::Computer)).size(), size_t{1});
    CHECK_EQ(*list.nearest_xy({0, 0, 0}, side_mask(Side::Human), h1), h2);
    CHECK_EQ(*list.nearest_xy({0, 0, 0}, kAllSides, h1), c1);
    CHECK(!list.nearest_xy({0, 0, 0}, side_mask(Side::Human), h1, 4.0f).has_value());
    list.find(c1)->flags |= UnitDead;
    CHECK_EQ(list.within_xy({0, 0, 0}, 5.0f).size(), size_t{2});
    // Auswahl: Tote und nicht wählbare nicht.
    CHECK(list.select(h1));
    CHECK(!list.select(c1));
    list.find(h2)->flags |= UnitNoSelect;
    CHECK(!list.select(h2));
    CHECK(list.selected() == std::vector<UnitId>{h1});
    list.clear_selection();
    CHECK(list.selected().empty());
}

TEST("game: Unit Zwischenbilder für Lage und Richtung über den kürzeren Winkel") {
    Unit u;
    u.place({0, 0, 0}, 3.0f);
    u.draw_position.store(1, vec3{2, 0, 0});
    u.draw_yaw.store(1, Heading{-3.0f});
    DrawTime t;
    t.tick = 1;
    t.alpha = 0.5f;
    CHECK_NEAR(u.draw_position.at(t).x, 1.0f, 1e-6f);
    // Von 3 nach -3 über pi (kürzerer Weg), nicht über 0.
    const float mid = u.draw_yaw.at(t).rad;
    CHECK(std::fabs(mid) > 3.0f);
    u.set_anim(UnitAnim::Walk, 5);
    u.set_anim(UnitAnim::Walk, 9);
    CHECK_EQ(u.anim_since_tick, uint64_t{5});
}

TEST("game: EventQueue Leser mit eigenem Zeiger, Alter zwei Ticks") {
    game::EventQueue q;
    q.begin_tick(1);
    q.push(game::EventKind::UnitKilled, 7, 3, 42);
    uint64_t early = 0, late = 0;
    std::vector<game::EventKind> seen;
    q.read(early, [&](const game::GameEvent& e) {
        seen.push_back(e.kind);
        CHECK_EQ(e.tick, uint64_t{1});
        if (e.kind != game::EventKind::UnitKilled) return;
        CHECK_EQ(e.unit, 7u);
        CHECK_EQ(e.a, 42);
        // Ein Leser darf Ereignisse erzeugen; sie kommen im selben Aufruf mit.
        q.push(game::EventKind::ScriptSignal);
    });
    CHECK_EQ(seen.size(), size_t{2});
    q.read(early, [&](const game::GameEvent&) { CHECK(false); });
    // Ein später Leser sieht im nächsten Tick noch alles vom vorigen Tick.
    q.begin_tick(2);
    int n = 0;
    q.read(late, [&](const game::GameEvent&) { ++n; });
    CHECK_EQ(n, 2);
    q.begin_tick(3);
    CHECK(q.events().empty());
    CHECK_EQ(q.next_seq(), uint64_t{3});
}

TEST("mission: apply_command schreibt Aufträge, übergeht Fremde, Tote und Skript-Einheiten") {
    UnitList list;
    game::EventQueue q;
    const UnitId a = list.add(make(Side::Human, {0, 0, 0}));
    const UnitId b = list.add(make(Side::Human, {0, 0, 0}));
    const UnitId c = list.add(make(Side::Computer, {0, 0, 0}));
    const UnitId d = list.add(make(Side::Human, {0, 0, 0}));
    list.find(d)->flags |= UnitScripted;
    list.select(a);
    list.select(b);
    mission::DirectCommandSink sink(list, &q);
    mission::Command move;
    move.kind = mission::CommandKind::Move;
    move.point = {10, 20, 0};
    sink.issue(move);  // gewählte Einheiten
    CHECK_EQ(sink.last_count(), 2);
    CHECK(list.find(a)->order.kind == OrderKind::Move);
    CHECK_EQ(list.find(a)->order.serial, 1u);
    CHECK_NEAR(list.find(b)->order.point.y, 20.0f, 0.0f);
    CHECK(list.find(c)->order.kind == OrderKind::None);
    mission::Command stop;
    stop.kind = mission::CommandKind::Stop;
    stop.units = {a, c, d};
    sink.issue(stop);
    CHECK_EQ(sink.last_count(), 1);
    CHECK(list.find(a)->order.kind == OrderKind::Stop);
    CHECK_EQ(list.find(a)->order.serial, 2u);
    stop.from_player = false;  // Skript darf alles
    sink.issue(stop);
    CHECK_EQ(sink.last_count(), 3);
    mission::Command mode;
    mode.kind = mission::CommandKind::Behaviour;
    mode.behaviour = Behaviour::Stealth;
    sink.issue(mode);
    CHECK(list.find(a)->behaviour == Behaviour::Stealth);
    int issued = 0, modes = 0;
    uint64_t cur = 0;
    q.read(cur, [&](const game::GameEvent& e) {
        if (e.kind == game::EventKind::OrderIssued) ++issued;
        if (e.kind == game::EventKind::ModeChanged) ++modes;
    });
    CHECK_EQ(issued, 6);
    CHECK_EQ(modes, 2);
}

TEST("game: EventQueue behält Ereignisse vor dem ersten begin_tick (Ladeschritte, Vorbereitung Welle 7)") {
    game::EventQueue q;
    // Create des Skripts vor dem ersten Tick des Einsatzes: Tick 0.
    q.push(game::EventKind::ScriptSignal, game::units::kNoUnit, game::units::kNoUnit, 0x2c, 0);
    CHECK_EQ(q.events().front().tick, uint64_t{0});
    // Erster Tick der Szene ist der globale Tick der Spiel-Uhr (hier 185): das Ereignis bekommt ihn und bleibt.
    q.begin_tick(185);
    REQUIRE(q.events().size() == size_t{1});
    CHECK_EQ(q.events().front().tick, uint64_t{185});
    uint64_t cursor = 0;
    int n = 0;
    q.read(cursor, [&](const game::GameEvent& e) {
        CHECK_EQ(e.a, 0x2c);
        ++n;
    });
    CHECK_EQ(n, 1);
    // Danach gilt das Alter wie sonst: zwei Ticks.
    q.begin_tick(186);
    CHECK_EQ(q.events().size(), size_t{1});
    q.begin_tick(187);
    CHECK(q.events().empty());
    // Später erzeugte Ereignisse werden nicht mehr umgestempelt.
    q.push(game::EventKind::UnitKilled);
    q.begin_tick(190);
    CHECK(q.events().empty());
}

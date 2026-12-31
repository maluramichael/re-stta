// Integration Welle 9: Auftrag Attack führt Soldaten in Reichweite (MovementSystem::set_attack_range_source,
// range_flag_update_4235f0), Anhalten zum Kämpfen über die Quelle set_hold_source (dispatch_by_mode64_429e90) und der
// Befehl Waffe wechseln (CommandKind::Weapon, Nachricht 0x246).
#include "test.h"

#include "mission/commands.h"
#include "mission/move.h"

#include <cmath>
#include <vector>

using namespace restta;
using namespace restta::mission;
using game::units::OrderKind;
using game::units::Unit;
using game::units::UnitId;
using game::units::UnitList;

namespace {

MoveParams quick_params() {
    MoveParams p;
    p.max_speed = 4.0f;
    p.acceleration = 1e6f;
    p.turn_rate = 100.0f;
    p.follow.radius = 0.5f;
    p.follow.advance_radius = 0.1f;
    p.follow.arrive_radius = 0.5f;
    p.follow.brake_distance = 0.0f;
    return p;
}

Unit make(game::units::UnitKind kind, game::units::Side side, vec3 pos) {
    Unit u;
    u.kind = kind;
    u.side = side;
    u.health = 50.0f;
    u.max_health = 50.0f;
    u.place(pos, 0.0f);
    return u;
}

struct World {
    UnitList units;
    game::EventQueue events;
    MovementSystem ms{nullptr, {}};
    uint64_t tick = 0;
    FrameTime time;
    World() {
        time.seconds = 1.0 / 30.0;
        time.seconds_avg = 1.0 / 30.0;
        ms.set_params_source([](const Unit&) { return quick_params(); });
    }
    void step(int n) {
        for (int i = 0; i < n; ++i) {
            ++tick;
            events.begin_tick(tick);
            ms.tick(units, events, time, tick);
        }
    }
    void order(UnitId who, CommandKind kind, UnitId target, vec3 point = {}) {
        DirectCommandSink sink(units, &events);
        Command c;
        c.kind = kind;
        c.units = {who};
        c.target = target;
        c.point = point;
        sink.issue(c);
    }
};

}  // namespace

TEST("mission: Angriff führt den Soldaten in Reichweite und hält ihn dort") {
    World w;
    const UnitId s = w.units.add(make(game::units::UnitKind::Soldier, game::units::Side::Human, {0.0f, 0.0f, 0.0f}));
    const UnitId b = w.units.add(make(game::units::UnitKind::Bug, game::units::Side::Computer, {60.0f, 0.0f, 0.0f}));
    w.ms.set_attack_range_source([](const Unit&) { return 28.0f; });
    w.order(s, CommandKind::Attack, b);
    w.step(30 * 12);
    const Unit& u = *w.units.find(s);
    const float d = game::units::distance_xy(u.position, w.units.find(b)->position);
    CHECK(d <= 28.0f + 0.5f);
    CHECK(d > 20.0f);                          // nicht bis auf das Ziel
    CHECK(u.order.kind == OrderKind::Attack);  // Auftrag bleibt, die Waffen feuern
    const vec3 before = u.position;
    w.step(30);
    CHECK_NEAR(game::units::distance_xy(before, w.units.find(s)->position), 0.0f, 0.05f);
}

TEST("mission: Artillery leads the soldier into range of the point and holds him there") {
    World w;
    const UnitId s = w.units.add(make(game::units::UnitKind::Soldier, game::units::Side::Human, {0.0f, 0.0f, 0.0f}));
    w.ms.set_attack_range_source([](const Unit&) { return 28.0f; });
    Unit& u = *w.units.find(s);
    u.order.kind = OrderKind::Artillery;
    u.order.point = {60.0f, 0.0f, 0.0f};
    u.order.serial = 7;
    w.step(30 * 12);
    CHECK(u.position.x >= 31.5f);
    CHECK(u.position.x < 40.0f);
    CHECK(u.order.kind == OrderKind::Artillery);  // the weapons fire and end it
    const vec3 before = u.position;
    w.step(30);
    CHECK_NEAR(game::units::distance_xy(before, u.position), 0.0f, 0.05f);
}

TEST("mission: the attack command onto the ground gives no order, beside an enemy it attacks him") {
    World w;
    const UnitId s = w.units.add(make(game::units::UnitKind::Soldier, game::units::Side::Human, {0.0f, 0.0f, 0.0f}));
    const UnitId b = w.units.add(make(game::units::UnitKind::Bug, game::units::Side::Computer, {60.0f, 0.0f, 0.0f}));
    w.order(s, CommandKind::Move, game::units::kNoUnit, {40.0f, 0.0f, 0.0f});
    const uint32_t serial = w.units.find(s)->order.serial;
    // ORIGINAL: the click ends the command, nobody gets an order and the soldier walks on (0x4a98f0, 0x4aaab1).
    w.order(s, CommandKind::Attack, game::units::kNoUnit, {60.0f, 6.0f, 0.0f});
    CHECK(w.units.find(s)->order.kind == OrderKind::Move);
    CHECK_EQ(w.units.find(s)->order.serial, serial);
    w.order(s, CommandKind::Attack, game::units::kNoUnit, {60.0f, 4.0f, 0.0f});
    CHECK(w.units.find(s)->order.kind == OrderKind::Attack);
    CHECK_EQ(w.units.find(s)->order.target, b);
}

TEST("mission: a soldier walks to his target while the weapons turn him away from the route") {
    // C1M7: the way to a spitter behind a wall starts away from it. The weapons turn the standing soldier to the target
    // every tick; the mover took that facing over, never got past 90 degrees and the soldier stood for good.
    World w;
    MoveParams slow = quick_params();
    slow.turn_rate = 3.14f;  // a soldier turns over several ticks
    w.ms.set_params_source([slow](const Unit&) { return slow; });
    w.ms.set_attack_range_source([](const Unit&) { return 28.0f; });
    const UnitId s = w.units.add(make(game::units::UnitKind::Soldier, game::units::Side::Human, {0.0f, 0.0f, 0.0f}));
    const UnitId b = w.units.add(make(game::units::UnitKind::Bug, game::units::Side::Computer, {60.0f, 0.0f, 0.0f}));
    w.order(s, CommandKind::Attack, b);
    for (int i = 0; i < 30 * 12; ++i) {
        w.units.find(s)->yaw = 3.14159f;  // face_target: opposite to the next route point
        w.step(1);
    }
    CHECK(w.units.find(s)->position.x > 20.0f);
}

TEST("mission: an order to lay mines leads into range of the point") {
    World w;
    const UnitId s = w.units.add(make(game::units::UnitKind::Soldier, game::units::Side::Human, {0.0f, 0.0f, 0.0f}));
    w.ms.set_attack_range_source([](const Unit&) { return 28.0f; });
    Unit& u = *w.units.find(s);
    u.order.kind = OrderKind::LayMines;
    u.order.point = {60.0f, 0.0f, 0.0f};
    u.order.serial = 7;
    w.step(30 * 12);
    CHECK(u.position.x >= 31.5f);
    CHECK(u.position.x < 40.0f);
}

TEST("mission: Angriff ohne Reichweitenquelle oder auf Bugs bewegt nicht") {
    World w;
    const UnitId s = w.units.add(make(game::units::UnitKind::Soldier, game::units::Side::Human, {0.0f, 0.0f, 0.0f}));
    const UnitId b = w.units.add(make(game::units::UnitKind::Bug, game::units::Side::Computer, {60.0f, 0.0f, 0.0f}));
    w.order(s, CommandKind::Attack, b);
    w.step(60);
    CHECK_NEAR(w.units.find(s)->position.x, 0.0f, 1e-4f);
    // Bugs lenkt die KI: eine Reichweitenquelle bewegt sie nicht.
    w.ms.set_attack_range_source([](const Unit&) { return 3.0f; });
    Unit& bug = *w.units.find(b);
    bug.order.kind = OrderKind::Attack;
    bug.order.target = s;
    bug.order.serial = 99;
    w.step(60);
    CHECK_NEAR(w.units.find(b)->position.x, 60.0f, 1e-4f);
}

TEST("mission: Anhalten zum Kämpfen hält die Fahrt an, der Auftrag Move bleibt") {
    World w;
    const UnitId s = w.units.add(make(game::units::UnitKind::Soldier, game::units::Side::Human, {0.0f, 0.0f, 0.0f}));
    bool hold = false;
    w.ms.set_hold_source([&hold](const Unit&) { return hold; });
    w.order(s, CommandKind::Move, game::units::kNoUnit, {40.0f, 0.0f, 0.0f});
    w.step(30);
    const float moved = w.units.find(s)->position.x;
    CHECK(moved > 3.0f);
    hold = true;
    w.step(30);
    CHECK_NEAR(w.units.find(s)->position.x, moved, 0.2f);
    CHECK(w.units.find(s)->order.kind == OrderKind::Move);
    hold = false;
    w.step(30 * 15);
    CHECK_NEAR(w.units.find(s)->position.x, 40.0f, 0.6f);
}

TEST("mission: Befehl Waffe wechseln setzt die Waffe in der Hand, nur auf belegte Plätze") {
    UnitList units;
    Unit u = make(game::units::UnitKind::Soldier, game::units::Side::Human, {});
    u.weapons[0].type = 190;
    u.weapons[1].type = 186;
    const UnitId id = units.add(std::move(u));
    Command c;
    c.kind = CommandKind::Weapon;
    c.units = {id};
    c.weapon = 1;
    uint32_t serial = 0;
    CHECK_EQ(apply_command(units, c, serial), 1);
    CHECK_EQ(units.find(id)->active_weapon, 1);
    CHECK(units.find(id)->order.kind == OrderKind::None);  // kein Auftrag
    c.weapon = 2;                                          // leer
    CHECK_EQ(apply_command(units, c, serial), 0);
    CHECK_EQ(units.find(id)->active_weapon, 1);
}

TEST("mission: Heilen führt den Sanitäter auf weniger als 5 m an das Ziel") {
    World w;
    const UnitId s = w.units.add(make(game::units::UnitKind::Soldier, game::units::Side::Human, {0.0f, 0.0f, 0.0f}));
    const UnitId t = w.units.add(make(game::units::UnitKind::Soldier, game::units::Side::Human, {30.0f, 0.0f, 0.0f}));
    w.ms.set_attack_range_source([](const Unit&) { return 28.0f; });
    Unit& u = *w.units.find(s);
    u.order.kind = OrderKind::Heal;
    u.order.target = t;
    u.order.serial = 1;
    w.step(30 * 12);
    const float d = game::units::distance_xy(w.units.find(s)->position, w.units.find(t)->position);
    CHECK(d < 5.0f);
    CHECK(d > 2.0f);  // bleibt davor stehen
    CHECK(w.units.find(s)->order.kind == OrderKind::Heal);
}

// Tests des Bewegers (mission/move.h): Ticks bis zum Ziel, Teilschritte, Stop, Formation, Aufträge, Zwischenbilder,
// Wegnetz, Debug-Befehle, Werte aus st_db_attr; mit RESTTA_DATA eine Fahrt auf dem Netz von C1M1A. Das Trennen steht
// in test_move_separation.cpp.
#include "test.h"

#include "exe_image.h"

#include "ai/formation_file.h"
#include "core/files.h"
#include "game/units/attr_table.h"
#include "mission/commands.h"
#include "mission/move.h"
#include "nav/nav_file.h"
#include "world/world.h"

#include "test_move_support.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

using namespace movetest;
using game::units::OrderKind;
using game::units::UnitAnim;

TEST("mission: Einheit erreicht das Ziel in der erwarteten Zahl Ticks, danach UnitArrived und UnitStopped") {
    MovementSystem ms(nullptr, {});
    ms.set_params_source([](const Unit&) { return fixed_params(); });
    Sim sim;
    const UnitId id = sim.units.add(soldier({0, 0, 0}));
    sim.move({id}, {10, 0, 0});
    // Je Tick 0,125 m. Ankunft wird vor der Bewegung geprüft: im Tick k gilt (10 - 0,125 (k - 1))² < 0,25 erstmals für
    // k = 78; in diesem Tick fährt die Einheit noch mit 2 m/s weiter (keine Steuerung, Nachricht 0x17).
    int arrived_at = 0;
    for (int i = 0; i < 200 && !arrived_at; ++i) {
        sim.step(ms);
        if (sim.happened(EventKind::UnitArrived, id)) arrived_at = static_cast<int>(sim.tick);
        if (sim.tick == 1) {
            const Unit* u = sim.units.find(id);
            CHECK_NEAR(u->position.x, 0.125, 1e-6);
            CHECK_NEAR(u->velocity.x, 2.0, 1e-6);
            CHECK(u->order.kind == OrderKind::Move);
            CHECK(u->state == game::units::UnitState::Moving);
            CHECK(u->anim == UnitAnim::Run);
            CHECK_EQ(u->anim_since_tick, 1u);
        }
    }
    CHECK_EQ(arrived_at, 78);
    const Unit* u = sim.units.find(id);
    CHECK(u->order.kind == OrderKind::None);
    CHECK_NEAR(u->position.x, 9.75, 1e-4);
    CHECK(!sim.happened(EventKind::UnitStopped, id));
    sim.step(ms);  // Ausrollen mit 1e6 m/s²: sofort 0
    CHECK(sim.happened(EventKind::UnitStopped, id));
    CHECK_NEAR(u->position.x, 9.75, 1e-4);
    CHECK_EQ(u->velocity.x, 0.0f);
    CHECK(u->state == game::units::UnitState::Idle);
    CHECK(u->anim == UnitAnim::Idle);
    sim.step(ms);
    CHECK(!sim.happened(EventKind::UnitStopped, id));  // nur einmal je Halt
}

TEST("mission: Bewegung mit 30 Ticks je Sekunde, Teilschritte von höchstens 1/15 s (0x49ea90)") {
    MovementSystem ms(nullptr, {});
    MoveParams p = fixed_params();
    p.max_speed = 3.0f;
    ms.set_params_source([p](const Unit&) { return p; });
    Sim sim;
    sim.time = FrameTime{};  // 1/30 s
    const UnitId id = sim.units.add(soldier({0, 0, 0}));
    sim.move({id}, {100, 0, 0});
    sim.step(ms);
    CHECK_NEAR(sim.units.find(id)->position.x, 0.1, 1e-5);
    // Eine lange Tickdauer (0,2 s) wird in Teilschritte zerlegt, die Strecke bleibt Geschwindigkeit mal Zeit.
    sim.time.seconds_avg = 0.2;
    sim.step(ms);
    CHECK_NEAR(sim.units.find(id)->position.x, 0.7, 1e-4);
}

TEST("mission: Stop hält an, Auftrag None, UnitStopped unter der Grenze 0,125 (speed_sq_below_limit_4e83a0)") {
    MovementSystem ms(nullptr, {});
    ms.set_params_source([](const Unit&) { return fixed_params(6.0f); });  // 0,375 m/s je Tick
    Sim sim;
    const UnitId id = sim.units.add(soldier({0, 0, 0}));
    sim.move({id}, {100, 0, 0});
    for (int i = 0; i < 10; ++i) sim.step(ms);
    const Unit* u = sim.units.find(id);
    CHECK_NEAR(u->velocity.x, 2.0, 1e-5);
    DirectCommandSink sink(sim.units, &sim.events);
    Command stop;
    stop.kind = CommandKind::Stop;
    stop.units = {id};
    sink.issue(stop);
    CHECK(u->order.kind == OrderKind::Stop);
    // Ausrollen: 1,625, 1,25, 0,875, 0,5 (0,25 >= 0,125), 0,125 -> im fünften Tick steht die Einheit.
    const float expect[] = {1.625f, 1.25f, 0.875f, 0.5f, 0.125f};
    for (int i = 0; i < 5; ++i) {
        sim.step(ms);
        CHECK(u->order.kind == OrderKind::None);
        CHECK_NEAR(u->velocity.x, expect[i], 1e-5);
        CHECK_EQ(sim.happened(EventKind::UnitStopped, id), i == 4);
    }
    sim.step(ms);
    CHECK_EQ(u->velocity.x, 0.0f);
    CHECK(!sim.happened(EventKind::UnitStopped, id));
    CHECK(!sim.happened(EventKind::UnitArrived, id));
    CHECK_EQ(kStoppedSpeedSq, 0.125f);
}

TEST("mission: Formation verteilt vier Einheiten, Anführer vorn, Plätze mit der Blickrichtung gedreht (0x492390)") {
    auto file = ai::parse_formation_file(
        "[ Test_Box ]\n"
        "Count = 4\n"
        "Offset[ 0] = ( 10, 10, 0)\n"
        "Orientation[ 0] = ( 0, 1, 0)\n"
        "Offset[ 1] = ( 8, 8, 0)\n"
        "Orientation[ 1] = ( 0, 1, 0)\n"
        "Offset[ 2] = ( 12, 8, 0)\n"
        "Orientation[ 2] = ( 0, 1, 0)\n"
        "Offset[ 3] = ( 10, 6, 0)\n"
        "Orientation[ 3] = ( -1, 0, 0)\n");
    REQUIRE(file.ok());
    MovementSystem ms(nullptr, {}, &*file);
    ms.set_formation_names({"Test_Box"});
    ms.set_params_source([](const Unit&) {
        MoveParams p = fixed_params(20.0f);
        p.turn_rate = 6.0f;
        return p;
    });
    Sim sim;
    std::vector<UnitId> ids;
    ids.reserve(4);
    for (int i = 0; i < 4; ++i) ids.push_back(sim.units.add(soldier({static_cast<float>(i), 0, 0})));
    sim.units.find(ids[1])->flags |= game::units::UnitLeader;
    sim.move(ids, {50, 0, 0}, 0, {1, 0, 0});
    sim.step(ms);
    // Drehung von (0,1) nach (1,0): (x, y) -> (y, -x). Versätze relativ zu Platz 0: (0,0), (-2,-2), (2,-2), (0,-4).
    // Reihenfolge: Anführer (Kennung 2), dann 1, 3, 4.
    const vec3 expect[4] = {{48, 2, 0}, {50, 0, 0}, {48, -2, 0}, {46, 0, 0}};
    for (int i = 0; i < 4; ++i) {
        const UnitMove* m = ms.state(ids[static_cast<size_t>(i)]);
        REQUIRE(m != nullptr);
        CHECK_NEAR(m->target.x, expect[i].x, 1e-4);
        CHECK_NEAR(m->target.y, expect[i].y, 1e-4);
    }
    // Blickrichtung des letzten Platzes (-1, 0) gedreht: (0, 1).
    CHECK_NEAR(ms.state(ids[3])->facing.x, 0.0, 1e-5);
    CHECK_NEAR(ms.state(ids[3])->facing.y, 1.0, 1e-5);
    int arrived = 0;
    for (int i = 0; i < 2000 && arrived < 4; ++i) {
        sim.step(ms);
        for (const UnitId id : ids) arrived += sim.happened(EventKind::UnitArrived, id) ? 1 : 0;
    }
    CHECK_EQ(arrived, 4);
    // Platz 3 liegt auf dem Weg des Anführers: Er wird dort verdrängt und läuft danach zurück (0x49d710, 0x49e08c).
    for (int i = 0; i < 200; ++i) sim.step(ms);
    for (int i = 0; i < 4; ++i) {
        const Unit* u = sim.units.find(ids[static_cast<size_t>(i)]);
        CHECK(game::units::distance_xy(u->position, expect[i]) < 0.6f);
    }
}

TEST("mission: ohne Formation bleibt die Anordnung um den Anführer bzw. den Schwerpunkt (0x492a40)") {
    MovementSystem ms(nullptr, {});
    ms.set_params_source([](const Unit&) { return fixed_params(); });
    Sim sim;
    const UnitId a = sim.units.add(soldier({0, 0, 0}));
    const UnitId b = sim.units.add(soldier({2, 1, 0}));
    const UnitId c = sim.units.add(soldier({4, -1, 0}));
    sim.move({a, b, c}, {20, 20, 0});
    sim.step(ms);
    // Schwerpunkt (2, 0).
    CHECK_NEAR(ms.state(a)->target.x, 18.0, 1e-5);
    CHECK_NEAR(ms.state(a)->target.y, 20.0, 1e-5);
    CHECK_NEAR(ms.state(c)->target.x, 22.0, 1e-5);
    CHECK_NEAR(ms.state(c)->target.y, 19.0, 1e-5);
    // Mit Leutnant: um ihn.
    sim.units.find(b)->flags |= game::units::UnitLeader;
    const vec3 pb = sim.units.find(b)->position;
    const vec3 pa = sim.units.find(a)->position;
    sim.move({a, b, c}, {40, 0, 0});
    sim.step(ms);
    CHECK_NEAR(ms.state(b)->target.x, 40.0, 1e-5);
    CHECK_NEAR(ms.state(a)->target.x, 40.0 + (pa.x - pb.x), 1e-4);
    CHECK_NEAR(ms.state(a)->target.y, pa.y - pb.y, 1e-4);
}

TEST("mission: Aufträge ohne serial und gleiche serial verschiedener Quellen bilden keine Formation") {
    MovementSystem ms(nullptr, {});
    ms.set_params_source([](const Unit&) { return fixed_params(); });
    Sim sim;
    const UnitId a = sim.units.add(soldier({0, 0, 0}));
    const UnitId b = sim.units.add(soldier({1, 0, 0}));
    const UnitId c = sim.units.add(soldier({2, 0, 0}));
    const UnitId d = sim.units.add(soldier({3, 0, 0}));
    // Direkt geschrieben (KI), serial 0, verschiedene Punkte.
    sim.units.find(a)->order.kind = OrderKind::Move;
    sim.units.find(a)->order.point = {10, 10, 0};
    sim.units.find(b)->order.kind = OrderKind::Move;
    sim.units.find(b)->order.point = {-10, 5, 0};
    // Zwei CommandSinks mit derselben serial 1, verschiedene Punkte.
    sim.move({c}, {30, 0, 0});
    sim.move({d}, {0, -30, 0});
    CHECK_EQ(sim.units.find(c)->order.serial, sim.units.find(d)->order.serial);
    sim.step(ms);
    CHECK(ms.state(a)->target == (vec3{10, 10, 0}));
    CHECK(ms.state(b)->target == (vec3{-10, 5, 0}));
    CHECK(ms.state(c)->target == (vec3{30, 0, 0}));
    CHECK(ms.state(d)->target == (vec3{0, -30, 0}));
}

TEST("mission: Zwischenbilder der Lage und Richtung werden je Tick gespeichert") {
    MovementSystem ms(nullptr, {});
    ms.set_params_source([](const Unit&) {
        MoveParams p = fixed_params();
        p.turn_rate = 4.0f;  // 0,25 rad je Tick
        return p;
    });
    Sim sim;
    const UnitId id = sim.units.add(soldier({0, 0, 0}));
    sim.step(ms);  // ohne Auftrag: nichts gespeichert
    const Unit* u = sim.units.find(id);
    CHECK_EQ(u->draw_position.tick(), 0u);
    sim.move({id}, {0, 10, 0});  // Ziel links: erst drehen
    sim.step(ms);
    CHECK_EQ(u->draw_yaw.tick(), sim.tick);
    CHECK_NEAR(u->yaw, 0.25, 1e-5);
    for (int i = 0; i < 10; ++i) sim.step(ms);
    CHECK_EQ(u->draw_position.tick(), sim.tick);
    const vec3 prev = u->draw_position.previous();
    const vec3 cur = u->draw_position.current();
    CHECK(!(prev == cur));
    const vec3 mid = u->draw_position.at(DrawTime{sim.tick, 0.5f, 0, 0.0});
    CHECK_NEAR(mid.x, (prev.x + cur.x) * 0.5, 1e-5);
    CHECK_NEAR(mid.y, (prev.y + cur.y) * 0.5, 1e-5);
    CHECK(u->draw_position.current() == u->position);
}

TEST("mission: Tote, Strukturen und Objekte bewegen sich nicht") {
    MovementSystem ms(nullptr, {});
    ms.set_params_source([](const Unit&) { return fixed_params(); });
    Sim sim;
    Unit dead = soldier({0, 0, 0});
    dead.flags |= game::units::UnitDead;
    Unit target = soldier({0, 5, 0});
    target.kind = game::units::UnitKind::Structure;
    Unit cage = soldier({0, 9, 0});
    cage.kind = game::units::UnitKind::Object;
    const UnitId a = sim.units.add(dead);
    const UnitId b = sim.units.add(target);
    const UnitId c = sim.units.add(cage);
    for (const UnitId id : {a, b, c}) {
        game::units::UnitOrder o;
        o.kind = OrderKind::Move;
        o.point = {50, 50, 0};
        o.serial = 7;
        sim.units.find(id)->order = o;
    }
    for (int i = 0; i < 10; ++i) sim.step(ms);
    CHECK(sim.units.find(a)->position == (vec3{0, 0, 0}));
    CHECK(sim.units.find(b)->position == (vec3{0, 5, 0}));
    CHECK(sim.units.find(c)->position == (vec3{0, 9, 0}));
    CHECK(ms.state(a) == nullptr);
}

TEST("mission: Auftrag der KI ohne neue serial, Folgen und Bodenhöhe") {
    MovementSystem ms(nullptr, [](float x, float) { return std::optional<float>(x * 0.5f); });
    ms.set_params_source([](const Unit&) { return fixed_params(); });
    Sim sim;
    const UnitId id = sim.units.add(soldier({0, 0, 0}));
    Unit* u = sim.units.find(id);
    u->order.kind = OrderKind::Move;  // direkt geschrieben, serial 0
    u->order.point = {5, 0, 0};
    sim.step(ms);
    CHECK_NEAR(u->position.x, 0.125, 1e-6);
    CHECK_NEAR(u->position.z, 0.0625, 1e-6);  // Bodenhöhe
    u->order.point = {-5, 0, 0};              // neuer Punkt, gleiche serial
    sim.step(ms);
    CHECK_NEAR(ms.state(id)->target.x, -5.0, 1e-6);
    // Folgen: Ziel ist die Lage einer anderen Einheit.
    const UnitId other = sim.units.add(soldier({0, 20, 0}));
    DirectCommandSink sink(sim.units, &sim.events);
    Command f;
    f.kind = CommandKind::Follow;
    f.units = {id};
    f.target = other;
    sink.issue(f);
    sim.step(ms);
    CHECK_NEAR(ms.state(id)->target.y, 20.0, 1e-6);
    sim.units.find(other)->position = {0, 40, 0};
    for (int i = 0; i < 20; ++i) sim.step(ms);
    CHECK_NEAR(ms.state(id)->target.y, 40.0, 1e-6);
    CHECK(sim.units.find(id)->order.kind == OrderKind::Follow);
}

namespace {

constexpr bool kUnquoted = false;  // Wort ohne Anführungszeichen (debug::Args::push)

// Werte für die Fahrt um die Ecke: 4 m/s, Beschleunigung und Drehen wie ein Soldat, Bremsweg 2,5 m.
MoveParams corner_params() {
    MoveParams p;
    p.max_speed = 4.0f;
    p.acceleration = 13.0f;
    p.turn_rate = 6.94f;
    p.follow.radius = 1.0f;
    p.follow.advance_radius = 0.1f;
    p.follow.arrive_radius = 0.9f;
    p.follow.brake_distance = 2.5f;
    return p;
}

// Im ersten Tick: Route über drei Regionen, nicht geradeaus.
void check_first_route(MovementSystem& ms, UnitId id) {
    const UnitMove* m = ms.state(id);
    REQUIRE(m != nullptr);
    CHECK_EQ(m->route.nodes.size(), 3u);
    CHECK(!m->straight);
}

// Zwei Saatknoten mit Weg zwischen sich, möglichst weit auseinander (höchstens 80 m).
struct SeedPair {
    nav::NodeIndex start = nav::kNoIndex;
    nav::NodeIndex goal = nav::kNoIndex;
    float distance = 0.0f;
};

bool connected(const nav::NavMesh& mesh, nav::NodeIndex s, nav::NodeIndex g, float width) {
    nav::PathQuery q;
    q.start = s;
    q.goal = g;
    q.min_width = width;
    return nav::find_path(mesh, q).found;
}

// Saatpunkte müssen in ihrer eigenen Region liegen (region_at), sonst ist der Fall ungeeignet.
bool in_own_regions(const nav::NavMesh& mesh, nav::NodeIndex s, nav::NodeIndex g) {
    const auto rs = mesh.region_at(mesh.node(s).pos), rg = mesh.region_at(mesh.node(g).pos);
    return rs && rg && mesh.region(*rs).node == s && mesh.region(*rg).node == g;
}

// Start: erster Saatknoten mit Weg; Ziel: der weiteste davon erreichbare (mit Breite width).
SeedPair farthest_seeds(const nav::NavMesh& mesh, float width) {
    std::vector<nav::NodeIndex> seeds;
    mesh.for_each_of_type(nav::kTypeRegion, [&](nav::NodeIndex n) {
        if (mesh.node(n).region != nav::kNoIndex) seeds.push_back(n);
        return true;
    });
    REQUIRE(seeds.size() >= 2);
    SeedPair best;
    for (const nav::NodeIndex s : seeds) {
        for (const nav::NodeIndex g : seeds) {
            if (s == g) continue;
            const float d = game::units::distance_xy(mesh.node(s).pos, mesh.node(g).pos);
            if (d <= best.distance || d > 80.0f) continue;
            if (!connected(mesh, s, g, width)) continue;
            if (!in_own_regions(mesh, s, g)) continue;
            best = {s, g, d};
        }
        if (best.distance > 40.0f) break;
    }
    return best;
}

}  // namespace

TEST("mission: Einheit fährt über das Wegnetz um die Ecke (Route A -> B -> C)") {
    const nav::NavMesh mesh = l_mesh();
    REQUIRE(mesh.regions().size() == 3);
    MovementSystem ms(&mesh, {});
    ms.set_params_source([](const Unit&) { return corner_params(); });
    Sim sim;
    sim.time = FrameTime{};
    const UnitId id = sim.units.add(soldier({2, 2, 0}));
    sim.move({id}, {15, 15, 0});
    bool through_b = false, off_net = false;
    int arrived_at = 0;
    for (int i = 0; i < 30 * 30 && !arrived_at; ++i) {
        sim.step(ms);
        const Unit* u = sim.units.find(id);
        if (u->position.x > 10.0f && u->position.y < 10.0f) through_b = true;
        if (!mesh.region_at(u->position)) off_net = true;
        if (sim.tick == 1) check_first_route(ms, id);
        if (sim.happened(EventKind::UnitArrived, id)) arrived_at = static_cast<int>(sim.tick);
    }
    CHECK(arrived_at > 0);
    CHECK(through_b);
    CHECK(!off_net);
    CHECK(game::units::distance_xy(sim.units.find(id)->position, {15, 15, 0}) < 1.2f);
    std::printf("             Ankunft nach %d Ticks\n", arrived_at);
}

TEST("mission: kein Weg (gesperrtes Portal) beendet den Auftrag, Ziel außerhalb fährt geradeaus") {
    nav::NavMesh mesh = l_mesh();
    mesh.set_link_blocked(mesh.link_between(mesh.find_id(100), mesh.find_id(101)), true);
    MovementSystem ms(&mesh, {});
    ms.set_params_source([](const Unit&) { return fixed_params(); });
    Sim sim;
    const UnitId id = sim.units.add(soldier({2, 2, 0}));
    sim.move({id}, {15, 15, 0});
    sim.step(ms);
    CHECK(sim.units.find(id)->order.kind == OrderKind::None);
    CHECK(ms.state(id)->no_path);
    CHECK(sim.units.find(id)->position == (vec3{2, 2, 0}));
    sim.move({id}, {-5, 2, 0});  // außerhalb des Netzes
    sim.step(ms);
    CHECK(ms.state(id)->straight);
    CHECK(sim.units.find(id)->position.x < 2.0f);
    // Attack on a target beside the net: no path (node_list_rebuild_49cef0), the soldier does not walk through the wall.
    Unit bug = soldier({-20, 2, 0});
    bug.kind = game::units::UnitKind::Bug;
    bug.side = game::units::Side::Computer;
    const UnitId b = sim.units.add(std::move(bug));
    const UnitId s = sim.units.add(soldier({4, 2, 0}));
    ms.set_attack_range_source([](const Unit&) { return 3.0f; });
    Unit& u = *sim.units.find(s);
    u.order.kind = OrderKind::Attack;
    u.order.target = b;
    u.order.serial = 99;
    for (int i = 0; i < 30; ++i) sim.step(ms);
    CHECK(sim.units.find(s)->position == (vec3{4, 2, 0}));
}

TEST("mission: Debug-Befehle orders und path lesen nur") {
    debug::Registry reg;  // vor den angemeldeten Objekten: sie melden sich beim Zerstören ab
    const nav::NavMesh mesh = l_mesh();
    MovementSystem ms(&mesh, {});
    ms.set_params_source([](const Unit&) { return fixed_params(); });
    ms.register_debug(reg);
    REQUIRE(reg.find("orders") != nullptr);
    REQUIRE(reg.find("path") != nullptr);
    debug::Output out;
    (*reg.find("orders"))(debug::Args{}, out);
    CHECK_EQ(out.lines().size(), 1u);  // noch kein Tick
    Sim sim;
    Unit u = soldier({2, 2, 0});
    u.label = "Reid";
    const UnitId id = sim.units.add(u);
    sim.move({id}, {15, 15, 0});
    sim.step(ms);
    out.clear();
    (*reg.find("orders"))(debug::Args{}, out);
    REQUIRE(out.lines().size() == 2u);
    const std::string& line = out.lines()[0];
    for (const char* part : {"einheit 1 \"Reid\"", "auftrag Move", "ziel 15.00,15.00", "route 1/3", "v 2.00 m/s"})
        CHECK(line.find(part) != std::string::npos);
    CHECK_EQ(out.lines()[1], std::string("einheiten mit auftrag: 1"));
    std::printf("             %s\n", line.c_str());
    // path: liest nur (Marken des Systems bleiben).
    out.clear();
    debug::Args args;
    args.push("2,2,0", kUnquoted);
    args.push("15,15,0", kUnquoted);
    const debug::Outcome o = (*reg.find("path"))(args, out);
    CHECK(o.kind() == debug::Outcome::Kind::Done);
    bool found = false, three = false, length = false;
    for (const std::string& l : out.lines()) {
        std::printf("             %s\n", l.c_str());
        found = found || l == "gefunden: ja";
        three = three || l == "regionen: 3";
        length = length || l.rfind("länge: ", 0) == 0;
    }
    CHECK(found);
    CHECK(three);
    CHECK(length);
    out.clear();
    debug::Args bad;
    bad.push("x", kUnquoted);
    CHECK((*reg.find("path"))(bad, out).kind() == debug::Outcome::Kind::Failed);
    debug::Registry reg2;
    MovementSystem without(nullptr, {});
    without.register_debug(reg2);
    CHECK((*reg2.find("path"))(args, out).kind() == debug::Outcome::Kind::Failed);
}

TEST("mission: Werte des Bewegers aus st_db_attr wie uniman_create_unit_497420, Grenzen aus der Exe") {
    game::units::AttrRecord rec;
    rec.stats.spd = 30.0f;
    rec.stats.mass = 85.0f;
    rec.stats.force = 1120.0f;
    rec.stats.size = 1.1f;
    rec.stats.nhr = 6.94444444f;
    rec.stats.intel = 0.1f;
    rec.stats.gnt = 1.2f;
    rec.stats.arrival = 2.5f;
    MoveParams p = move_params_from_attr(rec);
    CHECK_NEAR(p.max_speed, 8.333333, 1e-4);
    CHECK_NEAR(p.acceleration, 1120.0 / 85.0, 1e-4);
    CHECK_NEAR(p.turn_rate, 6.944444, 1e-5);
    CHECK_NEAR(p.follow.radius, 1.1, 1e-6);
    CHECK_NEAR(p.follow.advance_radius, 0.1, 1e-6);
    CHECK_NEAR(p.follow.arrive_radius, 1.2, 1e-6);
    CHECK_NEAR(p.follow.brake_distance, 2.5, 1e-6);
    CHECK_EQ(p.max_cost_class, 1u);
    p = move_params_from_attr(rec, 36.0f);  // SPD der Einheit geht vor
    CHECK_NEAR(p.max_speed, 10.0, 1e-4);

    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    CHECK_EQ(exe.f32(0x55c55c), kStoppedSpeedSq);  // speed_sq_below_limit_4e83a0
    CHECK_EQ(exe.f32(0x55c4a0), kSpeedFromSpd);    // uniman_create_unit_497420
    CHECK_EQ(exe.u32(0x55c4a0), 0x3e8e38e4u);
    CHECK_EQ(exe.f32(0x56bad0), static_cast<float>(SubStepper::kLower15));  // feste Bildzeit (0x49ea60)
    const files::FileSystem fs(dir);
    auto table = game::units::load_db_attr(fs);
    REQUIRE(table.ok());
    const game::units::AttrRecord* trooper = table->find(122);  // Vorlage von spawn_three_troopers_4b2db0
    REQUIRE(trooper != nullptr);
    p = move_params_from_attr(*trooper);
    CHECK_NEAR(p.max_speed, 30.0 * 0.2777778, 1e-4);
    CHECK_NEAR(p.follow.radius, 1.1, 1e-6);
    CHECK_NEAR(p.follow.arrive_radius, 1.2, 1e-6);
}

TEST("mission: Einheit fährt auf dem Netz von C1M1A von einem Knoten zu einem anderen") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    auto file = nav::load_nav_file(fs, "c1m1a");
    REQUIRE(file.ok());
    auto built = nav::NavMesh::build(*file);
    REQUIRE(built.ok());
    const nav::NavMesh mesh = built.take();
    world::World w;
    REQUIRE(w.load(fs, "c1m1a", world::TextureLookup{}).ok());
    auto table = game::units::load_db_attr(fs);
    REQUIRE(table.ok());
    MovementSystem ms(&mesh, [&w](float x, float y) { return w.ground_height(x, y); });
    ms.set_attr_table(&*table);
    const MoveParams params = move_params_from_attr(*table->find(122));
    // Start und Ziel mit Radius 1,1 wie die Soldaten.
    const SeedPair seeds = farthest_seeds(mesh, params.follow.radius);
    const nav::NodeIndex start = seeds.start, goal = seeds.goal;
    const float best = seeds.distance;
    REQUIRE(start != nav::kNoIndex);
    Sim sim;
    sim.time = FrameTime{};
    Unit u = soldier(mesh.node(start).pos);
    u.type = 122;
    const UnitId id = sim.units.add(u);
    const vec3 target = mesh.node(goal).pos;
    sim.move({id}, target);
    int arrived_at = 0, off = 0;
    size_t route_size = 0;
    for (int i = 0; i < 30 * 120 && !arrived_at; ++i) {
        sim.step(ms);
        if (sim.tick == 1 && ms.state(id)) route_size = ms.state(id)->route.nodes.size();
        if (!mesh.region_at(sim.units.find(id)->position)) ++off;
        if (sim.happened(EventKind::UnitArrived, id)) arrived_at = static_cast<int>(sim.tick);
    }
    const Unit* end = sim.units.find(id);
    std::printf(
        "             Knoten %d -> %d (%.1f m Luftlinie, Route %zu Regionen): Ankunft nach %d Ticks, %d Ticks "
        "neben dem Netz, Ende %.2f m vom Ziel\n",
        mesh.node(start).id, mesh.node(goal).id, static_cast<double>(best), route_size, arrived_at, off,
        static_cast<double>(game::units::distance_xy(end->position, target)));
    CHECK(arrived_at > 0);
    CHECK(route_size >= 2);
    CHECK(game::units::distance_xy(end->position, target) < params.follow.arrive_radius + 0.5f);
    CHECK(off == 0);
    // Bodenhöhe übernommen.
    const std::optional<float> gz = w.ground_height(end->position.x, end->position.y);
    REQUIRE(gz.has_value());
    CHECK_NEAR(end->position.z, *gz, 1e-4);
}

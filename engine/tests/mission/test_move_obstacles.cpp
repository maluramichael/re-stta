// Tests des Bewegers an Hinderniskugeln, in engen Durchgängen und mit der Kostenklasse (mission/move.h, Paket
// w10-wegnetz): erfundene Netze, dazu die Grube von C1M7 aus der Installation (RESTTA_DATA).
#include "test.h"

#include "core/files.h"
#include "game/events.h"
#include "mission/commands.h"
#include "mission/move.h"
#include "nav/nav_file.h"
#include "nav/obstacles.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

using namespace restta;
using namespace restta::mission;
using game::EventKind;
using game::units::Unit;
using game::units::UnitId;
using game::units::UnitList;

namespace {

constexpr uint32_t kCornerFlags = 0x10000u;
constexpr uint32_t kSphereFlags = 0x20000u;

struct NodeSpec {
    int32_t id = 0;
    uint32_t flags = 0;
    vec3 pos;
    float radius = 2.0f;
    const char* note = "";
};

struct Net {
    nav::NavFile file;
    int line = 1;
    void node(const NodeSpec& spec) {
        nav::FileNode n;
        n.id = spec.id;
        n.flags = spec.flags;
        n.pos = spec.pos;
        n.radius = spec.radius;
        n.note = spec.note;
        n.line = line++;
        file.nodes.push_back(n);
    }
    nav::FileNode& get(int32_t id) {
        for (nav::FileNode& n : file.nodes)
            if (n.id == id) return n;
        REQUIRE(false);
        return file.nodes.front();
    }
    void link(int32_t a, int32_t b, int32_t cost_class = 1, float weight = 10.0f) {
        get(a).links.push_back(nav::FileLink{a, b, 256, weight, cost_class});
        get(b).links.push_back(nav::FileLink{b, a, 256, weight, cost_class});
    }
    void ring(const std::vector<int32_t>& corners) {
        for (size_t i = 0; i < corners.size(); ++i) link(corners[i], corners[(i + 1) % corners.size()]);
    }
    nav::NavMesh build() const {
        auto m = nav::NavMesh::build(file);
        REQUIRE(m.ok());
        return m.take();
    }
};

// Ein Platz 40 x 20 m mit dem Saatknoten 100; Kugeln hängt der Test selbst an.
Net field() {
    Net n;
    n.node({100, 0, {2, 10, 0}, 40.0f});
    n.node({1, kCornerFlags, {0, 0, 0}});
    n.node({2, kCornerFlags, {40, 0, 0}});
    n.node({3, kCornerFlags, {40, 20, 0}});
    n.node({4, kCornerFlags, {0, 20, 0}});
    n.ring({1, 2, 3, 4});
    return n;
}

struct Sim {
    UnitList units;
    game::EventQueue events;
    uint64_t tick = 0;
    FrameTime time = [] {
        FrameTime t;
        t.seconds = t.seconds_avg = 1.0 / 30.0;
        return t;
    }();

    void step(MovementSystem& ms) {
        ++tick;
        events.begin_tick(tick);
        ms.tick(units, events, time, tick);
    }
    bool arrived(UnitId id) const {
        for (const game::GameEvent& e : events.events())
            if (e.kind == EventKind::UnitArrived && e.unit == id && e.tick == tick) return true;
        return false;
    }
    UnitId add(vec3 pos, game::units::UnitKind kind = game::units::UnitKind::Soldier, float radius = 1.0f) {
        Unit u;
        u.kind = kind;
        u.side = kind == game::units::UnitKind::Bug ? game::units::Side::Computer : game::units::Side::Human;
        u.radius = radius;
        u.place(pos, 0.0f);
        return units.add(u);
    }
    // Fährt die Einheit bis zur Ankunft.
    struct Driven {
        int ticks = 0;       // 0 = nicht angekommen
        float min_d = 1e9f;  // kleinster Abstand zu centre
    };
    Driven drive(MovementSystem& ms, UnitId id, vec3 centre, int limit = 600) {
        Driven d;
        for (int i = 1; i <= limit; ++i) {
            step(ms);
            d.min_d = std::min(d.min_d, game::units::distance_xy(units.find(id)->position, centre));
            if (arrived(id)) {
                d.ticks = i;
                return d;
            }
        }
        return d;
    }
    void order(std::vector<UnitId> ids, vec3 point) {
        DirectCommandSink sink(units, &events);
        Command c;
        c.kind = CommandKind::Move;
        c.units = std::move(ids);
        c.point = point;
        c.from_player = false;  // wie ein Skript: auch Bugs und Skripteinheiten
        sink.issue(c);
    }
};

}  // namespace

TEST("mission: Lenken um Hinderniskugeln wie object_steer_avoid_49cc60") {
    MoveParams p;
    p.turn_rate = 1.0f;
    // Eine Kugel voraus links (Mitte bei y > 0): Ausrichtung quer, nach rechts, Betrag bleibt.
    Mover m;
    m.velocity = {4, 0, 0};
    const vec3 centre{3, 0.5f, 0};
    const vec3 push{-0.9f, -0.15f, 0};
    steer_around(m, {0, 0, 0}, 1, push, centre, p, 0.1f);
    CHECK(m.heading.y < -0.9f);
    CHECK_NEAR(std::sqrt(m.velocity.x * m.velocity.x + m.velocity.y * m.velocity.y), 4.0, 1e-4);
    CHECK_NEAR(m.velocity.y, 4.0 * m.heading.y, 1e-4);
    // Gespiegelt: nach links.
    m = Mover{};
    m.velocity = {4, 0, 0};
    steer_around(m, {0, 0, 0}, 1, {-0.9f, 0.15f, 0}, {3, -0.5f, 0}, p, 0.1f);
    CHECK(m.heading.y > 0.9f);
    // Zwei Kugeln: höchstens um Drehrate mal dt zur Schubrichtung.
    m = Mover{};
    m.velocity = {4, 0, 0};
    steer_around(m, {0, 0, 0}, 2, {0, 1, 0}, {}, p, 0.1f);
    CHECK_NEAR(std::atan2(m.heading.y, m.heading.x), 0.1, 1e-5);
    CHECK_NEAR(std::sqrt(m.velocity.x * m.velocity.x + m.velocity.y * m.velocity.y), 4.0, 1e-4);
    // Ohne Kugel nichts.
    const Mover before = m;
    steer_around(m, {0, 0, 0}, 0, {0, 1, 0}, {}, p, 0.1f);
    CHECK(m.heading == before.heading);
}

TEST("mission: Soldat fährt um eine Hinderniskugel herum, ein Bug durch eine BUG-Kugel hindurch") {
    Net n = field();
    n.node({200, kSphereFlags, {20, 10.5f, 0}, 3.0f, "BUG"});
    const nav::NavMesh mesh = n.build();
    const vec3 centre{20, 10.5f, 0};
    float min_soldier = 0.0f, min_bug = 0.0f;
    {
        MovementSystem ms(&mesh, {});
        Sim sim;
        const UnitId id = sim.add({4, 10, 0});
        sim.order({id}, {36, 10, 0});
        const Sim::Driven run = sim.drive(ms, id, centre);
        min_soldier = run.min_d;
        CHECK(run.ticks > 0);
        CHECK(min_soldier > 3.3f);  // Rand bei r + R = 4, kurz eingedrungen
        CHECK(game::units::distance_xy(sim.units.find(id)->position, {36, 10, 0}) < 1.5f);
    }
    {
        MovementSystem ms(&mesh, {});
        Sim sim;
        const UnitId id = sim.add({4, 10, 0}, game::units::UnitKind::Bug);
        sim.order({id}, {36, 10, 0});
        const Sim::Driven run = sim.drive(ms, id, centre);
        min_bug = run.min_d;
        CHECK(run.ticks > 0);
        CHECK(min_bug < 1.0f);
    }
    std::printf("             nächster Abstand zur Kugelmitte: Soldat %.2f m, Bug %.2f m\n",
                static_cast<double>(min_soldier), static_cast<double>(min_bug));
}

TEST("mission: ohne Beweger-Flag und als Skripteinheit lenkt nichts um die Kugel") {
    Net n = field();
    n.node({200, kSphereFlags, {20, 10.5f, 0}, 3.0f});
    const nav::NavMesh mesh = n.build();
    for (const bool scripted : {false, true}) {
        MovementSystem ms(&mesh, {});
        if (!scripted)
            ms.set_params_source([](const Unit& u) {
                MoveParams p = default_move_params(u);
                p.mover = false;
                return p;
            });
        Sim sim;
        const UnitId id = sim.add({4, 10, 0});
        if (scripted) sim.units.find(id)->flags |= game::units::UnitScripted;
        sim.order({id}, {36, 10, 0});
        const Sim::Driven run = sim.drive(ms, id, {20, 10.5f, 0});
        CHECK(run.ticks > 0);
        CHECK(run.min_d < 1.0f);
    }
}

TEST("mission: Ziel in einer Hinderniskugel: der Befehl endet am Rand statt zu kreisen") {
    Net n = field();
    n.node({200, kSphereFlags, {30, 10, 0}, 4.0f});
    const nav::NavMesh mesh = n.build();
    MovementSystem ms(&mesh, {});
    Sim sim;
    const UnitId id = sim.add({4, 10.2f, 0});
    sim.order({id}, {30, 10, 0});
    const Sim::Driven run = sim.drive(ms, id, {30, 10, 0}, 900);
    REQUIRE(run.ticks > 0);
    const Unit* u = sim.units.find(id);
    CHECK(u->order.kind == game::units::OrderKind::None);
    CHECK(run.min_d > 4.0f);
    CHECK(game::units::distance_xy(u->position, {30, 10, 0}) < 7.0f);
    // Danach steht sie und kehrt nicht in die Kugel zurück.
    for (int i = 0; i < 90; ++i) sim.step(ms);
    u = sim.units.find(id);
    CHECK(game::units::distance_xy(u->position, {30, 10, 0}) > 4.9f);
    CHECK(u->velocity.x == 0.0f);
}

TEST("mission: stehende Einheit in einer Kugel wird hinausgeschoben, ohne sich zu drehen") {
    Net n = field();
    n.node({200, kSphereFlags, {20, 10, 0}, 3.0f});
    const nav::NavMesh mesh = n.build();
    MovementSystem ms(&mesh, {});
    Sim sim;
    const UnitId id = sim.add({19, 10, 0});
    sim.units.find(id)->yaw = 1.0f;
    for (int i = 0; i < 60; ++i) sim.step(ms);
    const Unit* u = sim.units.find(id);
    CHECK(game::units::distance_xy(u->position, {20, 10, 0}) > 3.99f);
    CHECK(u->position.x < 19.0f);
    CHECK_NEAR(u->yaw, 1.0, 1e-4);
}

TEST("mission: dynamisches Hindernis zur Laufzeit lenkt eine schon fahrende Einheit ab") {
    nav::NavMesh mesh = field().build();
    MovementSystem ms(&mesh, {});
    Sim sim;
    const UnitId id = sim.add({4, 10, 0});
    sim.order({id}, {36, 10, 0});
    for (int i = 0; i < 15; ++i) sim.step(ms);
    mesh.add_dynamic_object({22, 10.5f, 0}, 3.0f, "BOMB");
    const Sim::Driven run = sim.drive(ms, id, {22, 10.5f, 0});
    CHECK(run.ticks > 0);
    CHECK(run.min_d > 3.3f);
}

namespace {

// Schräger Gang (45 Grad) zwischen zwei Räumen: Raum A (0..10)², Gang von dessen Ecke aus nach (30..40)², Breite
// etwa 4,2 m. Saatknoten 100, 101, 102.
Net corridor() {
    Net n;
    n.node({100, 0, {4, 4, 0}, 10.0f});
    n.node({101, 0, {20, 20, 0}, 20.0f});
    n.node({102, 0, {36, 36, 0}, 10.0f});
    n.node({1, kCornerFlags, {0, 0, 0}});
    n.node({2, kCornerFlags, {10, 0, 0}});
    n.node({3, kCornerFlags, {10, 7, 0}});
    n.node({4, kCornerFlags, {7, 10, 0}});
    n.node({5, kCornerFlags, {0, 10, 0}});
    n.node({6, kCornerFlags, {33, 30, 0}});
    n.node({7, kCornerFlags, {30, 33, 0}});
    n.node({8, kCornerFlags, {40, 30, 0}});
    n.node({9, kCornerFlags, {40, 40, 0}});
    n.node({10, kCornerFlags, {30, 40, 0}});
    n.ring({1, 2, 3, 4, 5});
    n.link(3, 6);
    n.link(6, 7);
    n.link(7, 4);
    n.link(6, 8);
    n.link(8, 9);
    n.link(9, 10);
    n.link(10, 7);
    n.link(100, 101);
    n.link(101, 102);
    return n;
}

}  // namespace

TEST("mission: zwölf Soldaten durch einen schrägen Engpass, kein Stapeln und niemand in der Wand") {
    const nav::NavMesh mesh = corridor().build();
    REQUIRE(mesh.regions().size() == 3);
    MovementSystem ms(&mesh, {});
    Sim sim;
    std::vector<UnitId> ids;
    ids.reserve(12);
    for (int row = 0; row < 4; ++row)
        for (int col = 0; col < 3; ++col)
            ids.push_back(sim.add({2.0f + 2.1f * static_cast<float>(col), 1.5f + 2.1f * static_cast<float>(row), 0},
                                  game::units::UnitKind::Soldier, 1.0f));
    sim.order(ids, {35, 35, 0});
    int outside = 0;
    float worst_moving = 0.0f;
    for (int t = 0; t < 900; ++t) {
        sim.step(ms);
        for (size_t i = 0; i < ids.size(); ++i) {
            const vec3 p = sim.units.find(ids[i])->position;
            if (!mesh.region_at(p)) ++outside;
            for (size_t k = i + 1; k < ids.size(); ++k)
                if (t > 60)
                    worst_moving =
                        std::max(worst_moving, 2.0f - game::units::distance_xy(p, sim.units.find(ids[k])->position));
        }
    }
    int through = 0;
    float worst_end = 0.0f;
    for (size_t i = 0; i < ids.size(); ++i) {
        const vec3 p = sim.units.find(ids[i])->position;
        if (p.x > 28.0f && p.y > 28.0f) ++through;
        for (size_t k = i + 1; k < ids.size(); ++k)
            worst_end = std::max(worst_end, 2.0f - game::units::distance_xy(p, sim.units.find(ids[k])->position));
    }
    std::printf(
        "             %d von 12 im Zielraum, Überlappung unterwegs höchstens %.2f m, am Ende %.3f m, "
        "%d mal neben dem Netz\n",
        through, static_cast<double>(worst_moving), static_cast<double>(worst_end), outside);
    CHECK_EQ(through, 12);
    CHECK(worst_end < 0.1f);
    CHECK(worst_moving < 1.2f);  // nie mehr als gut die halbe Breite ineinander
    CHECK_EQ(outside, 0);
}

namespace {

// Zwei Felder (0..10) und (10..20), verbunden nur mit einer Kante der Klasse cost.
Net two_fields(int32_t cost) {
    Net n;
    n.node({100, 0, {5, 5, 0}, 10.0f});
    n.node({101, 0, {15, 5, 0}, 10.0f});
    n.node({1, kCornerFlags, {0, 0, 0}});
    n.node({2, kCornerFlags, {10, 0, 0}});
    n.node({3, kCornerFlags, {10, 10, 0}});
    n.node({4, kCornerFlags, {0, 10, 0}});
    n.node({5, kCornerFlags, {20, 0, 0}});
    n.node({6, kCornerFlags, {20, 10, 0}});
    n.ring({1, 2, 3, 4});
    n.link(2, 5);
    n.link(5, 6);
    n.link(6, 3);
    n.link(100, 101, cost);
    return n;
}

bool reaches(const nav::NavMesh& mesh, std::optional<uint32_t> cls) {
    MovementSystem ms(&mesh, {});
    Sim sim;
    const UnitId id = sim.add({2, 5, 0});
    if (cls) ms.set_max_cost_class(id, *cls);
    sim.order({id}, {17, 5, 0});
    return sim.drive(ms, id, {0, 0, 0}, 300).ticks > 0 &&
           game::units::distance_xy(sim.units.find(id)->position, {17, 5, 0}) < 2.0f;
}

}  // namespace

TEST("mission: Steuerblock 0x20 setzt die höchste Kostenklasse, über 7 gilt 4") {
    const nav::NavMesh three = two_fields(3).build();
    CHECK(!reaches(three, std::nullopt));  // Anlegen: Klasse 1
    CHECK(!reaches(three, 2u));
    CHECK(reaches(three, 3u));
    CHECK(reaches(three, 4u));  // C1M7 Sigma 5
    CHECK(reaches(three, 9u));  // L_49e774: über 7 wird 4
    const nav::NavMesh five = two_fields(5).build();
    CHECK(reaches(five, 7u));
    CHECK(!reaches(five, 8u));
    CHECK(!reaches(five, 100u));
    const nav::NavMesh one = two_fields(1).build();
    CHECK(reaches(one, std::nullopt));
    CHECK(!reaches(one, 0u));
}

TEST("mission: Sigma 5 erreicht die Ziele in der Grube von C1M7 erst mit Kostenklasse 4") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    auto file = nav::load_nav_file(fs, "c1m7");
    REQUIRE(file.ok());
    auto built = nav::NavMesh::build(*file);
    REQUIRE(built.ok());
    const nav::NavMesh mesh = built.take();
    // Startplätze aus placement.txt (Zim und die fünf Soldaten), Ziele aus der Exe (0x574be8, 0x574b28 + i).
    const vec3 from[] = {{879.762f, 1195.747f, 2.647f}, {874.0f, 1187.5f, 0.2f}, {882.0f, 1186.5f, 0.0f},
                         {916.5f, 1196.5f, 0.1f},       {885.6f, 1206.0f, 0.0f}, {903.5f, 1207.7f, 0.8f}};
    const vec3 to[] = {{900.9f, 1205.3f, 2.9f}, {886.5f, 1192.0f, 0.0f}, {893.0f, 1194.0f, 0.0f},
                       {896.5f, 1192.0f, 0.0f}, {889.0f, 1196.0f, 0.0f}, {894.0f, 1196.0f, 0.0f}};
    int low = 0, high = 0, region = 0;
    for (int i = 0; i < 6; ++i) {
        const auto a = mesh.region_at(from[i]), b = mesh.region_at(to[i]);
        if (!a || !b) continue;
        ++region;
        nav::PathQuery q;
        q.start = mesh.region(*a).node;
        q.goal = mesh.region(*b).node;
        q.from = from[i];
        q.to = to[i];
        q.min_width = 1.1f;
        if (nav::find_path(mesh, q).found) ++low;
        q.max_cost_class = kCostClassFallback;
        if (nav::find_path(mesh, q).found) ++high;
    }
    std::printf("             C1M7 Sigma 5: %d von 6 im Netz, Weg mit Klasse 1: %d, mit Klasse 4: %d\n", region, low,
                high);
    CHECK_EQ(region, 6);
    CHECK_EQ(high, 6);
    CHECK(low < high);
}

namespace {

// Eine Fahrt quer über eine Kugel: von from nach to, centre ist die Mitte der Kugel.
struct Crossing {
    vec3 from;
    vec3 to;
    vec3 centre;
};

struct CrossingResult {
    int ticks = 0;
    float closest = 0.0f;  // kleinster Abstand zur Mitte der Kugel
    float end = 0.0f;      // Abstand zum Ziel am Ende
};

// Dieselbe Fahrt mit und ohne Beweger-Flag (avoid): ohne Flag lenkt nichts um die Kugeln.
CrossingResult drive_across(const nav::NavMesh& mesh, const Crossing& c, bool avoid) {
    MovementSystem ms(&mesh, {});
    ms.set_params_source([avoid](const Unit& u) {
        MoveParams p = default_move_params(u);
        p.mover = avoid;
        return p;
    });
    Sim sim;
    const UnitId id = sim.add(c.from, game::units::UnitKind::Soldier, 1.1f);
    sim.order({id}, c.to);
    const Sim::Driven run = sim.drive(ms, id, c.centre, 900);
    return {run.ticks, run.min_d, game::units::distance_xy(sim.units.find(id)->position, c.to)};
}

struct Tally {
    int drives = 0;
    int stuck = 0;
    int deep = 0;
};

// Fahrten quer über eine Kugel in vier Richtungen, wo Start und Ziel im Netz liegen, frei von Kugeln sind und ein Weg
// besteht.
void tally_sphere(const nav::NavMesh& mesh, const nav::NavNode& sphere, const char* name, Tally& tally) {
    const float out = sphere.radius + 5.0f;
    for (const vec3 d : {vec3{1, 0, 0}, vec3{0, 1, 0}, vec3{-1, 0, 0}, vec3{0, -1, 0}}) {
        const vec3 from{sphere.pos.x - d.x * out, sphere.pos.y - d.y * out, sphere.pos.z};
        const vec3 to{sphere.pos.x + d.x * out, sphere.pos.y + d.y * out, sphere.pos.z};
        if (!mesh.region_at(from) || !mesh.region_at(to)) continue;
        // Start und Ziel frei von Kugeln (Einheiten stehen nach dem ersten Bild nie darin).
        if (nav::obstacle_repel(mesh, from, 1.1f, nav::Walker::Other).count > 0 ||
            nav::obstacle_repel(mesh, to, 1.1f, nav::Walker::Other).count > 0)
            continue;
        const Crossing crossing{from, to, sphere.pos};
        const CrossingResult without = drive_across(mesh, crossing, false);
        const CrossingResult with = drive_across(mesh, crossing, true);
        if (without.ticks == 0 || without.ticks > 240) continue;  // ohne Kugeln schon kein kurzer Weg
        ++tally.drives;
        if (with.ticks == 0 || with.end > sphere.radius + 6.0f) {
            ++tally.stuck;
            std::printf("             %s: Kugel %d (r %.1f) Richtung %.0f,%.0f: %d Ticks, %.1f m vor dem Ziel\n", name,
                        sphere.id, static_cast<double>(sphere.radius), static_cast<double>(d.x),
                        static_cast<double>(d.y), with.ticks, static_cast<double>(with.end));
        }
        if (with.closest < 0.5f * (sphere.radius + 1.1f)) ++tally.deep;
    }
}

}  // namespace

TEST("mission: an den Hinderniskugeln aller Wegnetze bleibt kein Soldat hängen") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    const char* const missions[] = {"c1m1b", "c1m2", "c1m3", "c1m4", "c1m5", "c1m6", "c1m7",
                                    "c2m1",  "c2m2", "c2m3", "c2m4", "c2m5", "c2m6", "c2m7",
                                    "c3m1",  "c3m2", "c3m3", "c3m4", "c3m5", "c3m6", "c3m7"};
    // Je Kugel Fahrten quer darüber in vier Richtungen. Verglichen wird mit derselben Fahrt ohne Kugeln (ohne
    // Beweger-Flag): nur was dort ankommt, zählt.
    Tally tally;
    for (const char* name : missions) {
        auto file = nav::load_nav_file(fs, name);
        REQUIRE(file.ok());
        auto built = nav::NavMesh::build(*file);
        REQUIRE(built.ok());
        const nav::NavMesh mesh = built.take();
        for (const nav::NodeIndex n : mesh.sphere_nodes()) tally_sphere(mesh, mesh.node(n), name, tally);
    }
    std::printf("             %d Fahrten quer über Hinderniskugeln: %d hängen, %d tief hinein\n", tally.drives,
                tally.stuck, tally.deep);
    CHECK(tally.drives > 200);
    CHECK(tally.stuck * 50 <= tally.drives);  // höchstens 2 %
}

// Tests des Trennens im Beweger (mission/move.h, Paket w9-trennen): Abstoßung wie repel_accumulate_49cb30, Veto nach
// Masse und Seite, enge Gruppen, Angreifer neben dem Opfer, Formationen im engen Gang, belegte Plätze, Wände und
// Kostenklassen, Sturmangriff.
#include "test.h"
#include "test_move_support.h"

#include "exe_image.h"

#include "ai/formation_file.h"
#include "core/files.h"
#include "game/units/attr_table.h"
#include "game/weapons.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

using namespace movetest;
using game::units::OrderKind;

namespace {

// Toleranz der Abnahme: so viel dürfen sich zwei Hüllkreise nach dem Ausschieben noch überlappen.
constexpr float kOverlapTolerance = 0.05f;

// Typwerte für Soldat (Typ 122) und Krieger (Typ 26): aus der Installation, sonst die Zahlen von st_db_attr.txt.
struct Types {
    game::units::AttrTable table;
    bool from_data = false;
    float soldier_radius = 1.1f;
    float warrior_radius = 1.4f;

    Types() {
        const std::string dir = test::data_dir();
        if (!dir.empty()) {
            auto t = game::units::load_db_attr(files::FileSystem(dir));
            REQUIRE(t.ok());
            table = *t;
            from_data = true;
        } else {
            const auto add = [this](int id, float spd, float mass, float force, float size, float nhr, float gnt) {
                game::units::AttrRecord& r = table.rows[static_cast<size_t>(id)];
                r.id = static_cast<game::units::TypeId>(id);
                r.stats.spd = spd;
                r.stats.mass = mass;
                r.stats.force = force;
                r.stats.size = size;
                r.stats.nhr = nhr;
                r.stats.intel = 0.1f;
                r.stats.gnt = gnt;
                r.stats.arrival = 2.5f;
                r.flags = kTypeFlagMover | kTypeFlagAvoids | kTypeFlagObstacle | kTypeFlagPushes;
                table.present[static_cast<size_t>(id)] = true;
            };
            add(122, 30.0f, 85.0f, 1120.0f, 1.1f, 6.94f, 1.2f);
            add(26, 50.0f, 200.0f, 5000.0f, 1.4f, 9.42f, 1.5f);
        }
        soldier_radius = table[122].stats.size;
        warrior_radius = table[26].stats.size;
    }

    Unit trooper(vec3 pos) const {
        Unit u = soldier(pos);
        u.type = 122;
        u.radius = soldier_radius;
        return u;
    }
    Unit warrior(vec3 pos) const {
        Unit u = soldier(pos);
        u.kind = game::units::UnitKind::Bug;
        u.side = game::units::Side::Computer;
        u.type = 26;
        u.radius = warrior_radius;
        return u;
    }
};

// Größte Überlappung zweier lebender, beweglicher Einheiten (<= 0: keine).
float worst_overlap(const UnitList& units) {
    std::vector<const Unit*> all;
    units.for_each([&](const Unit& u) {
        if (u.alive() && u.kind != game::units::UnitKind::Structure && u.kind != game::units::UnitKind::Object &&
            !u.has(game::units::UnitHidden))
            all.push_back(&u);
    });
    float worst = -1e9f;
    for (size_t i = 0; i < all.size(); ++i)
        for (size_t k = i + 1; k < all.size(); ++k)
            worst = std::max(
                worst, all[i]->radius + all[k]->radius - game::units::distance_xy(all[i]->position, all[k]->position));
    return worst;
}

// Ein Gang entlang x: 100 m lang, width breit (eine Region).
nav::NavMesh corridor(float width) {
    Net n;
    n.node(100, 0, 50, width * 0.5f);
    n.node(1, kCorner, 0, 0);
    n.node(2, kCorner, 100, 0);
    n.node(3, kCorner, 100, width);
    n.node(4, kCorner, 0, width);
    n.link(1, 2);
    n.link(2, 3);
    n.link(3, 4);
    n.link(4, 1);
    auto r = nav::NavMesh::build(n.file);
    REQUIRE(r.ok());
    return r.take();
}

}  // namespace

TEST("mission: Abstoßung schiebt um die halbe Überlappung wie repel_accumulate_49cb30, Veto nach Masse und Seite") {
    // d = 1, Radien 1,1 und 1,1: Überlappung 1,2, die bewegte Einheit weicht um 0,6.
    vec3 p = separation_push({{0, 0, 0}, 1.1f}, {{1, 0, 0}, 1.1f}, 1);
    CHECK_NEAR(p.x, -0.6, 1e-5);
    CHECK_NEAR(p.y, 0.0, 1e-6);
    p = separation_push({{0, 0, 0}, 1.1f}, {{2.3f, 0, 0}, 1.1f}, 1);
    CHECK(p == (vec3{}));
    // Abstand in 3D, Schub nur in der Ebene: (d - r) * 0,5 / d mal Vektor.
    p = separation_push({{0, 0, 0}, 1.0f}, {{0.6f, 0.0f, 0.8f}, 1.0f}, 1);
    CHECK_NEAR(p.x, -0.3, 1e-5);
    CHECK_EQ(p.z, 0.0f);
    // Auf einem Punkt (Original: kein Schub): halbe Überlappung in eine Richtung je Kennung.
    p = separation_push({{3, 4, 0}, 1.0f}, {{3, 4, 0}, 1.0f}, 1);
    CHECK_NEAR(std::sqrt(p.x * p.x + p.y * p.y), 1.0, 1e-5);
    const vec3 q = separation_push({{3, 4, 0}, 1.0f}, {{3, 4, 0}, 1.0f}, 2);
    CHECK(!(p == q));

    const Types t;
    const Unit a = t.trooper({0, 0, 0});
    const Unit bug = t.warrior({0, 0, 0});
    Unit enemy = t.trooper({0, 0, 0});
    enemy.side = game::units::Side::Computer;
    CHECK(yields_to(a, 85.0f, a, 180.0f));  // Freunde immer
    CHECK(yields_to(a, 180.0f, a, 85.0f));
    CHECK(yields_to(a, 85.0f, bug, 200.0f));   // schwererer Gegner
    CHECK(!yields_to(a, 85.0f, bug, 80.0f));   // leichterer Gegner (Chariot)
    CHECK(!yields_to(bug, 200.0f, a, 85.0f));  // Bugs weichen Leichteren nicht, gleich welcher Seite
    CHECK(!yields_to(bug, 200.0f, bug, 150.0f));
    CHECK(yields_to(bug, 200.0f, bug, 200.0f));
    CHECK(yields_to(a, 85.0f, enemy, 85.0f));  // ABWEICHUNG bei gleicher Masse

    const MoveParams w = move_params_from_attr(t.table[26]);
    CHECK_EQ(w.mass, 200.0f);
    CHECK(w.avoids);
    CHECK(w.pushes);
    if (t.from_data) {
        const MoveParams transport = move_params_from_attr(t.table[201]);  // Typflags ohne 0x200000 und 0x400000
        CHECK(!transport.avoids);
        CHECK(!transport.pushes);
        CHECK_EQ(move_params_from_attr(t.table[122]).mass, 85.0f);
        const std::string dir = test::data_dir();
        const test::ExeImage exe(dir);
        if (exe.is_nvidia()) CHECK_EQ(exe.f32(0x55c308), kSeparationFactor);
    }
}

TEST("mission: zwölf Soldaten und drei Krieger auf engem Raum trennen sich binnen 30 Ticks") {
    const Types t;
    MovementSystem ms(nullptr, {});
    ms.set_attr_table(&t.table);
    Sim sim;
    sim.time = FrameTime{};
    // 4 x 3 Soldaten im Abstand 0,6 m, zwei Krieger mitten darin, der dritte genau auf einem Soldaten.
    for (int y = 0; y < 3; ++y)
        for (int x = 0; x < 4; ++x)
            sim.units.add(t.trooper({static_cast<float>(x) * 0.6f, static_cast<float>(y) * 0.6f, 0.0f}));
    sim.units.add(t.warrior({0.3f, 0.3f, 0.0f}));
    sim.units.add(t.warrior({1.5f, 0.9f, 0.0f}));
    sim.units.add(t.warrior({0.6f, 0.6f, 0.0f}));
    const float before = worst_overlap(sim.units);
    for (int i = 0; i < 30; ++i) sim.step(ms);
    const float after = worst_overlap(sim.units);
    float spread = 0.0f;
    sim.units.for_each(
        [&](const Unit& u) { spread = std::max(spread, game::units::distance_xy(u.position, {0.9f, 0.6f, 0})); });
    std::printf("             %s: Überlappung %.2f m -> %.4f m nach 30 Ticks, weitester %.1f m von der Mitte\n",
                t.from_data ? "Installation" : "feste Werte", static_cast<double>(before), static_cast<double>(after),
                static_cast<double>(spread));
    CHECK(after <= kOverlapTolerance);
    CHECK(spread < 15.0f);
    // Danach bleiben sie stehen.
    std::vector<vec3> at;
    sim.units.for_each([&](const Unit& u) { at.push_back(u.position); });
    for (int i = 0; i < 90; ++i) sim.step(ms);
    size_t k = 0;
    float moved = 0.0f;
    sim.units.for_each([&](const Unit& u) { moved = std::max(moved, game::units::distance_xy(u.position, at[k++])); });
    CHECK(moved < 0.2f);
    CHECK(worst_overlap(sim.units) <= kOverlapTolerance);
}

TEST("mission: a warrior on a steep slope pushes a halted soldier to level ground (RST-6191)") {
    const Types t;
    // 14 degrees up to x = 14, level behind it.
    MovementSystem ms(nullptr, [](float x, float) { return std::optional<float>(std::min(x, 14.0f) * 0.25f); });
    ms.set_attr_table(&t.table);
    ms.set_hold_source([](const Unit& u) { return u.kind == game::units::UnitKind::Soldier; });  // halted to fight
    Sim sim;
    sim.time = FrameTime{};
    const UnitId victim = sim.units.add(t.trooper({10, 0, 2.5f}));
    const UnitId bug = sim.units.add(t.warrior({7.5f, 0, 1.875f}));
    sim.units.find(bug)->weapons[0].type = game::kWarriorClawType;
    sim.move({victim}, {60, 0, 3.5f});
    CHECK(game::claw_blocked_by_slope(*sim.units.find(bug), *sim.units.find(victim)));
    int ticks = 0;
    for (; ticks < 300; ++ticks) {
        const Unit* v = sim.units.find(victim);
        if (!game::claw_blocked_by_slope(*sim.units.find(bug), *v)) break;
        Unit* b = sim.units.find(bug);  // like the AI: on to the victim
        if (b->order.kind != OrderKind::Move || game::units::distance_xy(b->order.point, v->position) > 2.0f) {
            b->order.kind = OrderKind::Move;
            b->order.point = v->position;
            ++b->order.serial;
        }
        sim.step(ms);
    }
    std::printf("             pushed to x = %.1f m in %d ticks\n",
                static_cast<double>(sim.units.find(victim)->position.x), ticks);
    CHECK(ticks < 300);
    CHECK(sim.units.find(victim)->position.x > 11.0f);
}

TEST("mission: ein angreifender Krieger steht neben seinem Opfer, nicht auf ihm") {
    const Types t;
    MovementSystem ms(nullptr, {});
    ms.set_attr_table(&t.table);
    Sim sim;
    sim.time = FrameTime{};
    const UnitId victim = sim.units.add(t.trooper({20, 0, 0}));
    const UnitId bug = sim.units.add(t.warrior({0, 0, 0}));
    const float rr = t.soldier_radius + t.warrior_radius;
    // Wie die Bug-KI: Laufbefehl auf die Lage des Opfers, neu bei mehr als 2 m Abweichung.
    const auto chase = [&] {
        Unit* b = sim.units.find(bug);
        const vec3 v = sim.units.find(victim)->position;
        if (b->order.kind != OrderKind::Move || game::units::distance_xy(b->order.point, v) > 2.0f) {
            b->order.kind = OrderKind::Move;
            b->order.point = v;
            ++b->order.serial;
        }
    };
    for (int i = 0; i < 150; ++i) {
        chase();
        sim.step(ms);
    }
    const Unit* v = sim.units.find(victim);
    const Unit* b = sim.units.find(bug);
    const float d = game::units::distance_xy(v->position, b->position);
    std::printf("             Abstand %.2f m (Radien %.2f), Opfer um %.2f m verschoben\n", static_cast<double>(d),
                static_cast<double>(rr), static_cast<double>(game::units::distance_xy(v->position, {20, 0, 0})));
    CHECK(d >= rr - kOverlapTolerance);
    CHECK(d <= rr + 0.5f);
    CHECK(game::units::distance_xy(v->position, {20, 0, 0}) < 2.0f);
    CHECK(ms.state(bug)->blocked);
    CHECK(b->order.kind == OrderKind::Move);  // der Auftrag der KI bleibt
    CHECK_EQ(b->velocity.x, 0.0f);
    const vec3 to_victim = v->position - b->position;
    CHECK_NEAR(std::cos(b->yaw - std::atan2(to_victim.y, to_victim.x)), 1.0, 0.02);  // dem Opfer zugewandt
    // Mit Angriffsbefehl auf dem Opfer abgesetzt (Sprung, Wanzenloch): das leichtere Opfer weicht, der Krieger nicht.
    Unit* b2 = sim.units.find(bug);
    b2->order.kind = OrderKind::Attack;
    b2->order.target = victim;
    ++b2->order.serial;
    b2->position = sim.units.find(victim)->position + vec3{0.2f, 0.0f, 0.0f};
    const vec3 on_top = b2->position;
    for (int i = 0; i < 30; ++i) sim.step(ms);
    CHECK(sim.units.find(bug)->position == on_top);
    CHECK(game::units::distance_xy(sim.units.find(victim)->position, on_top) >= rr - kOverlapTolerance);
}

namespace {

// Formationen aus der Installation, sonst eigene Plätze: Linie quer zur Blickrichtung und Keil, Abstand 3 m.
ai::FormationFile line_and_wedge() {
    ai::FormationFile formations;
    const std::string dir = test::data_dir();
    if (!dir.empty()) {
        auto f = ai::load_formation_file(files::FileSystem(dir));
        REQUIRE(f.ok());
        formations = *f;
        return formations;
    }
    for (const char* name : {"TPL_ExtendedLine", "TPL_ArrowHead"}) {
        ai::Formation f;
        f.name = name;
        f.count = 12;
        const bool wedge = f.name == "TPL_ArrowHead";
        for (int i = 0; i < 12; ++i) {
            const int rank = (i + 1) / 2;
            const float side = static_cast<float>(rank) * (i % 2 ? 1.0f : -1.0f);
            ai::FormationSlot s;
            s.orientation = {0, 1, 0};
            s.offset = {side * 3.0f, wedge ? -std::fabs(side) * 3.0f : 0.0f, 0.0f};
            f.slots.push_back(s);
        }
        formations.formations.push_back(f);
    }
    return formations;
}

// Kleinster Abstand zweier Zielplätze; jeder Platz liegt im Netz. farthest: größter Abstand zum Befehlspunkt.
float closest_targets(MovementSystem& ms, const nav::NavMesh& mesh, const std::vector<UnitId>& ids, float& farthest) {
    float closest = 1e9f;
    for (size_t i = 0; i < ids.size(); ++i) {
        const vec3 a = ms.state(ids[i])->target;
        CHECK(mesh.region_at(a).has_value());
        farthest = std::max(farthest, game::units::distance_xy(a, {60, 2.5f, 0}));
        for (size_t k = i + 1; k < ids.size(); ++k)
            closest = std::min(closest, game::units::distance_xy(a, ms.state(ids[k])->target));
    }
    return closest;
}

bool any_moving(const Sim& sim, const std::vector<UnitId>& ids) {
    for (const UnitId id : ids)
        if (sim.units.find(id)->order.kind == OrderKind::Move) return true;
    return false;
}

// Zwölf Soldaten in zwei Reihen im 5 m breiten Gang, Laufbefehl mit Formation which (0 Linie, 1 Keil).
void check_formation_in_corridor(const Types& t, const ai::FormationFile& formations, const nav::NavMesh& mesh,
                                 int which) {
    MovementSystem ms(&mesh, {}, &formations);
    ms.set_attr_table(&t.table);
    ms.set_formation_names({"TPL_ExtendedLine", "TPL_ArrowHead"});
    Sim sim;
    sim.time = FrameTime{};
    std::vector<UnitId> ids;
    ids.reserve(12);
    for (int i = 0; i < 12; ++i) {
        const int column = i / 2;
        ids.push_back(sim.units.add(t.trooper({3.0f + static_cast<float>(column) * 2.5f, i % 2 ? 3.8f : 1.2f, 0.0f})));
    }
    sim.move(ids, {60, 2.5f, 0}, which, {1, 0, 0});
    sim.step(ms);
    float farthest = 0.0f;
    const float closest = closest_targets(ms, mesh, ids, farthest);
    CHECK(closest >= 2.0f * t.soldier_radius - kOverlapTolerance);
    int ticks = 0;
    while (any_moving(sim, ids) && ticks < 900) {
        sim.step(ms);
        ++ticks;
    }
    for (int i = 0; i < 90; ++i) sim.step(ms);
    std::printf(
        "             %s: Plätze mindestens %.2f m auseinander, höchstens %.1f m vom Befehlspunkt, alle "
        "angekommen nach %d Ticks, Überlappung %.4f m\n",
        which ? "Keil" : "Extended Line", static_cast<double>(closest), static_cast<double>(farthest), ticks,
        static_cast<double>(worst_overlap(sim.units)));
    CHECK(!any_moving(sim, ids));
    CHECK(worst_overlap(sim.units) <= kOverlapTolerance);
    for (const UnitId id : ids) CHECK(mesh.region_at(sim.units.find(id)->position).has_value());
}

}  // namespace

TEST("mission: Extended Line und Keil an einem engen Wegnetz ohne zwei Plätze auf einem Punkt (ersetzt 13.40 d)") {
    const Types t;
    const ai::FormationFile formations = line_and_wedge();
    const nav::NavMesh mesh = corridor(5.0f);
    for (int which = 0; which < 2; ++which) check_formation_in_corridor(t, formations, mesh, which);
}

TEST("mission: Befehl auf einen belegten Platz endet daneben, wer verdrängt wird läuft zurück") {
    const Types t;
    MovementSystem ms(nullptr, {});
    ms.set_attr_table(&t.table);
    Sim sim;
    sim.time = FrameTime{};
    const UnitId stand = sim.units.add(t.trooper({10, 0, 0}));
    const UnitId walker = sim.units.add(t.trooper({0, 0, 0}));
    sim.move({walker}, {10, 0, 0});
    int arrived = 0;
    for (int i = 0; i < 200; ++i) {
        sim.step(ms);
        arrived += sim.happened(EventKind::UnitArrived, walker) ? 1 : 0;
    }
    CHECK_EQ(arrived, 1);
    CHECK(sim.units.find(walker)->order.kind == OrderKind::None);
    CHECK(sim.units.find(stand)->position == (vec3{10, 0, 0}));
    CHECK(worst_overlap(sim.units) <= kOverlapTolerance);
    // Der Läufer geht fast mitten durch den Stehenden: der wird weit abgedrängt und kehrt an seinen Platz zurück.
    sim.units.find(walker)->position = {0, 0.1f, 0};
    sim.move({walker}, {30, 0.1f, 0});
    float pushed = 0.0f;
    bool returned = false;
    for (int i = 0; i < 300; ++i) {
        sim.step(ms);
        const Unit* s = sim.units.find(stand);
        pushed = std::max(pushed, game::units::distance_xy(s->position, {10, 0, 0}));
        returned = returned || ms.state(stand)->returning;
    }
    CHECK(pushed > 1.5f);
    CHECK(returned);
    const float left = game::units::distance_xy(sim.units.find(stand)->position, {10, 0, 0});
    std::printf("             verdrängt um %.2f m, danach %.2f m vom Platz (Ankunftsradius 1,2), Rückweg %s\n",
                static_cast<double>(pushed), static_cast<double>(left), returned ? "ja" : "nein");
    CHECK(left < 1.2f);
    CHECK(game::units::distance_xy(sim.units.find(walker)->position, {30, 0.1f, 0}) < 2.2f);
    CHECK(sim.units.find(stand)->state == game::units::UnitState::Idle);
}

TEST("mission: Strukturen, Tote und Verladene schieben nicht, Skripteinheiten weichen nicht, niemand durch Wände") {
    const Types t;
    MovementSystem ms(nullptr, {});
    ms.set_attr_table(&t.table);
    Sim sim;
    sim.time = FrameTime{};
    Unit hole = t.trooper({0, 0, 0});
    hole.kind = game::units::UnitKind::Structure;
    Unit dead = t.trooper({0, 0, 0});
    dead.flags |= game::units::UnitDead;
    Unit aboard = t.trooper({0, 0, 0});
    aboard.flags |= game::units::UnitHidden;
    sim.units.add(hole);
    sim.units.add(dead);
    sim.units.add(aboard);
    const UnitId a = sim.units.add(t.trooper({0, 0, 0}));
    for (int i = 0; i < 10; ++i) sim.step(ms);
    CHECK(sim.units.find(a)->position == (vec3{0, 0, 0}));
    Unit scripted = t.trooper({0.5f, 0, 0});
    scripted.flags |= game::units::UnitScripted;
    const UnitId s = sim.units.add(scripted);
    for (int i = 0; i < 30; ++i) sim.step(ms);
    CHECK(sim.units.find(s)->position == (vec3{0.5f, 0, 0}));
    CHECK(game::units::distance_xy(sim.units.find(a)->position, {0.5f, 0, 0}) >= 2.2f - kOverlapTolerance);

    // Im 3 m breiten Gang bleibt beim Ausschieben jede Einheit auf dem Netz.
    const nav::NavMesh mesh = corridor(3.0f);
    MovementSystem walls(&mesh, {});
    walls.set_attr_table(&t.table);
    Sim tight;
    tight.time = FrameTime{};
    std::vector<UnitId> ids;
    ids.reserve(6);
    for (int i = 0; i < 6; ++i)
        ids.push_back(
            tight.units.add(t.trooper({50.0f + 0.1f * static_cast<float>(i), 0.2f + 0.5f * static_cast<float>(i), 0})));
    bool off = false;
    for (int i = 0; i < 120; ++i) {
        tight.step(walls);
        for (const UnitId id : ids) off = off || !mesh.region_at(tight.units.find(id)->position);
    }
    CHECK(!off);
    CHECK(worst_overlap(tight.units) <= kOverlapTolerance);
}

TEST("mission: soldiers walk through a passable unit, it pushes nobody (flag 0x400000 cleared, C1M5)") {
    const Types t;
    MovementSystem ms(nullptr, {});
    ms.set_attr_table(&t.table);
    Sim sim;
    sim.time = FrameTime{};
    Unit engineer = t.trooper({10.0f, 0.0f, 0.0f});
    engineer.flags |= game::units::UnitScripted | game::units::UnitPassable;
    const UnitId e = sim.units.add(engineer);
    const UnitId a = sim.units.add(t.trooper({10.5f, 0.0f, 0.0f}));
    for (int i = 0; i < 30; ++i) sim.step(ms);
    CHECK(sim.units.find(a)->position == (vec3{10.5f, 0.0f, 0.0f}));
    CHECK(sim.units.find(e)->position == (vec3{10.0f, 0.0f, 0.0f}));
}

TEST("mission: orders zeigt den Abstand zum nächsten Nachbarn") {
    debug::Registry reg;  // vor den angemeldeten Objekten: sie melden sich beim Zerstören ab
    MovementSystem ms(nullptr, {});
    ms.set_params_source([](const Unit&) { return fixed_params(); });
    ms.register_debug(reg);
    Sim sim;
    const UnitId a = sim.units.add(soldier({0, 0, 0}));
    sim.units.add(soldier({0, 3, 0}));
    sim.move({a}, {10, 0, 0});
    sim.step(ms);
    debug::Output out;
    (*reg.find("orders"))(debug::Args{}, out);
    REQUIRE(out.lines().size() == 2u);
    CHECK(out.lines()[0].find("nachbar 2 3.00 m (radien 1.00)") != std::string::npos);
    std::printf("             %s\n", out.lines()[0].c_str());
}

TEST("mission: eine Kante über der Kostenklasse ist Wand, auch für den Schub eines Nachbarn (fn_49ed70)") {
    // B (y bis 10) und C (ab 10) hängen über eine Verbindung der Klasse 2 zusammen.
    nav::NavMesh mesh = l_mesh();
    const nav::LinkIndex l = mesh.link_between(mesh.find_id(101), mesh.find_id(102));
    REQUIRE(l != nav::kNoIndex);
    mesh.set_link_class(l, 2);
    for (const uint32_t cls : {1u, 4u}) {
        MovementSystem ms(&mesh, {});
        Sim sim;
        Unit pushed = soldier({15.0f, 9.8f, 0.0f});
        pushed.radius = 1.0f;
        Unit pusher = soldier({15.0f, 9.0f, 0.0f});
        pusher.radius = 1.0f;
        const UnitId id = sim.units.add(pushed);
        sim.units.add(pusher);
        ms.set_max_cost_class(id, cls);
        for (int i = 0; i < 20; ++i) sim.step(ms);
        const float y = sim.units.find(id)->position.y;
        CHECK(cls < 2 ? y <= 10.0f : y > 10.0f);
    }
}

TEST("mission: a charging unit runs 4 times as fast, also within a running order") {
    MovementSystem ms(nullptr, {});
    MoveParams p = fixed_params();
    p.max_speed = 3.0f;
    p.acceleration = 1e6f;
    ms.set_params_source([p](const Unit&) { return p; });
    Sim sim;
    const UnitId id = sim.units.add(soldier({0, 0, 0}));
    sim.move({id}, {100, 0, 0});
    sim.step(ms);
    CHECK_NEAR(sim.units.find(id)->velocity.x, 3.0, 1e-4);
    sim.units.find(id)->charging = true;
    sim.step(ms);
    CHECK_NEAR(sim.units.find(id)->velocity.x, 12.0, 1e-4);
    sim.units.find(id)->charging = false;
    sim.step(ms);
    CHECK_NEAR(sim.units.find(id)->velocity.x, 3.0, 1e-4);
}

TEST("mission: a body wider than the unit index grid still pushes a neighbour far from its position") {
    MovementSystem ms(nullptr, {});
    ms.set_params_source([](const Unit&) { return fixed_params(); });
    Sim sim;
    Unit wide = soldier({0, 0, 0});
    wide.radius = 20.0f;
    sim.units.add(wide);
    Unit neighbour = soldier({15, 0, 0});  // far outside the box a grid body is searched in
    neighbour.radius = 1.0f;
    const UnitId id = sim.units.add(neighbour);
    sim.step(ms);
    CHECK(sim.units.find(id)->position.x > 15.0f);
}

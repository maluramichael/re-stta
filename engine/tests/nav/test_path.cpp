#include "test.h"

#include "core/files.h"
#include "core/random.h"
#include "nav/path.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <deque>
#include <limits>
#include <queue>
#include <string>
#include <utility>
#include <vector>

using namespace restta;
using namespace restta::nav;

namespace {

constexpr uint32_t kCorner = 0x10000u;  // Typ 1
constexpr uint32_t kSeed = 0x0u;        // Typ 0

// Handnetz: jede Kante unter beiden Knoten, wie der Schreiber 0x48c5d0.
struct Net {
    NavFile file;
    int line = 1;

    void node(int32_t id, uint32_t flags, float x, float y, float z = 0.0f, float radius = 2.0f) {
        FileNode n;
        n.id = id;
        n.flags = flags;
        n.pos = {x, y, z};
        n.radius = radius;
        n.line = line++;
        file.nodes.push_back(n);
    }
    FileNode& get(int32_t id) {
        for (FileNode& n : file.nodes) {
            if (n.id == id) return n;
        }
        REQUIRE(false);
        return file.nodes.front();
    }
    void link(int32_t a, int32_t b, uint32_t flags = 0, float w = 1.0f, int32_t cls = 1) {
        get(a).links.push_back(FileLink{a, b, flags, w, cls});
        get(b).links.push_back(FileLink{b, a, flags, w, cls});
    }
    void ring(std::initializer_list<int32_t> ids) {
        const std::vector<int32_t> v(ids);
        for (size_t i = 0; i < v.size(); ++i) link(v[i], v[(i + 1) % v.size()], 256);
    }
};

NavMesh build(const NavFile& f) {
    auto r = NavMesh::build(f);
    REQUIRE(r.ok());
    return r.take();
}

std::vector<int32_t> ids(const NavMesh& m, const std::vector<NodeIndex>& nodes) {
    std::vector<int32_t> out;
    for (const NodeIndex n : nodes) out.push_back(m.node(n).id);
    return out;
}

PathQuery query(const NavMesh& m, int32_t from_id, int32_t to_id) {
    PathQuery q;
    q.start = m.find_id(from_id);
    q.goal = m.find_id(to_id);
    REQUIRE(q.start != kNoIndex && q.goal != kNoIndex);
    return q;
}

// Eigene Breitensuche: erreichbar über erlaubte Kanten (dieselben Filter wie fn_48b3c0, ohne Vorgängerkante).
bool reachable(const NavMesh& m, const PathQuery& q) {
    if (q.start == q.goal) return true;
    std::vector<uint8_t> seen(m.nodes().size(), 0);
    std::deque<NodeIndex> open{q.start};
    seen[q.start] = 1;
    while (!open.empty()) {
        const NodeIndex n = open.front();
        open.pop_front();
        for (const LinkIndex l : m.node(n).links) {
            const NodeIndex o = m.link(l).other(n);
            if (seen[o] || !path_link_allowed(m, l, o, q)) continue;
            if (o == q.goal) return true;
            seen[o] = 1;
            open.push_back(o);
        }
    }
    return false;
}

// Kürzester Weg nach den Kosten des Originals (Dijkstra mit path_step_cost).
double shortest_cost(const NavMesh& m, const PathQuery& q) {
    if (q.start == q.goal) return 0.0;
    std::vector<double> dist(m.nodes().size(), std::numeric_limits<double>::infinity());
    using Item = std::pair<double, NodeIndex>;
    std::priority_queue<Item, std::vector<Item>, std::greater<>> open;
    dist[q.start] = 0.0;
    open.push({0.0, q.start});
    while (!open.empty()) {
        const auto [d, n] = open.top();
        open.pop();
        if (d > dist[n]) continue;
        if (n == q.goal) return d;
        for (const LinkIndex l : m.node(n).links) {
            const NodeIndex o = m.link(l).other(n);
            if (!path_link_allowed(m, l, o, q)) continue;
            const double nd = d + path_step_cost(m, n, l, o, q);
            if (nd < dist[o]) {
                dist[o] = nd;
                open.push({nd, o});
            }
        }
    }
    return std::numeric_limits<double>::infinity();
}

// Folge ist ein gültiger Weg: Start, Ziel, je zwei Nachbarn über eine erlaubte Kante.
bool valid_path(const NavMesh& m, const PathQuery& q, const std::vector<NodeIndex>& nodes) {
    if (nodes.empty() || nodes.front() != q.start || nodes.back() != q.goal) return false;
    for (size_t i = 1; i < nodes.size(); ++i) {
        bool ok = false;
        for (const LinkIndex l : m.node(nodes[i - 1]).links) {
            if (m.link(l).other(nodes[i - 1]) == nodes[i] && path_link_allowed(m, l, nodes[i], q)) ok = true;
        }
        if (!ok) return false;
    }
    return true;
}

// Drei Quadrate: A (0..10, 0..10), B (10..20, 0..10), C (10..20, 10..20) über B. Saatknoten 100, 101, 102.
Net three_squares() {
    Net n;
    n.node(100, kSeed, 5, 5);
    n.node(101, kSeed, 15, 5);
    n.node(102, kSeed, 15, 15);
    n.node(1, kCorner, 0, 0);
    n.node(2, kCorner, 10, 0);
    n.node(3, kCorner, 10, 10);
    n.node(4, kCorner, 0, 10);
    n.node(5, kCorner, 20, 0);
    n.node(6, kCorner, 20, 10);
    n.node(7, kCorner, 20, 20);
    n.node(8, kCorner, 10, 20);
    n.ring({1, 2, 3, 4});
    n.link(2, 5, 256);
    n.link(5, 6, 256);
    n.link(6, 3, 256);
    n.link(6, 7, 256);
    n.link(7, 8, 256);
    n.link(8, 3, 256);
    n.link(100, 101, 0, 10.0f);
    n.link(101, 102, 0, 10.0f);
    return n;
}

}  // namespace

TEST("nav: find_path Kette, Kosten wie fn_48b3c0 (Start- und Zielpunkt, Gewichte dazwischen)") {
    Net n;
    n.node(1, kSeed, 0, 0);
    n.node(2, kSeed, 10, 0);
    n.node(3, kSeed, 20, 0);
    n.node(4, kSeed, 30, 0);
    n.link(1, 2, 0, 50.0f);
    n.link(2, 3, 0, 7.0f);
    n.link(3, 4, 0, 50.0f);
    const NavMesh m = build(n.file);
    PathQuery q = query(m, 1, 4);
    q.from = vec3{1, 0, 0};
    q.to = vec3{29, 0, 0};
    const PathResult r = find_path(m, q);
    REQUIRE(r.found);
    CHECK_EQ(ids(m, r.nodes), (std::vector<int32_t>{1, 2, 3, 4}));
    // Start -> 2: Abstand vom Startpunkt (9), 2 -> 3: Gewicht (7), 3 -> Ziel: Abstand vom Zielpunkt (9).
    CHECK_NEAR(path_cost(m, r.nodes, q), 25.0, 1e-5);
    // Ohne Punkte die Knotenlagen.
    q.from.reset();
    q.to.reset();
    CHECK_NEAR(path_cost(m, r.nodes, q), 27.0, 1e-5);
    CHECK_NEAR(path_heuristic(m, m.find_id(1), m.find_id(4)), 30.0, 1e-6);
    // 0x5b3140: Knoten mit dem kleinsten h (Knoten 3, h = 10; das Ziel selbst wird nie bewertet).
    CHECK_EQ(m.node(r.nearest).id, 3);
    CHECK_NEAR(r.nearest_h, 10.0, 1e-6);
}

TEST("nav: find_path Start gleich Ziel, kein Weg, Knoten außerhalb") {
    Net n;
    n.node(1, kSeed, 0, 0);
    n.node(2, kSeed, 10, 0);
    n.node(3, kSeed, 50, 0);
    n.link(1, 2);
    const NavMesh m = build(n.file);
    PathResult r = find_path(m, query(m, 2, 2));
    CHECK(r.found);
    CHECK_EQ(ids(m, r.nodes), (std::vector<int32_t>{2}));
    r = find_path(m, query(m, 1, 3));
    CHECK(!r.found);
    CHECK(r.nodes.empty());
    PathQuery bad;
    bad.start = 999;
    bad.goal = 0;
    CHECK(!find_path(m, bad).found);
}

TEST("nav: ORIGINAL Ziel beim ersten Auftauchen mit Manhattan-h ist nicht immer der kürzeste Weg") {
    // S (0,0), A (-1,0) hinter dem Start, B (5,-3) schräg, G (10,0). f(A) = 1 + 11 = 12, f(B) = 5,83 + 8 = 13,83:
    // A kommt zuerst dran und entdeckt G. Weg über A kostet 1 + 11 = 12, über B 2 * 5,83 = 11,66.
    Net n;
    n.node(1, kSeed, 0, 0);
    n.node(2, kSeed, -1, 0);
    n.node(3, kSeed, 5, -3);
    n.node(4, kSeed, 10, 0);
    n.link(1, 2);
    n.link(1, 3);
    n.link(2, 4);
    n.link(3, 4);
    const NavMesh m = build(n.file);
    const PathQuery q = query(m, 1, 4);
    const PathResult r = find_path(m, q);
    REQUIRE(r.found);
    CHECK_EQ(ids(m, r.nodes), (std::vector<int32_t>{1, 2, 4}));
    CHECK_NEAR(path_cost(m, r.nodes, q), 12.0, 1e-5);
    const double best = shortest_cost(m, q);
    CHECK_NEAR(best, 2.0 * std::sqrt(34.0), 1e-5);
    CHECK(path_cost(m, r.nodes, q) > best + 0.1);
}

TEST("nav: ORIGINAL offene Liste: gleiches f kommt vor die gleichen, wenn das letzte f größer ist (0x48b250)") {
    // Nachbarn von S in Kantenreihenfolge: X (f 20), Y (f 30), Z (f 20). X wird angehängt, Y angehängt, Z kommt vor X
    // (letztes f 30 > 20). Z wird zuerst erweitert und entdeckt G.
    Net n;
    n.node(1, kSeed, 0, 0);
    n.node(2, kSeed, 0, 5);
    n.node(3, kSeed, -10, 0);
    n.node(4, kSeed, 0, -5);
    n.node(5, kSeed, 10, 0);
    n.link(1, 2);
    n.link(1, 3);
    n.link(1, 4);
    n.link(2, 5);
    n.link(4, 5);
    const NavMesh m = build(n.file);
    const PathResult r = find_path(m, query(m, 1, 5));
    REQUIRE(r.found);
    CHECK_EQ(ids(m, r.nodes), (std::vector<int32_t>{1, 4, 5}));
    // Ohne Y hängt Z hinter X an (letztes f 20 ist nicht größer): dann gewinnt X.
    Net n2;
    n2.node(1, kSeed, 0, 0);
    n2.node(2, kSeed, 0, 5);
    n2.node(4, kSeed, 0, -5);
    n2.node(5, kSeed, 10, 0);
    n2.link(1, 2);
    n2.link(1, 4);
    n2.link(2, 5);
    n2.link(4, 5);
    const NavMesh m2 = build(n2.file);
    const PathResult r2 = find_path(m2, query(m2, 1, 5));
    REQUIRE(r2.found);
    CHECK_EQ(ids(m2, r2.nodes), (std::vector<int32_t>{1, 2, 5}));
}

TEST("nav: find_path besserer Weg zu einem offenen Knoten (0x48b1e0)") {
    // S -> M teuer direkt (Abstand 10 vom Start), S -> K -> M billig über Gewicht 1. f(K) = 1,41 + 30 kommt vor
    // f(M) = 10 + 22; K verbessert den offenen Eintrag von M auf 2,41 + 22. Danach M -> P -> G.
    Net n;
    n.node(1, kSeed, 0, 0);
    n.node(2, kSeed, 0, 10);   // M
    n.node(3, kSeed, 1, 1);    // K
    n.node(4, kSeed, 2, 30);   // G
    n.node(5, kSeed, 2, 25);   // P vor G
    n.link(1, 2);
    n.link(1, 3);
    n.link(3, 2, 0, 1.0f);
    n.link(2, 5, 0, 1.0f);
    n.link(5, 4, 0, 1.0f);
    const NavMesh m = build(n.file);
    const PathQuery q = query(m, 1, 4);
    const PathResult r = find_path(m, q);
    REQUIRE(r.found);
    CHECK_EQ(ids(m, r.nodes), (std::vector<int32_t>{1, 3, 2, 5, 4}));
}

TEST("nav: find_path gesperrte Kanten und Kostenklasse (vorzeichenlos)") {
    Net n;
    n.node(1, kSeed, 0, 0);
    n.node(2, kSeed, 5, 0);
    n.node(3, kSeed, 10, 0);
    n.node(4, kSeed, 5, 5);
    n.link(1, 2);
    n.link(2, 3, 4);  // Feld 3 = 4: gesperrt (fn_48b3c0 prüft +0x14 & 4)
    n.link(1, 4, 0, 1.0f, 3);
    n.link(4, 3);
    NavMesh m = build(n.file);
    PathQuery q = query(m, 1, 3);
    CHECK(!find_path(m, q).found);  // Klasse 3 über der Vorgabe 1
    CHECK(!reachable(m, q));
    q.max_cost_class = 3;
    PathResult r = find_path(m, q);
    REQUIRE(r.found);
    CHECK_EQ(ids(m, r.nodes), (std::vector<int32_t>{1, 4, 3}));
    // Sperre zur Laufzeit lösen (link_set_dir_488240).
    const LinkIndex l23 = m.link_between(m.find_id(2), m.find_id(3));
    REQUIRE(l23 != kNoIndex);
    CHECK(m.link(l23).blocked());
    m.set_link_blocked(l23, false);
    q.max_cost_class = 1;
    r = find_path(m, q);
    REQUIRE(r.found);
    CHECK_EQ(ids(m, r.nodes), (std::vector<int32_t>{1, 2, 3}));
    // Negative Klasse ist vorzeichenlos riesig und nie erlaubt.
    m.set_link_class(l23, -1);
    q.max_cost_class = 7;
    r = find_path(m, q);
    REQUIRE(r.found);
    CHECK_EQ(ids(m, r.nodes), (std::vector<int32_t>{1, 4, 3}));
}

TEST("nav: find_path min_width und Typbits sperren Knoten") {
    Net n;
    n.node(1, kSeed, 0, 0);
    n.node(2, kSeed, 5, 0, 0, 0.5f);  // schmal
    n.node(3, kSeed, 10, 0);
    n.node(4, kCorner, 5, 5);         // Eckpunkt (Typ 1): nie begehbar
    n.node(5, kSeed, 5, -5);
    n.link(1, 2);
    n.link(2, 3);
    n.link(1, 4);
    n.link(4, 3);
    n.link(1, 5);
    n.link(5, 3);
    const NavMesh m = build(n.file);
    PathQuery q = query(m, 1, 3);
    PathResult r = find_path(m, q);
    REQUIRE(r.found);
    CHECK_EQ(ids(m, r.nodes), (std::vector<int32_t>{1, 2, 3}));
    q.min_width = 1.0f;
    r = find_path(m, q);
    REQUIRE(r.found);
    CHECK_EQ(ids(m, r.nodes), (std::vector<int32_t>{1, 5, 3}));
    q.min_width = 5.0f;  // auch das Ziel ist zu schmal
    CHECK(!find_path(m, q).found);
    // Ziel mit Typbits wird nie gefunden.
    CHECK(!find_path(m, query(m, 1, 4)).found);
}

TEST("nav: Suchlauf-Zähler steigen um 2, Überlauf setzt 2 / 3 und löscht die Marken (0x48af10)") {
    const Net n = three_squares();
    const NavMesh m = build(n.file);
    PathSearch s;
    CHECK_EQ(s.run_low(), 2u);
    CHECK_EQ(s.run_high(), 3u);
    const PathQuery q = query(m, 100, 102);
    PathResult r = s.find(m, q);
    REQUIRE(r.found);
    CHECK_EQ(s.run_low(), 4u);
    CHECK_EQ(s.run_high(), 5u);
    const std::vector<NodeIndex> first = r.nodes;
    for (int i = 0; i < 10; ++i) {
        r = s.find(m, i % 2 ? q : query(m, 102, 100));
        CHECK(r.found);
    }
    CHECK_EQ(s.run_low(), 24u);
    s.set_run_counters(0xfffffffcu, 0xfffffffdu);
    r = s.find(m, q);
    CHECK_EQ(r.nodes, first);
    CHECK_EQ(s.run_high(), 0xffffffffu);
    CHECK_EQ(s.resets(), 0u);
    r = s.find(m, q);
    CHECK_EQ(r.nodes, first);
    CHECK_EQ(s.run_low(), 2u);
    CHECK_EQ(s.run_high(), 3u);
    CHECK_EQ(s.resets(), 1u);
    r = s.find(m, q);
    CHECK_EQ(r.nodes, first);
}

TEST("nav: orient und Streckenschnitt wie 0x4888f0 / 0x4889c0") {
    const vec3 a{0, 0, 0}, b{10, 0, 0};
    CHECK_EQ(orient(a, b, {5, 1, 0}), 1);
    CHECK_EQ(orient(a, b, {5, -1, 0}), -1);
    CHECK_EQ(orient(a, b, {5, 0, 0}), 0);
    CHECK_EQ(orient(a, b, {-1, 0, 0}), -1);
    CHECK_EQ(orient(a, b, {11, 0, 0}), 1);
    CHECK(segments_intersect(a, b, {5, -1, 0}, {5, 1, 0}));
    CHECK(segments_intersect(a, b, {10, 0, 0}, {10, 5, 0}));  // Berührung zählt
    CHECK(!segments_intersect(a, b, {5, 1, 0}, {5, 3, 0}));
    CHECK(!segments_intersect(a, b, {11, 0, 0}, {12, 0, 0}));
}

TEST("nav: Portalpunkt um den Radius gekürzt, letztes Portal mit Zielstrecke (0x4885b0, 0x488a30)") {
    const Net n = three_squares();
    NavMesh m = build(n.file);
    REQUIRE(m.regions().size() == 3);
    const NodeIndex a = m.find_id(100), b = m.find_id(101), c = m.find_id(102);
    // Portal A-B bei x = 10, y 0..10; gekürzt um 1: y 1..9.
    std::optional<vec3> p = portal_point(m, a, b, {5, 2, 3}, 1.0f);
    REQUIRE(p.has_value());
    CHECK_NEAR(p->x, 10.0, 1e-5);
    CHECK_NEAR(p->y, 2.0, 1e-5);
    CHECK_EQ(p->z, 0.0f);  // Kantenenden mit z = 0 wie im Original
    p = portal_point(m, a, b, {5, -3, 0}, 1.0f);
    REQUIRE(p.has_value());
    CHECK_NEAR(p->y, 1.0, 1e-5);
    p = portal_point(m, a, b, {5, 30, 0}, 1.0f);
    REQUIRE(p.has_value());
    CHECK_NEAR(p->y, 9.0, 1e-5);
    // Von B aus zu A dasselbe Portal.
    p = portal_point(m, b, a, {15, 5, 0}, 0.0f);
    REQUIRE(p.has_value());
    CHECK_NEAR(p->x, 10.0, 1e-5);
    CHECK_NEAR(p->y, 5.0, 1e-5);
    // Zu schmal (Länge 10 < 2 * 6) und kein Nachbar.
    CHECK(!portal_point(m, a, b, {5, 5, 0}, 6.0f).has_value());
    CHECK(!portal_point(m, a, c, {5, 5, 0}, 0.0f).has_value());
    // 0x488a30: Strecke zum Ziel kreuzt das gekürzte Portal -> Ziel selbst.
    p = portal_point_toward(m, a, b, {5, 5, 0}, {15, 6, 2}, 1.0f);
    REQUIRE(p.has_value());
    CHECK_EQ(*p, (vec3{15, 6, 2}));
    // Kreuzt außerhalb der Kürzung: nächster Punkt.
    p = portal_point_toward(m, a, b, {5, 5, 0}, {15, 15, 0}, 1.0f);
    REQUIRE(p.has_value());
    CHECK_NEAR(p->x, 10.0, 1e-5);
    CHECK_NEAR(p->y, 5.0, 1e-5);
    // Gesperrtes Portal zählt nicht.
    m.set_link_blocked(m.link_between(a, b), true);
    CHECK(!portal_point(m, a, b, {5, 5, 0}, 1.0f).has_value());
}

TEST("nav: trace_segment folgt offenen Portalen und hält an Wänden") {
    const Net n = three_squares();
    NavMesh m = build(n.file);
    const NodeIndex a = m.find_id(100), b = m.find_id(101), c = m.find_id(102);
    auto end = trace_segment(m, {5, 5, 0}, {15, 5, 0});
    REQUIRE(end.has_value());
    CHECK_EQ(m.region(*end).node, b);
    end = trace_segment(m, {5, 4, 0}, {15, 15, 0});  // durch B nach C (kreuzt y = 10 bei x 13,6)
    REQUIRE(end.has_value());
    CHECK_EQ(m.region(*end).node, c);
    CHECK(!trace_segment(m, {2, 4, 0}, {15, 15, 0}).has_value());  // trifft die Wand oben an A
    CHECK(!trace_segment(m, {5, 5, 0}, {25, 5, 0}).has_value());   // aus B hinaus
    CHECK(!trace_segment(m, {-5, 5, 0}, {5, 5, 0}).has_value());   // Start außerhalb
    end = trace_segment(m, {2, 2, 0}, {8, 8, 0});
    REQUIRE(end.has_value());
    CHECK_EQ(m.region(*end).node, a);
    m.set_link_blocked(m.link_between(a, b), true);
    CHECK(!trace_segment(m, {5, 5, 0}, {15, 5, 0}).has_value());
    const LineOfSight los = mesh_line_of_sight(m);
    CHECK(!los({5, 5, 0}, {15, 5, 0}).has_value());
    CHECK_EQ(*los({15, 5, 0}, {15, 15, 0}), c);
}

TEST("nav: follow_route Portal für Portal, Weiterschalten, Ankunft (0x49d030)") {
    const Net n = three_squares();
    const NavMesh m = build(n.file);
    const NodeIndex a = m.find_id(100), b = m.find_id(101), c = m.find_id(102);
    PathQuery q;
    q.start = a;
    q.goal = c;
    q.from = vec3{2, 2, 0};
    q.to = vec3{15, 15, 0};
    const PathResult r = find_path(m, q);
    REQUIRE(r.found);
    Route route;
    route.nodes = r.nodes;
    route.target = {15, 15, 0};
    CHECK_EQ(route.nodes, (std::vector<NodeIndex>{a, b, c}));
    CHECK_EQ(route.index_of(b), 1u);
    CHECK_EQ(route.index_of(9999), kNoIndex);
    FollowParams p;
    p.radius = 1.0f;
    p.advance_radius = 0.1f;
    p.arrive_radius = 0.9f;
    FollowStep s = follow_route(m, route, 0, {2, 2, 0}, p);
    CHECK(s.steer == Steer::Toward);
    CHECK_EQ(s.index, 0u);
    CHECK_NEAR(s.point.x, 10.0, 1e-5);
    CHECK_NEAR(s.point.y, 2.0, 1e-5);
    // Am Portalpunkt (näher als 0,1): weiter zum letzten Portal; die Strecke zum Ziel kreuzt es, also das Ziel.
    s = follow_route(m, route, 0, {9.95f, 2, 0}, p);
    CHECK(s.steer == Steer::Toward);
    CHECK_EQ(s.index, 1u);
    CHECK_EQ(s.point, route.target);
    s = follow_route(m, route, 2, {15, 13, 0}, p);
    CHECK(s.steer == Steer::Arrive);
    s = follow_route(m, route, 2, {15, 14.5f, 0}, p);
    CHECK(s.steer == Steer::Arrived);
    // Vorausschau mit Sichtlinie: von (2,4) ist C nicht frei, das nächste Portal wird angesteuert.
    p.ahead = 2;
    const LineOfSight los = mesh_line_of_sight(m);
    s = follow_route(m, route, 0, {2, 4, 0}, p, los);
    CHECK(s.steer == Steer::Toward);
    CHECK_NEAR(s.point.x, 10.0, 1e-5);
    CHECK_NEAR(s.point.y, 4.0, 1e-5);
    // Aus B ist das Ziel frei und liegt in der nächsten Region: direkt hin.
    s = follow_route(m, route, 1, {12, 4, 0}, p, los);
    CHECK(s.steer == Steer::Toward);
    CHECK_EQ(s.point, route.target);
    // Direktprüfung (check_direct) aus C: Routenende.
    p.check_direct = true;
    s = follow_route(m, route, 2, {15, 12, 0}, p, los);
    CHECK(s.steer == Steer::Arrive);
}

TEST("nav: Wegsuche auf allen Netzen der Installation gegen eigene Breitensuche und Dijkstra") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    int nets = 0;
    long searches = 0, found = 0, not_shortest = 0;
    double worst = 1.0;
    for (const std::string& mission : fs.list("missions")) {
        if (!fs.exists("missions/" + mission + "/bstarnetwork.txt")) continue;
        Diagnostics diag;
        auto file = load_nav_file(fs, mission, &diag);
        REQUIRE(file.ok());
        auto built = NavMesh::build(*file, &diag);
        REQUIRE(built.ok());
        const NavMesh m = built.take();
        ++nets;
        std::vector<NodeIndex> seeds;
        m.for_each_of_type(kTypeRegion, [&](NodeIndex n) {
            seeds.push_back(n);
            return true;
        });
        if (seeds.size() < 2) {
            std::printf("             %-8s %4zu Regionen, keine Paare\n", mission.c_str(), seeds.size());
            continue;
        }
        // Kleine Netze: alle Paare (rohe Gewalt), sonst 150 Paare per MsvcRand mit fester Saat.
        std::vector<std::pair<NodeIndex, NodeIndex>> pairs;
        if (seeds.size() <= 40) {
            for (const NodeIndex x : seeds)
                for (const NodeIndex y : seeds) pairs.emplace_back(x, y);
        } else {
            MsvcRand rnd(static_cast<uint32_t>(nets));
            for (int i = 0; i < 150; ++i) {
                const NodeIndex x = seeds[static_cast<size_t>(rnd.next()) % seeds.size()];
                const NodeIndex y = seeds[static_cast<size_t>(rnd.next()) % seeds.size()];
                pairs.emplace_back(x, y);
            }
        }
        PathSearch search;  // Marken über viele Läufe wie im Original
        int net_found = 0, net_total = 0;
        for (const auto& [x, y] : pairs) {
            for (int variant = 0; variant < 3; ++variant) {
                PathQuery q;
                q.start = x;
                q.goal = y;
                q.max_cost_class = variant == 1 ? 7u : kDefaultMaxCostClass;
                q.min_width = variant == 2 ? 1.1f : 0.0f;  // SIZE der Soldaten
                const PathResult r = search.find(m, q);
                ++searches;
                ++net_total;
                CHECK_EQ(r.found, reachable(m, q));
                if (!r.found) continue;
                ++found;
                ++net_found;
                CHECK(valid_path(m, q, r.nodes));
                const double cost = path_cost(m, r.nodes, q);
                const double best = shortest_cost(m, q);
                CHECK(cost + 1e-3 >= best);
                if (cost > best + 1e-3) {
                    ++not_shortest;
                    if (best > 0.0) worst = std::max(worst, cost / best);
                }
                // Gleiches Ergebnis wie mit frischem Zustand.
                if (net_total % 37 == 0) CHECK_EQ(find_path(m, q).nodes, r.nodes);
            }
        }
        std::printf("             %-8s %4zu Regionen, %4d von %4d Suchen mit Weg\n", mission.c_str(), seeds.size(),
                    net_found, net_total);
    }
    CHECK_EQ(nets, 25);
    std::printf("             %ld Suchen, %ld mit Weg, davon %ld nicht kürzest (höchstens %.3f-fach)\n", searches,
                found, not_shortest, worst);
}

#include "test.h"

#include "core/files.h"
#include "nav/nav_mesh.h"
#include "nav_test_net.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <utility>

using namespace restta;
using namespace restta::nav;

namespace {

constexpr uint32_t kCorner = 0x10000u;  // Typ 1
constexpr uint32_t kSeed = 0x0u;        // Typ 0
constexpr uint32_t kBall = 0x20000u;    // Typ 2
constexpr bool kBlock = true;           // set_link_blocked: sperren
constexpr bool kOpen = false;           // set_link_blocked: öffnen
constexpr bool kFlagOn = true;          // set_node_flag31
constexpr bool kFlagOff = false;

// Handnetz mit Radius 0.75 je Knoten.
struct Net : test_net::NetBuilder {
    Net() : NetBuilder(0.75f) {}
};

NavMesh build_ok(const NavFile& f, Diagnostics& diag) {
    auto r = NavMesh::build(f, &diag);
    REQUIRE(r.ok());
    return r.take();
}

std::string dump(const Diagnostics& diag) {
    std::string s;
    for (const Diagnostic& d : diag) s += "\n  " + std::to_string(d.line) + " " + d.code + " " + d.text;
    return s;
}

int count_code(const Diagnostics& diag, const std::string& code) {
    int n = 0;
    for (const Diagnostic& d : diag) n += d.code == code ? 1 : 0;
    return n;
}

std::vector<int32_t> corner_ids(const NavMesh& m, RegionIndex r) {
    std::vector<int32_t> ids;
    for (const NodeIndex c : m.region(r).corners) ids.push_back(m.node(c).id);
    return ids;
}

std::pair<int32_t, int32_t> pair_key(int32_t a, int32_t b) {
    return a < b ? std::pair(a, b) : std::pair(b, a);
}

std::set<int32_t> corner_set(const NavMesh& m, RegionIndex r) {
    const std::vector<int32_t> ids = corner_ids(m, r);
    return std::set<int32_t>(ids.begin(), ids.end());
}

// Doppelte Fläche (Schuhbandformel); negativ heißt im Uhrzeigersinn (x nach rechts, y nach oben).
double signed_area2(const NavMesh& m, RegionIndex r) {
    const auto& c = m.region(r).corners;
    double a = 0;
    for (size_t i = 0; i < c.size(); ++i) {
        const vec3 p = m.node(c[i]).pos;
        const vec3 q = m.node(c[(i + 1) % c.size()]).pos;
        a += static_cast<double>(p.x) * q.y - static_cast<double>(q.x) * p.y;
    }
    return a;
}

// Zwei Quadrate nebeneinander: A (0..10) und B (10..20), gemeinsame Kante 2-3; Saatknoten 100 (A) und 101 (B).
Net two_squares() {
    Net n;
    n.node(100, kSeed, {5, 5});
    n.node(101, kSeed, {15, 5});
    n.node(1, kCorner, {0, 0});
    n.node(2, kCorner, {10, 0});
    n.node(3, kCorner, {10, 10});
    n.node(4, kCorner, {0, 10});
    n.node(5, kCorner, {20, 0});
    n.node(6, kCorner, {20, 10});
    n.ring({1, 2, 3, 4});
    n.link(2, 5);
    n.link(5, 6);
    n.link(6, 3);
    n.link(100, 101, {0, 10.0f, 2});
    return n;
}

}  // namespace

TEST("nav: Netz ohne Knoten ist ein Fehler") {
    CHECK(!NavMesh::build(NavFile{}).ok());
}

TEST("nav: Quadrat ergibt eine Region im Uhrzeigersinn") {
    Net n;
    n.node(10, kSeed, {5, 5});
    n.node(1, kCorner, {0, 0});
    n.node(2, kCorner, {10, 0});
    n.node(3, kCorner, {10, 10});
    n.node(4, kCorner, {0, 10});
    n.ring({1, 2, 3, 4});
    Diagnostics diag;
    const NavMesh m = build_ok(n.file, diag);
    CHECK(diag.empty());
    REQUIRE(m.regions().size() == 1);
    const NavRegion& r = m.region(0);
    CHECK_EQ(m.node(r.node).id, 10);
    CHECK_EQ(m.node(r.node).region, 0u);
    CHECK_EQ(r.corners.size(), 4u);
    CHECK(signed_area2(m, 0) < 0);
    CHECK_EQ(corner_set(m, 0), (std::set<int32_t>{1, 2, 3, 4}));
    CHECK_EQ(r.z_min, 0.0f);
    CHECK_EQ(r.z_max, 0.0f);
    CHECK_EQ(r.min.x, 0.0f);
    CHECK_EQ(r.max.y, 10.0f);
    CHECK_NEAR(r.bounds.center.x, 5.0, 1e-6);
    CHECK_NEAR(r.bounds.radius, std::sqrt(50.0), 1e-5);
    for (const RegionEdge& e : r.edges) CHECK(!e.portal());
    CHECK_EQ(m.region_at({5, 5, 0}), std::optional<RegionIndex>(0));
    CHECK_EQ(m.region_at({0.5f, 9.5f, 0}), std::optional<RegionIndex>(0));
    CHECK(!m.region_at({15, 5, 0}).has_value());
    CHECK(!m.region_at({5, 5, 50}).has_value());  // außerhalb der Kugel
    CHECK_EQ(m.report().regions, 1);
    CHECK_EQ(m.report().region_errors, 0);
}

TEST("nav: Portal zwischen zwei Regionen, Eckkante bekommt Bit 0x100") {
    const Net n = two_squares();
    Diagnostics diag;
    const NavMesh m = build_ok(n.file, diag);
    CHECK(diag.empty());
    REQUIRE(m.regions().size() == 2);
    const NodeIndex a = m.find_id(100);
    const NodeIndex b = m.find_id(101);
    const RegionIndex ra = m.node(a).region;
    const RegionIndex rb = m.node(b).region;
    const bool both_in_region = ra != kNoIndex && rb != kNoIndex;
    REQUIRE(both_in_region);
    CHECK_EQ(corner_set(m, ra), (std::set<int32_t>{1, 2, 3, 4}));
    CHECK_EQ(corner_set(m, rb), (std::set<int32_t>{2, 5, 6, 3}));
    const LinkIndex ab = m.link_between(a, b);
    REQUIRE(ab != kNoIndex);
    // Je Region genau eine Portalkante, und zwar zwischen den Ecken 2 und 3.
    for (const RegionIndex r : {ra, rb}) {
        int portals = 0;
        const NavRegion& reg = m.region(r);
        for (size_t i = 0; i < reg.edges.size(); ++i) {
            if (!reg.edges[i].portal()) continue;
            ++portals;
            CHECK_EQ(reg.edges[i].link, ab);
            CHECK_EQ(reg.edges[i].neighbor, r == ra ? b : a);
            const int32_t from = m.node(reg.corners[(i + reg.corners.size() - 1) % reg.corners.size()]).id;
            const int32_t to = m.node(reg.corners[i]).id;
            CHECK_EQ(std::set<int32_t>({from, to}), (std::set<int32_t>{2, 3}));
        }
        CHECK_EQ(portals, 1);
    }
    const LinkIndex c23 = m.link_between(m.find_id(2), m.find_id(3));
    REQUIRE(c23 != kNoIndex);
    CHECK(m.link(c23).portal());
    CHECK(!m.link(m.link_between(m.find_id(1), m.find_id(2))).portal());
    CHECK_EQ(m.report().portal_links, 1);
    CHECK_EQ(m.report().portal_edges, 2);
    CHECK_EQ(m.report().portal_errors, 0);
    // Kante a-b: Gewicht und Klasse der Datei.
    CHECK_EQ(m.link(ab).weight_ab, 10.0f);
    CHECK_EQ(m.link(ab).cost_class, 2);
    CHECK_EQ(m.region_at({5, 5, 0}), std::optional<RegionIndex>(ra));
    CHECK_EQ(m.region_at({15, 5, 0}), std::optional<RegionIndex>(rb));
    CHECK(!m.region_at({25, 5, 0}).has_value());
}

TEST("nav: zwei gemeinsame Ringkanten ergeben die Fehlerzeile GEx (0x48a240)") {
    // Wie two_squares, die gemeinsame Kante ist aber am Eckpunkt 7 geteilt: A und B teilen 2-7 und 7-3.
    Net n;
    n.node(100, kSeed, {5, 3});
    n.node(101, kSeed, {15, 3});
    n.node(1, kCorner, {0, 0});
    n.node(2, kCorner, {10, 0});
    n.node(3, kCorner, {10, 10});
    n.node(4, kCorner, {0, 10});
    n.node(5, kCorner, {20, 0});
    n.node(6, kCorner, {20, 10});
    n.node(7, kCorner, {10, 5});
    n.ring({1, 2, 7, 3, 4});
    n.link(2, 5);
    n.link(5, 6);
    n.link(6, 3);
    n.link(100, 101);
    Diagnostics diag;
    const NavMesh m = build_ok(n.file, diag);
    REQUIRE(m.regions().size() == 2);
    CHECK_EQ(corner_set(m, m.node(m.find_id(101)).region), (std::set<int32_t>{2, 7, 3, 6, 5}));
    CHECK_EQ(m.report().portal_errors, 1);
    CHECK_EQ(m.report().portal_links, 2);
    CHECK_EQ(m.report().portal_edges, 4);
    REQUIRE(diag.size() == 1);
    CHECK_EQ(diag[0].code, std::string("nav.portal"));
    CHECK_EQ(diag[0].text, std::string("GEx2:N64,L(     5,     3,     0)"));
    CHECK_EQ(diag[0].line, 1);
    CHECK(m.link(m.link_between(m.find_id(2), m.find_id(7))).portal());
    CHECK(m.link(m.link_between(m.find_id(7), m.find_id(3))).portal());
}

TEST("nav: Kante sperren und öffnen (0x488240)") {
    const Net n = two_squares();
    Diagnostics diag;
    NavMesh m = build_ok(n.file, diag);
    const LinkIndex ab = m.link_between(m.find_id(100), m.find_id(101));
    REQUIRE(ab != kNoIndex);
    CHECK(!m.link(ab).blocked());
    CHECK(m.set_link_blocked(ab, kBlock));
    CHECK(m.link(ab).blocked());
    CHECK(!m.set_link_blocked(ab, kBlock));  // schon gesperrt: keine Änderung
    // Die Portalkanten beider Regionen sehen die Sperre über ihre Kante.
    for (const NavRegion& r : m.regions()) {
        for (const RegionEdge& e : r.edges) {
            if (e.portal()) CHECK(m.link(e.link).blocked());
        }
    }
    CHECK(m.set_link_blocked(ab, kOpen));
    CHECK(!m.link(ab).blocked());
    CHECK(!m.set_link_blocked(ab, kOpen));
    CHECK_EQ(m.set_link_class(ab, 5), 2);
    CHECK_EQ(m.link(ab).cost_class, 5);
    // Gesperrt aus der Datei (Feld 3 = 4) und Bit 256 der Datei fällt beim Laden weg.
    Net g = two_squares();
    for (FileLink& l : g.get(100).links) l.flags = 4 | 256;
    const NavMesh m2 = build_ok(g.file, diag);
    const LinkIndex ab2 = m2.link_between(m2.find_id(100), m2.find_id(101));
    CHECK_EQ(m2.link(ab2).flags, kLinkBlocked);
}

TEST("nav: Bindung wählt die Startkante vor der nächsten Kante") {
    Net n = two_squares();
    // Saatknoten 100 liegt in A, die Bindung nennt aber die Kante 5-6 (Rand von B).
    n.get(100).binding = (5u << 16) | 6u;
    Diagnostics diag;
    const NavMesh m = build_ok(n.file, diag);
    const RegionIndex ra = m.node(m.find_id(100)).region;
    REQUIRE(ra != kNoIndex);
    CHECK_EQ(corner_set(m, ra), (std::set<int32_t>{2, 3, 5, 6}));
    CHECK_EQ(corner_ids(m, ra).front(), 6);  // Kreuzprodukt positiv: Ring beginnt beim zweiten Ende
    // Umgekehrte Schreibweise der Bindung trifft dieselbe Kante (0x48a7e0).
    n.get(100).binding = (6u << 16) | 5u;
    const NavMesh m2 = build_ok(n.file, diag);
    CHECK_EQ(corner_ids(m2, m2.node(m2.find_id(100)).region).front(), 6);
}

TEST("nav: offener Zug ist eine Fehlerzeile im Format des Originals") {
    Net n;
    n.node(10, kSeed, {5, 5});
    n.node(1, kCorner, {0, 0});
    n.node(2, kCorner, {10, 0});
    n.node(3, kCorner, {10, 10});
    n.link(1, 2);
    n.link(2, 3);
    Diagnostics diag;
    const NavMesh m = build_ok(n.file, diag);
    CHECK(m.regions().empty());
    CHECK_EQ(m.node(m.find_id(10)).region, kNoIndex);
    CHECK_EQ(m.report().region_errors, 1);
    REQUIRE(diag.size() == 1);
    CHECK_EQ(diag[0].code, std::string("nav.region"));
    CHECK_EQ(diag[0].text, std::string("Na,L(     5,     5,     0)"));
    CHECK_EQ(diag[0].line, 1);
    CHECK(!m.region_at({5, 5, 0}).has_value());
}

namespace {

// Kreisring mit corners Ecken um einen Saatknoten; 39 ergibt eine Region, 40 eine Fehlerzeile.
void check_ring(int corners) {
    Net n;
    n.node(1000, kSeed, {0.3f, 0.2f});
    const std::vector<int32_t> ids;
    for (int k = 0; k < corners; ++k) {
        const double a = 2.0 * 3.14159265358979 * k / corners;
        n.node(k + 1, kCorner, {static_cast<float>(50 * std::cos(a)), static_cast<float>(50 * std::sin(a))});
    }
    for (int k = 0; k < corners; ++k) n.link(k + 1, (k + 1) % corners + 1, {256});
    Diagnostics diag;
    const NavMesh m = build_ok(n.file, diag);
    if (corners == 39) {
        REQUIRE(m.regions().size() == 1);
        CHECK_EQ(m.region(0).corners.size(), 39u);
        CHECK(diag.empty());
    } else {
        CHECK(m.regions().empty());
        CHECK_EQ(count_code(diag, "nav.region"), 1);
    }
}

}  // namespace

TEST("nav: Ring mit 39 Ecken gilt, mit 40 nicht (0x48a240)") {
    for (const int corners : {39, 40}) check_ring(corners);
}

TEST("nav: übereinanderliegende Regionen, region_at wählt nach der Höhe (0x489350)") {
    Net n;
    n.node(100, kSeed, {50, 50, 0});
    n.node(101, kSeed, {50, 50, 10});
    n.node(1, kCorner, {0, 0, 0});
    n.node(2, kCorner, {100, 0, 0});
    n.node(3, kCorner, {100, 100, 0});
    n.node(4, kCorner, {0, 100, 0});
    n.node(11, kCorner, {0, 0, 10});
    n.node(12, kCorner, {100, 0, 10});
    n.node(13, kCorner, {100, 100, 10});
    n.node(14, kCorner, {0, 100, 10});
    n.ring({1, 2, 3, 4});
    n.ring({11, 12, 13, 14});
    Diagnostics diag;
    const NavMesh m = build_ok(n.file, diag);
    CHECK(diag.empty());
    REQUIRE(m.regions().size() == 2);
    const RegionIndex lo = m.node(m.find_id(100)).region;
    const RegionIndex hi = m.node(m.find_id(101)).region;
    CHECK_EQ(corner_set(m, hi), (std::set<int32_t>{11, 12, 13, 14}));
    CHECK_EQ(m.region_z_distance(lo, 6.0f), 6.0f);
    CHECK_EQ(m.region_z_distance(hi, 6.0f), 4.0f);
    CHECK_EQ(m.region_z_distance(hi, 12.0f), 2.0f);
    CHECK_EQ(m.region_at({50, 50, 4}), std::optional<RegionIndex>(lo));
    CHECK_EQ(m.region_at({50, 50, 6}), std::optional<RegionIndex>(hi));
    CHECK_EQ(m.region_at({50, 50, -3}), std::optional<RegionIndex>(lo));
}

TEST("nav: ORIGINAL z_min beginnt bei 1000, z_max bei -1000") {
    Net n;
    n.node(10, kSeed, {7, 3, 2000});
    n.node(1, kCorner, {0, 0, 2000});
    n.node(2, kCorner, {10, 0, 2000});
    n.node(3, kCorner, {10, 10, 2000});
    n.ring({1, 2, 3});
    Diagnostics diag;
    const NavMesh m = build_ok(n.file, diag);
    REQUIRE(m.regions().size() == 1);
    CHECK_EQ(m.region(0).z_max, 2000.0f);
    CHECK_EQ(m.region(0).z_min, 1000.0f);
    CHECK_EQ(m.region_z_distance(0, 1500.0f), 0.0f);
}

TEST("nav: ORIGINAL beide Richtungen bekommen das Gewicht der ersten L-Zeile") {
    Net n;
    n.node(1, kBall, {0, 0});
    n.node(2, kBall, {10, 0});
    n.get(1).links.push_back(FileLink{1, 2, 0, 3.0f, 1});
    n.get(2).links.push_back(FileLink{2, 1, 0, 5.0f, 4});
    Diagnostics diag;
    const NavMesh m = build_ok(n.file, diag);
    REQUIRE(m.links().size() == 1);
    const NavLink& l = m.link(0);
    CHECK_EQ(m.node(l.a).id, 1);
    CHECK_EQ(l.weight_ab, 3.0f);
    CHECK_EQ(l.weight_ba, 3.0f);
    CHECK_EQ(l.cost_class, 1);
    CHECK_EQ(l.weight_from(l.b), 3.0f);
    // Mit Bit 0 (Gewicht b->a fehlt) trägt die Gegenzeile ihr Gewicht nach (edge_fix_flags in 0x48bc80).
    n.get(1).links[0].flags = 1;
    const NavMesh m2 = build_ok(n.file, diag);
    CHECK_EQ(m2.link(0).weight_ab, 3.0f);
    CHECK_EQ(m2.link(0).weight_ba, 5.0f);
    CHECK_EQ(m2.link(0).flags, 0u);
}

TEST("nav: Platzhalter, doppelte Knoten und Reihenfolge der Knotenliste (0x48bc80)") {
    Net n;
    n.node(1, kBall, {1, 1});
    n.node(3, kBall, {3, 3});
    n.get(1).links.push_back(FileLink{1, 2, 0, 1.0f, 1});  // 2 erst später: Platzhalter, dann überschrieben
    n.node(2, kBall, {2, 2});
    n.get(2).links.push_back(FileLink{2, 1, 0, 1.0f, 1});
    n.get(3).links.push_back(FileLink{3, 9, 0, 1.0f, 1});  // 9 nie: Platzhalter bleibt
    n.node(1, kCorner, {7, 7});                            // doppelte Kennung: erster gewinnt, Kanten kommen dazu
    n.get(3).links.push_back(FileLink{3, 1, 0, 1.0f, 1});
    Diagnostics diag;
    const NavMesh m = build_ok(n.file, diag);
    // Reihenfolge: 1, 2 (als Ziel von 1), 3, 9 (als Ziel von 3).
    REQUIRE(m.nodes().size() == 4);
    CHECK_EQ(m.node(0).id, 1);
    CHECK_EQ(m.node(1).id, 2);
    CHECK_EQ(m.node(2).id, 3);
    CHECK_EQ(m.node(3).id, 9);
    CHECK_EQ(m.node(1).pos.x, 2.0f);
    CHECK_EQ(m.node(1).flags, kBall);
    CHECK_EQ(m.node(0).type(), kTypeSphere);
    CHECK_EQ(m.node(3).flags, kNodePlaceholder);
    CHECK_EQ(m.report().placeholders, 1);
    CHECK_EQ(count_code(diag, "nav.placeholder"), 1);
    // Platzhalter hat Typ 0 und ist damit Saatknoten ohne Ring (wie im Original).
    CHECK_EQ(m.report().region_seeds, 1);
    CHECK_EQ(count_code(diag, "nav.region"), 1);
    CHECK(m.link_between(0, 2) != kNoIndex);
    CHECK_EQ(m.links().size(), 3u);
    // Typ-2-Knoten im Kugelbaum.
    CHECK_EQ(m.sphere_nodes().size(), 3u);
    CHECK_EQ(m.sphere_tree().leaf_count(), 3u);
}

TEST("nav: Notizsuche, Bit 31, Typen") {
    Net n;
    n.node(1, kBall, {0, 0});
    n.node(2, 0x090000u, {1, 0});
    n.node(3, 0x090000u, {2, 0});
    n.node(4, kCorner, {3, 0});
    n.get(2).note = "RZone";
    n.get(3).note = "rzone";
    n.get(4).note = "SS1";
    Diagnostics diag;
    NavMesh m = build_ok(n.file, diag);
    CHECK_EQ(m.find_by_note("RZONE"), 1u);
    CHECK_EQ(m.find_by_note("RZon"), kNoIndex);
    std::vector<NodeIndex> all;
    m.for_each_by_note("rZone", [&](NodeIndex i) {
        all.push_back(i);
        return true;
    });
    CHECK_EQ(all.size(), 2u);
    std::vector<NodeIndex> pre;
    m.for_each_by_note_prefix("rz", 2, [&](NodeIndex i) {
        pre.push_back(i);
        return true;
    });
    CHECK_EQ(pre.size(), 2u);
    pre.clear();
    m.for_each_by_note_prefix("SS", 2, [&](NodeIndex i) {
        pre.push_back(i);
        return true;
    });
    CHECK_EQ(pre, std::vector<NodeIndex>{3});
    pre.clear();
    m.for_each_by_note_prefix("SS1X", 10, [&](NodeIndex i) {  // länger als die Notiz: muss ganz passen
        pre.push_back(i);
        return true;
    });
    CHECK(pre.empty());
    int bugholes = 0;
    m.for_each_of_type(kTypeBughole, [&](NodeIndex) {
        ++bugholes;
        return true;
    });
    CHECK_EQ(bugholes, 2);
    m.set_node_flag31(1, kFlagOn);
    CHECK_EQ(m.node(1).flags, 0x80090000u);
    m.set_node_flag31(1, kFlagOff);
    CHECK_EQ(m.node(1).flags, 0x00090000u);
}

TEST("nav: dynamische Netzobjekte (0x489930)") {
    Net n;
    n.node(5, kBall, {0, 0});
    n.node(17, kBall, {100, 0});
    Diagnostics diag;
    NavMesh m = build_ok(n.file, diag);
    // ORIGINAL: Notiz auf 7 Zeichen gekürzt (strncpy 7).
    const NodeIndex a = m.add_dynamic_object({10, 0, 0}, 2.0f, "BUGHOLE_1");
    const NodeIndex b = m.add_dynamic_object({20, 0, 0}, 2.0f, "BUG");
    CHECK_EQ(m.node(a).note, std::string("BUGHOLE"));
    CHECK_EQ(m.node(a).id, 18);
    CHECK_EQ(m.node(b).id, 19);
    CHECK_EQ(m.node(a).type(), kTypeSphere);
    CHECK(m.node(a).dynamic);
    CHECK_EQ(m.find_by_note("bug"), b);
    CHECK_EQ(m.dynamic_nodes().size(), 2u);
    CHECK_EQ(m.dynamic_tree().leaf_count(), 2u);
    // Strahl entlang x: erst a (Eintritt bei 8), dann b.
    auto hit = m.raycast_dynamic({0, 0, 0}, {1, 0, 0}, 1000.0f);
    REQUIRE(hit.has_value());
    CHECK_EQ(hit->node, a);
    CHECK_NEAR(hit->t, 8.0, 1e-4);
    CHECK_NEAR(hit->point.x, 8.0, 1e-4);
    CHECK(!m.raycast_dynamic({0, 0, 0}, {1, 0, 0}, 5.0f).has_value());  // zu kurz
    CHECK(!m.raycast_dynamic({0, 0, 0}, {-1, 0, 0}, 1000.0f).has_value());
    CHECK(!m.raycast_dynamic({10, 0, 0}, {0, 1, 0}, 1000.0f).has_value());  // Start in der Kugel zählt nicht
    CHECK(m.remove_dynamic_object(a));
    CHECK(!m.remove_dynamic_object(a));
    CHECK(!m.remove_dynamic_object(0));  // Knoten der Datei
    hit = m.raycast_dynamic({0, 0, 0}, {1, 0, 0}, 1000.0f);
    REQUIRE(hit.has_value());
    CHECK_EQ(hit->node, b);
    CHECK_EQ(m.find_by_note("BUGHOLE"), kNoIndex);
    CHECK_EQ(m.dynamic_nodes().size(), 1u);
    // Statische Kugeln bleiben im eigenen Baum.
    CHECK_EQ(m.sphere_tree().leaf_count(), 2u);
}

TEST("nav: F-Zeilen über NavWorld binden") {
    struct World : NavWorld {
        uint32_t find_object(std::string_view name) const override { return name == "Bridge" ? 7u : kNoObject; }
    };
    const World world{};
    Net n;
    n.node(1, kBall, {0, 0});
    n.get(1).objects = {"Bridge", "Fehlt", "Bridge"};
    Diagnostics diag;
    NavMesh m = build_ok(n.file, diag);
    CHECK_EQ(m.node(0).objects.size(), 3u);
    m.link_objects(world, &diag);
    CHECK_EQ(m.node(0).object_handles, std::vector<uint32_t>{7});
    CHECK_EQ(count_code(diag, "nav.object"), 1);
}

namespace {

// Summen über alle Netze der Installation.
struct MeshStats {
    int nets = 0;
    long seeds = 0, regions = 0, region_errors = 0, portal_errors = 0, conflicts = 0, placeholders = 0;
    long own = 0, not_own = 0, multi_2d = 0, max_corners = 0;
    long file_portal_pairs = 0, mesh_portal_links = 0, weight_asym = 0, z_ties = 0;
    std::vector<std::string> mismatches;
};

void count_report(const std::string& mission, const NavMesh& m, const Diagnostics& diag, MeshStats& s) {
    const NavBuildReport& rep = m.report();
    s.seeds += rep.region_seeds;
    s.regions += rep.regions;
    s.region_errors += rep.region_errors;
    s.portal_errors += rep.portal_errors;
    s.conflicts += rep.portal_conflicts;
    s.placeholders += rep.placeholders;
    CHECK_EQ(static_cast<int>(diag.size()),
             rep.region_errors + rep.portal_errors + rep.portal_conflicts + rep.placeholders);
    if (rep.region_errors || rep.portal_errors || rep.portal_conflicts || rep.placeholders) {
        std::printf("  %s: %d Saatknoten, %d Regionen, %d Fehlerzeilen N, %d GEx, %d Konflikte, %d Platzhalter%s\n",
                    mission.c_str(), rep.region_seeds, rep.regions, rep.region_errors, rep.portal_errors,
                    rep.portal_conflicts, rep.placeholders, dump(diag).substr(0, 400).c_str());
    }
    for (const NavRegion& r : m.regions())
        s.max_corners = std::max<long>(s.max_corners, static_cast<long>(r.corners.size()));
}

// Ein Typ-0-Knoten: eigene Region unter seinem Ort, und in wie vielen Ringen er in x/y liegt.
void check_region_node(const std::string& mission, const NavMesh& m, const NavNode& n, MeshStats& s) {
    const auto at = m.region_at(n.pos);
    if (n.region != kNoIndex && at && *at == n.region) {
        ++s.own;
    } else {
        ++s.not_own;
        if (s.not_own <= 10) {
            std::printf("  %s: Knoten %d (%.1f,%.1f,%.1f) region_at %d, eigene %d\n", mission.c_str(), n.id,
                        static_cast<double>(n.pos.x), static_cast<double>(n.pos.y), static_cast<double>(n.pos.z),
                        at ? static_cast<int>(*at) : -1, n.region == kNoIndex ? -1 : static_cast<int>(n.region));
        }
    }
    // In x/y in mehreren Ringen (Ebenen übereinander) und davon gleicher Höhenabstand wie die eigene
    // Region (dann hinge region_at von der Reihenfolge der Sortierung ab, siehe ABWEICHUNG in region_at).
    int containing = 0;
    bool tie = false;
    for (RegionIndex r = 0; r < m.regions().size(); ++r) {
        if (!m.region_contains(r, n.pos)) continue;
        ++containing;
        if (r != n.region && n.region != kNoIndex &&
            m.region_z_distance(r, n.pos.z) == m.region_z_distance(n.region, n.pos.z))
            tie = true;
    }
    if (containing > 1) ++s.multi_2d;
    if (tie) ++s.z_ties;
}

// Kanten mit Bit 256 in der Datei; zählt dabei Gewichte, die je Richtung verschieden sind.
std::set<std::pair<int32_t, int32_t>> file_portals(const NavFile& file, MeshStats& s) {
    std::set<std::pair<int32_t, int32_t>> file_portal;
    std::map<std::pair<int32_t, int32_t>, float> weight;
    for (const FileNode& fn : file.nodes) {
        for (const FileLink& l : fn.links) {
            const auto key = pair_key(l.from, l.to);
            if (l.flags & 256) file_portal.insert(key);
            const auto [it, fresh] = weight.emplace(key, l.weight);
            if (!fresh && it->second != l.weight) ++s.weight_asym;
        }
    }
    return file_portal;
}

// Bit 256 der Datei gegen kLinkPortal (0x488420 setzt es beim Bau neu, der Lader löscht es mit & 7).
void compare_portals(const std::string& mission, const NavFile& file, const NavMesh& m, MeshStats& s) {
    const std::set<std::pair<int32_t, int32_t>> file_portal = file_portals(file, s);
    s.file_portal_pairs += static_cast<long>(file_portal.size());
    for (const NavLink& l : m.links()) {
        const auto key = pair_key(m.node(l.a).id, m.node(l.b).id);
        s.mesh_portal_links += l.portal() ? 1 : 0;
        if (l.portal() != (file_portal.contains(key))) {
            s.mismatches.push_back(mission + " " + std::to_string(key.first) + "-" + std::to_string(key.second) +
                                   (l.portal() ? " nur Netz" : " nur Datei"));
        }
    }
}

void check_mesh(const files::FileSystem& fs, const std::string& mission, MeshStats& s) {
    Diagnostics fdiag;
    const auto file = load_nav_file(fs, mission, &fdiag);
    REQUIRE(file.ok());
    Diagnostics diag;
    const auto built = NavMesh::build(*file, &diag);
    REQUIRE(built.ok());
    const NavMesh& m = *built;
    ++s.nets;
    count_report(mission, m, diag, s);
    for (NodeIndex i = 0; i < m.nodes().size(); ++i) {
        const NavNode& n = m.node(i);
        if (n.type() != kTypeRegion) continue;
        check_region_node(mission, m, n, s);
    }
    compare_portals(mission, *file, m, s);
}

void print_mesh_stats(const MeshStats& s) {
    std::printf(
        "  %d Netze: %ld Saatknoten, %ld Regionen (bis %ld Ecken), Fehlerzeilen %ld N / %ld GEx, %ld Konflikte, "
        "%ld Platzhalter\n",
        s.nets, s.seeds, s.regions, s.max_corners, s.region_errors, s.portal_errors, s.conflicts, s.placeholders);
    std::printf(
        "  region_at eigene Region %ld, sonst %ld; in x/y in mehreren Ringen %ld, davon gleicher "
        "Höhenabstand %ld\n",
        s.own, s.not_own, s.multi_2d, s.z_ties);
    std::printf("  Portale: Datei (Bit 256) %ld Paare, Netz %ld Kanten; Gewicht je Richtung verschieden %ld\n",
                s.file_portal_pairs, s.mesh_portal_links, s.weight_asym);
    for (const std::string& m : s.mismatches) std::printf("  Portal verschieden: %s\n", m.c_str());
}

}  // namespace

// Alle 25 Netze der Installation: Aufbau ohne Absturz, Fehlerzeilen gezählt, jeder Typ-0-Knoten in genau einer
// Region (region_at an seinem Ort liefert die eigene Region), Portale gegen Bit 256 der Datei.
TEST("nav: alle Netze der Installation") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    MeshStats s;
    for (const std::string& mission : fs.list("missions")) {
        if (!fs.exists("missions/" + mission + "/bstarnetwork.txt")) continue;
        check_mesh(fs, mission, s);
    }
    print_mesh_stats(s);
    CHECK_EQ(s.nets, 25);
    CHECK_EQ(s.not_own, 0L);
    CHECK_EQ(s.z_ties, 0L);
    CHECK_EQ(s.region_errors + s.portal_errors + s.conflicts + s.placeholders, 0L);
    CHECK(s.max_corners < static_cast<long>(NavMesh::kMaxRegionCorners));
    // Bit 256 der Datei stimmt bis auf eine Kante: c3m6 111-134 trägt es, beide Ecken haben aber nur zwei Kanten,
    // sodass nur eine Region an ihr liegen kann (vermutet: Rest eines früheren Editorstands; 0x48a240 löscht das Bit
    // nie, der Schreiber 0x48c5d0 schreibt die Flags der Kante).
    CHECK_EQ(s.mismatches, std::vector<std::string>{"c3m6 111-134 nur Datei"});
    CHECK_EQ(s.seeds, s.regions + s.region_errors);
}

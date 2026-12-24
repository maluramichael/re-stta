// Debug-Befehle "orders" und "path" der Bewegung (mission/move.h, Kopf dort; liest nur, Entscheidung 13.13).
#include "core/text.h"
#include "mission/move.h"
#include "mission/move_detail.h"
#include "world/ground_height.h"

#include <cmath>
#include <cstdio>
#include <string>

namespace restta::mission {

using game::units::OrderKind;
using game::units::Unit;
using move_detail::movable;
using move_detail::plane_dist_sq;
using move_detail::tangible;

namespace {

struct Neighbour {
    const Unit* unit = nullptr;
    float distance = 0.0f;
};

// Nächster Nachbar unter den Einheiten, die sich trennen.
Neighbour nearest_neighbour(const game::units::UnitList& units, const Unit& u) {
    Neighbour best;
    if (!movable(u) || !tangible(u)) return best;
    units.for_each([&](const Unit& o) {
        if (o.id == u.id || !movable(o) || !tangible(o)) return;
        const float d = game::units::distance_xy(u.position, o.position);
        if (!best.unit || d < best.distance) best = {&o, d};
    });
    return best;
}

const char* steer_name(nav::Steer s) {
    switch (s) {
        case nav::Steer::Toward:
            return "Toward";
        case nav::Steer::Arrive:
            return "Arrive";
        case nav::Steer::Arrived:
            return "Arrived";
    }
    return "?";
}

// "X,Y,Z" oder "X,Y" (z = 0).
std::optional<vec3> parse_vec(std::string_view s) {
    const std::vector<std::string_view> parts = text::split(s, ',');
    if (parts.size() != 2 && parts.size() != 3) return std::nullopt;
    float v[3] = {0.0f, 0.0f, 0.0f};
    for (size_t i = 0; i < parts.size(); ++i) {
        if (!text::parse_float(text::trim(parts[i]), v[i])) return std::nullopt;
    }
    return vec3{v[0], v[1], v[2]};
}

// One line of "orders": appended piece by piece into a fixed buffer, cut at its end.
class OrderLine {
public:
    template <typename... V>
    void add(const char* fmt, V... v) {
        if (len_ < 0 || static_cast<size_t>(len_) >= sizeof buf_) return;
        if constexpr (sizeof...(v) == 0)  // plain text: not a format string (GCC, Clang: -Wformat-security)
            len_ += std::snprintf(buf_ + len_, sizeof buf_ - static_cast<size_t>(len_), "%s", fmt);
        else
            len_ += std::snprintf(buf_ + len_, sizeof buf_ - static_cast<size_t>(len_), fmt, v...);
    }
    const char* text() const { return buf_; }

private:
    char buf_[512] = {};
    int len_ = 0;
};

// What the system knows about the ground under a unit (for the line of "orders").
struct GroundView {
    const nav::NavMesh* mesh = nullptr;
    const world::World* world = nullptr;
    const std::vector<std::vector<uint32_t>>* region_objects = nullptr;
};

float plane_speed(const Unit& u) {
    return std::sqrt(u.velocity.x * u.velocity.x + u.velocity.y * u.velocity.y);
}

bool overlaps(const Unit& u, const Neighbour& nearest) {
    return nearest.unit && nearest.distance < u.radius + nearest.unit->radius - kContactSlack;
}

// Without order, movement or overlap: listed only with "orders all".
bool quiet(const Unit& u, const UnitMove* m, const Neighbour& nearest) {
    const float speed = plane_speed(u);
    return u.order.kind == OrderKind::None && speed * speed < kStoppedSpeedSq && !(m && (m->active || m->no_path)) &&
           !overlaps(u, nearest);
}

void add_route(OrderLine& line, const UnitMove* m) {
    if (m && m->active) {
        line.add(", ziel %.2f,%.2f,%.2f", static_cast<double>(m->target.x), static_cast<double>(m->target.y),
                 static_cast<double>(m->target.z));
        if (m->straight || m->route.empty())
            line.add(", route geradeaus");
        else
            line.add(", route %u/%zu", m->progress + 1, m->route.nodes.size());
        line.add(", steuer %s %.2f,%.2f", steer_name(m->steer), static_cast<double>(m->steer_point.x),
                 static_cast<double>(m->steer_point.y));
    } else if (m && m->no_path) {
        line.add(", kein weg");
    }
    if (m && m->blocked) line.add(", angelehnt");
    if (m && m->returning) line.add(", rückweg");
}

void add_ground(OrderLine& line, const Unit& u, const UnitMove* m, const GroundView& g) {
    line.add(", v %.2f m/s, lage %.2f,%.2f,%.2f", static_cast<double>(plane_speed(u)),
             static_cast<double>(u.position.x), static_cast<double>(u.position.y), static_cast<double>(u.position.z));
    if (m && g.mesh && m->region != nav::kNoIndex)
        line.add(", knoten %d", g.mesh->node(g.mesh->region(m->region).node).id);
    if (m && g.world) {
        if (const std::optional<float> h = g.world->heightfield().height_at(u.position.x, u.position.y))
            line.add(", gitter %.2f", static_cast<double>(*h));
        if (m->region < g.region_objects->size() && !(*g.region_objects)[m->region].empty())
            line.add(", objekte %zu", (*g.region_objects)[m->region].size());
    }
}

void add_neighbour(OrderLine& line, const Unit& u, const UnitMove* m, const Neighbour& nearest) {
    if (m && m->avoiding > 0) line.add(", kugel");
    if (nearest.unit)
        line.add(", nachbar %u %.2f m (radien %.2f)", nearest.unit->id, static_cast<double>(nearest.distance),
                 static_cast<double>(u.radius + nearest.unit->radius));
}

}  // namespace

void MovementSystem::register_debug(debug::Registry& reg) {
    reg_orders_ = debug::Registration(
        reg, reg.add("orders", "orders [all]: Aufträge und Bewegung der Einheiten (Ziel, Route, Boden, Nachbar)",
                     [this](const debug::Args& a, debug::Output& out) { return debug_orders(a, out); }));
    reg_path_ = debug::Registration(
        reg, reg.add("path", "path X,Y,Z X,Y,Z [KLASSE] [BREITE]: Wegsuche auf dem Wegnetz (Regionen, Länge)",
                     [this](const debug::Args& a, debug::Output& out) { return debug_path(a, out); }));
}

debug::Outcome MovementSystem::debug_orders(const debug::Args& args, debug::Output& out) const {
    const bool all = !args.empty() && args[0] == "all";
    if (!args.empty() && !all) return debug::Outcome::failed("Aufruf: orders [all]");
    if (!units_) {
        out.line("einheiten: 0 (noch kein Tick)");
        return debug::Outcome::done();
    }
    const GroundView ground{mesh_, world_, &region_objects_};
    int shown = 0;
    units_->for_each([&](const Unit& u) {
        const UnitMove* m = state(u.id);
        const Neighbour nearest = nearest_neighbour(*units_, u);
        if (!(all && movable(u)) && quiet(u, m, nearest)) return;
        ++shown;
        OrderLine line;
        line.add("einheit %u \"%s\": auftrag %s #%u", u.id, u.label.c_str(), game::units::order_kind_name(u.order.kind),
                 u.order.serial);
        add_route(line, m);
        add_ground(line, u, m, ground);
        add_neighbour(line, u, m, nearest);
        out.line(line.text());
    });
    out.print("einheiten mit auftrag: %d", shown);
    return debug::Outcome::done();
}

debug::Outcome MovementSystem::debug_path(const debug::Args& args, debug::Output& out) const {
    if (!mesh_) return debug::Outcome::failed("kein Wegnetz geladen");
    if (args.size() < 2) return debug::Outcome::failed("Aufruf: path X,Y,Z X,Y,Z [KLASSE] [BREITE]");
    const std::optional<vec3> a = parse_vec(args[0]);
    const std::optional<vec3> b = parse_vec(args[1]);
    if (!a || !b) return debug::Outcome::failed("Punkt nicht lesbar (X,Y,Z)");
    nav::PathQuery q;
    if (args.size() > 2) {
        const std::optional<int> cls = args.integer(2);
        if (!cls || *cls < 0) return debug::Outcome::failed("KLASSE nicht lesbar");
        q.max_cost_class = static_cast<uint32_t>(*cls);
    }
    if (args.size() > 3 && !text::parse_float(args[3], q.min_width))
        return debug::Outcome::failed("BREITE nicht lesbar");
    const std::optional<nav::RegionIndex> ra = mesh_->region_at(*a);
    const std::optional<nav::RegionIndex> rb = mesh_->region_at(*b);
    const auto region_line = [&](const char* key, vec3 p, std::optional<nav::RegionIndex> r) {
        if (r)
            out.print("%s: %.2f,%.2f,%.2f region %u knoten %d", key, static_cast<double>(p.x), static_cast<double>(p.y),
                      static_cast<double>(p.z), *r, mesh_->node(mesh_->region(*r).node).id);
        else
            out.print("%s: %.2f,%.2f,%.2f außerhalb des Netzes", key, static_cast<double>(p.x),
                      static_cast<double>(p.y), static_cast<double>(p.z));
    };
    region_line("von", *a, ra);
    region_line("nach", *b, rb);
    if (!ra || !rb) {
        out.line("gefunden: nein");
        return debug::Outcome::done();
    }
    q.start = mesh_->region(*ra).node;
    q.goal = mesh_->region(*rb).node;
    q.from = *a;
    q.to = *b;
    // Eigene Suche: der Befehl ändert keine Suchlauf-Marken des Systems.
    const nav::PathResult r = nav::find_path(*mesh_, q);
    out.print("gefunden: %s", r.found ? "ja" : "nein");
    out.print("erweitert: %u", r.expanded);
    if (!r.found) return debug::Outcome::done();
    out.print("regionen: %zu", r.nodes.size());
    std::string ids = "knoten:";
    for (const nav::NodeIndex n : r.nodes) ids += " " + std::to_string(mesh_->node(n).id);
    out.line(ids);
    // Länge über die Portalpunkte (ungekürzt) in der Ebene.
    double len = 0.0;
    vec3 prev = *a;
    for (size_t i = 0; i + 1 < r.nodes.size(); ++i) {
        const std::optional<vec3> pt =
            i + 2 >= r.nodes.size() ? nav::portal_point_toward(*mesh_, {r.nodes[i], r.nodes[i + 1], 0.0f}, prev, *b)
                                    : nav::portal_point(*mesh_, {r.nodes[i], r.nodes[i + 1], 0.0f}, prev);
        const vec3 p = pt ? *pt : mesh_->node(r.nodes[i + 1]).pos;
        len += std::sqrt(static_cast<double>(plane_dist_sq(prev, p)));
        prev = p;
    }
    len += std::sqrt(static_cast<double>(plane_dist_sq(prev, *b)));
    out.print("länge: %.2f m", len);
    out.print("kosten: %.2f", nav::path_cost(*mesh_, r.nodes, q));
    return debug::Outcome::done();
}

}  // namespace restta::mission

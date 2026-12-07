#include "nav/path.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace restta::nav {

namespace {

// sqrt_guarded_53c9f0 auf die Quadratsumme in der Ebene (Abstand wie in fn_48b3c0, Summe als float).
double plane_distance(vec3 a, vec3 b) {
    const float dx = a.x - b.x;
    const float dy = a.y - b.y;
    const float s = dy * dy + dx * dx;
    return s > 0.0f ? std::sqrt(static_cast<double>(s)) : 0.0;
}

// dist2_sq_49cfa0: Quadrat des Abstands in der Ebene.
float plane_dist_sq(vec3 a, vec3 b) {
    const float dx = b.x - a.x;
    const float dy = b.y - a.y;
    return dx * dx + dy * dy;
}

vec3 start_point(const NavMesh& mesh, const PathQuery& q) {
    return q.from ? *q.from : mesh.node(q.start).pos;
}
vec3 goal_point(const NavMesh& mesh, const PathQuery& q) {
    return q.to ? *q.to : mesh.node(q.goal).pos;
}

// Gemeinsamer Kern von edge_nearest_point_4885b0 und nearest_edge_point_488a30 (target != nullptr).
std::optional<vec3> nearest_portal(const NavMesh& mesh, NodeIndex region_node, NodeIndex next_node, vec3 p,
                                   const vec3* target, float r) {
    if (region_node >= mesh.nodes().size()) return std::nullopt;
    const RegionIndex ri = mesh.node(region_node).region;
    if (ri == kNoIndex) return std::nullopt;
    const NavRegion& reg = mesh.region(ri);
    const size_t n = reg.corners.size();
    bool found = false;
    float best = 0.0f;
    vec3 out;
    for (size_t i = 0, prev = n - 1; i < n; prev = i, ++i) {
        const RegionEdge& e = reg.edges[i];
        // Flagwort der Ringkante: Kennung des Nachbarn in Bits 2..21; Bit 1 spiegelt die Sperre der Kante
        // (slots_update_bits_4882c0 aus link_set_dir_488240), die Maske 0x56a858 = 3 schließt sie aus.
        if (e.neighbor != next_node) continue;
        if (e.link != kNoIndex && mesh.link(e.link).blocked()) continue;
        const vec3 c0 = mesh.node(reg.corners[prev]).pos;
        const vec3 c1 = mesh.node(reg.corners[i]).pos;
        vec3 a{c0.x, c0.y, 0.0f};
        vec3 b{c1.x, c1.y, 0.0f};
        const float dx = b.x - a.x;
        const float dy = b.y - a.y;
        const float len = std::sqrt(dy * dy + dx * dx);
        if (!(len >= r + r)) continue;
        const float t = r / len;
        const float sx = t * dx;
        const float sy = t * dy;
        a.x = sx + a.x;
        a.y = sy + a.y;
        b.x = b.x - sx;
        b.y = b.y - sy;
        if (target && segments_intersect(a, b, p, *target)) return *target;
        const float ex = b.x - a.x;
        const float ey = b.y - a.y;
        const float px = p.x - a.x;
        const float py = p.y - a.y;
        const float dot = py * ey + px * ex;
        if (!(dot >= 0.0f)) {
            const float d = py * py + px * px;
            if (found && d >= best) continue;
            best = d;
            found = true;
            out = a;
            continue;
        }
        const float l2 = ey * ey + ex * ex;
        const float dot2 = dot * dot;
        if (dot2 > l2 * l2) {
            const float qx = p.x - b.x;
            const float qy = p.y - b.y;
            const float d = qy * qy + qx * qx;
            if (found && d >= best) continue;
            best = d;
            found = true;
            out = b;
            continue;
        }
        const float h = (py * py + px * px) * l2 - dot2;
        if (found && !(l2 * best > h)) continue;
        const float inv = 1.0f / l2;
        found = true;
        const float s = inv * dot;
        out = vec3{ex * s + a.x, ey * s + a.y, 0.0f};
        best = inv * h;
    }
    if (!found) return std::nullopt;
    return out;
}

double cross2(double ax, double ay, double bx, double by) {
    return ax * by - ay * bx;
}

}  // namespace

// ---------------------------------------------------------------- Suche

bool path_link_allowed(const NavMesh& mesh, LinkIndex link, NodeIndex other, const PathQuery& q) {
    const NavLink& e = mesh.link(link);
    if (static_cast<uint32_t>(e.cost_class) > q.max_cost_class) return false;
    if (e.blocked()) return false;
    const NavNode& o = mesh.node(other);
    if ((o.flags & 0xff0000u) != 0) return false;
    if (!(o.radius >= q.min_width)) return false;
    return true;
}

double path_step_cost(const NavMesh& mesh, NodeIndex n, LinkIndex link, NodeIndex other, const PathQuery& q) {
    if (n == q.start) return plane_distance(start_point(mesh, q), mesh.node(other).pos);
    if (other == q.goal) return plane_distance(goal_point(mesh, q), mesh.node(n).pos);
    return static_cast<double>(mesh.link(link).weight_from(n));
}

double path_cost(const NavMesh& mesh, const std::vector<NodeIndex>& nodes, const PathQuery& q) {
    double sum = 0.0;
    for (size_t i = 1; i < nodes.size(); ++i) {
        const LinkIndex l = mesh.link_between(nodes[i - 1], nodes[i]);
        if (l == kNoIndex) return -1.0;
        sum += path_step_cost(mesh, nodes[i - 1], l, nodes[i], q);
    }
    return sum;
}

double path_heuristic(const NavMesh& mesh, NodeIndex n, NodeIndex goal) {
    const vec3 ref = mesh.node(goal).pos;
    const vec3 p = mesh.node(n).pos;
    double dx = static_cast<double>(ref.x) - p.x;
    const float dy = ref.y - p.y;
    const float dz = ref.z - p.z;
    if (!(dx >= 0.0)) dx = -dx;
    const float ady = !(dy >= 0.0f) ? -dy : dy;
    const float adz = !(dz >= 0.0f) ? -dz : dz;
    double sum = dx + ady;
    sum = sum + adz;
    return sum;
}

float PathSearch::track_h(const NavMesh& mesh, NodeIndex n, NodeIndex goal, PathResult& r) const {
    const double h = path_heuristic(mesh, n, goal);
    // 0x48b320: neuer nächster Knoten, wenn noch keiner da ist oder h kleiner ist (Gleichstand: der erste bleibt).
    if (r.nearest == kNoIndex || !(h >= static_cast<double>(r.nearest_h))) {
        r.nearest_h = static_cast<float>(h);
        r.nearest = n;
    }
    return static_cast<float>(h);
}

void PathSearch::open_insert(uint32_t e) {
    Entry& x = entries_[e];
    x.open = true;
    // sorted_insert_f20_48b250: nur wenn das letzte f größer ist, vor den ersten Eintrag mit f >= neu.
    uint32_t at = kNone;
    if (tail_ != kNone && entries_[tail_].f > x.f) {
        at = head_;
        while (at != kNone && !(entries_[at].f >= x.f)) at = entries_[at].next;
    }
    if (at == kNone) {  // hinten anhängen
        x.prev = tail_;
        x.next = kNone;
        if (tail_ != kNone)
            entries_[tail_].next = e;
        else
            head_ = e;
        tail_ = e;
        return;
    }
    x.next = at;
    x.prev = entries_[at].prev;
    if (x.prev != kNone)
        entries_[x.prev].next = e;
    else
        head_ = e;
    entries_[at].prev = e;
}

void PathSearch::open_remove(uint32_t e) {
    Entry& x = entries_[e];
    if (x.prev != kNone)
        entries_[x.prev].next = x.next;
    else
        head_ = x.next;
    if (x.next != kNone)
        entries_[x.next].prev = x.prev;
    else
        tail_ = x.prev;
    x.prev = x.next = kNone;
    x.open = false;
}

void PathSearch::open_reinsert(uint32_t e) {
    // list_reinsert_by_f20_48b1e0: rückwärts über alle Vorgänger mit f >= neu (NaN bricht ab), dahinter einhängen.
    uint32_t p = entries_[e].prev;
    while (p != kNone && entries_[p].f >= entries_[e].f) p = entries_[p].prev;
    open_remove(e);
    Entry& x = entries_[e];
    x.open = true;
    x.prev = p;
    x.next = p == kNone ? head_ : entries_[p].next;
    if (p != kNone)
        entries_[p].next = e;
    else
        head_ = e;
    if (x.next != kNone)
        entries_[x.next].prev = e;
    else
        tail_ = e;
}

uint32_t PathSearch::open_pop() {
    const uint32_t e = head_;
    if (e != kNone) open_remove(e);
    return e;
}

void PathSearch::finish(const NavMesh& mesh) {
    // lists_merge_bump_48af10: beide Zähler um 2; Überlauf der oberen setzt 2 / 3 und löscht alle Marken.
    low_ += 2;
    const uint32_t old = high_;
    const uint32_t nw = old + 2;
    if (nw >= old) {
        high_ = nw;
    } else {
        low_ = 2;
        high_ = 3;
        std::fill(marks_.begin(), marks_.end(), 0u);
        ++resets_;
    }
    (void)mesh;
    entries_.clear();
    head_ = tail_ = kNone;
}

PathResult PathSearch::find(const NavMesh& mesh, const PathQuery& q) {
    PathResult r;
    const size_t count = mesh.nodes().size();
    if (q.start >= count || q.goal >= count) return r;
    if (marks_.size() < count) {
        marks_.resize(count, 0u);
        entry_of_.resize(count, kNone);
    }
    entries_.clear();
    head_ = tail_ = kNone;

    // Erster Eintrag (fn_48b3c0 vor der Schleife).
    Entry e0;
    e0.node = q.start;
    e0.g = 0.0f;
    const double h0 = path_heuristic(mesh, q.start, q.goal);
    track_h(mesh, q.start, q.goal, r);
    e0.h = static_cast<float>(h0);
    e0.f = static_cast<float>(h0);
    entries_.push_back(e0);
    entry_of_[q.start] = 0;
    marks_[q.start] = high_;
    r.opened = 1;
    if (q.start == q.goal) {
        r.found = true;
        r.nodes.push_back(q.start);
        finish(mesh);
        return r;
    }
    open_insert(0);

    for (uint32_t cur = open_pop(); cur != kNone; cur = open_pop()) {
        ++r.expanded;
        const NodeIndex n = entries_[cur].node;
        for (const LinkIndex l : mesh.node(n).links) {
            const NodeIndex other = mesh.link(l).other(n);
            const double cost = path_step_cost(mesh, n, l, other, q);
            if (l == entries_[cur].via || !path_link_allowed(mesh, l, other, q)) continue;
            const float g = static_cast<float>(cost + static_cast<double>(entries_[cur].g));
            if (marks_[other] < low_) {
                // Neuer Knoten in diesem Lauf.
                Entry m;
                m.node = other;
                m.pred = cur;
                m.via = l;
                const uint32_t mi = static_cast<uint32_t>(entries_.size());
                ++r.opened;
                if (other == q.goal) {
                    // Ziel beim ersten Auftauchen: Weg über die Vorgänger (list_clone_48ae30).
                    entries_.push_back(m);
                    for (uint32_t k = mi; k != kNone; k = entries_[k].pred) r.nodes.push_back(entries_[k].node);
                    std::reverse(r.nodes.begin(), r.nodes.end());
                    r.found = true;
                    finish(mesh);
                    return r;
                }
                m.g = g;
                const double h = path_heuristic(mesh, other, q.goal);
                track_h(mesh, other, q.goal, r);
                m.h = static_cast<float>(h);
                m.f = static_cast<float>(h + static_cast<double>(m.g));
                entries_.push_back(m);
                entry_of_[other] = mi;
                marks_[other] = high_;
                open_insert(mi);
            } else {
                const uint32_t mi = entry_of_[other];
                if (entries_[mi].g > g) {
                    Entry& m = entries_[mi];
                    m.g = g;
                    const double h = path_heuristic(mesh, other, q.goal);
                    m.h = static_cast<float>(h);
                    track_h(mesh, other, q.goal, r);
                    m.pred = cur;
                    m.via = l;
                    m.f = static_cast<float>(h + static_cast<double>(m.g));
                    if (marks_[other] & 1u) {
                        open_reinsert(mi);
                    } else {
                        // Aus der geschlossenen Liste zurück in die offene (list_remove_48b310, 0x48b250).
                        open_insert(mi);
                    }
                    marks_[other] |= 1u;
                }
            }
        }
        marks_[n] &= ~1u;  // geschlossen (list_push_back_at20_48b1c0)
    }
    finish(mesh);
    return r;
}

PathResult find_path(const NavMesh& mesh, const PathQuery& q) {
    PathSearch s;
    return s.find(mesh, q);
}

// ---------------------------------------------------------------- Portale und Strecken

int orient(vec3 a, vec3 b, vec3 c) {
    const float ux = b.x - a.x;
    const float uy = b.y - a.y;
    const float wx = c.x - a.x;
    const float wy = c.y - a.y;
    const float p1 = wy * ux;
    const float p2 = wx * uy;
    if (p1 > p2) return 1;
    if (p1 < p2) return -1;
    // Auf der Geraden: vor a -1, hinter b 1, dazwischen 0 (Vergleiche wie 0x4888f0, NaN ergibt -1).
    if (!(wx * ux >= 0.0f)) return -1;
    if (!(wy * uy >= 0.0f)) return -1;
    if (!(wy * wy + wx * wx <= uy * uy + ux * ux)) return 1;
    return 0;
}

bool segments_intersect(vec3 a, vec3 b, vec3 c, vec3 d) {
    if (orient(a, b, c) * orient(a, b, d) > 0) return false;
    if (orient(c, d, a) * orient(c, d, b) > 0) return false;
    return true;
}

std::optional<vec3> portal_point(const NavMesh& mesh, NodeIndex region_node, NodeIndex next_node, vec3 pos,
                                 float shrink) {
    return nearest_portal(mesh, region_node, next_node, pos, nullptr, shrink);
}

std::optional<vec3> portal_point_toward(const NavMesh& mesh, NodeIndex region_node, NodeIndex next_node, vec3 pos,
                                        vec3 target, float shrink) {
    return nearest_portal(mesh, region_node, next_node, pos, &target, shrink);
}

std::optional<RegionIndex> trace_segment(const NavMesh& mesh, vec3 from, vec3 to) {
    const std::optional<RegionIndex> start = mesh.region_at(from);
    if (!start) return std::nullopt;
    RegionIndex r = *start;
    const double dx = static_cast<double>(to.x) - from.x;
    const double dy = static_cast<double>(to.y) - from.y;
    double t_cur = 0.0;
    NodeIndex came_from = kNoIndex;  // Saatknoten der Region, aus der die Strecke kam
    // Jede Region höchstens einmal je Richtung; die Grenze fängt Rundungsfehler ab.
    for (size_t step = 0; step <= mesh.regions().size(); ++step) {
        if (mesh.region_contains(r, to)) return r;
        const NavRegion& reg = mesh.region(r);
        const size_t n = reg.corners.size();
        double best_t = std::numeric_limits<double>::infinity();
        size_t best = n;
        for (size_t i = 0, prev = n - 1; i < n; prev = i, ++i) {
            if (came_from != kNoIndex && reg.edges[i].neighbor == came_from) continue;
            const vec3 a = mesh.node(reg.corners[prev]).pos;
            const vec3 b = mesh.node(reg.corners[i]).pos;
            const double ex = static_cast<double>(b.x) - a.x;
            const double ey = static_cast<double>(b.y) - a.y;
            const double den = cross2(dx, dy, ex, ey);
            if (den == 0.0) continue;
            const double wx = static_cast<double>(a.x) - from.x;
            const double wy = static_cast<double>(a.y) - from.y;
            const double t = cross2(wx, wy, ex, ey) / den;
            const double u = cross2(wx, wy, dx, dy) / den;
            if (u < -1e-9 || u > 1.0 + 1e-9 || t < t_cur - 1e-9 || t > 1.0 + 1e-9) continue;
            if (t < best_t) {
                best_t = t;
                best = i;
            }
        }
        if (best == n) return std::nullopt;
        const RegionEdge& e = reg.edges[best];
        if (!e.portal()) return std::nullopt;
        if (e.link != kNoIndex && mesh.link(e.link).blocked()) return std::nullopt;
        const RegionIndex next = mesh.node(e.neighbor).region;
        if (next == kNoIndex) return std::nullopt;
        came_from = reg.node;
        r = next;
        t_cur = best_t;
    }
    return std::nullopt;
}

LineOfSight mesh_line_of_sight(const NavMesh& mesh) {
    return [&mesh](vec3 from, vec3 to) -> std::optional<NodeIndex> {
        const std::optional<RegionIndex> r = trace_segment(mesh, from, to);
        if (!r) return std::nullopt;
        return mesh.region(*r).node;
    };
}

// ---------------------------------------------------------------- Route

uint32_t Route::index_of(NodeIndex n) const {
    for (size_t i = 0; i < nodes.size(); ++i) {
        if (nodes[i] == n) return static_cast<uint32_t>(i);
    }
    return kNoIndex;
}

FollowStep route_end(const Route& route, vec3 pos, const FollowParams& p, uint32_t index) {
    FollowStep s;
    s.index = index;
    s.point = route.target;
    // route_arrive_or_report: Abstand im Quadrat unter arrive_radius im Quadrat ist Ankunft.
    const float d2 = plane_dist_sq(pos, route.target);
    s.steer = d2 < p.arrive_radius * p.arrive_radius ? Steer::Arrived : Steer::Arrive;
    return s;
}

FollowStep follow_route(const NavMesh& mesh, const Route& route, uint32_t current, vec3 pos, const FollowParams& p,
                        const LineOfSight& los) {
    const uint32_t n = static_cast<uint32_t>(route.nodes.size());
    if (n == 0 || current >= n) return route_end(route, pos, p, current);
    const float adv2 = p.advance_radius * p.advance_radius;

    // Direktprüfung (0x49d180 mit check): frei bis zum Ziel und Ende in der letzten Region der Route.
    if (p.check_direct && los) {
        const std::optional<NodeIndex> end = los(pos, route.target);
        if (end && *end == route.nodes.back()) return route_end(route, pos, p, current);
    }

    const int ahead = los ? std::clamp(p.ahead, 0, kMaxAhead) : 0;
    if (ahead == 0) {
        // object_follow_route_49d030: Portal für Portal.
        for (uint32_t i = current;; ++i) {
            if (i + 1 >= n) return route_end(route, pos, p, i);
            const NodeIndex cur = route.nodes[i];
            const NodeIndex nxt = route.nodes[i + 1];
            const std::optional<vec3> pt = (i + 2 >= n)
                                               ? portal_point_toward(mesh, cur, nxt, pos, route.target, p.radius)
                                               : portal_point(mesh, cur, nxt, pos, p.radius);
            const vec3 point = pt ? *pt : mesh.node(nxt).pos;
            if (plane_dist_sq(pos, point) < adv2) continue;
            return FollowStep{Steer::Toward, point, i};
        }
    }

    // object_follow_route_ahead_49d180: bis zu ahead Einträge voraus, vom entferntesten rückwärts der erste direkt
    // erreichbare.
    const uint32_t count = std::min<uint32_t>(static_cast<uint32_t>(ahead), n - 1 - current);
    for (uint32_t k = count; k > 0; --k) {
        const uint32_t idx = current + k;
        vec3 point;
        if (k > 1) {
            const NodeIndex node = route.nodes[idx];
            const vec3 np = mesh.node(node).pos;
            const std::optional<NodeIndex> end = los(pos, np);
            if (!end || *end != node) continue;
            point = np;
        } else {
            point = route.target;
            const std::optional<NodeIndex> end = los(pos, route.target);
            if (!end || *end != route.nodes[current + 1]) {
                const std::optional<vec3> pt = portal_point_toward(mesh, route.nodes[current], route.nodes[current + 1],
                                                                   pos, route.target, p.radius);
                point = pt ? *pt : mesh.node(route.nodes[current + 1]).pos;
            }
        }
        if (!(plane_dist_sq(pos, point) < adv2)) return FollowStep{Steer::Toward, point, idx - 1};
        // ABWEICHUNG: Ist der Punkt schon erreicht, steuert das Original im selben Durchlauf auf den folgenden Punkt
        // und prüft weiter; die letzte Steuerung des Durchlaufs gewinnt, und nach der Schleife kommt immer das
        // Routenende. Hier gilt nur die Entscheidung, die das Original am Ende wirksam lässt (Steuerpunkt weiter unten
        // oder Routenende); die zusätzlichen Zwischensteuerungen entfallen.
    }
    return route_end(route, pos, p, current);
}

}  // namespace restta::nav

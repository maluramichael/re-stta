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

// Bester Portalpunkt bisher (edge_nearest_point_4885b0): kleinster Abstand im Quadrat, bei Gleichstand der erste.
struct NearestPoint {
    bool found = false;
    float best = 0.0f;
    vec3 out;

    void offer(float d, vec3 point) {
        if (found && d >= best) return;
        best = d;
        found = true;
        out = point;
    }
};

// Portal a-b an beiden Enden um r kürzen; false, wenn es kürzer als 2 * r ist.
bool shrink_portal(vec3& a, vec3& b, float r) {
    const float dx = b.x - a.x;
    const float dy = b.y - a.y;
    const float len = std::sqrt(dy * dy + dx * dx);
    if (!(len >= r + r)) return false;
    const float t = r / len;
    const float sx = t * dx;
    const float sy = t * dy;
    a.x = sx + a.x;
    a.y = sy + a.y;
    b.x = b.x - sx;
    b.y = b.y - sy;
    return true;
}

// Nächster Punkt zu p auf der Strecke a-b als Kandidat, Vergleiche und Rundung wie 0x4885b0.
void offer_nearest(NearestPoint& n, vec3 a, vec3 b, vec3 p) {
    const float ex = b.x - a.x;
    const float ey = b.y - a.y;
    const float px = p.x - a.x;
    const float py = p.y - a.y;
    const float dot = py * ey + px * ex;
    if (!(dot >= 0.0f)) {
        n.offer(py * py + px * px, a);
        return;
    }
    const float l2 = ey * ey + ex * ex;
    const float dot2 = dot * dot;
    if (dot2 > l2 * l2) {
        const float qx = p.x - b.x;
        const float qy = p.y - b.y;
        n.offer(qy * qy + qx * qx, b);
        return;
    }
    const float h = (py * py + px * px) * l2 - dot2;
    if (n.found && !(l2 * n.best > h)) return;
    const float inv = 1.0f / l2;
    n.found = true;
    const float s = inv * dot;
    n.out = vec3{ex * s + a.x, ey * s + a.y, 0.0f};
    n.best = inv * h;
}

// Gemeinsamer Kern von edge_nearest_point_4885b0 und nearest_edge_point_488a30 (target != nullptr).
std::optional<vec3> nearest_portal(const NavMesh& mesh, const PortalQuery& portal, vec3 p, const vec3* target) {
    if (portal.region_node >= mesh.nodes().size()) return std::nullopt;
    const RegionIndex ri = mesh.node(portal.region_node).region;
    if (ri == kNoIndex) return std::nullopt;
    const NavRegion& reg = mesh.region(ri);
    const size_t n = reg.corners.size();
    NearestPoint nearest;
    for (size_t i = 0, prev = n - 1; i < n; prev = i, ++i) {
        const RegionEdge& e = reg.edges[i];
        // Flagwort der Ringkante: Kennung des Nachbarn in Bits 2..21; Bit 1 spiegelt die Sperre der Kante
        // (slots_update_bits_4882c0 aus link_set_dir_488240), die Maske 0x56a858 = 3 schließt sie aus.
        if (e.neighbor != portal.next_node) continue;
        if (e.link != kNoIndex && mesh.link(e.link).blocked()) continue;
        const vec3 c0 = mesh.node(reg.corners[prev]).pos;
        const vec3 c1 = mesh.node(reg.corners[i]).pos;
        vec3 a{c0.x, c0.y, 0.0f};
        vec3 b{c1.x, c1.y, 0.0f};
        if (!shrink_portal(a, b, portal.shrink)) continue;
        if (target && segments_intersect(a, b, p, *target)) return *target;
        offer_nearest(nearest, a, b, p);
    }
    if (!nearest.found) return std::nullopt;
    return nearest.out;
}

double cross2(double ax, double ay, double bx, double by) {
    return ax * by - ay * bx;
}

// Strecke from + t * (dx, dy) ab t_cur (trace_segment).
struct SegmentTrace {
    vec3 from;
    double dx = 0.0;
    double dy = 0.0;
    double t_cur = 0.0;
};

struct Crossing {
    size_t edge = 0;  // Kante der Region, corners.size() ohne Treffer
    double t = 0.0;
};

// Erste Kante der Region, die die Strecke ab t_cur kreuzt; die Kante zurück zur Region von came_from zählt nicht.
Crossing first_crossing(const NavMesh& mesh, const NavRegion& reg, NodeIndex came_from, const SegmentTrace& s) {
    const size_t n = reg.corners.size();
    Crossing best{n, std::numeric_limits<double>::infinity()};
    for (size_t i = 0, prev = n - 1; i < n; prev = i, ++i) {
        if (came_from != kNoIndex && reg.edges[i].neighbor == came_from) continue;
        const vec3 a = mesh.node(reg.corners[prev]).pos;
        const vec3 b = mesh.node(reg.corners[i]).pos;
        const double ex = static_cast<double>(b.x) - a.x;
        const double ey = static_cast<double>(b.y) - a.y;
        const double den = cross2(s.dx, s.dy, ex, ey);
        if (den == 0.0) continue;
        const double wx = static_cast<double>(a.x) - s.from.x;
        const double wy = static_cast<double>(a.y) - s.from.y;
        const double t = cross2(wx, wy, ex, ey) / den;
        const double u = cross2(wx, wy, s.dx, s.dy) / den;
        if (u < -1e-9 || u > 1.0 + 1e-9 || t < s.t_cur - 1e-9 || t > 1.0 + 1e-9) continue;
        if (t < best.t) best = Crossing{i, t};
    }
    return best;
}

// Was follow_route über Netz, Route, Einheit und Sichtlinie braucht.
struct FollowContext {
    const NavMesh& mesh;
    const Route& route;
    const RouteFollower& f;
    const LineOfSight& los;
};

// object_follow_route_49d030: Portal für Portal.
FollowStep follow_portals(const FollowContext& c) {
    const uint32_t n = static_cast<uint32_t>(c.route.nodes.size());
    const float adv2 = c.f.params.advance_radius * c.f.params.advance_radius;
    for (uint32_t i = c.f.current;; ++i) {
        if (i + 1 >= n) return route_end(c.route, c.f.pos, c.f.params, i);
        const PortalQuery portal{c.route.nodes[i], c.route.nodes[i + 1], c.f.params.radius};
        const std::optional<vec3> pt = (i + 2 >= n) ? portal_point_toward(c.mesh, portal, c.f.pos, c.route.target)
                                                    : portal_point(c.mesh, portal, c.f.pos);
        const vec3 point = pt ? *pt : c.mesh.node(portal.next_node).pos;
        if (plane_dist_sq(c.f.pos, point) < adv2) continue;
        return FollowStep{Steer::Toward, point, i};
    }
}

// Steuerpunkt k Einträge voraus (0x49d180): weiter als einen Eintrag nur der frei erreichbare Saatpunkt; einen Eintrag
// voraus das Ziel, wenn die Strecke frei in der nächsten Region endet, sonst der Portalpunkt dorthin.
std::optional<vec3> ahead_point(const FollowContext& c, uint32_t k) {
    const uint32_t current = c.f.current;
    if (k > 1) {
        const NodeIndex node = c.route.nodes[current + k];
        const vec3 np = c.mesh.node(node).pos;
        const std::optional<NodeIndex> end = c.los(c.f.pos, np);
        if (!end || *end != node) return std::nullopt;
        return np;
    }
    const std::optional<NodeIndex> end = c.los(c.f.pos, c.route.target);
    if (end && *end == c.route.nodes[current + 1]) return c.route.target;
    const PortalQuery portal{c.route.nodes[current], c.route.nodes[current + 1], c.f.params.radius};
    const std::optional<vec3> pt = portal_point_toward(c.mesh, portal, c.f.pos, c.route.target);
    return pt ? *pt : c.mesh.node(portal.next_node).pos;
}

// object_follow_route_ahead_49d180: bis zu ahead Einträge voraus, vom entferntesten rückwärts der erste direkt
// erreichbare.
FollowStep follow_ahead(const FollowContext& c, int ahead) {
    const uint32_t n = static_cast<uint32_t>(c.route.nodes.size());
    const float adv2 = c.f.params.advance_radius * c.f.params.advance_radius;
    const uint32_t count = std::min<uint32_t>(static_cast<uint32_t>(ahead), n - 1 - c.f.current);
    for (uint32_t k = count; k > 0; --k) {
        const std::optional<vec3> point = ahead_point(c, k);
        if (!point) continue;
        if (!(plane_dist_sq(c.f.pos, *point) < adv2)) return FollowStep{Steer::Toward, *point, c.f.current + k - 1};
        // ABWEICHUNG: Ist der Punkt schon erreicht, steuert das Original im selben Durchlauf auf den folgenden Punkt
        // und prüft weiter; die letzte Steuerung des Durchlaufs gewinnt, und nach der Schleife kommt immer das
        // Routenende. Hier gilt nur die Entscheidung, die das Original am Ende wirksam lässt (Steuerpunkt weiter unten
        // oder Routenende); die zusätzlichen Zwischensteuerungen entfallen.
    }
    return route_end(c.route, c.f.pos, c.f.params, c.f.current);
}

}  // namespace

// Suche

bool path_link_allowed(const NavMesh& mesh, LinkIndex link, NodeIndex other, const PathQuery& q) {
    const NavLink& e = mesh.link(link);
    if (static_cast<uint32_t>(e.cost_class) > q.max_cost_class) return false;
    if (e.blocked()) return false;
    const NavNode& o = mesh.node(other);
    if ((o.flags & 0xff0000u) != 0) return false;
    if (!(o.radius >= q.min_width)) return false;
    return true;
}

double path_step_cost(const NavMesh& mesh, const PathStep& step, const PathQuery& q) {
    if (step.from == q.start) return plane_distance(start_point(mesh, q), mesh.node(step.to).pos);
    if (step.to == q.goal) return plane_distance(goal_point(mesh, q), mesh.node(step.from).pos);
    return static_cast<double>(mesh.link(step.link).weight_from(step.from));
}

double path_cost(const NavMesh& mesh, const std::vector<NodeIndex>& nodes, const PathQuery& q) {
    double sum = 0.0;
    for (size_t i = 1; i < nodes.size(); ++i) {
        const LinkIndex l = mesh.link_between(nodes[i - 1], nodes[i]);
        if (l == kNoIndex) return -1.0;
        sum += path_step_cost(mesh, {nodes[i - 1], l, nodes[i]}, q);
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

float PathSearch::track_h(const NavMesh& mesh, NodeIndex n, NodeIndex goal, PathResult& r) {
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

void PathSearch::begin(const NavMesh& mesh, const PathQuery& q, PathResult& r) {
    const size_t count = mesh.nodes().size();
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
}

bool PathSearch::expand(const Run& run, uint32_t cur, LinkIndex l) {
    const NodeIndex n = entries_[cur].node;
    const NodeIndex other = run.mesh.link(l).other(n);
    const double cost = path_step_cost(run.mesh, {n, l, other}, run.q);
    if (l == entries_[cur].via || !path_link_allowed(run.mesh, l, other, run.q)) return false;
    const float g = static_cast<float>(cost + static_cast<double>(entries_[cur].g));
    const Candidate c{cur, l, other, g};
    if (marks_[other] < low_) return open_new(run, c);
    relax(run, c);
    return false;
}

bool PathSearch::open_new(const Run& run, const Candidate& c) {
    // Neuer Knoten in diesem Lauf.
    Entry m;
    m.node = c.other;
    m.pred = c.cur;
    m.via = c.via;
    const uint32_t mi = static_cast<uint32_t>(entries_.size());
    ++run.r.opened;
    if (c.other == run.q.goal) {
        // Ziel beim ersten Auftauchen: Weg über die Vorgänger (list_clone_48ae30).
        entries_.push_back(m);
        for (uint32_t k = mi; k != kNone; k = entries_[k].pred) run.r.nodes.push_back(entries_[k].node);
        std::reverse(run.r.nodes.begin(), run.r.nodes.end());
        run.r.found = true;
        return true;
    }
    m.g = c.g;
    const double h = path_heuristic(run.mesh, c.other, run.q.goal);
    track_h(run.mesh, c.other, run.q.goal, run.r);
    m.h = static_cast<float>(h);
    m.f = static_cast<float>(h + static_cast<double>(m.g));
    entries_.push_back(m);
    entry_of_[c.other] = mi;
    marks_[c.other] = high_;
    open_insert(mi);
    return false;
}

void PathSearch::relax(const Run& run, const Candidate& c) {
    const uint32_t mi = entry_of_[c.other];
    if (!(entries_[mi].g > c.g)) return;
    Entry& m = entries_[mi];
    m.g = c.g;
    const double h = path_heuristic(run.mesh, c.other, run.q.goal);
    m.h = static_cast<float>(h);
    track_h(run.mesh, c.other, run.q.goal, run.r);
    m.pred = c.cur;
    m.via = c.via;
    m.f = static_cast<float>(h + static_cast<double>(m.g));
    if (marks_[c.other] & 1u) {
        open_reinsert(mi);
    } else {
        // Aus der geschlossenen Liste zurück in die offene (list_remove_48b310, 0x48b250).
        open_insert(mi);
    }
    marks_[c.other] |= 1u;
}

PathResult PathSearch::find(const NavMesh& mesh, const PathQuery& q) {
    PathResult r;
    const size_t count = mesh.nodes().size();
    if (q.start >= count || q.goal >= count) return r;
    begin(mesh, q, r);
    if (q.start == q.goal) {
        r.found = true;
        r.nodes.push_back(q.start);
        finish(mesh);
        return r;
    }
    open_insert(0);

    const Run run{mesh, q, r};
    for (uint32_t cur = open_pop(); cur != kNone; cur = open_pop()) {
        ++r.expanded;
        const NodeIndex n = entries_[cur].node;
        for (const LinkIndex l : mesh.node(n).links) {
            if (!expand(run, cur, l)) continue;
            finish(mesh);
            return r;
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

// Portale und Strecken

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

std::optional<vec3> portal_point(const NavMesh& mesh, const PortalQuery& portal, vec3 pos) {
    return nearest_portal(mesh, portal, pos, nullptr);
}

std::optional<vec3> portal_point_toward(const NavMesh& mesh, const PortalQuery& portal, vec3 pos, vec3 target) {
    return nearest_portal(mesh, portal, pos, &target);
}

std::optional<RegionIndex> trace_segment(const NavMesh& mesh, vec3 from, vec3 to) {
    const std::optional<RegionIndex> start = mesh.region_at(from);
    if (!start) return std::nullopt;
    RegionIndex r = *start;
    SegmentTrace s;
    s.from = from;
    s.dx = static_cast<double>(to.x) - from.x;
    s.dy = static_cast<double>(to.y) - from.y;
    NodeIndex came_from = kNoIndex;  // Saatknoten der Region, aus der die Strecke kam
    // Jede Region höchstens einmal je Richtung; die Grenze fängt Rundungsfehler ab.
    for (size_t step = 0; step <= mesh.regions().size(); ++step) {
        if (mesh.region_contains(r, to)) return r;
        const NavRegion& reg = mesh.region(r);
        const Crossing best = first_crossing(mesh, reg, came_from, s);
        if (best.edge == reg.corners.size()) return std::nullopt;
        const RegionEdge& e = reg.edges[best.edge];
        if (!e.portal()) return std::nullopt;
        if (e.link != kNoIndex && mesh.link(e.link).blocked()) return std::nullopt;
        const RegionIndex next = mesh.node(e.neighbor).region;
        if (next == kNoIndex) return std::nullopt;
        came_from = reg.node;
        r = next;
        s.t_cur = best.t;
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

// Route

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

FollowStep follow_route(const NavMesh& mesh, const Route& route, const RouteFollower& f, const LineOfSight& los) {
    const uint32_t n = static_cast<uint32_t>(route.nodes.size());
    if (n == 0 || f.current >= n) return route_end(route, f.pos, f.params, f.current);

    // Direktprüfung (0x49d180 mit check): frei bis zum Ziel und Ende in der letzten Region der Route.
    if (f.params.check_direct && los) {
        const std::optional<NodeIndex> end = los(f.pos, route.target);
        if (end && *end == route.nodes.back()) return route_end(route, f.pos, f.params, f.current);
    }

    const FollowContext c{mesh, route, f, los};
    const int ahead = los ? std::clamp(f.params.ahead, 0, kMaxAhead) : 0;
    if (ahead == 0) return follow_portals(c);
    return follow_ahead(c, ahead);
}

}  // namespace restta::nav

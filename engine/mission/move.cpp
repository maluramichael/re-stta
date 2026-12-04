#include "mission/move.h"

#include "core/log.h"
#include "core/text.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <utility>

namespace restta::mission {

using game::units::OrderKind;
using game::units::Unit;
using game::units::UnitAnim;
using game::units::UnitId;
using game::units::UnitKind;
using game::units::UnitState;

namespace {

constexpr float kPi = 3.14159265358979323846f;

// Folgen: neues Ziel, wenn sich das verfolgte Ziel um mehr als so viele Ankunftsradien entfernt hat, spätestens alle
// kFollowTicks Ticks (eigene Regel, das Original folgt über die KI; Annahme).
constexpr float kFollowRetarget = 2.0f;
constexpr uint64_t kFollowTicks = 15;

float plane_len(vec3 v) { return std::sqrt(v.x * v.x + v.y * v.y); }
float plane_dist_sq(vec3 a, vec3 b) {
    const float dx = b.x - a.x, dy = b.y - a.y;
    return dx * dx + dy * dy;
}

// vec3_normalize_53ca50 in der Ebene: Länge 0 (oder NaN) bleibt unverändert.
vec3 normalize_plane(vec3 v) {
    const float s = v.x * v.x + v.y * v.y;
    if (s == 0.0f || s != s) return vec3{v.x, v.y, 0.0f};
    const float inv = 1.0f / std::sqrt(s);
    return vec3{v.x * inv, v.y * inv, 0.0f};
}

bool movable(const Unit& u) {
    return u.alive() && u.kind != UnitKind::Structure && u.kind != UnitKind::Object;
}

const char* order_name(OrderKind k) {
    switch (k) {
        case OrderKind::None: return "None";
        case OrderKind::Move: return "Move";
        case OrderKind::Attack: return "Attack";
        case OrderKind::Stop: return "Stop";
        case OrderKind::Hold: return "Hold";
        case OrderKind::Follow: return "Follow";
    }
    return "?";
}

const char* steer_name(nav::Steer s) {
    switch (s) {
        case nav::Steer::Toward: return "Toward";
        case nav::Steer::Arrive: return "Arrive";
        case nav::Steer::Arrived: return "Arrived";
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

}  // namespace

// ---------------------------------------------------------------- Werte

MoveParams move_params_from_attr(const game::units::AttrRecord& rec, float spd) {
    const game::units::AttrStats& s = rec.stats;
    MoveParams p;
    p.max_speed = (spd >= 0.0f ? spd : s.spd) * kSpeedFromSpd;
    // +0x18 = 1 / MASS (0x55c30c / Beschreibung +0x34), Beschleunigung = +0x40 * +0x18.
    // ABWEICHUNG: MASS 0 ergäbe im Original 1/0 (unendlich bzw. NaN mit FORCE 0); hier gilt dann FORCE selbst.
    p.acceleration = s.mass != 0.0f ? s.force * (1.0f / s.mass) : s.force;
    p.turn_rate = s.nhr;
    p.follow.radius = s.size;
    p.follow.advance_radius = s.intel;
    p.follow.arrive_radius = s.gnt;
    p.follow.brake_distance = s.arrival;
    return p;
}

MoveParams default_move_params(const Unit& u) {
    MoveParams p;
    // Annahme: Werte der Soldatentypen 118 bis 130 (st_db_attr.txt: SPD 30, MASS 85, FORCE 1120, SIZE 1,1,
    // NHR 6,94, INT 0,1, GNT 1,2, ARRIVAL 2,5); Unit::max_speed und Unit::radius gehen vor.
    p.max_speed = u.max_speed > 0.0f ? u.max_speed : 30.0f * kSpeedFromSpd;
    p.acceleration = 1120.0f / 85.0f;
    p.turn_rate = 6.94444444f;
    p.follow.radius = u.radius;
    p.follow.advance_radius = 0.1f;
    p.follow.arrive_radius = 1.2f;
    p.follow.brake_distance = 2.5f;
    return p;
}

// ---------------------------------------------------------------- Steuern

vec3 rotate_toward(vec3 a, vec3 b, float angle) {
    // 0x53c3e0: Winkel auf -pi..pi begrenzt; reicht er bis b (cos(Winkel) <= a·b), wird b übernommen.
    angle = std::clamp(angle, -kPi, kPi);
    const float c = std::cos(angle);
    const float dot = a.x * b.x + a.y * b.y;
    if (c <= dot) return vec3{b.x, b.y, 0.0f};
    // Drehsinn nach dem Kreuzprodukt; genau entgegengesetzt dreht links herum (im Original wählt die Drehung in 3D
    // eine eigene Achse, für Richtungen in der Ebene vermutet gleichwertig).
    const float cr = a.x * b.y - a.y * b.x;
    const float s = cr < 0.0f ? -std::sin(angle) : std::sin(angle);
    return vec3{a.x * c - a.y * s, a.x * s + a.y * c, 0.0f};
}

void steer_toward(Mover& m, vec3 pos, vec3 target, const MoveParams& p, float dt) {
    const vec3 dir = normalize_plane(vec3{target.x - pos.x, target.y - pos.y, 0.0f});
    const vec3 nd = rotate_toward(m.heading, dir, dt * p.turn_rate);
    const float dot = nd.x * dir.x + nd.y * dir.y;
    float speed = std::sqrt(m.velocity.x * m.velocity.x + m.velocity.y * m.velocity.y + m.velocity.z * m.velocity.z);
    const float a = p.acceleration * dt;
    if (dot > 0.0f) {
        // Richtung passt: bis zur Höchstgeschwindigkeit beschleunigen, darüber auf sie bremsen.
        if (speed < p.max_speed) {
            speed += a;
            if (!(speed <= p.max_speed)) speed = p.max_speed;
        } else {
            speed -= a;
            if (speed < p.max_speed) speed = p.max_speed;
        }
    } else {
        // Ziel seitlich oder hinten: bremsen; im Stand die Ausrichtung übernehmen (object_set_heading_49c470).
        speed -= a;
        if (speed <= 0.0f) {
            m.heading = nd;
            speed = 0.0f;
        }
    }
    m.velocity = vec3{speed * nd.x, speed * nd.y, 0.0f};
}

void steer_arrive(Mover& m, vec3 pos, vec3 target, float brake, const MoveParams& p, float dt) {
    if (!(brake > 0.0f)) {
        steer_toward(m, pos, target, p, dt);
        return;
    }
    const vec3 d{target.x - pos.x, target.y - pos.y, 0.0f};
    const float dist = plane_len(d);
    if (dist == 0.0f) {
        m.velocity = vec3{};
        return;
    }
    float want = dist / brake * p.max_speed;
    if (want > p.max_speed) want = p.max_speed;
    const float cur = std::sqrt(m.velocity.x * m.velocity.x + m.velocity.y * m.velocity.y + m.velocity.z * m.velocity.z);
    if (cur < want) want = std::min(want, cur + p.acceleration * dt);
    const vec3 dir{d.x / dist, d.y / dist, 0.0f};
    const vec3 nd = rotate_toward(m.heading, dir, dt * p.turn_rate);
    m.velocity = vec3{want * nd.x, want * nd.y, 0.0f};
}

void decay_velocity(Mover& m, const MoveParams& p, float dt) {
    const float len2 = m.velocity.x * m.velocity.x + m.velocity.y * m.velocity.y + m.velocity.z * m.velocity.z;
    if (!(len2 > 0.0f)) return;
    const float len = std::sqrt(len2);
    float nl = len - p.acceleration * dt;
    if (nl < 0.0f) nl = 0.0f;
    m.velocity = m.velocity * (nl / len);
}

// ---------------------------------------------------------------- System

MovementSystem::MovementSystem(const nav::NavMesh* mesh, GroundFn ground, const ai::FormationFile* formations)
    : mesh_(mesh), ground_(std::move(ground)) {
    if (formations) {
        formations_ = *formations;
        for (ai::Formation& f : formations_.formations) ai::prepare_formation(f);
    }
    if (mesh_) los_ = nav::mesh_line_of_sight(*mesh_);
    if (debug::Registry* r = debug::active()) register_debug(*r);
}

void MovementSystem::register_debug(debug::Registry& reg) {
    reg_orders_ = debug::Registration(
        reg, reg.add("orders", "orders: Aufträge und Bewegung der Einheiten (Ziel, Route, Geschwindigkeit)",
                     [this](const debug::Args& a, debug::Output& out) { return debug_orders(a, out); }));
    reg_path_ = debug::Registration(
        reg, reg.add("path", "path X,Y,Z X,Y,Z [KLASSE] [BREITE]: Wegsuche auf dem Wegnetz (Regionen, Länge)",
                     [this](const debug::Args& a, debug::Output& out) { return debug_path(a, out); }));
}

const UnitMove* MovementSystem::state(UnitId id) const {
    const auto it = moves_.find(id);
    return it == moves_.end() ? nullptr : &it->second;
}

MoveParams MovementSystem::params_for(const Unit& u) const {
    if (params_fn_) return params_fn_(u);
    if (attr_ && game::units::valid_type(u.type)) {
        if (const game::units::AttrRecord* rec = attr_->find(u.type)) {
            const float spd = u.max_speed > 0.0f ? u.max_speed / kSpeedFromSpd : -1.0f;
            return move_params_from_attr(*rec, spd);
        }
    }
    return default_move_params(u);
}

const ai::Formation* MovementSystem::formation_by_index(int index) const {
    if (index < 0 || static_cast<size_t>(index) >= formation_names_.size()) return nullptr;
    // Namen wie die Prog-Suche (Nachricht 0x12f) in genauer Schreibung.
    return formations_.find(formation_names_[static_cast<size_t>(index)]);
}

void MovementSystem::build_route(const Unit& u, UnitMove& m) {
    m.route = nav::Route{};
    m.route.target = m.target;
    m.progress = 0;
    m.straight = false;
    m.no_path = false;
    if (!mesh_) {
        m.straight = true;
        return;
    }
    std::optional<nav::RegionIndex> rs = mesh_->region_at(u.position);
    if (!rs && m.region != nav::kNoIndex) rs = m.region;
    const std::optional<nav::RegionIndex> rg = mesh_->region_at(m.target);
    if (!rs || !rg) {
        // ABWEICHUNG: Steht die Einheit oder das Ziel außerhalb des Wegnetzes, bewegt sich die Einheit im Original
        // nicht (entry_87_message_49d710 kehrt ohne Region zurück, node_list_rebuild_49cef0 scheitert ohne Ziel).
        // Hier fährt sie geradeaus, damit eine knapp neben dem Netz angelegte Einheit nicht für immer steht.
        m.straight = true;
        log::info("Bewegung: Einheit %u %s außerhalb des Wegnetzes, fährt geradeaus", u.id,
                  rs ? "Ziel" : "Start");
        return;
    }
    nav::PathQuery q;
    q.start = mesh_->region(*rs).node;
    q.goal = mesh_->region(*rg).node;
    q.from = u.position;
    q.to = m.target;
    q.max_cost_class = m.params.max_cost_class;
    q.min_width = m.params.follow.radius;
    const nav::PathResult r = search_.find(*mesh_, q);
    if (!r.found) {
        m.no_path = true;
        m.active = false;
        log::info("Bewegung: kein Weg für Einheit %u von Knoten %d nach %d", u.id, mesh_->node(q.start).id,
                  mesh_->node(q.goal).id);
        return;
    }
    m.route.nodes = r.nodes;
}

void MovementSystem::start_move(Unit& u, UnitMove& m, vec3 target, vec3 facing) {
    m.target = target;
    m.facing = facing;
    m.active = true;
    m.params = params_for(u);
    build_route(u, m);
    if (m.no_path) {
        // Ohne Weg bleibt die Einheit stehen; der Auftrag ist erledigt (node_list_rebuild_49cef0 liefert 0).
        if (u.order.kind == OrderKind::Move) u.order.kind = OrderKind::None;
        m.kind = u.order.kind;
    }
}

void MovementSystem::take_orders(game::units::UnitList& units, uint64_t tick) {
    // Neue Move-Aufträge, gruppiert nach serial, Punkt und Formation (mehrere CommandSinks zählen ihre serial je für
    // sich; serial 0 heißt ohne Befehl geschrieben, etwa von der KI, und bleibt einzeln).
    std::vector<std::vector<Unit*>> groups;
    const auto add_to_group = [&groups](Unit& u) {
        if (u.order.serial != 0) {
            for (std::vector<Unit*>& g : groups) {
                const game::units::UnitOrder& o = g.front()->order;
                if (o.serial == u.order.serial && o.point == u.order.point && o.formation == u.order.formation) {
                    g.push_back(&u);
                    return;
                }
            }
        }
        groups.push_back({&u});
    };
    units.for_each([&](Unit& u) {
        if (!movable(u)) {
            moves_.erase(u.id);
            if (!u.alive()) u.velocity = vec3{};
            return;
        }
        auto [it, fresh] = moves_.try_emplace(u.id);
        UnitMove& m = it->second;
        if (fresh) {
            m.serial = u.order.serial;
            m.kind = OrderKind::None;  // ein schon erteilter Auftrag wird unten übernommen
            m.mover.heading = vec3{std::cos(u.yaw), std::sin(u.yaw), 0.0f};
            m.mover.velocity = vec3{u.velocity.x, u.velocity.y, 0.0f};
            m.params = params_for(u);
        }
        const bool changed = fresh ? u.order.kind != OrderKind::None
                                   : u.order.serial != m.serial || u.order.kind != m.kind ||
                                         (u.order.kind == OrderKind::Move && !(u.order.point == m.order_point));
        // Folgen: Ziel nachführen.
        if (!changed && m.kind == OrderKind::Follow) {
            const Unit* t = units.find(u.order.target);
            if (!t || !t->alive()) {
                u.order.kind = OrderKind::None;
                m.kind = OrderKind::None;
                m.active = false;
                return;
            }
            const float lim = kFollowRetarget * m.params.follow.arrive_radius;
            if (plane_dist_sq(t->position, m.target) > lim * lim || tick >= m.follow_tick + kFollowTicks) {
                m.follow_tick = tick;
                if (plane_dist_sq(t->position, m.target) > 0.0001f) start_move(u, m, t->position, vec3{});
            }
            return;
        }
        if (!changed) return;
        m.serial = u.order.serial;
        m.kind = u.order.kind;
        m.order_point = u.order.point;
        switch (u.order.kind) {
            case OrderKind::Move: add_to_group(u); break;
            case OrderKind::Stop:
                // "Stop pressed": Route verwerfen, ausrollen (vec3_decay_length_49c690), Auftrag erledigt.
                m.active = false;
                m.route = nav::Route{};
                u.order.kind = OrderKind::None;
                m.kind = OrderKind::None;
                break;
            case OrderKind::Follow: {
                const Unit* t = units.find(u.order.target);
                m.follow_tick = tick;
                if (t && t->alive()) {
                    start_move(u, m, t->position, vec3{});
                } else {
                    u.order.kind = OrderKind::None;
                    m.kind = OrderKind::None;
                    m.active = false;
                }
                break;
            }
            case OrderKind::Hold:
            case OrderKind::Attack:
            case OrderKind::None:
                // Hold und Attack bewegen hier nicht (Waffen bzw. KI); eine laufende Fahrt rollt aus.
                m.active = false;
                m.route = nav::Route{};
                break;
        }
    });

    // ABWEICHUNG (Integration Welle 8): Ist der Platz vom Befehlspunkt aus nicht frei (Bewegungstest), nimmt das
    // Original den Befehlspunkt selbst. Die Engine trennt Einheiten nicht; in schmalen Regionen standen so alle
    // Soldaten auf einem Punkt und blieben dort, weil die nächste Bewegung die Abstände zum Schwerpunkt übernimmt
    // (Lauf C1M2). Hier wird der Versatz bis zu dreimal halbiert, erst dann gilt der Befehlspunkt.
    int fell_back = 0;  // Plätze auf dem Befehlspunkt (Logzeile je Befehl)
    const auto fit_slot = [this, &fell_back](vec3 point, vec3 slot) {
        if (!mesh_ || !los_) return slot;
        vec3 off{slot.x - point.x, slot.y - point.y, slot.z - point.z};
        for (int k = 0; k < 4; ++k) {
            const vec3 s{point.x + off.x, point.y + off.y, point.z + off.z};
            if (los_(point, s)) return s;
            off = off * 0.5f;
        }
        ++fell_back;
        return point;
    };
    for (std::vector<Unit*>& group : groups) {
        const game::units::UnitOrder o = group.front()->order;
        fell_back = 0;
        struct Report {
            const int& n;
            size_t size;
            ~Report() {
                if (n > 0) log::info("Bewegung: %d von %zu Plätzen nicht frei, Befehlspunkt", n, size);
            }
        } report{fell_back, group.size()};
        if (group.size() == 1) {
            start_move(*group.front(), moves_[group.front()->id], o.point, o.facing);
            continue;
        }
        // Anführer nach vorn. ABWEICHUNG: Das Original nimmt die Einheit mit dem Schlüssel des Aufrufers (HUD: 0) bzw.
        // dem größten Feld +0x58 (vermutet Rang) und sortiert die übrigen per qsort danach absteigend (0x492370); hier
        // der Leutnant (UnitLeader), sonst die kleinste Kennung, die übrigen nach Kennung.
        std::stable_sort(group.begin(), group.end(), [](const Unit* a, const Unit* b) { return a->id < b->id; });
        const auto lead = std::find_if(group.begin(), group.end(),
                                       [](const Unit* u) { return u->has(game::units::UnitLeader); });
        if (lead != group.end()) std::rotate(group.begin(), lead, lead + 1);
        const Unit& leader = *group.front();
        const size_t n = group.size();
        const ai::Formation* f = formation_by_index(o.formation);
        if (f && f->count > 0 && !f->slots.empty()) {
            // formation_apply_492390: Plätze mit der Drehung von der Blickrichtung des Platzes 0 zur Blickrichtung
            // facing; ohne facing die Richtung vom Anführer zum Ziel (vermutet, der HUD-Aufruf ist nicht gelesen).
            vec3 facing = normalize_plane(o.facing);
            if (facing.x == 0.0f && facing.y == 0.0f)
                facing = normalize_plane(vec3{o.point.x - leader.position.x, o.point.y - leader.position.y, 0.0f});
            const vec3 base = normalize_plane(f->slots[0].orientation);
            float angle = 0.0f;
            if ((facing.x != 0.0f || facing.y != 0.0f) && (base.x != 0.0f || base.y != 0.0f))
                angle = std::atan2(facing.y, facing.x) - std::atan2(base.y, base.x);
            const float c = std::cos(angle), s = std::sin(angle);
            const auto rot = [&](vec3 v) { return vec3{v.x * c - v.y * s, v.x * s + v.y * c, v.z}; };
            for (size_t i = 0; i < n; ++i) {
                Unit& u = *group[i];
                UnitMove& m = moves_[u.id];
                const size_t slots = std::min<size_t>({static_cast<size_t>(f->count), f->slots.size(),
                                                       static_cast<size_t>(kFormationGroupMax)});
                if (i >= slots) {
                    // ABWEICHUNG: Einheiten über der Platzzahl bekommen im Original keine Nachricht 0x24b; hier fahren
                    // sie zum Befehlspunkt.
                    start_move(u, m, o.point, o.facing);
                    continue;
                }
                const vec3 off = rot(f->slots[i].offset);
                vec3 slot{o.point.x + off.x, o.point.y + off.y, o.point.z + off.z};
                // ABWEICHUNG: Den Bewegungstest trace_point_move_4a0350 ersetzt hier: Platz außerhalb des Netzes oder
                // nicht frei vom Befehlspunkt aus ergibt den Befehlspunkt.
                slot = fit_slot(o.point, slot);
                start_move(u, m, slot, rot(f->slots[i].orientation));
            }
            continue;
        }
        // unitman_formation_create_492a40: Anordnung um den Anführer (sonst um den Schwerpunkt) an den Zielpunkt
        // übertragen; schlägt der Bewegungstest fehl, gilt der Zielpunkt selbst.
        vec3 centre;
        if (leader.has(game::units::UnitLeader)) {
            centre = leader.position;
        } else {
            for (const Unit* u : group) centre = centre + u->position;
            centre = centre * (1.0f / static_cast<float>(n));
        }
        for (size_t i = 0; i < n; ++i) {
            Unit& u = *group[i];
            UnitMove& m = moves_[u.id];
            if (i >= static_cast<size_t>(kFormationGroupMax)) {
                start_move(u, m, o.point, o.facing);
                continue;
            }
            const vec3 d{u.position.x - centre.x, u.position.y - centre.y, u.position.z - centre.z};
            vec3 slot{o.point.x + d.x, o.point.y + d.y, o.point.z + d.z};
            slot = fit_slot(o.point, slot);
            start_move(u, m, slot, o.facing);
        }
    }
}

void MovementSystem::step_unit(Unit& u, UnitMove& m, game::EventQueue& events, float dt, uint64_t tick) {
    (void)tick;
    if (mesh_) {
        if (const std::optional<nav::RegionIndex> r = mesh_->region_at(u.position)) m.region = *r;
    }
    if (m.active) {
        nav::FollowStep s;
        const bool routed = mesh_ && !m.straight && !m.route.empty();
        if (!routed) {
            s = nav::route_end(m.route, u.position, m.params.follow, 0);
        } else {
            uint32_t idx = m.region != nav::kNoIndex ? m.route.index_of(mesh_->region(m.region).node) : nav::kNoIndex;
            if (idx == nav::kNoIndex && m.region != nav::kNoIndex) {
                // Region nicht auf der Route (abgedrängt): neu suchen von der Region der Einheit zum letzten Eintrag
                // (Zweig L_49dd63 in 0x49d710; Zielpunkt bleibt, Kosten zum Ziel über den Zielknoten).
                nav::PathQuery q;
                q.start = mesh_->region(m.region).node;
                q.goal = m.route.nodes.back();
                q.from = u.position;
                q.max_cost_class = m.params.max_cost_class;
                q.min_width = m.params.follow.radius;
                const nav::PathResult r = search_.find(*mesh_, q);
                if (r.found) {
                    m.route.nodes = r.nodes;
                    idx = 0;
                } else {
                    m.active = false;
                    m.no_path = true;
                }
            }
            if (!m.active) {
                s.steer = nav::Steer::Arrived;
            } else if (idx == nav::kNoIndex) {
                // ABWEICHUNG: außerhalb des Netzes ohne bekannte Region geradeaus zum Ziel (Original: kein Schritt).
                s = nav::route_end(m.route, u.position, m.params.follow, 0);
            } else {
                s = nav::follow_route(*mesh_, m.route, idx, u.position, m.params.follow, los_);
            }
        }
        if (m.active) {
            m.steer = s.steer;
            m.steer_point = s.point;
            m.progress = s.index;
            switch (s.steer) {
                case nav::Steer::Toward: steer_toward(m.mover, u.position, s.point, m.params, dt); break;
                case nav::Steer::Arrive:
                    steer_arrive(m.mover, u.position, s.point, m.params.follow.brake_distance, m.params, dt);
                    break;
                case nav::Steer::Arrived:
                    // Nachricht 0x17 an die Einheit: Auftrag erledigt; die Geschwindigkeit rollt ab dem nächsten
                    // Schritt aus.
                    m.active = false;
                    m.route = nav::Route{};
                    if (u.order.kind == OrderKind::Move) {
                        u.order.kind = OrderKind::None;
                        m.kind = OrderKind::None;
                        events.push(game::EventKind::UnitArrived, u.id);
                    }
                    break;
            }
        } else if (m.no_path && u.order.kind == OrderKind::Move) {
            u.order.kind = OrderKind::None;
            m.kind = OrderKind::None;
        }
    } else {
        decay_velocity(m.mover, m.params, dt);
    }
    u.position.x += m.mover.velocity.x * dt;
    u.position.y += m.mover.velocity.y * dt;
    if (ground_) {
        if (const std::optional<float> z = ground_(u.position.x, u.position.y)) u.position.z = *z;
    }
    // object_heading_from_velocity_49c650: Ausrichtung aus der Geschwindigkeit, wenn sie nicht 0 ist.
    const vec3 h = normalize_plane(m.mover.velocity);
    if (h.x != 0.0f || h.y != 0.0f) m.mover.heading = h;
}

void MovementSystem::finish_unit(Unit& u, UnitMove& m, game::EventQueue& events, uint64_t tick, vec3 old_pos,
                                 float old_yaw) {
    u.velocity = m.mover.velocity;
    const float speed2 = u.velocity.x * u.velocity.x + u.velocity.y * u.velocity.y + u.velocity.z * u.velocity.z;
    const bool fast = !(speed2 < kStoppedSpeedSq);
    if (fast) {
        m.moving = true;
    } else if (m.moving) {
        m.moving = false;
        events.push(game::EventKind::UnitStopped, u.id);
    }
    const float yaw = std::atan2(m.mover.heading.y, m.mover.heading.x);
    if (std::fabs(yaw - u.yaw) > 1e-6f) u.yaw = yaw;
    if (u.state == UnitState::Idle || u.state == UnitState::Moving)
        u.state = (fast || m.active) ? UnitState::Moving : UnitState::Idle;
    // Animationswunsch nur zwischen Idle, Walk und Run (Feuer, Treffer, Tod setzen andere Systeme).
    if (u.anim == UnitAnim::Idle || u.anim == UnitAnim::Walk || u.anim == UnitAnim::Run) {
        UnitAnim want = UnitAnim::Idle;
        // Annahme: Laufen ab der halben Höchstgeschwindigkeit (die Schwellen des Zustandsautomaten
        // unit_anim_state_update_4213a0 sind im Nachbau naked asm und nicht gelesen).
        if (fast) want = std::sqrt(speed2) >= 0.5f * m.params.max_speed ? UnitAnim::Run : UnitAnim::Walk;
        u.set_anim(want, tick);
    }
    if (u.position.x != old_pos.x || u.position.y != old_pos.y || u.position.z != old_pos.z)
        u.draw_position.store(tick, u.position);
    if (u.yaw != old_yaw) u.draw_yaw.store(tick, game::units::Heading{u.yaw});
}

void MovementSystem::tick(game::units::UnitList& units, game::EventQueue& events, const FrameTime& time,
                          uint64_t tick) {
    units_ = &units;
    take_orders(units, tick);
    units.for_each([&](Unit& u) {
        if (!movable(u)) return;
        const auto it = moves_.find(u.id);
        if (it == moves_.end()) return;
        UnitMove& m = it->second;
        // Ausrichtung von außen geändert (Waffen, Skript): übernehmen, solange die Einheit steht.
        if (!m.moving && std::fabs(std::atan2(m.mover.heading.y, m.mover.heading.x) - u.yaw) > 1e-4f)
            m.mover.heading = vec3{std::cos(u.yaw), std::sin(u.yaw), 0.0f};
        const vec3 old_pos = u.position;
        const float old_yaw = u.yaw;
        // Teilschritte wie time_step_5cee0c_49ea90 über die mittlere Tickdauer (store_frame_time_49ea60).
        SubStepper steps(SubStepper::kLower15, SubStepper::kUpper15, SubStepper::kStep15);
        steps.start(time.seconds_avg);
        double dt = 0.0, inv = 0.0;
        while (steps.next(dt, inv)) step_unit(u, m, events, static_cast<float>(dt), tick);
        finish_unit(u, m, events, tick, old_pos, old_yaw);
    });
    for (auto it = moves_.begin(); it != moves_.end();) {
        if (!units.find(it->first)) it = moves_.erase(it);
        else ++it;
    }
}

// ---------------------------------------------------------------- Debug

debug::Outcome MovementSystem::debug_orders(const debug::Args& args, debug::Output& out) const {
    (void)args;
    if (!units_) {
        out.line("einheiten: 0 (noch kein Tick)");
        return debug::Outcome::done();
    }
    int shown = 0;
    units_->for_each([&](const Unit& u) {
        const auto it = moves_.find(u.id);
        const UnitMove* m = it == moves_.end() ? nullptr : &it->second;
        const float speed = std::sqrt(u.velocity.x * u.velocity.x + u.velocity.y * u.velocity.y);
        if (u.order.kind == OrderKind::None && speed * speed < kStoppedSpeedSq && !(m && (m->active || m->no_path)))
            return;
        ++shown;
        char buf[512];
        int len = std::snprintf(buf, sizeof buf, "einheit %u \"%s\": auftrag %s #%u", u.id, u.label.c_str(),
                                order_name(u.order.kind), u.order.serial);
        const auto add = [&](const char* fmt, auto... v) {
            if (len >= 0 && static_cast<size_t>(len) < sizeof buf)
                len += std::snprintf(buf + len, sizeof buf - static_cast<size_t>(len), fmt, v...);
        };
        if (m && m->active) {
            add(", ziel %.2f,%.2f,%.2f", static_cast<double>(m->target.x), static_cast<double>(m->target.y),
                static_cast<double>(m->target.z));
            if (m->straight || m->route.empty()) add(", route geradeaus");
            else add(", route %u/%zu", m->progress + 1, m->route.nodes.size());
            add(", steuer %s %.2f,%.2f", steer_name(m->steer), static_cast<double>(m->steer_point.x),
                static_cast<double>(m->steer_point.y));
        } else if (m && m->no_path) {
            add(", kein weg");
        }
        add(", v %.2f m/s, lage %.2f,%.2f,%.2f", static_cast<double>(speed), static_cast<double>(u.position.x),
            static_cast<double>(u.position.y), static_cast<double>(u.position.z));
        out.line(buf);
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
            out.print("%s: %.2f,%.2f,%.2f region %u knoten %d", key, static_cast<double>(p.x),
                      static_cast<double>(p.y), static_cast<double>(p.z), *r, mesh_->node(mesh_->region(*r).node).id);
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
            i + 2 >= r.nodes.size() ? nav::portal_point_toward(*mesh_, r.nodes[i], r.nodes[i + 1], prev, *b, 0.0f)
                                    : nav::portal_point(*mesh_, r.nodes[i], r.nodes[i + 1], prev, 0.0f);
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

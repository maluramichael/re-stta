// Bewegung der Einheiten im Einsatz (Köpfe in move.h).
//
// Im Original bewegt ein eigenes Objekt der Klasse 0x87 (Beweger, Nachrichtenfunktion entry_87_message_49d710 STTA
// 0x49d710, angelegt in uniman_create_unit_497420 STTA 0x497420) jede Einheit. Belegt aus dem Nachbau:
// - Zeit: Je Bild nimmt der Beweger die mittlere Bildzeit (store_frame_time_49ea60 STTA 0x49ea60 nach 0x5cee0c) und
//   zerlegt sie in Teilschritte von höchstens 1/15 s (time_step_5cee0c_49ea90 STTA 0x49ea90, dt nach 0x5cee10). Er
//   nutzt also Sekunden, nicht den Zeitfaktor g_time_scale. Hier: FrameTime::seconds_avg mit SubStepper(kLower15,
//   kUpper15, kStep15); bei 30 Ticks je Sekunde ein Teilschritt von 1/30 s. Das ist dieselbe Strecke wie max_speed mal
//   FrameTime::scale mal 0,03 (architektur.md 4).
// - Werte (Beschreibung des Bewegers in 0x497420, Spalten aus units/st_db_attr.txt): Höchstgeschwindigkeit +0x44 = SPD
//   der Einheit mal 0,2777778 (0x55c4a0, km/h zu m/s); Beschleunigung +0x40 mal +0x18 = FORCE / MASS des Typs; Drehrate
//   +0x84 = NHR (rad/s); Radius +0x10 = SIZE des Typs; +0x4c = INT, +0x50 = GNT, +0x48 = ARRIVAL (siehe nav/path.h).
// - Pro Teilschritt: Region unter der Einheit (find_entry_containing_point_488dc0), Route ab dieser Region abfahren
//   (nav::follow_route), Steuern (object_steer_toward_49c720 STTA 0x49c720, object_steer_arrive_49c880 STTA 0x49c880),
//   ohne Route die Geschwindigkeit um Beschleunigung mal dt verkürzen (vec3_decay_length_49c690 STTA 0x49c690), Lage +=
//   Geschwindigkeit mal dt, Ausrichtung aus der Geschwindigkeit (object_heading_from_velocity_49c650 STTA 0x49c650).
//   Gesteuert wird in der Ebene (Beweger +0x7c Bit 0 beim Anlegen gesetzt); die Höhe kommt nach den Teilschritten vom
//   Boden (ground_height_objects_488fd0 STTA 0x488fd0, Aufruf 0x49e527): Gitter und nur die Weltobjekte, die der
//   Knoten der Region unter der Einheit nennt (world/ground_height.h, set_object_ground).
// - Region unter der Einheit (Beweger +0x9c): Der Wandtest fn_49fc60 reicht den Knoten über die Portale weiter. Hier
//   gilt die bisherige Region, solange sie die Einheit enthält, dann eine Nachbarregion über ein Portal, erst dann die
//   Suche nach der Höhe (find_entry_containing_point_488dc0).
// - Halt: speed_sq_below_limit_4e83a0 STTA 0x4e83a0 (C1M1A "Player stopped") prüft das Quadrat der Geschwindigkeit
//   gegen 0,125 (0x55c55c). Darunter gilt die Einheit als stehend; das System meldet UnitStopped, sobald eine Einheit
//   nach einer Bewegung darunter fällt.
// - Formationen: formation_apply_492390 STTA 0x492390 (benannte Formation) und unitman_formation_create_492a40 STTA
//   0x492a40 (ohne Formation: Anordnung um den Anführer bzw. den Schwerpunkt bleibt erhalten).
//
// Trennen der Einheiten (Paket w9-trennen). Im Original schiebt der Beweger je Teilschritt: Lage += Geschwindigkeit mal
// dt, dann object_steer_avoid_49cc60 STTA 0x49cc60, dessen Summe sofort zur Lage addiert wird (0x49d710, Zweige mit und
// ohne Route), erst danach der Wandtest fn_49fc60. Die Geschwindigkeit bleibt, wie sie ist.
// - Wer: Das Raster liefert Einheiten, deren Typflags passen (uniman_create_unit_497420: Maske +0x38 = Flag 0x200000
// mal
//   2, also fragt nur ein Typ mit 0x200000 und findet nur Typen mit 0x400000; ohne Beweger, Flag 0x80000, ruft
//   node_pair_call_49c440 nichts). Flag 0x40000000 fehlt: Beweger +0x7c Bit 0x10, die Einheit schiebt niemanden.
//   Das Raster prüft die Flags der Einheit (+0x18, beim Anlegen aus dem Typ). Skripte löschen dort 0x400000: die
//   Einheit wird nicht mehr gefunden und schiebt niemanden (UnitPassable; C1M5 0x4b7dc0).
// - Paar (repel_accumulate_49cb30 STTA 0x49cb30): Radien +0x10 = SIZE, Abstand d in 3D. Ist d < ra + rb, bekommt die
//   gerade bewegte Einheit (d - ra - rb) * 0,5 / d (0x55c308) mal Vektor zum Nachbarn, in der Ebene: die halbe
//   Überlappung vom Nachbarn weg. d == 0 schiebt dort gar nicht.
// - Veto (Nachricht 0x2f an das Gehirn der bewegten Einheit): Soldaten (0x413930, Zweig 0x413f06) weichen Freunden
//   immer, Gegnern nur, wenn deren MASS (Einheit +0x9c) größer als die eigene ist; Bugs (bug_message_431da0, Zweig
//   0x432068) weichen niemandem, der leichter ist. "Gegner" ist die Maske aus Antwort 0x123 (Deutung vermutet).
// - Verdrängt im Stand (0x49d710, Zweig 0x49e08c): Der Beweger merkt sich den Platz (+0x7c Bit 0x80) und läuft zurück,
//   sobald ihn niemand mehr berührt (node_list_rebuild_49cef0).
//
// Hinderniskugeln (Paket w10-wegnetz). object_steer_avoid_49cc60 holt außerdem den Schub der Kugeln des Wegnetzes
// (nav/obstacles.h, jeder Beweger) und lenkt um sie herum; der Schub wird mit dem der Einheiten zur Lage addiert.
// - Zwei und mehr Kugeln: Ausrichtung höchstens um Drehrate mal dt zur Schubrichtung drehen.
// - Genau eine Kugel: Ausrichtung sofort quer zur Richtung n von der Kugelmitte zur um den Schub versetzten Einheit,
//   Drehsinn nach cross(Schub, Ausrichtung): >= 0 ergibt (-n.y, n.x), sonst (n.y, -n.x). Die Seite liegt so von der
//   Kugel weg.
// - Der Betrag der Geschwindigkeit bleibt, sie zeigt entlang der neuen Ausrichtung.
// Steuerblock 0x20 der Skripte (belegt, Kostenklasse): c1m7_enable_sigma5_4d1c00 schickt Nachricht 0x20 mit 4 an den
// Beweger (Einheit +0xc8); in dessen Sprungtabelle 0x49e840 führt 0x20 nach L_49e774: Wert über 7 wird 4, dann nach
// route +0x38 (höchste Kostenklasse der Wegsuche). 0x21 (L_49e766) liest sie.
//
#include "mission/move.h"

#include "core/log.h"
#include "core/zones.h"
#include "game/rhino_charge.h"
#include "mission/move_detail.h"
#include "nav/obstacles.h"
#include "world/ground_height.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace restta::mission {

using game::units::OrderKind;
using game::units::Unit;
using game::units::UnitAnim;
using game::units::UnitId;
using game::units::UnitState;
using move_detail::kPi;
using move_detail::movable;
using move_detail::normalize_plane;
using move_detail::plane_len;
using move_detail::tangible;

namespace {

// Zwischenbilder nach den Teilschritten: Lage und Gieren, wenn sie sich seit dem Beginn des Ticks geändert haben.
void store_draw(Unit& u, uint64_t tick, vec3 old_pos, float old_yaw) {
    if (u.position.x != old_pos.x || u.position.y != old_pos.y || u.position.z != old_pos.z)
        u.draw_position.store(tick, u.position);
    if (u.yaw != old_yaw) u.draw_yaw.store(tick, game::units::Heading{u.yaw});
}

}  // namespace

// System

MovementSystem::MovementSystem(const nav::NavMesh* mesh, GroundFn ground, const ai::FormationFile* formations)
    : mesh_(mesh), ground_(std::move(ground)) {
    if (formations) {
        formations_ = *formations;
        for (ai::Formation& f : formations_.formations) ai::prepare_formation(f);
    }
    if (mesh_) los_ = nav::mesh_line_of_sight(*mesh_);
    if (debug::Registry* r = debug::active()) register_debug(*r);
}

const UnitMove* MovementSystem::state(UnitId id) const {
    const auto it = moves_.find(id);
    return it == moves_.end() ? nullptr : &it->second;
}

void MovementSystem::set_object_ground(const world::World* world) {
    world_ = world;
    region_objects_.clear();
    if (!world_ || !mesh_) return;
    const world::InstanceNames names(world_->map());
    region_objects_.resize(mesh_->regions().size());
    size_t named = 0, found = 0;
    for (size_t r = 0; r < region_objects_.size(); ++r) {
        const nav::NavNode& node = mesh_->node(mesh_->region(static_cast<nav::RegionIndex>(r)).node);
        region_objects_[r] = names.resolve(node.objects);
        named += node.objects.size();
        found += region_objects_[r].size();
    }
    log::info("Bewegung: Bodenhöhe nach den Wegnetzknoten, %zu von %zu Objekten der F-Zeilen gefunden", found, named);
}

void MovementSystem::set_max_cost_class(UnitId id, uint32_t cls) {
    if (cls > kMaxCostClassSetting) cls = kCostClassFallback;  // L_49e774
    cost_class_[id] = cls;
    if (const auto it = moves_.find(id); it != moves_.end()) it->second.params.max_cost_class = cls;
}

MoveParams MovementSystem::params_for(const Unit& u) const {
    MoveParams p = params_base(u);
    if (const auto it = cost_class_.find(u.id); it != cost_class_.end()) p.max_cost_class = it->second;
    if (u.charging) {  // rhino charge (game/rhino_charge.h)
        p.max_speed *= game::kChargeSpeedFactor;
        p.acceleration *= game::kChargeForceFactor;
    }
    p.max_speed *= u.factors.of(game::units::UnitStat::Speed);
    return p;
}

MoveParams MovementSystem::params_base(const Unit& u) const {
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
    const nav::RegionIndex under = region_under(m, u.position);
    const std::optional<nav::RegionIndex> rs =
        under != nav::kNoIndex ? std::optional<nav::RegionIndex>(under) : std::nullopt;
    const std::optional<nav::RegionIndex> rg = mesh_->region_at(m.target);
    // An order that approaches a target beside the net finds no path, as in the original (node_list_rebuild_49cef0).
    // The straight drive below would lead the soldier through the walls.
    if (rs && !rg && approaches(u)) {
        m.no_path = true;
        m.active = false;
        return;
    }
    if (!rs || !rg) {
        // ABWEICHUNG: Steht die Einheit oder das Ziel außerhalb des Wegnetzes, bewegt sich die Einheit im Original
        // nicht (entry_87_message_49d710 kehrt ohne Region zurück, node_list_rebuild_49cef0 scheitert ohne Ziel).
        // Hier fährt sie geradeaus, damit eine knapp neben dem Netz angelegte Einheit nicht für immer steht.
        m.straight = true;
        log::info("Bewegung: Einheit %u %s außerhalb des Wegnetzes, fährt geradeaus", u.id, rs ? "Ziel" : "Start");
        return;
    }
    nav::PathQuery q;
    q.start = mesh_->region(*rs).node;
    q.goal = mesh_->region(*rg).node;
    q.from = u.position;
    q.to = m.target;
    q.max_cost_class = m.params.max_cost_class;
    q.min_width = m.params.follow.radius;
    const prof::Scope zone(prof::Zone::Paths);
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
    m.blocked = false;
    m.returning = false;
    m.home.reset();
    m.best_distance = 1e30f;
    m.stall = 0;
    m.orbit = 0;
    m.orbit_best = 1e30f;
    m.params = params_for(u);
    build_route(u, m);
    if (m.no_path) {
        // Ohne Weg bleibt die Einheit stehen; der Auftrag ist erledigt (node_list_rebuild_49cef0 liefert 0).
        if (u.order.kind == OrderKind::Move) u.order.kind = OrderKind::None;
        m.kind = u.order.kind;
    }
}

bool MovementSystem::walkable(vec3 from, vec3 to) const {
    // Ohne Netz oder von außerhalb des Netzes gibt es keine Wand.
    if (!mesh_ || !los_ || !mesh_->region_at(from)) return true;
    return los_(from, to).has_value();
}

bool MovementSystem::fits(vec3 p, vec3 step) const {
    return walkable(p, vec3{p.x + step.x, p.y + step.y, p.z});
}

// Richtung der Ringkante i der Region (von der Ecke davor zur Ecke i), in der Ebene.
vec3 MovementSystem::edge_direction(const nav::NavRegion& r, size_t i) const {
    const vec3 a = mesh_->node(r.corners[(i + r.corners.size() - 1) % r.corners.size()]).pos;
    const vec3 b = mesh_->node(r.corners[i]).pos;
    return normalize_plane(vec3{b.x - a.x, b.y - a.y, 0.0f});
}

void MovementSystem::finish_route(Unit& u, UnitMove& m, game::EventQueue& events) {
    // Nachricht 0x17 an die Einheit: Auftrag erledigt.
    m.active = false;
    m.returning = false;
    m.route = nav::Route{};
    if (u.order.kind == OrderKind::Move) {
        u.order.kind = OrderKind::None;
        m.kind = OrderKind::None;
        events.push(game::EventKind::UnitArrived, u.id);
    }
}

vec3 MovementSystem::shift(Unit& u, const UnitMove& m, vec3 step) const {
    if (!fits(u.position, step)) step = wall_slide(u.position, m, step);
    u.position.x += step.x;
    u.position.y += step.y;
    return step;
}

vec3 MovementSystem::wall_slide(vec3 p, const UnitMove& m, vec3 step) const {
    // Der Wandtest fn_49fc60 gleitet an der Wand entlang: den Anteil in Richtung einer Wand der eigenen Region
    // nehmen, den längsten, der passt.
    vec3 best;
    float best_len = 0.0f;
    if (mesh_ && m.region != nav::kNoIndex) {
        const nav::NavRegion& r = mesh_->region(m.region);
        for (size_t i = 0; i < r.edges.size(); ++i) {
            if (r.edges[i].portal()) continue;
            const vec3 e = edge_direction(r, i);
            const float along = step.x * e.x + step.y * e.y;
            const vec3 v{e.x * along, e.y * along, 0.0f};
            if (std::fabs(along) > best_len && fits(p, v)) {
                best = v;
                best_len = std::fabs(along);
            }
        }
    }
    if (best_len != 0.0f) return best;
    for (const vec3 v : {vec3{step.x, 0.0f, 0.0f}, vec3{0.0f, step.y, 0.0f}})
        if (fits(p, v)) return v;
    return best;
}

vec3 MovementSystem::drive_step(Unit& u, const UnitMove& m, vec3 step) const {
    const vec3 done = shift(u, m, step);
    if (done.x != 0.0f || done.y != 0.0f) return done;
    // In einer Ecke gefangen: die kleinste Drehung des Schritts, die passt (der Wandtest lenkt im Original auch die
    // Ausrichtung um, 0x49dea2).
    for (const float angle : {0.25f, -0.25f, 0.5f, -0.5f, 0.75f, -0.75f}) {
        const float c = std::cos(angle * kPi), s = std::sin(angle * kPi);
        const vec3 v{step.x * c - step.y * s, step.x * s + step.y * c, 0.0f};
        if (!fits(u.position, v)) continue;
        u.position.x += v.x;
        u.position.y += v.y;
        return v;
    }
    return vec3{};
}

// Wandtest fn_49fc60 STTA 0x49fc60 mit fn_49ed70 STTA 0x49ed70: eine Ringkante ist auch dann Wand, wenn die
// Kostenklasse ihrer Verbindung (Bits 22..25 des Flagworts, link_set_bits22_488330) über der der Einheit liegt (route
// +0x38). Ohne das schiebt ein Nachbar die Einheit in eine Region, aus der ihre Suche keinen Weg mehr findet.
void MovementSystem::keep_cost_class(Unit& u, const UnitMove& m, vec3 before) const {
    if (!mesh_ || m.region == nav::kNoIndex) return;
    const nav::RegionIndex now = region_under(m, u.position);
    if (now == m.region) return;
    const nav::NavRegion& r = mesh_->region(m.region);
    for (size_t i = 0; i < r.edges.size(); ++i) {
        const nav::RegionEdge& e = r.edges[i];
        if (!e.portal() || e.link == nav::kNoIndex || mesh_->node(e.neighbor).region != now) continue;
        if (static_cast<uint32_t>(mesh_->link(e.link).cost_class) <= m.params.max_cost_class) return;
        // Entlang der Kante gleiten, sonst stehen bleiben.
        const vec3 d = edge_direction(r, i);
        const float along = (u.position.x - before.x) * d.x + (u.position.y - before.y) * d.y;
        u.position.x = before.x + d.x * along;
        u.position.y = before.y + d.y * along;
        if (region_under(m, u.position) == m.region) return;
        u.position.x = before.x;
        u.position.y = before.y;
        return;
    }
}

nav::RegionIndex MovementSystem::region_under(const UnitMove& m, vec3 pos) const {
    if (!mesh_) return nav::kNoIndex;
    if (m.region != nav::kNoIndex) {
        const auto close = [&](nav::RegionIndex r) {
            return mesh_->region_contains(r, pos) && mesh_->region_z_distance(r, pos.z) <= nav::NavMesh::kTraceZWindow;
        };
        if (close(m.region)) return m.region;
        nav::RegionIndex best = nav::kNoIndex;
        float best_z = 0.0f;
        for (const nav::RegionEdge& e : mesh_->region(m.region).edges) {
            if (!e.portal()) continue;
            const nav::RegionIndex r = mesh_->node(e.neighbor).region;
            if (r == nav::kNoIndex || !close(r)) continue;
            const float z = mesh_->region_z_distance(r, pos.z);
            if (best == nav::kNoIndex || z < best_z) {
                best = r;
                best_z = z;
            }
        }
        if (best != nav::kNoIndex) return best;
    }
    if (const std::optional<nav::RegionIndex> r = mesh_->region_at(pos)) return *r;
    return m.region;  // außerhalb des Netzes: die letzte behalten (Beweger +0x9c)
}

void MovementSystem::settle_ground(Unit& u, const UnitMove& m) const {
    std::optional<float> z;
    if (world_) {
        std::span<const uint32_t> objects;
        if (m.region < region_objects_.size()) objects = region_objects_[m.region];
        z = world::ground_height_objects(*world_, objects, u.position.x, u.position.y);
    } else if (ground_below_) {
        z = ground_below_(u.position.x, u.position.y, u.position.z + kStepUp);
    } else if (ground_) {
        z = ground_(u.position.x, u.position.y);
    }
    if (z) u.position.z = *z;
}

void MovementSystem::step_unit(const Body& self, game::EventQueue& events, float dt) {
    Unit& u = *self.unit;
    UnitMove& m = *self.move;
    m.region = region_under(m, u.position);
    const vec3 before = u.position;
    if (m.active && m.kind == OrderKind::Move && hold_fn_ && hold_fn_(u)) {
        // zum Kämpfen angehalten (dispatch_by_mode64_429e90): ausrollen, Auftrag bleibt
        decay_velocity(m.mover, m.params, dt);
    } else if (m.active && (hold_at_occupied_target(self, events, dt) || hold_before_obstacle(self, events))) {
        // angelehnt: nicht steuern
    } else if (m.active) {
        follow(u, m, events, dt);
    } else {
        decay_velocity(m.mover, m.params, dt);
    }
    drive(u, m, dt);
    separate(self, dt);
    keep_cost_class(u, m, before);
    m.region = region_under(m, u.position);
    // object_heading_from_velocity_49c650: Ausrichtung aus der Geschwindigkeit, wenn sie nicht 0 ist.
    const vec3 h = normalize_plane(m.mover.velocity);
    if (h.x != 0.0f || h.y != 0.0f) m.mover.heading = h;
}

void MovementSystem::follow(Unit& u, UnitMove& m, game::EventQueue& events, float dt) {
    const nav::FollowStep s = next_follow_step(u, m);
    if (m.active) {
        m.steer = s.steer;
        m.steer_point = s.point;
        m.progress = s.index;
        const SteerFrame frame{u.position, m.params, dt};
        switch (s.steer) {
            case nav::Steer::Toward:
                steer_toward(m.mover, frame, s.point);
                break;
            case nav::Steer::Arrive:
                steer_arrive(m.mover, frame, s.point);
                break;
            case nav::Steer::Arrived:
                // Die Geschwindigkeit rollt ab dem nächsten Schritt aus.
                finish_route(u, m, events);
                break;
        }
    } else if (m.no_path && u.order.kind == OrderKind::Move) {
        u.order.kind = OrderKind::None;
        m.kind = OrderKind::None;
    }
}

nav::FollowStep MovementSystem::next_follow_step(const Unit& u, UnitMove& m) {
    const bool routed = mesh_ && !m.straight && !m.route.empty();
    if (!routed) return nav::route_end(m.route, u.position, m.params.follow, 0);
    uint32_t idx = m.region != nav::kNoIndex ? m.route.index_of(mesh_->region(m.region).node) : nav::kNoIndex;
    if (idx == nav::kNoIndex && m.region != nav::kNoIndex) idx = reroute(u, m);
    if (!m.active) {
        nav::FollowStep s;
        s.steer = nav::Steer::Arrived;
        return s;
    }
    // ABWEICHUNG: außerhalb des Netzes ohne bekannte Region geradeaus zum Ziel (Original: kein Schritt).
    if (idx == nav::kNoIndex) return nav::route_end(m.route, u.position, m.params.follow, 0);
    return nav::follow_route(*mesh_, m.route, {idx, u.position, m.params.follow}, los_);
}

uint32_t MovementSystem::reroute(const Unit& u, UnitMove& m) {
    // Region nicht auf der Route (abgedrängt): neu suchen von der Region der Einheit zum letzten Eintrag
    // (Zweig L_49dd63 in 0x49d710; Zielpunkt bleibt, Kosten zum Ziel über den Zielknoten).
    nav::PathQuery q;
    q.start = mesh_->region(m.region).node;
    q.goal = m.route.nodes.back();
    q.from = u.position;
    q.max_cost_class = m.params.max_cost_class;
    q.min_width = m.params.follow.radius;
    const prof::Scope zone(prof::Zone::Paths);
    const nav::PathResult r = search_.find(*mesh_, q);
    if (r.found) {
        m.route.nodes = r.nodes;
        return 0;
    }
    m.active = false;
    m.no_path = true;
    return nav::kNoIndex;
}

void MovementSystem::drive(Unit& u, UnitMove& m, float dt) const {
    const vec3 step{m.mover.velocity.x * dt, m.mover.velocity.y * dt, 0.0f};
    if (m.avoiding > 0 && (step.x != 0.0f || step.y != 0.0f)) {
        // Um eine Kugel herum verlässt die Fahrt die Route: nicht durch die Wand, und die Ausrichtung folgt dem
        // Gleiten. ABWEICHUNG: Das Original prüft jeden Schritt (fn_49fc60), hier nur nach einer Berührung.
        const vec3 done = drive_step(u, m, step);
        if (!(done == step) && (done.x != 0.0f || done.y != 0.0f)) {
            const float speed = plane_len(m.mover.velocity);
            m.mover.heading = normalize_plane(done);
            m.mover.velocity = m.mover.heading * speed;
        }
    } else {
        u.position.x += step.x;
        u.position.y += step.y;
    }
}

void MovementSystem::finish_unit(Unit& u, UnitMove& m, game::EventQueue& events, uint64_t tick) {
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
}

void MovementSystem::collect_bodies(game::units::UnitList& units) {
    bodies_.clear();
    body_of_.assign(units.id_limit(), -1);
    drift_ = 0.0f;
    units.for_each([&](Unit& u) {
        if (!movable(u)) return;
        const auto it = moves_.find(u.id);
        if (it == moves_.end()) return;
        UnitMove& m = it->second;
        // Vom Skript oder einer Sequenz versetzt: kein Rückweg an den alten Platz.
        if (m.home && game::units::distance_xy(u.position, m.left_at) > 0.01f) m.home.reset();
        const bool there = tangible(u);
        body_of_[u.id] = static_cast<int32_t>(bodies_.size());
        bodies_.push_back(
            Body{&u, &m, there && m.params.pushes && !u.has(game::units::UnitPassable),
                 there && m.params.avoids && !u.has(game::units::UnitScripted | game::units::UnitNoAvoid)});
    });
    index_.build(units, [](const Unit& u) { return u.radius; });
}

void MovementSystem::tick(game::units::UnitList& units, game::EventQueue& events, const FrameTime& time,
                          uint64_t tick) {
    const prof::Scope zone(prof::Zone::Movement);
    units_ = &units;
    take_orders(units, tick);
    collect_bodies(units);
    for (const Body& b : bodies_) {
        Unit& u = *b.unit;
        UnitMove& m = *b.move;
        // Ausrichtung von außen geändert (Waffen, Skript): übernehmen, solange die Einheit steht. Nicht beim Anmarsch
        // auf ein Ziel (0x424f70 Fall 1: außer Reichweite nur laufen, das Drehen zum Ziel 0x4241d0 kommt erst in
        // Reichweite): die Waffen drehten den Stehenden sonst jeden Tick zurück, und er kam nie los.
        if (!m.moving && !(m.active && approaches(u)) &&
            std::fabs(std::atan2(m.mover.heading.y, m.mover.heading.x) - u.yaw) > 1e-4f)
            m.mover.heading = vec3{std::cos(u.yaw), std::sin(u.yaw), 0.0f};
        const vec3 old_pos = u.position;
        const float old_yaw = u.yaw;
        // Teilschritte wie time_step_5cee0c_49ea90 über die mittlere Tickdauer (store_frame_time_49ea60).
        SubStepper steps(SubStepper::kLower15, SubStepper::kUpper15, SubStepper::kStep15);
        steps.start(time.seconds_avg);
        double dt = 0.0, inv = 0.0;
        while (steps.next(dt, inv)) step_unit(b, events, static_cast<float>(dt));
        settle_ground(u, m);  // einmal je Bild nach den Teilschritten (0x49e527)
        finish_unit(u, m, events, tick);
        store_draw(u, tick, old_pos, old_yaw);
        m.left_at = u.position;
        drift_ = std::max(drift_, game::units::distance_xy(u.position, old_pos));
    }
    bodies_.clear();
    for (auto it = moves_.begin(); it != moves_.end();) {
        if (!units.find(it->first))
            it = moves_.erase(it);
        else
            ++it;
    }
}

}  // namespace restta::mission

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
#include "core/text.h"
#include "game/specialists.h"
#include "nav/obstacles.h"
#include "world/ground_height.h"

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
constexpr float kGoldenAngle = 2.39996323f;  // verteilt die Ausweichrichtungen von Einheiten auf einem Punkt
// Ringe der Platzsuche um den Befehlspunkt (reicht für kFormationGroupMax und enge Gänge).
constexpr int kSpotRings = 24;
// Weiter als so weit seit dem letzten Tick versetzt (Skript, Sequenz): Region neu nach der Höhe suchen.
constexpr float kMovedByOthers = 1.0f;
// Spielraum, in dem eine Einheit vor einer Kugel über dem Ziel als so nah wie möglich gilt (eigene Zahl).
constexpr float kObstacleReach = 0.5f;

// Folgen: neues Ziel, wenn sich das verfolgte Ziel um mehr als so viele Ankunftsradien entfernt hat, spätestens alle
// kFollowTicks Ticks (eigene Regel, das Original folgt über die KI; Annahme).
constexpr float kFollowRetarget = 2.0f;
constexpr uint64_t kFollowTicks = 15;

float plane_len(vec3 v) {
    return std::sqrt(v.x * v.x + v.y * v.y);
}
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

// Steht der Nachbar dem Trennen überhaupt im Weg (verladen oder sterbend nicht; Soldatenzustand 8/9 im Original)?
bool tangible(const Unit& u) {
    return !u.has(game::units::UnitHidden) && u.state != UnitState::Dying;
}

nav::Walker walker_of(const Unit& u) {
    return u.kind == UnitKind::Bug ? nav::Walker::Bug : nav::Walker::Other;
}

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
    p.mass = s.mass;
    const bool mover = (rec.flags & kTypeFlagMover) != 0;
    p.avoids = mover && (rec.flags & kTypeFlagAvoids) != 0;
    p.pushes = mover && (rec.flags & kTypeFlagObstacle) != 0 && (rec.flags & kTypeFlagPushes) != 0;
    p.mover = mover;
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
    p.mass = u.kind == UnitKind::Bug ? 200.0f : 85.0f;
    p.avoids = p.pushes = u.kind != UnitKind::Vehicle;
    return p;
}

// ---------------------------------------------------------------- Trennen

vec3 separation_push(const Disc& a, const Disc& b, uint32_t tie) {
    const vec3 d{b.position.x - a.position.x, b.position.y - a.position.y, b.position.z - a.position.z};
    const float d2 = d.x * d.x + d.y * d.y + d.z * d.z;
    const float r = a.radius + b.radius;
    if (!(d2 < r * r)) return vec3{};
    const float len = std::sqrt(d2);
    if (d.x * d.x + d.y * d.y < 1e-8f) {
        // ABWEICHUNG: Auf einem Punkt schiebt das Original gar nicht (0x49cb30 bei d == 0), zwei dort angelegte oder
        // dorthin befohlene Einheiten blieben ineinander. Hier eine Richtung je tie.
        const float angle = static_cast<float>(tie) * kGoldenAngle;
        const float s = (r - len) * kSeparationFactor;
        return vec3{std::cos(angle) * s, std::sin(angle) * s, 0.0f};
    }
    // (d - ra - rb) * 0,5 / d mal Vektor zum Nachbarn; z entfällt (Beweger +0x7c Bit 0).
    const float f = (len - a.radius - b.radius) * kSeparationFactor / len;
    return vec3{f * d.x, f * d.y, 0.0f};
}

bool yields_to(const Unit& a, float mass_a, const Unit& b, float mass_b) {
    // Soldaten weichen Freunden immer (0x413f06 gibt außerhalb der Gegnermaske 0 zurück).
    if (a.kind != UnitKind::Bug && a.side == b.side) return true;
    // Bugs (0x432068) und Soldaten gegen Gegner (0x413f06): Leichteren weicht niemand.
    // ABWEICHUNG: Gleich schweren Gegnern weicht der Soldat im Original auch nicht (beide blieben ineinander), hier
    // schon. Außerdem weicht ein Bug dort nur in den Zuständen 1 und 2 (+0x60); die Zustände kennt die Engine nicht,
    // die Massenregel gilt immer, damit Bugs nicht ineinander stehen bleiben.
    return mass_b >= mass_a;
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
    const float cur =
        std::sqrt(m.velocity.x * m.velocity.x + m.velocity.y * m.velocity.y + m.velocity.z * m.velocity.z);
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

void steer_around(Mover& m, vec3 pos, int count, vec3 push, vec3 centre, const MoveParams& p, float dt) {
    if (count <= 0) return;
    const float speed = plane_len(m.velocity);
    vec3 heading = m.heading;
    if (count >= 2) {
        heading = rotate_toward(m.heading, normalize_plane(push), dt * p.turn_rate);
    } else {
        const vec3 n = normalize_plane(vec3{pos.x - centre.x + push.x, pos.y - centre.y + push.y, 0.0f});
        if (n.x == 0.0f && n.y == 0.0f) return;
        // cross(Schub, Ausrichtung) = Anteil des Schubs quer zur Fahrt, mit Vorzeichen (0x49cdba).
        const bool left = push.x * m.heading.y - push.y * m.heading.x >= 0.0f;
        heading = left ? vec3{-n.y, n.x, 0.0f} : vec3{n.y, -n.x, 0.0f};
    }
    m.heading = heading;
    m.velocity = vec3{speed * heading.x, speed * heading.y, 0.0f};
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
        reg, reg.add("orders", "orders [all]: Aufträge und Bewegung der Einheiten (Ziel, Route, Boden, Nachbar)",
                     [this](const debug::Args& a, debug::Output& out) { return debug_orders(a, out); }));
    reg_path_ = debug::Registration(
        reg, reg.add("path", "path X,Y,Z X,Y,Z [KLASSE] [BREITE]: Wegsuche auf dem Wegnetz (Regionen, Länge)",
                     [this](const debug::Args& a, debug::Output& out) { return debug_path(a, out); }));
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

bool MovementSystem::approaches(const Unit& u) const {
    if (!range_fn_ || u.kind != UnitKind::Soldier || u.side != game::units::Side::Human) return false;
    if (u.order.kind == OrderKind::LayMines) return true;  // to the point of the order
    return (u.order.kind == OrderKind::Attack || game::units::is_treatment(u.order.kind)) &&
           u.order.target != game::units::kNoUnit;
}

void MovementSystem::approach_target(Unit& u, UnitMove& m, const game::units::UnitList& units, uint64_t tick) {
    const bool at_point = u.order.kind == OrderKind::LayMines;
    const Unit* t = at_point ? nullptr : units.find(u.order.target);
    const bool treat = game::units::is_treatment(u.order.kind);
    const float range = treat ? game::kTreatRange : range_fn_(u);
    if ((!at_point && (!t || !t->alive())) || !(range > 0.0f)) {
        m.active = false;  // die Waffen verwerfen den Auftrag
        return;
    }
    // Behandeln verlangt wie dist2_less_4230e0 weniger als die Reichweite, Angreifen höchstens sie.
    const vec3 goal = t ? t->position : u.order.point;
    const float d2 = plane_dist_sq(goal, u.position);
    if (treat ? d2 < range * range : d2 <= range * range) {
        if (m.active) {
            m.active = false;  // in Reichweite: ausrollen, Auftrag bleibt (die Waffen feuern)
            m.route = nav::Route{};
        }
        return;
    }
    const float lim = kFollowRetarget * m.params.follow.arrive_radius;
    if (!m.active || plane_dist_sq(goal, m.target) > lim * lim || tick >= m.follow_tick + kFollowTicks) {
        m.follow_tick = tick;
        start_move(u, m, goal, vec3{});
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
        } else if (game::units::distance_xy(u.position, m.left_at) > kMovedByOthers) {
            m.region = nav::kNoIndex;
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
        if (!changed && approaches(u)) {
            approach_target(u, m, units, tick);
            return;
        }
        if (!changed) return;
        m.serial = u.order.serial;
        m.kind = u.order.kind;
        m.order_point = u.order.point;
        m.blocked = false;
        m.returning = false;
        m.home.reset();
        switch (u.order.kind) {
            case OrderKind::Move:
                add_to_group(u);
                break;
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
            case OrderKind::Heal:
            case OrderKind::Repair:
            case OrderKind::LayMines:
            case OrderKind::Attack:
                if (approaches(u)) {
                    m.active = false;
                    approach_target(u, m, units, tick);
                    break;
                }
                m.active = false;
                m.route = nav::Route{};
                break;
            case OrderKind::Hold:
            case OrderKind::None:
                // Hold und Attack bewegen hier nicht (Waffen bzw. KI); eine laufende Fahrt rollt aus.
                m.active = false;
                m.route = nav::Route{};
                break;
        }
    });

    for (std::vector<Unit*>& group : groups) {
        const game::units::UnitOrder o = group.front()->order;
        if (group.size() == 1) {
            // Ist der Punkt selbst besetzt, lehnt sich die Einheit an (hold_at_occupied_target).
            start_move(*group.front(), moves_[group.front()->id], o.point, o.facing);
            continue;
        }
        // Anführer nach vorn. ABWEICHUNG: Das Original nimmt die Einheit mit dem Schlüssel des Aufrufers (HUD: 0) bzw.
        // dem größten Feld +0x58 (vermutet Rang) und sortiert die übrigen per qsort danach absteigend (0x492370); hier
        // der Leutnant (UnitLeader), sonst die kleinste Kennung, die übrigen nach Kennung.
        std::stable_sort(group.begin(), group.end(), [](const Unit* a, const Unit* b) { return a->id < b->id; });
        const auto lead =
            std::find_if(group.begin(), group.end(), [](const Unit* u) { return u->has(game::units::UnitLeader); });
        if (lead != group.end()) std::rotate(group.begin(), lead, lead + 1);
        const Unit& leader = *group.front();
        const size_t n = group.size();
        std::vector<std::optional<vec3>> wanted(n);
        std::vector<vec3> facings(n, o.facing);
        std::vector<float> radii(n);
        for (size_t i = 0; i < n; ++i) radii[i] = group[i]->radius;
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
            const float co = std::cos(angle), si = std::sin(angle);
            const auto rot = [&](vec3 v) { return vec3{v.x * co - v.y * si, v.x * si + v.y * co, v.z}; };
            // ABWEICHUNG: Einheiten über der Platzzahl bekommen im Original keine Nachricht 0x24b; hier bekommen sie
            // einen Platz am Befehlspunkt.
            const size_t slots = std::min<size_t>(
                {n, static_cast<size_t>(f->count), f->slots.size(), static_cast<size_t>(kFormationGroupMax)});
            for (size_t i = 0; i < slots; ++i) {
                const vec3 off = rot(f->slots[i].offset);
                wanted[i] = vec3{o.point.x + off.x, o.point.y + off.y, o.point.z + off.z};
                facings[i] = rot(f->slots[i].orientation);
            }
        } else {
            // unitman_formation_create_492a40: Anordnung um den Anführer (sonst um den Schwerpunkt) an den Zielpunkt
            // übertragen; schlägt der Bewegungstest fehl, gilt der Zielpunkt selbst.
            vec3 centre;
            if (leader.has(game::units::UnitLeader)) {
                centre = leader.position;
            } else {
                for (const Unit* u : group) centre = centre + u->position;
                centre = centre * (1.0f / static_cast<float>(n));
            }
            for (size_t i = 0; i < std::min<size_t>(n, kFormationGroupMax); ++i) {
                const vec3 p = group[i]->position;
                wanted[i] = vec3{o.point.x + p.x - centre.x, o.point.y + p.y - centre.y, o.point.z + p.z - centre.z};
            }
        }
        const std::vector<vec3> targets = fit_slots(o.point, wanted, radii);
        for (size_t i = 0; i < n; ++i) start_move(*group[i], moves_[group[i]->id], targets[i], facings[i]);
    }
}

bool MovementSystem::walkable(vec3 from, vec3 to) const {
    // Ohne Netz oder von außerhalb des Netzes gibt es keine Wand.
    if (!mesh_ || !los_ || !mesh_->region_at(from)) return true;
    return los_(from, to).has_value();
}

std::vector<vec3> MovementSystem::fit_slots(vec3 point, const std::vector<std::optional<vec3>>& wanted,
                                            const std::vector<float>& radii) const {
    std::vector<vec3> out(wanted.size(), point);
    std::vector<size_t> taken, open;
    for (size_t i = 0; i < wanted.size(); ++i) {
        // Bewegungstest trace_point_move_4a0350 vom Befehlspunkt zum Platz.
        if (wanted[i] && walkable(point, *wanted[i])) {
            out[i] = *wanted[i];
            taken.push_back(i);
        } else {
            open.push_back(i);
        }
    }
    int blocked = 0;
    for (const size_t i : open) {
        if (wanted[i]) ++blocked;
        const auto vacant = [&](vec3 s) {
            for (const size_t k : taken)
                if (game::units::distance_xy(s, out[k]) < radii[i] + radii[k] - kContactSlack) return false;
            return true;
        };
        // Das Original nimmt für einen gesperrten Platz den Befehlspunkt selbst, auch für mehrere Einheiten; sie
        // schieben sich dort auseinander und keine außer der ersten kommt an.
        // ABWEICHUNG (ersetzt 13.40 d, das Halbieren des Versatzes): Der erste bekommt den Befehlspunkt, jeder weitere
        // den nächsten freien, begehbaren Platz auf Ringen um ihn, damit keine zwei Plätze zusammenfallen.
        const float step = std::max(2.0f * radii[i], 0.5f);
        for (int ring = 0; ring <= kSpotRings; ++ring) {
            const int count = ring == 0 ? 1 : 6 * ring;
            bool found = false;
            for (int k = 0; k < count && !found; ++k) {
                const float angle = 2.0f * kPi * static_cast<float>(k) / static_cast<float>(count);
                const float dist = step * static_cast<float>(ring);
                const vec3 s{point.x + std::cos(angle) * dist, point.y + std::sin(angle) * dist, point.z};
                if (vacant(s) && (ring == 0 || walkable(point, s))) {
                    out[i] = s;
                    found = true;
                }
            }
            if (found) break;
        }
        taken.push_back(i);
    }
    if (blocked > 0)
        log::info("Bewegung: %d von %zu Plätzen nicht frei, Plätze am Befehlspunkt", blocked, wanted.size());
    return out;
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

bool MovementSystem::hold_at_occupied_target(const Body& self, game::EventQueue& events, float dt) {
    Unit& u = *self.unit;
    UnitMove& m = *self.move;
    m.blocked = false;
    if (u.has(game::units::UnitScripted) || !tangible(u)) return false;  // Skript lenkt: wie ohne Trennen
    const float remaining = game::units::distance_xy(u.position, m.target);
    const Body* occupant = nullptr;  // steht am Ziel und an der Einheit
    const Body* queue = nullptr;     // steht zwischen Einheit und nahem Ziel
    for (const Body& o : bodies_) {
        if (o.unit == &u || !o.pushes || (o.move->active && !o.move->blocked)) continue;
        const float rr = u.radius + o.unit->radius;
        if (game::units::distance_xy(u.position, o.unit->position) > rr + kContactSlack) continue;
        const float to_target = game::units::distance_xy(o.unit->position, m.target);
        // Näher als so kommt die Einheit dem Ziel nie, solange o dort steht.
        if (to_target <= rr - m.params.follow.arrive_radius)
            occupant = &o;
        else if (to_target < remaining && remaining <= 4.0f * rr)
            queue = &o;
    }
    if (remaining < m.best_distance - 0.1f) {
        m.best_distance = remaining;
        m.stall = 0;
    } else if (queue) {
        ++m.stall;
    }
    const Body* by = occupant ? occupant : (m.stall >= kStallTicks ? queue : nullptr);
    if (!by) return false;
    // ABWEICHUNG: Das Original läuft weiter gegen die Einheit am Ziel an und schiebt sie vor sich her (Bugs hält dort
    // die KI an, sobald die Klaue reicht). Hier bleibt die Einheit angelehnt stehen: ein Krieger steht neben seinem
    // Opfer, und ein Befehl auf einen belegten Platz endet.
    m.mover.velocity = vec3{};
    // Wie beim Weiterlaufen (0x49c720) dreht sie sich dabei zum Ziel; die Klaue trifft nur im Kegel davor.
    const vec3 to =
        normalize_plane(vec3{by->unit->position.x - u.position.x, by->unit->position.y - u.position.y, 0.0f});
    if (to.x != 0.0f || to.y != 0.0f) m.mover.heading = rotate_toward(m.mover.heading, to, dt * m.params.turn_rate);
    if (m.returning) {
        m.active = false;
        m.returning = false;
        m.route = nav::Route{};
    } else if (u.order.kind == OrderKind::Move && u.kind != UnitKind::Bug && by->unit->side == u.side) {
        finish_route(u, m, events);
    } else {
        m.blocked = true;  // Gegner am Ziel, Folgen oder Bug: Auftrag bleibt
    }
    return true;
}

vec3 MovementSystem::shift(Unit& u, const UnitMove& m, vec3 step) const {
    const vec3 p = u.position;
    const auto fits = [&](vec3 v) { return walkable(p, vec3{p.x + v.x, p.y + v.y, p.z}); };
    if (!fits(step)) {
        // Der Wandtest fn_49fc60 gleitet an der Wand entlang: den Anteil in Richtung einer Wand der eigenen Region
        // nehmen, den längsten, der passt.
        vec3 best;
        float best_len = 0.0f;
        if (mesh_ && m.region != nav::kNoIndex) {
            const nav::NavRegion& r = mesh_->region(m.region);
            for (size_t i = 0; i < r.edges.size(); ++i) {
                if (r.edges[i].portal()) continue;
                const vec3 a = mesh_->node(r.corners[(i + r.corners.size() - 1) % r.corners.size()]).pos;
                const vec3 b = mesh_->node(r.corners[i]).pos;
                const vec3 e = normalize_plane(vec3{b.x - a.x, b.y - a.y, 0.0f});
                const float along = step.x * e.x + step.y * e.y;
                const vec3 v{e.x * along, e.y * along, 0.0f};
                if (std::fabs(along) > best_len && fits(v)) {
                    best = v;
                    best_len = std::fabs(along);
                }
            }
        }
        if (best_len == 0.0f) {
            for (const vec3 v : {vec3{step.x, 0.0f, 0.0f}, vec3{0.0f, step.y, 0.0f}}) {
                if (!fits(v)) continue;
                best = v;
                break;
            }
        }
        step = best;
    }
    u.position.x += step.x;
    u.position.y += step.y;
    return step;
}

vec3 MovementSystem::drive_step(Unit& u, const UnitMove& m, vec3 step) const {
    const vec3 done = shift(u, m, step);
    if (done.x != 0.0f || done.y != 0.0f) return done;
    // In einer Ecke gefangen: die kleinste Drehung des Schritts, die passt (der Wandtest lenkt im Original auch die
    // Ausrichtung um, 0x49dea2).
    for (const float angle : {0.25f, -0.25f, 0.5f, -0.5f, 0.75f, -0.75f}) {
        const float c = std::cos(angle * kPi), s = std::sin(angle * kPi);
        const vec3 v{step.x * c - step.y * s, step.x * s + step.y * c, 0.0f};
        if (!walkable(u.position, vec3{u.position.x + v.x, u.position.y + v.y, u.position.z})) continue;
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
        const vec3 a = mesh_->node(r.corners[(i + r.corners.size() - 1) % r.corners.size()]).pos;
        const vec3 b = mesh_->node(r.corners[i]).pos;
        const vec3 d = normalize_plane(vec3{b.x - a.x, b.y - a.y, 0.0f});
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

vec3 MovementSystem::avoid_obstacles(const Body& self, float dt) {
    const Unit& u = *self.unit;
    UnitMove& m = *self.move;
    if (m.avoiding > 0) --m.avoiding;
    // Veto 0x30: Soldaten nicht verladen oder sterbend; Skripteinheiten lenkt wie beim Trennen nichts.
    if (!mesh_ || !m.params.mover || !tangible(u) || u.has(game::units::UnitScripted)) return vec3{};
    const nav::ObstacleRepel r = nav::obstacle_repel(*mesh_, u.position, u.radius, walker_of(u));
    if (r.count == 0) return vec3{};
    m.avoiding = kAvoidMemory;
    // ABWEICHUNG: Im Stand nur der Schub. Das Original dreht auch eine stehende Einheit quer zur Kugel, hier gehört
    // ihre Richtung dann den Waffen.
    if (plane_len(m.mover.velocity) > 0.0f)
        steer_around(m.mover, u.position, r.count, r.push, mesh_->node(r.last).pos, m.params, dt);
    return r.push;
}

bool MovementSystem::inside_obstacle(const Unit& u, vec3 p) const {
    if (!mesh_) return false;
    return nav::obstacle_repel(*mesh_, p, u.radius, walker_of(u)).count > 0;
}

bool MovementSystem::hold_before_obstacle(const Body& self, game::EventQueue& events) {
    Unit& u = *self.unit;
    UnitMove& m = *self.move;
    if (!mesh_ || m.avoiding == 0 || !m.params.mover || !tangible(u) || u.has(game::units::UnitScripted)) return false;
    const float remaining = game::units::distance_xy(u.position, m.target);
    for (const nav::NodeIndex n : nav::obstacles_in_range(*mesh_, u.position, u.radius + kObstacleReach)) {
        const nav::NavNode& node = mesh_->node(n);
        if (u.kind == UnitKind::Bug && nav::bugs_ignore_obstacle(node)) continue;
        // So tief liegt das Ziel in der Kugel (samt Hüllkreis der Einheit): näher kommt sie nicht.
        const float dx = m.target.x - node.pos.x, dy = m.target.y - node.pos.y, dz = u.position.z - node.pos.z;
        const float covered = node.radius + u.radius - std::sqrt(dx * dx + dy * dy + dz * dz);
        if (covered <= m.params.follow.arrive_radius) continue;
        if (remaining < m.orbit_best - 0.1f) {
            m.orbit_best = remaining;
            m.orbit = 0;
        } else {
            ++m.orbit;
        }
        if (remaining > covered + m.params.follow.arrive_radius + kObstacleReach && m.orbit < kObstacleStallSteps)
            return false;
        // ABWEICHUNG: Das Original kreist um die Kugel, solange der Auftrag das Ziel in ihr nennt.
        m.mover.velocity = vec3{};
        if (m.returning) {
            m.active = false;
            m.returning = false;
            m.route = nav::Route{};
        } else if (u.order.kind == OrderKind::Move && u.kind != UnitKind::Bug) {
            finish_route(u, m, events);
        } else {
            m.blocked = true;  // Folgen oder Bug: Auftrag bleibt
        }
        return true;
    }
    return false;
}

void MovementSystem::separate(const Body& self, float dt) {
    Unit& u = *self.unit;
    UnitMove& m = *self.move;
    vec3 push;
    bool pushed = false, by_passer = false;
    if (self.avoids) {
        for (const Body& o : bodies_) {
            if (o.unit == &u || !o.pushes) continue;
            const vec3 d = separation_push({u.position, u.radius}, {o.unit->position, o.unit->radius}, u.id);
            if (d.x == 0.0f && d.y == 0.0f) continue;
            if (!yields_to(u, m.params.mass, *o.unit, o.move->params.mass)) continue;
            push = push + d;
            pushed = true;
            by_passer = by_passer || (o.move->active && !o.move->blocked);
        }
    }
    // Die Kugeln des Wegnetzes an derselben Lage; beide Schübe gehen zusammen zur Lage (0x49d710).
    const vec3 obstacle = avoid_obstacles(self, dt);
    const vec3 total = push + obstacle;
    if (pushed) {
        // ABWEICHUNG: Merken nur bei Verdrängung durch eine fahrende Einheit; das Original merkt sich auch den Platz im
        // Gedränge und läuft dann dorthin zurück, wo die anderen noch stehen.
        // ABWEICHUNG: Schübe der Kugeln merken keinen Platz, sonst liefe die Einheit in die Kugel zurück.
        if (by_passer && !m.active && !m.home) m.home = u.position;
    }
    if (total.x != 0.0f || total.y != 0.0f) shift(u, m, total);
    if (pushed || !m.home || m.active) return;
    // Niemand berührt sie mehr: zurück an den gemerkten Platz (0x49e08c, node_list_rebuild_49cef0).
    const vec3 home = *m.home;
    if (game::units::distance_xy(u.position, home) < m.params.follow.arrive_radius) {
        m.home.reset();
        return;
    }
    if (inside_obstacle(u, home)) {
        m.home.reset();
        return;
    }
    // ABWEICHUNG: Erst, wenn der Platz frei ist; das Original läuft sofort los und drängt gegen den, der dort steht.
    for (const Body& o : bodies_)
        if (o.unit != &u && o.pushes && game::units::distance_xy(home, o.unit->position) < u.radius + o.unit->radius)
            return;
    start_move(u, m, home, vec3{});
    m.returning = m.active;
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
                case nav::Steer::Toward:
                    steer_toward(m.mover, u.position, s.point, m.params, dt);
                    break;
                case nav::Steer::Arrive:
                    steer_arrive(m.mover, u.position, s.point, m.params.follow.brake_distance, m.params, dt);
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
    } else {
        decay_velocity(m.mover, m.params, dt);
    }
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
    separate(self, dt);
    keep_cost_class(u, m, before);
    m.region = region_under(m, u.position);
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
    bodies_.clear();
    units.for_each([&](Unit& u) {
        if (!movable(u)) return;
        const auto it = moves_.find(u.id);
        if (it == moves_.end()) return;
        UnitMove& m = it->second;
        // Vom Skript oder einer Sequenz versetzt: kein Rückweg an den alten Platz.
        if (m.home && game::units::distance_xy(u.position, m.left_at) > 0.01f) m.home.reset();
        const bool there = tangible(u);
        bodies_.push_back(
            Body{&u, &m, there && m.params.pushes, there && m.params.avoids && !u.has(game::units::UnitScripted)});
    });
    for (const Body& b : bodies_) {
        Unit& u = *b.unit;
        UnitMove& m = *b.move;
        // Ausrichtung von außen geändert (Waffen, Skript): übernehmen, solange die Einheit steht.
        if (!m.moving && std::fabs(std::atan2(m.mover.heading.y, m.mover.heading.x) - u.yaw) > 1e-4f)
            m.mover.heading = vec3{std::cos(u.yaw), std::sin(u.yaw), 0.0f};
        const vec3 old_pos = u.position;
        const float old_yaw = u.yaw;
        // Teilschritte wie time_step_5cee0c_49ea90 über die mittlere Tickdauer (store_frame_time_49ea60).
        SubStepper steps(SubStepper::kLower15, SubStepper::kUpper15, SubStepper::kStep15);
        steps.start(time.seconds_avg);
        double dt = 0.0, inv = 0.0;
        while (steps.next(dt, inv)) step_unit(b, events, static_cast<float>(dt));
        settle_ground(u, m);  // einmal je Bild nach den Teilschritten (0x49e527)
        finish_unit(u, m, events, tick, old_pos, old_yaw);
        m.left_at = u.position;
    }
    bodies_.clear();
    for (auto it = moves_.begin(); it != moves_.end();) {
        if (!units.find(it->first))
            it = moves_.erase(it);
        else
            ++it;
    }
}

// ---------------------------------------------------------------- Debug

debug::Outcome MovementSystem::debug_orders(const debug::Args& args, debug::Output& out) const {
    const bool all = !args.empty() && args[0] == "all";
    if (!args.empty() && !all) return debug::Outcome::failed("Aufruf: orders [all]");
    if (!units_) {
        out.line("einheiten: 0 (noch kein Tick)");
        return debug::Outcome::done();
    }
    int shown = 0;
    units_->for_each([&](const Unit& u) {
        const auto it = moves_.find(u.id);
        const UnitMove* m = it == moves_.end() ? nullptr : &it->second;
        const float speed = std::sqrt(u.velocity.x * u.velocity.x + u.velocity.y * u.velocity.y);
        const auto [near, near_d] = nearest_neighbour(*units_, u);
        const bool overlap = near && near_d < u.radius + near->radius - kContactSlack;
        if (!(all && movable(u)) && u.order.kind == OrderKind::None && speed * speed < kStoppedSpeedSq &&
            !(m && (m->active || m->no_path)) && !overlap)
            return;
        ++shown;
        char buf[512];
        int len = std::snprintf(buf, sizeof buf, "einheit %u \"%s\": auftrag %s #%u", u.id, u.label.c_str(),
                                game::units::order_kind_name(u.order.kind), u.order.serial);
        const auto add = [&](const char* fmt, auto... v) {
            if (len >= 0 && static_cast<size_t>(len) < sizeof buf) {
                if constexpr (sizeof...(v) == 0)  // plain text: not a format string (GCC, Clang: -Wformat-security)
                    len += std::snprintf(buf + len, sizeof buf - static_cast<size_t>(len), "%s", fmt);
                else
                    len += std::snprintf(buf + len, sizeof buf - static_cast<size_t>(len), fmt, v...);
            }
        };
        if (m && m->active) {
            add(", ziel %.2f,%.2f,%.2f", static_cast<double>(m->target.x), static_cast<double>(m->target.y),
                static_cast<double>(m->target.z));
            if (m->straight || m->route.empty())
                add(", route geradeaus");
            else
                add(", route %u/%zu", m->progress + 1, m->route.nodes.size());
            add(", steuer %s %.2f,%.2f", steer_name(m->steer), static_cast<double>(m->steer_point.x),
                static_cast<double>(m->steer_point.y));
        } else if (m && m->no_path) {
            add(", kein weg");
        }
        if (m && m->blocked) add(", angelehnt");
        if (m && m->returning) add(", rückweg");
        add(", v %.2f m/s, lage %.2f,%.2f,%.2f", static_cast<double>(speed), static_cast<double>(u.position.x),
            static_cast<double>(u.position.y), static_cast<double>(u.position.z));
        if (m && mesh_ && m->region != nav::kNoIndex) add(", knoten %d", mesh_->node(mesh_->region(m->region).node).id);
        if (m && world_) {
            if (const std::optional<float> g = world_->heightfield().height_at(u.position.x, u.position.y))
                add(", gitter %.2f", static_cast<double>(*g));
            if (m->region < region_objects_.size() && !region_objects_[m->region].empty())
                add(", objekte %zu", region_objects_[m->region].size());
        }
        if (m && m->avoiding > 0) add(", kugel");
        if (near)
            add(", nachbar %u %.2f m (radien %.2f)", near->id, static_cast<double>(near_d),
                static_cast<double>(u.radius + near->radius));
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

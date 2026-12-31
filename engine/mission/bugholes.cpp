// Wanzenlöcher des Einsatzes (Köpfe und Belege in bugholes.h).
//
// Belege (Nvidia-Stand, Basis 0x400000, Nachbau src/re/game/text_43*.cpp, text_w23_1.cpp, text_w24_2.cpp, text_4f.cpp):
// - Anlegen misscont_spawn_uber_bugholes_4f1330 (aus fn_4edb00 nach den Features): je Typ-9-Knoten mit Bit 24
//   (0x1000000) eine Einheit Typ 0x22 der Partei "Computer"; mit Bit 26 (0x4000000) ein Uber-Loch: Notiz "%d %d %d"
//   (0x585714), zweite Zahl k; Kandidaten sind Nachbarknoten ohne Bit 26, höchstens 39 (node_collect_4f1300); unter k
//   Kandidaten Logzeile 0x58568c, sonst k-mal rand() % Kandidaten (Kandidat entfernt) und je eine Einheit am
//   Uber-Knoten. Unmittelbar davor setzt fn_4edb00 den Zähler lebender Bugs 0x5b851c auf 0 und die Grenze 0x5b8520 auf
//   Level +0xc4 (text_w24_9.cpp, "mov eax, [0x5b7fec]"; 0x5b7fec - 0x5b7f28 = 0xc4).
// - Nachrichtenfunktion entry_b5_message_439d20 (Klasse 0xb5, naked asm, Befehl für Befehl gelesen):
//   Nachricht 1 (Anlegen): bughole_init_43ca20 (Richtungsknoten: erster Nachbar vom Typ 9 ohne Bit 24,
//   node_find_type9_43ce00; ohne ihn Richtung (0, 0, 1) und Bit 0x100000 "Hopper"; Weltobjekte "Bug Hole" und
//   "BugHoleClosed" am Knoten: Art 0 Feature mit link_pair_43ce60 = offen, Radius 150; sonst Art 1 dynamisch mit
//   reset_state_43ce30 = zu, Radius 60), bughole_init_43cba0 (Vorgaben aus dem Level, Zeitgeber 2000 ms), die Datei
//   bh_<Notiz>.txt (send_300_mission_text_43cf10), dann Zeitgeber +0x20 mit der Zeit des Startmodus, Zone
//   (spawn_marker_43ae40), Logzeilen 0x563e18/0x563e44/0x563e70 je Art.
//   Nachricht 6 (Zeitgeber): +0x20 erzeugt einen Bug (fn_4395c0) bei aktivem, offenem Loch; +0x24 (2000 ms) rechnet bei
//   dynamischen, nicht schlafenden Löchern den Einfluss (influence_sum_434b00) und hebt den Alarm +0xb4.
//   Nachricht 0x213 (je Bild): timer_step_43cf80 (Alarm hält 40 s, 0x55c4c4, dann -0,2/s, 0x55c32c, nicht unter den
//   Einfluss), Zustand 0 zu: Ausbruch bei Alarm > Schwelle (dispatch_123_cmp_43b3c0), 2 offen: Nähe des Spielers
//   (near_check_toggle_43ac00) und Modus passiv/alarmiert nach der Zone (timer_slot_sync_43b400).
//   Nachricht 0x219 (Treffer): Bit 0x10000 (Einfluss + 5 beim nächsten Zeitgeber), bei Gesundheit <= 0 Abbau.
//   Nachrichten 0x341 bis 0x35f: erzeugen, aktiv, wecken (0x344), Zeit und Zahl je Modus (0x345, 0x346), Tod eines
//   Kindes (0x349), Typverteilung (0x34a, 0x34b), Modus setzen (0x353), Abfragen.
// - Erzeugen fn_4395c0 mit add_target_439b00, weighted_pick_439bd0, spawn_pos_random_439940; Ausbruch
// erupt_start_43afc0,
//   Ende des Ausbruchs event_bug_spawn_439550 mit limit_scale_439c20.
//
// Anlegen: bughole_create.cpp; Nachrichten der Skripte: bughole_control.cpp.
//
#include "mission/bugholes.h"

#include "core/files.h"
#include "core/log.h"
#include "core/zones.h"
#include "data/scan.h"
#include "game/units/presence.h"
#include "game/weapons.h"
#include "mission/float32.h"

#include <cmath>
#include <cstddef>
#include <cstdio>

namespace restta::mission {

using game::units::kNoType;
using game::units::kNoUnit;
using game::units::Side;
using game::units::TypeId;
using game::units::Unit;
using game::units::UnitId;
using game::units::UnitInvulnerable;
using game::units::UnitKind;
using game::units::UnitList;

namespace {

constexpr double kRandScale = 1.0 / 32767.0;  // 0x55c4ac (3,0518509e-05 als float)
constexpr float kPi = 3.14159274f;            // 0x40490fdb (spawn_pos_random_439940)
constexpr float kAlarmHoldSeconds = 40.0f;    // 0x55c4c4 (timer_step_43cf80)
constexpr float kZoneHoldSeconds = 40.0f;     // 0x55c4c4 (tree_time_update_43f270)
constexpr float kAlarmDecay = 0.2f;           // 0x55c32c
constexpr float kHitBonus = 5.0f;             // 0x55c344 (Nachricht 6, Bit 0x10000)
constexpr float kBurstAlarmCap = 8.0f;        // 0x55c380 (limit_scale_439c20)
constexpr float kBurstScale = 0.125f;         // 0x55c55c
constexpr float kAgeCap = 900.0f;             // 0x55c438 (Nachricht 0x213, +0xa4)
constexpr uint32_t kHoleRing = 0x1000;        // fn_4395c0: Platz auf dem Ring der Zone, Setzer nicht gefunden

float dist_sq(vec3 a, vec3 b) {
    const float dx = b.x - a.x, dy = b.y - a.y, dz = b.z - a.z;
    return dx * dx + dy * dy + dz * dz;
}

// Wie MsTimers::update ohne Überhang (timers_ms_update 0x5377d0, timer_ms_add_e0_537530 mit Flags 1).
bool countdown(uint32_t& left, uint32_t elapsed, uint32_t period) {
    if (left > elapsed) {
        left -= elapsed;
        return false;
    }
    left = period;
    return true;
}

}  // namespace

const char* hole_kind_name(HoleKind k) {
    switch (k) {
        case HoleKind::Feature:
            return "feature";
        case HoleKind::Dynamic:
            return "dynamisch";
        case HoleKind::SpawningPoint:
            return "erzeugungspunkt";
    }
    return "?";
}
const char* hole_state_name(HoleState s) {
    switch (s) {
        case HoleState::Closed:
            return "zu";
        case HoleState::Erupting:
            return "bricht_aus";
        case HoleState::Open:
            return "offen";
        case HoleState::Destroyed:
            return "zerstört";
    }
    return "?";
}
const char* hole_mode_name(HoleMode m) {
    switch (m) {
        case HoleMode::Passive:
            return "passiv";
        case HoleMode::Alert:
            return "alarmiert";
        case HoleMode::Special:
            return "speziell";
    }
    return "?";
}

TypeId pick_bug_type(const std::array<int32_t, 15>& weights, int32_t sum, MsvcRand& rand) {
    // ABWEICHUNG: weighted_pick_439bd0 rechnet rand() % Summe ohne Prüfung. Leert eine Datei die Verteilung
    // (0x34a vor dem ersten bug_type) und trifft keine Zeile einen Typnamen (bug_type = larva, 3 Zeilen in den Daten),
    // ist die Summe 0 und das Original stürzt beim ersten Bug ab (Division durch 0). Hier gilt dann warrior.
    if (sum <= 0) return 0x1a;
    const uint32_t m = static_cast<uint32_t>(rand.next()) % static_cast<uint32_t>(sum);
    int32_t acc = 0;
    for (int i = 0; i < 15; ++i) {
        acc += weights[static_cast<size_t>(i)];
        if (acc > static_cast<int32_t>(m)) {
            const int v = i + 0xd;
            return static_cast<TypeId>(v == 0x1b ? 0x1c : v);
        }
    }
    return 0x1a;
}

std::optional<int32_t> parse_uber_note(std::string_view note) {
    int32_t a = 0, k = 0, b = 0;
    data::Scanner s(note);
    s.space().i32(a).space().i32(k).space().i32(b);
    if (s.fields() != 3) return std::nullopt;
    return k;
}

vec3 spawn_position(const Bughole& h, MsvcRand& rand, const nav::NavMesh* nav) {
    // spawn_pos_random_439940: Streuung pi bei Art 0 und 2, 0,5 bei Art 1; Abstand 10 bis 15 m (doppelt beim
    // Tanker-Loch), Basis der Richtungsknoten (Art 2) bzw. das Loch, Richtung +0x58 um den Zufallswinkel gedreht.
    float spread = 0.0f;
    if (h.kind == HoleKind::Feature || h.kind == HoleKind::SpawningPoint)
        spread = kPi;
    else if (h.kind == HoleKind::Dynamic)
        spread = 0.5f;
    float dist = static_cast<float>(static_cast<double>(rand.next()) * kRandScale * 5.0 + 10.0);
    if (h.flags & kBugholeTanker) dist = dist + dist;
    const vec3 base = h.kind == HoleKind::SpawningPoint ? h.direction_node : h.position;
    const float ang =
        static_cast<float>((static_cast<double>(rand.next()) * kRandScale * 2.0 - 1.0) * static_cast<double>(spread));
    const double c = std::cos(static_cast<double>(ang)), s = std::sin(static_cast<double>(ang));
    const float t1 = static_cast<float>(c * h.direction.x);
    const float dx = static_cast<float>(t1 - s * h.direction.y);
    const float t2 = static_cast<float>(c * h.direction.y);
    const float dy = static_cast<float>(s * h.direction.x + t2);
    const vec3 pos{static_cast<float>(static_cast<double>(dx) * dist + base.x),
                   static_cast<float>(static_cast<double>(dy) * dist + base.y), base.z};
    if (!h.in_region) return base;  // ohne Region (+0x70) bleibt der Bug an der Basis
    // ABWEICHUNG: Das Original zieht den Punkt mit dem Bewegungstest fn_49fc60 von der Basis aus durch das Netz (bleibt
    // an Wänden hängen). Hier: liegt der Punkt außerhalb des Netzes, gilt die Basis.
    if (nav && !nav->region_at(pos)) return base;
    return pos;
}

std::function<bool(const nav::NavNode&)> bughole_feature_check(const world::MapFile& map) {
    const world::MapFile* m = &map;
    return [m](const nav::NavNode& n) {
        // bughole_init_43ca20: Objekte der Knotenliste q+0x28, Klassenname per _strcmpi gegen "Bug Hole" (0x5645ac,
        // Unterobjekt +0x2c) und "BugHoleClosed" (0x56459c, +0x30); Feature nur mit beiden.
        bool open = false, closed = false;
        for (const std::string& name : n.objects)
            for (const world::Instance& in : m->instances) {
                if (!files::iequals(in.name, name)) continue;
                if (files::iequals(in.class_name, "Bug Hole")) open = true;
                if (files::iequals(in.class_name, "BugHoleClosed")) closed = true;
                break;
            }
        return open && closed;
    };
}

Bugholes::Bugholes(MsvcRand& rand, BugSpawner spawner, BugholeParams params)
    : rand_(rand), spawner_(std::move(spawner)), params_(std::move(params)) {
    if (debug::Registry* r = debug::active()) reg_ = register_debug(*r);
}

Bughole* Bugholes::find_mut(UnitId hole) {
    for (Bughole& h : holes_)
        if (h.unit == hole) return &h;
    return nullptr;
}
const Bughole* Bugholes::find(UnitId hole) const {
    for (const Bughole& h : holes_)
        if (h.unit == hole) return &h;
    return nullptr;
}

std::vector<vec3> Bugholes::open_holes() const {
    std::vector<vec3> out;
    for (const Bughole& h : holes_)
        if (h.state == HoleState::Open) out.push_back(h.position);
    return out;
}

UnitId Bugholes::nearest_hole(vec3 from) const {
    UnitId best = game::units::kNoUnit;
    float best_sq = 0.0f;
    for (const Bughole& h : holes_) {
        const vec3 d = h.position - from;
        const float sq = d.x * d.x + d.y * d.y + d.z * d.z;
        if (best == game::units::kNoUnit || sq < best_sq) best = h.unit, best_sq = sq;
    }
    return best;
}

void Bugholes::switch_mode(Bughole& h, HoleMode m) {
    // timer_restart_slot_43b390 mit timer_restart_43b2c0: Modus merken, Zeitgeber +0x20 mit dessen Zeit neu.
    h.mode = m;
    restart_spawn_timer(h);
}

void Bugholes::restart_spawn_timer(Bughole& h) {
    const int32_t t = h.mode_time_ms[static_cast<size_t>(h.mode)];
    h.spawn_timer = t != 0;
    h.spawn_left_ms = static_cast<uint32_t>(t);
    if (!h.spawn_timer) log::info("[BUGHOLE] Timer interval set to 0, not invalid but probably not a good thing.");
}

void Bugholes::erupt(Bughole& h, EruptStart start) const {
    // erupt_start_43afc0
    if (h.kind != HoleKind::Dynamic) {
        log::info("[BUGHOLE] Errupt message sent to non-dynamic bughole.");
        return;
    }
    if (h.state != HoleState::Closed) {
        log::info("[BUGHOLE] Errupt message sent to non-inert bughole.");
        return;
    }
    if (start == EruptStart::Open) {
        h.state = HoleState::Open;  // Animation +0x48, kein Ereignis
        h.erupt_left = 0.0f;
    } else {
        h.state = HoleState::Erupting;  // Animation +0x44, Effekt 0x637, Ton 0x219
        h.erupt_left = static_cast<float>(params_.erupt_seconds);
    }
    // fn_43c3a0 legt hier das Modell an und mit Bit 0x4000 den Tanker; ein Loch bricht nur einmal aus.
    if ((h.flags & kBugholeTanker) && params_.tanker_bug) h.tanker_due = true;
}

void Bugholes::sync_shield(Bughole& h, Unit& u) const {
    const bool always = (h.flags & (kHoleImmune | kHoleQueen)) != 0 || h.kind == HoleKind::SpawningPoint;
    const bool want = h.state != HoleState::Destroyed && (always || (params_.shield_closed && hole_immune(h)));
    // Nur das eigene Bit zurücknehmen: ein Skript darf die Einheit selbst schützen.
    if (want && !u.has(UnitInvulnerable)) {
        u.flags |= UnitInvulnerable;
        h.shielded = true;
    } else if (!want && h.shielded) {
        u.flags &= ~static_cast<uint32_t>(UnitInvulnerable);
        h.shielded = false;
    }
}

void Bugholes::finish_erupt(Bughole& h, UnitList& units, game::EventQueue& events) {
    // event_bug_spawn_439550 Phase 0: offen; Phase 3: limit_scale_439c20, dann bis zu +0xc4 Bugs, Abbruch beim ersten
    // Fehlschlag.
    h.state = HoleState::Open;
    float a = h.alarm;
    if (a > kBurstAlarmCap) a = kBurstAlarmCap;
    const double n = static_cast<double>(a * kBurstScale) *
                     static_cast<double>(h.mode_count[static_cast<size_t>(h.mode)] + h.centre_room);
    h.burst = static_cast<int32_t>(n);  // __ftol schneidet ab
    for (int32_t i = 0; i < h.burst; ++i)
        if (!spawn_bug(h, kNoType, units, events)) break;
}

bool Bugholes::enemy_in_zone(const Bughole& h, const UnitList& units) const {
    // ABWEICHUNG: Im Original setzen die Wachen der Zone das Bit, wenn sie einen Gegner bemerkt haben
    // (targets_start_43f070 aus den Zuständen der Bug-KI). Die KI der Engine meldet das nicht; hier gilt ein lebender,
    // sichtbarer Gegner im Radius der Zone (fn_43eb90: 25,0) um das Loch.
    const Unit* hu = units.find(h.unit);
    const Side side = hu ? hu->side : Side::Computer;
    const float r2 = params_.zone_radius * params_.zone_radius;
    bool hit = false;
    units.for_each([&](const Unit& u) {
        if (hit || u.side == side || !u.alive() || u.has(game::units::UnitHidden) || u.kind == UnitKind::Object) return;
        if (dist_sq(u.position, h.position) <= r2) hit = true;
    });
    return hit;
}

void Bugholes::update_zone(Bughole& h, const UnitList& units, double seconds) {
    // Zone des Lochs: jeder Alarm setzt ihre Zeit +0x38 auf 0 (targets_start_43f070), erst nach mehr als 40 s ohne
    // neuen Alarm fällt Bit 0 in +0x20 wieder (tree_time_update_43f270, flags20_clear_43f180). Der Modus des Lochs
    // folgt diesem Bit (timer_slot_sync_43b400).
    // ABWEICHUNG: Eine Zone ohne Wachen (+0x98 = 0) bliebe im Original für immer alarmiert; hier fällt auch sie ab.
    if (enemy_in_zone(h, units)) {
        h.zone_alert = true;
        h.zone_quiet = 0.0f;
        return;
    }
    if (!h.zone_alert) return;
    h.zone_quiet = static_cast<float>(h.zone_quiet + seconds);  // float wie im Original
    if (h.zone_quiet > kZoneHoldSeconds) h.zone_alert = false;
}

float Bugholes::influence_sum(const Bughole& h, const UnitList& units) {
    // influence_sum_434b00: per enemy within radius c (+0x88 of the hole) weight * sight factor * (1 - d²/c²).
    // ORIGINAL: the first unit adds 1 whatever its factor is, so a cloaked unit alone still gives 1.
    // Type flags: with 0x400000 and without 0x10040c8 are only soldiers and bugs (st_db_attr.txt); a script that clears
    // 0x400000 sets UnitPassable. Message 0x21c, not zero for a unit out of action, is alive() here.
    const Unit* hu = units.find(h.unit);
    const Side side = hu ? hu->side : Side::Computer;
    const float c = h.radius;
    const float c2 = c * c;
    float acc = 0.0f;
    bool first = false;
    units.for_each([&](const Unit& u) {
        if (u.side == side || !u.alive() || u.has(game::units::UnitHidden | game::units::UnitPassable)) return;
        if (u.kind != UnitKind::Soldier && u.kind != UnitKind::Bug) return;
        const float d2 = dist_sq(h.position, u.position);
        if (static_cast<double>(d2) > static_cast<double>(c2)) return;
        double v = static_cast<double>(game::units::presence_weight(u)) *
                   static_cast<double>(game::WeaponSystem::sight_factor(u)) *
                   (1.0 - static_cast<double>(d2) / static_cast<double>(c2));
        if (!first) {
            v += 1.0;
            first = true;
        }
        acc = static_cast<float>(v + static_cast<double>(acc));
    });
    return acc;
}

void Bugholes::near_check(Bughole& h, const UnitList& units, double seconds_avg) const {
    // near_check_toggle_43ac00: nah, solange der Spieler nah ist nur alle 10 s prüfen, fern in jedem Tick.
    if (!(h.flags & kHoleFar)) {
        h.near_time += seconds_avg;
        if (!(h.near_time >= params_.near_period_s)) return;
    }
    h.near_time = 0.0;
    const float zr = h.radius;  // +0xd8: Radius der Zone (group_center_radius_43f7d0 mit Einheit +0x88)
    bool is_near = false;
    if (params_.camera_point) {
        if (const std::optional<vec3> cam = params_.camera_point()) {
            const float s = view_distance_ + zr;  // Level +0x58
            if (!(dist_sq(*cam, h.position) > s * s)) is_near = true;
        }
    }
    if (!is_near) {
        const Unit* hu = units.find(h.unit);
        const Side side = hu ? hu->side : Side::Computer;
        units.for_each([&](const Unit& u) {
            if (is_near || u.side == side || !u.alive() || u.has(game::units::UnitHidden) || u.kind == UnitKind::Object)
                return;
            // ABWEICHUNG: Radius max(Einheit +0x88, 100); +0x88 der Menschen ist nicht gelesen, es gilt 100 (0x55c318).
            const float s = params_.near_unit_radius + zr;
            if (!(dist_sq(u.position, h.position) > s * s)) is_near = true;
        });
    }
    // toggle_flag_1000000_43ade0 (dessen Nachrichten an die Kinder, 0x32c und 0x43b280, entfallen).
    if (is_near)
        h.flags &= ~static_cast<uint32_t>(kHoleFar);
    else
        h.flags |= kHoleFar;
}

bool Bugholes::spawn_bug(Bughole& h, TypeId type_arg, UnitList& units, game::EventQueue& events) {
    // fn_4395c0
    if (!(alive_bugs_ < bug_limit_)) return false;  // global_5b851c_below_limit
    if (static_cast<int>(h.children.size()) >= h.max_children || too_many_units(units)) return false;
    const size_t mode = static_cast<size_t>(h.mode);
    TypeId type = type_arg;
    if (type == kNoType) {
        const bool room = h.centre_alive < h.centre_room || h.mode_alive < h.mode_count[mode];
        if (room && h.total_left != 0 && !(h.flags & kHoleFar)) {
            if (!(h.flags & kHoleRing) && h.total_left > 0) --h.total_left;
            type = (h.flags & kHoleFixedType) ? h.fixed_type : pick_bug_type(h.weights, h.weight_sum, rand_);
        } else {
            if (h.workers_alive >= h.num_workers) return false;
            type = ai::kWorkerBugType;
        }
    }
    BugSpawnRequest r;
    r.type = type;
    r.hole = h.unit;
    r.side = Side::Computer;
    if (const Unit* hu = units.find(h.unit)) r.side = hu->side;
    r.yaw = std::atan2(h.direction.y, h.direction.x);
    // Im Original legt 0x113 den Bug am Loch an und setzt ihn danach (0x266) auf den Zufallspunkt; die Reihenfolge der
    // Züge von rand() ist dieselbe. Ohne Richtungsknoten bleibt er am Loch. Der Platz auf dem Ring der Zone
    // (place_at_random_ring_439810, Bit 0x1000) entfällt: kein Setzer von Bit 0x1000 gefunden.
    r.position = (h.flags & kHoleNoDirection) ? h.position : spawn_position(h, rand_, nav_);
    const UnitId id = make_bug(r, units, events);
    if (id == kNoUnit) return false;
    register_child(h, id, type);
    report_spawn(h, {id, type}, r.position, events);
    return true;
}

bool Bugholes::too_many_units(const UnitList& units) const {
    if (params_.swarm == game::SwarmRules{}) return false;  // the original has no such limit
    int living = 0;
    units.for_each([&](const Unit& u) { living += u.alive() ? 1 : 0; });
    return living >= kModLivingUnitCap;
}

UnitId Bugholes::make_bug(const BugSpawnRequest& r, UnitList& units, game::EventQueue& events) {
    UnitId id = kNoUnit;
    if (spawner_) {
        id = spawner_(r);
    } else {
        Unit u;
        u.kind = UnitKind::Bug;
        u.type = r.type;
        u.side = r.side;
        u.place(r.position, r.yaw);
        id = units.add(std::move(u));
        events.push(game::EventKind::UnitCreated, id);
    }
    if (Unit* u = units.find(id)) u->owner = r.hole;
    return id;
}

void Bugholes::register_child(Bughole& h, UnitId id, TypeId type) {
    // add_target_439b00: Arbeiter zählen in +0x120 bis +0x124, die übrigen erst in die Mitte (+0x128 bis +0x12c), dann
    // in den Modus (+0x130 bis zur Zahl des Modus); nur diese zählen global (global_5b851c_next). Ohne Platz bleibt der
    // Bug ohne Eintrag (ORIGINAL: fn_4395c0 meldet trotzdem Erfolg).
    const size_t mode = static_cast<size_t>(h.mode);
    bool registered = false;
    if (static_cast<int>(h.children.size()) < h.max_children) {
        if (type == ai::kWorkerBugType) {
            if (h.workers_alive < h.num_workers) {
                ++h.workers_alive;
                registered = true;
            }
        } else {
            if (h.centre_alive < h.centre_room) {
                ++h.centre_alive;
                registered = true;
            } else if (h.mode_alive < h.mode_count[mode]) {
                ++h.mode_alive;
                registered = true;
            }
            if (registered) ++alive_bugs_;
        }
    }
    if (registered) h.children.push_back(BugholeChild{id, type});
}

void Bugholes::report_spawn(Bughole& h, const BugholeChild& child, vec3 pos, game::EventQueue& events) {
    ++h.spawned;
    game::GameEvent e;
    e.kind = game::EventKind::BugSpawned;
    e.unit = child.unit;
    e.other = h.unit;
    e.a = child.type;
    e.pos = pos;
    events.push(std::move(e));
}

void Bugholes::spawn_tanker(Bughole& h, UnitList& units, game::EventQueue& events) {
    // fn_43c3a0 mit Bit 0x4000: 0x113 (Typ 0x19) bei Loch + Richtung * 16 (0x55c568), Blick in Richtung, 0x34d
    // (add_target_439b00), Kennung nach +0x1f8. Ohne Prüfung der Höchstzahl lebender Bugs.
    BugSpawnRequest r;
    r.type = kTankerBugType;
    r.hole = h.unit;
    r.side = Side::Computer;
    if (const Unit* hu = units.find(h.unit)) r.side = hu->side;
    r.position = h.position + h.direction * kTankerOffset;
    r.yaw = std::atan2(h.direction.y, h.direction.x);
    const UnitId id = make_bug(r, units, events);
    if (id == kNoUnit) return;
    h.tanker = id;
    if (Unit* t = units.find(id)) t->emerge_left = -1.0f;  // action 6 of the tanker: the "erupt" clip
    register_child(h, id, r.type);
    report_spawn(h, {id, r.type}, r.position, events);
    log::info("[BUGHOLE] Tanker-Bug %u aus Loch %s", static_cast<unsigned>(id), h.note.c_str());
}

void Bugholes::child_died(Bughole& h, const BugholeChild& c) {
    // Nachricht 0x349 (L_43a80c in entry_b5_message_439d20). ORIGINAL: Ein toter Bug zieht zuerst vom Modus ab, dann
    // von der Mitte, gleich in welchen Zähler er beim Anlegen kam; Arbeiter nur, wenn das Loch Arbeiter hat.
    if (c.type == ai::kWorkerBugType && h.num_workers > 0) {
        --h.workers_alive;
    } else if (h.mode_alive > 0) {
        if (alive_bugs_ > 0) --alive_bugs_;  // global_5b851c_prev
        --h.mode_alive;
    } else if (h.centre_alive > 0) {
        --h.centre_alive;
        if (alive_bugs_ > 0) --alive_bugs_;
    }
    for (size_t i = 0; i < h.children.size(); ++i)
        if (h.children[i].unit == c.unit) {
            h.children.erase(h.children.begin() + static_cast<std::ptrdiff_t>(i));
            break;
        }
}

void Bugholes::cleanup(Bughole& h) {
    // cleanup_spawn_effects_43b540 (ohne Effekte, Trümmer, Ton): Zustand 3, Zeitgeber weg, Werte 0. Die Meldung 0x918
    // an die Missionssteuerung kommt hier als UnitKilled des Lochs aus den Waffen (Wunsch im Bericht).
    h.state = HoleState::Destroyed;
    h.spawn_timer = false;
    h.alarm = 0.0f;
    h.influence = 0.0f;
    h.burst = 0;
}

uint32_t Bugholes::elapsed_ms(const FrameTime& time) {
    uint32_t elapsed = 0;
    if (!have_total_) {
        elapsed = static_cast<uint32_t>(std::llround(time.ms));
        have_total_ = true;
    } else {
        elapsed = static_cast<uint32_t>(time.total_ms - last_total_ms_);
    }
    last_total_ms_ = time.total_ms;
    return elapsed;
}

void Bugholes::on_event(const game::GameEvent& e, UnitList& units, game::EventQueue& events) {
    if (e.kind == game::EventKind::BugholeControl) {
        control(e.a, {e.b, e.value, e.pos}, units, events);
        return;
    }
    if (e.kind == game::EventKind::ScriptSignal) {
        read_level_mark(e, units, events);
        return;
    }
    if (e.kind != game::EventKind::UnitDamaged) return;
    Bughole* h = find_mut(e.unit);
    if (!h) return;
    h->flags |= kHoleHit;
    const Unit* hu = units.find(h->unit);
    if (hu && hu->health <= 0.0f && h->state != HoleState::Destroyed) cleanup(*h);
}

void Bugholes::tick(UnitList& units, game::EventQueue& events, const FrameTime& time, uint64_t /*tick*/) {
    const prof::Scope zone(prof::Zone::Bugholes);
    HoleStep step;
    step.elapsed_ms = elapsed_ms(time);
    step.seconds = float32(time.seconds_avg);  // frame_seconds_avg, float im Original

    // Treffer (Nachricht 0x219, L_43a473): Bit 0x10000 für den nächsten Einfluss; ist die Gesundheit danach <= 0,
    // Abbau. Das Original prüft die Gesundheit nur hier, nicht in jedem Bild.
    // Nachrichten der Skripte (BugholeControl und die Marken) kommen aus demselben Zeiger.
    events.read(cursor_, [&](const game::GameEvent& e) { on_event(e, units, events); });

    for (Bughole& h : holes_) tick_hole(h, units, events, step);
}

void Bugholes::tick_hole(Bughole& h, UnitList& units, game::EventQueue& events, const HoleStep& step) {
    reap(h, units);
    if (h.state == HoleState::Destroyed) return;
    run_timers(h, units, events, step.elapsed_ms);
    // Nachricht 0x213 (je Bild).
    step_alarm(h, step.seconds);
    step_state(h, units, events, step.seconds);
    if (h.tanker_due) {
        h.tanker_due = false;
        spawn_tanker(h, units, events);
    }
    if (Unit* hu = units.find(h.unit)) sync_shield(h, *hu);
}

void Bugholes::reap(Bughole& h, const UnitList& units) {
    // Tod des Lochs (Einheit tot oder entfernt, UnitDead setzen die Waffen) und Tod der Kinder (0x349).
    if (h.state != HoleState::Destroyed) {
        const Unit* hu = units.find(h.unit);
        if (!hu || !hu->alive()) cleanup(h);
    }
    for (size_t i = 0; i < h.children.size();) {
        const BugholeChild c = h.children[i];
        const Unit* u = units.find(c.unit);
        if (!u || !u->alive())
            child_died(h, c);
        else
            ++i;
    }
}

void Bugholes::run_timers(Bughole& h, UnitList& units, game::EventQueue& events, uint32_t elapsed) {
    // Zeitgeber (Nachricht 6), in der Reihenfolge ihres Anlegens: +0x24 Einfluss, +0x20 Erzeugen.
    if (countdown(h.influence_left_ms, elapsed, kBugholeInfluencePeriodMs) && h.kind == HoleKind::Dynamic &&
        !h.dormant() && h.radius > 0.0f) {
        h.influence = influence_sum(h, units);
        if (h.flags & kHoleHit) {
            h.influence += kHitBonus;
            h.flags &= ~static_cast<uint32_t>(kHoleHit);
        }
        if (!(h.influence < h.alarm)) {
            h.alarm_hold = 0.0f;
            h.alarm = h.influence;
        }
    }
    if (h.spawn_timer &&
        countdown(h.spawn_left_ms, elapsed, static_cast<uint32_t>(h.mode_time_ms[static_cast<size_t>(h.mode)]))) {
        if (h.active() && h.state == HoleState::Open) spawn_bug(h, kNoType, units, events);
    }
}

void Bugholes::step_alarm(Bughole& h, double seconds) {
    // Rechnung in float wie im Original: jede Operation auf float gerundet.
    if (h.age < kAgeCap) h.age = static_cast<float>(h.age + seconds);
    if (h.alarm_hold < kAlarmHoldSeconds) {  // timer_step_43cf80
        h.alarm_hold = static_cast<float>(h.alarm_hold + seconds);
    } else {
        h.alarm = static_cast<float>(h.alarm - float32(seconds * kAlarmDecay));
        if (h.alarm < h.influence) h.alarm = h.influence;
    }
}

void Bugholes::step_state(Bughole& h, UnitList& units, game::EventQueue& events, double seconds) {
    switch (h.state) {
        case HoleState::Closed:
            if (!h.dormant() && h.alarm > h.threshold) erupt(h, EruptStart::Animated);  // dispatch_123_cmp_43b3c0
            break;
        case HoleState::Erupting:
            // Im Original Effekte am Loch (random_child_effect_43b130), dann das Ereignis der Animation.
            h.erupt_left = static_cast<float>(h.erupt_left - seconds);
            if (!(h.erupt_left > 0.0f)) finish_erupt(h, units, events);
            break;
        case HoleState::Open:
            step_open(h, units, seconds);
            break;
        case HoleState::Destroyed:
            break;
    }
}

void Bugholes::step_open(Bughole& h, const UnitList& units, double seconds) {
    if (h.kind != HoleKind::SpawningPoint && !(h.flags & kHoleNoDirection)) near_check(h, units, seconds);
    // timer_slot_sync_43b400: passiv <-> alarmiert nach der Zone; speziell bleibt.
    update_zone(h, units, seconds);
    if (h.mode == HoleMode::Passive && h.zone_alert)
        switch_mode(h, HoleMode::Alert);
    else if (h.mode == HoleMode::Alert && !h.zone_alert)
        switch_mode(h, HoleMode::Passive);
}

void Bugholes::debug_lines(debug::Output& out) const {
    out.print("wanzenlöcher: %u lebend=%d grenze=%d", static_cast<unsigned>(holes_.size()), alive_bugs_, bug_limit_);
    for (const Bughole& h : holes_) {
        const size_t m = static_cast<size_t>(h.mode);
        char line[400];
        std::snprintf(line, sizeof line,
                      "loch: id=%u notiz=%s nr=%d art=%s zustand=%s modus=%s aktiv=%d schlaf=%d fern=%d "
                      "zeitgeber=%dms rest=%ums alarm=%.2f schwelle=%.2f erzeugt=%d kinder=%u mitte=%d/%d "
                      "modus_bugs=%d/%d arbeiter=%d/%d übrig=%d geschützt=%d tanker=%u",
                      static_cast<unsigned>(h.unit), h.note.c_str(), h.id, hole_kind_name(h.kind),
                      hole_state_name(h.state), hole_mode_name(h.mode), h.active() ? 1 : 0, h.dormant() ? 1 : 0,
                      (h.flags & kHoleFar) ? 1 : 0, h.mode_time_ms[m], h.spawn_timer ? h.spawn_left_ms : 0u,
                      static_cast<double>(h.alarm), static_cast<double>(h.threshold), h.spawned,
                      static_cast<unsigned>(h.children.size()), h.centre_alive, h.centre_room, h.mode_alive,
                      h.mode_count[m], h.workers_alive, h.num_workers, h.total_left, h.shielded ? 1 : 0,
                      static_cast<unsigned>(h.tanker));
        out.line(line);
    }
    if (controls_ > 0)
        out.print("steuerung: anzahl=%u zuletzt=0x%x id=%d löcher=%d", controls_, static_cast<unsigned>(last_control_),
                  last_control_id_, last_control_holes_);
}

debug::Registration Bugholes::register_debug(debug::Registry& registry) {
    return debug::Registration(
        registry,
        registry.add("bugs",
                     "bugs: KI der Bugs (Zustand, Ziel, Abstand, Auftrag) und Wanzenlöcher (Modus, Zeitgeber, "
                     "erzeugt, übrig)",
                     [this](const debug::Args&, debug::Output& out) {
                         if (ai_) ai_->debug_lines(out);
                         debug_lines(out);
                         return debug::Outcome::done();
                     }));
}

}  // namespace restta::mission

#include "mission/bugholes.h"

#include "core/files.h"
#include "core/log.h"
#include "data/scan.h"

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
using game::units::UnitKind;
using game::units::UnitList;

namespace {

constexpr double kRandScale = 1.0 / 32767.0;   // 0x55c4ac (3,0518509e-05 als float)
constexpr float kPi = 3.14159274f;             // 0x40490fdb (spawn_pos_random_439940)
constexpr uint32_t kInfluencePeriodMs = 2000;  // bughole_init_43cba0: timer_ms_add_e0_537530(target, 2000, ...)
constexpr float kAlarmHoldSeconds = 40.0f;     // 0x55c4c4 (timer_step_43cf80)
constexpr float kZoneHoldSeconds = 40.0f;      // 0x55c4c4 (tree_time_update_43f270)
constexpr float kAlarmDecay = 0.2f;            // 0x55c32c
constexpr float kHitBonus = 5.0f;              // 0x55c344 (Nachricht 6, Bit 0x10000)
constexpr float kBurstAlarmCap = 8.0f;         // 0x55c380 (limit_scale_439c20)
constexpr float kBurstScale = 0.125f;          // 0x55c55c
constexpr float kAgeCap = 900.0f;              // 0x55c438 (Nachricht 0x213, +0xa4)
constexpr int kMaxUberCandidates = 0x27;       // node_collect_4f1300
constexpr uint32_t kHoleRing = 0x1000;         // fn_4395c0: Platz auf dem Ring der Zone, Setzer nicht gefunden
constexpr float kFeatureRadius = 150.0f;       // link_pair_43ce60: Einheit +0x88 = 0x43160000
constexpr float kDynamicRadius = 60.0f;        // reset_state_43ce30: Einheit +0x88 = 0x42700000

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

void note(Diagnostics* diag, std::string code, std::string text) {
    if (diag) diag->push_back(Diagnostic{0, std::move(code), std::move(text)});
}

std::string format(const char* fmt, double a, double b) {
    char buf[160];
    std::snprintf(buf, sizeof buf, fmt, a, b);
    return buf;
}

const char* designator_name(BugholeKey k) {
    switch (k) {
        case BugholeKey::Cage:
            return "cage";
        case BugholeKey::HopperCage:
            return "hopper cage";
        case BugholeKey::TrainingCage:
            return "training cage";
        case BugholeKey::Queen:
            return "queen";
        default:
            return "?";
    }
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
    return const_cast<Bugholes*>(this)->find_mut(hole);
}

int Bugholes::create(const nav::NavMesh& nav, std::span<const MissionBughole> bh_files, const LevelEntry& level,
                     UnitList& units, game::EventQueue* events, Diagnostics* diag) {
    nav_ = &nav;
    // fn_4edb00 direkt vor misscont_spawn_uber_bugholes_4f1330: Zähler 0x5b851c = 0, Grenze 0x5b8520 = Level +0xc4.
    alive_bugs_ = 0;
    bug_limit_ = level.unknown_c4;
    view_distance_ = level.view_distance;
    std::vector<UnitId> adopted;
    const auto& nodes = nav.nodes();
    int made = 0;

    const auto make = [&](nav::NodeIndex ni) {
        const nav::NavNode& n = nodes[ni];
        // Einheit Typ 0x22 am Knoten: vorhandene übernehmen (anderes System hat sie schon angelegt), sonst anlegen.
        Unit* hole_unit = nullptr;
        units.for_each([&](Unit& u) {
            if (hole_unit || u.kind != UnitKind::Structure || u.type != kBugholeUnitType) return;
            for (UnitId a : adopted)
                if (a == u.id) return;
            if (game::units::distance_xy(u.position, n.pos) < 0.5f) hole_unit = &u;
        });
        if (!hole_unit) {
            Unit u;
            u.kind = UnitKind::Structure;
            u.type = kBugholeUnitType;
            u.side = Side::Computer;
            u.flags = game::units::UnitNoSelect;
            u.label = n.note;
            u.place(n.pos, 0.0f);
            const UnitId id = units.add(std::move(u));
            hole_unit = units.find(id);
            if (events) events->push(game::EventKind::UnitCreated, id);
        }
        adopted.push_back(hole_unit->id);

        BugholeSite site;
        site.position = hole_unit->position;
        site.note = n.note;
        // bughole_init_43ca20 mit node_find_type9_43ce00: erster Nachbar vom Typ 9 ohne Bit 24.
        for (const nav::LinkIndex l : n.links) {
            const nav::NavNode& o = nodes[nav.link(l).other(ni)];
            if (o.removed || o.type() != nav::kTypeBughole || (o.flags & kNodeBughole)) continue;
            site.direction_node = o.pos;
            break;
        }
        site.feature = params_.is_feature ? params_.is_feature(n) : n.objects.size() >= 2;
        site.in_region = nav.region_at(site.position).has_value();
        const BugholeFile* file = nullptr;
        for (const MissionBughole& f : bh_files)
            if (files::iequals(f.note, n.note)) {
                file = &f.file;
                break;
            }
        if (!file)
            note(diag, "bughole.no_file",
                 "Knoten " + std::to_string(n.id) + " Notiz [" + n.note + "]: keine bh-Datei, Vorgaben des Levels");
        add(*hole_unit, site, file, level, diag);
        ++made;
    };

    for (nav::NodeIndex i = 0; i < nodes.size(); ++i) {
        const nav::NavNode& n = nodes[i];
        if (n.removed || n.type() != nav::kTypeBughole || !(n.flags & kNodeBughole)) continue;
        if (!(n.flags & kNodeUberBughole)) {
            make(i);
            continue;
        }
        // Uber-Loch (misscont_spawn_uber_bugholes_4f1330). In den 25 Einsätzen trägt kein Typ-9-Knoten Bit 26.
        const std::optional<int32_t> k = parse_uber_note(n.note);
        if (!k) {
            note(diag, "misscont.uber_note",
                 "[MISSCONT] Uber-bughole creation, failed to parse note string. Notiz [" + n.note + "]");
            continue;
        }
        std::vector<nav::NodeIndex> cand;
        for (const nav::LinkIndex l : n.links) {
            const nav::NodeIndex o = nav.link(l).other(i);
            if (!(nodes[o].flags & kNodeUberBughole) && static_cast<int>(cand.size()) < kMaxUberCandidates)
                cand.push_back(o);
        }
        // Vergleich vorzeichenlos wie im Original (negative Zahl: zu wenig Kandidaten).
        if (cand.size() < static_cast<uint32_t>(*k)) {
            note(diag, "misscont.uber_nodes", "[MISSCONT] Uber-bughole creation, less than minimum number of nodes.");
            continue;
        }
        for (int32_t left = *k; left != 0; --left) {
            const uint32_t idx = static_cast<uint32_t>(rand_.next()) % static_cast<uint32_t>(cand.size());
            // ORIGINAL (Nachbau 0x4f1330): Jedes der k Löcher entsteht am Uber-Knoten selbst; der gezogene Kandidat
            // wird nur aus der Liste genommen.
            make(i);
            cand.erase(cand.begin() + idx);
        }
    }
    return made;
}

Bughole& Bugholes::add(Unit& hole_unit, const BugholeSite& site, const BugholeFile* file, const LevelEntry& level,
                       Diagnostics* diag) {
    bug_limit_ = level.unknown_c4;
    view_distance_ = level.view_distance;
    Bughole h;
    h.unit = hole_unit.id;
    h.note = site.note;
    h.position = hole_unit.position;
    // bughole_init_43ca20: Richtung zum Richtungsknoten in der Ebene, normiert; ohne ihn Hopper-Loch.
    if (site.direction_node) {
        h.direction_node = *site.direction_node;
        vec3 d{site.direction_node->x - h.position.x, site.direction_node->y - h.position.y, 0.0f};
        const float len = std::sqrt(d.x * d.x + d.y * d.y);
        // ABWEICHUNG: Richtungsknoten genau auf dem Loch ergäbe im Original eine Division durch 0
        // (vec3_normalize_53ca50).
        h.direction = len > 0.0f ? vec3{d.x / len, d.y / len, 0.0f} : vec3{1.0f, 0.0f, 0.0f};
    } else {
        note(diag, "bughole.no_direction",
             "[BUGHOLE] Bughole with no direction node found...Creating Hopper Bughole (" + site.note + ")");
        h.direction = vec3{0.0f, 0.0f, 1.0f};
        h.direction_node = h.position;
        h.flags |= kHoleNoDirection;
    }
    if (site.feature) {
        h.kind = HoleKind::Feature;  // link_pair_43ce60: offen, Radius 150, Netzobjekt "BUG"
        h.state = HoleState::Open;
        h.radius = kFeatureRadius;
    } else {
        h.kind = HoleKind::Dynamic;  // reset_state_43ce30: zu, Radius 60
        h.state = HoleState::Closed;
        h.radius = kDynamicRadius;
    }
    // bughole_init_43cba0
    h.in_region = false;
    if (!(h.flags & kHoleNoDirection)) {
        h.in_region = site.in_region;
        if (!h.in_region)
            note(diag, "bughole.outside",
                 format("[BUGHOLE] Bughole created outside BStar net: Pos[%f, %f].", h.position.x, h.position.y));
    }
    h.influence_left_ms = kInfluencePeriodMs;
    h.threshold = 1.0f;
    h.weights = {};
    h.weights[kDefaultBugKind] = kDefaultBugPercent;  // Nachrichten 0x34a, 0x34b(0xd, 100)
    h.weight_sum = kDefaultBugPercent;
    h.num_workers = (!(h.flags & kHoleNoDirection) && h.kind == HoleKind::Feature) ? level.bughole_workers : 0;
    h.centre_bugs = level.bughole_centrebugs - 1;
    if (h.centre_bugs < 1) h.centre_bugs = 1;
    h.mode_count = {0, level.unknown_b4, 0};
    h.total_left = level.total_bugs;
    h.mode_time_ms = {level.timer_b8_ms, level.timer_bc_ms, 20000};
    h.id = 0;
    h.fixed_type = ai::kWorkerBugType;  // +0x74 = 0x1b
    h.mode = HoleMode::Passive;
    // send_300_mission_text_43cf10: Datei bh_<Notiz>.txt
    if (file) apply_file(h, *file, diag);
    // Zeitgeber +0x20 mit der Zeit des Startmodus (timer_restart_43b2c0).
    h.spawn_timer = h.mode_time_ms[static_cast<size_t>(h.mode)] != 0;
    h.spawn_left_ms = static_cast<uint32_t>(h.mode_time_ms[static_cast<size_t>(h.mode)]);
    if (!h.spawn_timer)
        note(diag, "bughole.timer_zero",
             "[BUGHOLE] Timer interval set to 0, not invalid but probably not a good thing. (" + h.note + ")");
    // spawn_marker_43ae40 und tree_sum_9c_43f780: Platz der Mitte aus der Zone (vermutet: nur dieses Loch).
    h.centre_room = h.centre_bugs;
    switch (h.kind) {
        case HoleKind::Feature:
            // Spieler gilt zuerst als fern; near_check_toggle_43ac00 prüft dann sofort (hier im nächsten Tick).
            if (!(h.flags & kHoleNoDirection)) h.flags |= kHoleFar;
            log::debug("[BUGHOLE] Feature Object Bughole Created. (%s)", h.note.c_str());
            break;
        case HoleKind::Dynamic:
            log::debug("[BUGHOLE] Dynamic Object Bughole Created. (%s)", h.note.c_str());
            break;
        case HoleKind::SpawningPoint:
            log::debug("[BUGHOLE] Spawning Point Bughole Created. (%s)", h.note.c_str());
            break;
    }
    holes_.push_back(std::move(h));
    return holes_.back();
}

void Bugholes::apply_file(Bughole& h, const BugholeFile& f, Diagnostics* diag) {
    // bughole_read_key_43bae0; die Werte gelten wie die letzte wirksame Zeile (bughole_file.h).
    for (size_t m = 0; m < 3; ++m) {
        if (f.modes[m].count) h.mode_count[m] = *f.modes[m].count;        // 0x346
        if (f.modes[m].time_ms) h.mode_time_ms[m] = *f.modes[m].time_ms;  // 0x345
    }
    if (f.replaces_bug_types) {  // 0x34a vor dem ersten bug_type
        h.weights = {};
        h.weight_sum = 0;
    }
    for (const BugholeBugType& t : f.bug_types) {  // 0x34b: Anteil setzen, Summe über alle 15 neu
        if (t.kind < 0 || t.kind >= 15) continue;
        h.weights[static_cast<size_t>(t.kind)] = t.percent;
        int32_t sum = 0;
        for (int32_t w : h.weights) sum += w;
        h.weight_sum = sum;
    }
    if (f.activated) {
        if (*f.activated)
            h.flags &= ~static_cast<uint32_t>(kBugholeInactive);
        else
            h.flags |= kBugholeInactive;
    }
    if (f.id) h.id = *f.id;
    if (f.start_mode) h.mode = static_cast<HoleMode>(*f.start_mode);
    h.flags |= f.flags_set;
    if (f.threshold) h.threshold = *f.threshold;
    if (f.num_workers) h.num_workers = *f.num_workers;
    if (f.centre_bugs) h.centre_bugs = *f.centre_bugs;
    if (f.total_bugs) h.total_left = *f.total_bugs;
    // Bezeichner in Dateireihenfolge. ABWEICHUNG möglich: Zahlen hinter einem Bezeichner (z.B. num_workers nach
    // spawning_point) wirken im Original danach; bughole_file.h hält nur den letzten Wert ohne Zeile.
    for (const BugholeDesignator& d : f.designators) {
        const std::string at = " (Zeile " + std::to_string(d.line) + ", " + h.note + ")";
        switch (d.key) {
            case BugholeKey::SpawningPoint:
                if (h.kind == HoleKind::Feature) {
                    note(diag, "bughole.designator",
                         "[BUGHOLE] Cannot make a feature object bughole into a spawning point." + at);
                    break;
                }
                h.kind = HoleKind::SpawningPoint;  // +0x10 = 2, +0xc = 2, Markierung weg, +0x124 = 0
                h.state = HoleState::Open;
                h.num_workers = 0;
                break;
            case BugholeKey::Cage:
            case BugholeKey::HopperCage:
            case BugholeKey::TrainingCage:
            case BugholeKey::Queen: {
                const uint32_t bit = d.key == BugholeKey::Cage           ? kHoleCage
                                     : d.key == BugholeKey::HopperCage   ? kHoleHopperCage
                                     : d.key == BugholeKey::TrainingCage ? kHoleTrainingCage
                                                                         : kHoleQueen;
                if (h.kind != HoleKind::Dynamic) {
                    note(
                        diag, "bughole.designator",
                        std::string("[BUGHOLE] Designator ") + designator_name(d.key) + " not on dynamic bughole" + at);
                    break;
                }
                if (h.flags & bit) {
                    note(diag, "bughole.designator",
                         std::string("[BUGHOLE] Designator ") + designator_name(d.key) + " used twice" + at);
                    break;
                }
                h.flags |= bit;  // Käfige verändern nur Aussehen und Größe des Objekts (fn_43c3a0)
                break;
            }
            case BugholeKey::Erupted:
                if (h.kind != HoleKind::Dynamic) {
                    note(diag, "bughole.designator", "[BUGHOLE] Bughole text file contains erupted, not dynamic" + at);
                    break;
                }
                erupt(h, true);  // erupt_start_43afc0(p, 0, 1): sofort offen
                break;
            case BugholeKey::Wall:
                if (h.kind != HoleKind::Feature) {
                    note(diag, "bughole.designator", "[BUGHOLE] Identifier wall used on non-feature bughole" + at);
                    break;
                }
                h.flags |= kHoleWall;  // nur Lage des Objekts
                break;
            default:
                break;
        }
    }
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

void Bugholes::erupt(Bughole& h, bool open_now) {
    // erupt_start_43afc0
    if (h.kind != HoleKind::Dynamic) {
        log::info("[BUGHOLE] Errupt message sent to non-dynamic bughole.");
        return;
    }
    if (h.state != HoleState::Closed) {
        log::info("[BUGHOLE] Errupt message sent to non-inert bughole.");
        return;
    }
    if (open_now) {
        h.state = HoleState::Open;  // Animation +0x48, kein Ereignis
        h.erupt_left = 0.0f;
    } else {
        h.state = HoleState::Erupting;  // Animation +0x44, Effekt 0x637, Ton 0x219
        h.erupt_left = params_.erupt_seconds;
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

void Bugholes::update_zone(Bughole& h, const UnitList& units, float seconds) {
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
    h.zone_quiet += seconds;
    if (h.zone_quiet > kZoneHoldSeconds) h.zone_alert = false;
}

float Bugholes::influence_sum(const Bughole& h, const UnitList& units) const {
    // influence_sum_434b00: je Gegner im Radius c (Einheit +0x88 des Lochs) e * Faktor * (1 - d²/c²), der erste + 1.
    // ABWEICHUNG: e = (+0x9c * 0,001 + 1) * 2 mit +0x9c = 0 und Faktor (Nachricht 0x250) = 1; beide Werte der
    // Einheiten sind nicht gelesen.
    const Unit* hu = units.find(h.unit);
    const Side side = hu ? hu->side : Side::Computer;
    const float c = h.radius;
    const float c2 = c * c;
    float acc = 0.0f;
    bool first = false;
    units.for_each([&](const Unit& u) {
        if (u.side == side || !u.alive() || u.has(game::units::UnitHidden) || u.kind == UnitKind::Object) return;
        const float d2 = dist_sq(h.position, u.position);
        if (static_cast<double>(d2) > static_cast<double>(c2)) return;
        const float e = 2.0f;
        double v = static_cast<double>(e) * (1.0 - static_cast<double>(d2) / static_cast<double>(c2));
        if (!first) {
            v += 1.0;
            first = true;
        }
        acc = static_cast<float>(v + static_cast<double>(acc));
    });
    return acc;
}

void Bugholes::near_check(Bughole& h, const UnitList& units, float seconds_avg) {
    // near_check_toggle_43ac00: nah, solange der Spieler nah ist nur alle 10 s prüfen, fern in jedem Tick.
    if (!(h.flags & kHoleFar)) {
        h.near_time += seconds_avg;
        if (!(h.near_time >= params_.near_period_s)) return;
    }
    h.near_time = 0.0f;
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
    if (static_cast<int>(h.children.size()) >= kBugholeMaxChildren) return false;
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
    UnitId id = kNoUnit;
    if (spawner_) {
        id = spawner_(r);
    } else {
        Unit u;
        u.kind = UnitKind::Bug;
        u.type = type;
        u.side = r.side;
        u.owner = h.unit;
        u.place(r.position, r.yaw);
        id = units.add(std::move(u));
        events.push(game::EventKind::UnitCreated, id);
    }
    if (id == kNoUnit) return false;
    if (Unit* u = units.find(id)) u->owner = h.unit;
    // add_target_439b00: Arbeiter zählen in +0x120 bis +0x124, die übrigen erst in die Mitte (+0x128 bis +0x12c), dann
    // in den Modus (+0x130 bis zur Zahl des Modus); nur diese zählen global (global_5b851c_next). Ohne Platz bleibt der
    // Bug ohne Eintrag (ORIGINAL: fn_4395c0 meldet trotzdem Erfolg).
    bool registered = false;
    if (static_cast<int>(h.children.size()) < kBugholeMaxChildren) {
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
    ++h.spawned;
    game::GameEvent e;
    e.kind = game::EventKind::BugSpawned;
    e.unit = id;
    e.other = h.unit;
    e.a = type;
    e.pos = r.position;
    events.push(std::move(e));
    return true;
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

void Bugholes::tick(UnitList& units, game::EventQueue& events, const FrameTime& time, uint64_t /*tick*/) {
    uint32_t elapsed = 0;
    if (!have_total_) {
        elapsed = static_cast<uint32_t>(std::llround(time.ms));
        have_total_ = true;
    } else {
        elapsed = static_cast<uint32_t>(time.total_ms - last_total_ms_);
    }
    last_total_ms_ = time.total_ms;
    const float secs = static_cast<float>(time.seconds_avg);  // frame_seconds_avg

    // Treffer (Nachricht 0x219, L_43a473): Bit 0x10000 für den nächsten Einfluss; ist die Gesundheit danach <= 0,
    // Abbau. Das Original prüft die Gesundheit nur hier, nicht in jedem Bild.
    // Nachrichten der Skripte (0x353) kommen als Marke aus demselben Zeiger.
    events.read(cursor_, [&](const game::GameEvent& e) {
        if (e.kind == game::EventKind::ScriptSignal && e.text == kSignalBugholeMode) {
            if (e.b >= 0 && e.b <= static_cast<int32_t>(HoleMode::Special))
                set_mode_by_id(e.a, static_cast<HoleMode>(e.b));
            return;
        }
        if (e.kind != game::EventKind::UnitDamaged) return;
        Bughole* h = find_mut(e.unit);
        if (!h) return;
        h->flags |= kHoleHit;
        const Unit* hu = units.find(h->unit);
        if (hu && hu->health <= 0.0f && h->state != HoleState::Destroyed) cleanup(*h);
    });

    for (Bughole& h : holes_) {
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
        if (h.state == HoleState::Destroyed) continue;

        // Zeitgeber (Nachricht 6), in der Reihenfolge ihres Anlegens: +0x24 Einfluss, +0x20 Erzeugen.
        if (countdown(h.influence_left_ms, elapsed, kInfluencePeriodMs)) {
            if (h.kind == HoleKind::Dynamic && !h.dormant() && h.radius > 0.0f) {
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
        }
        if (h.spawn_timer &&
            countdown(h.spawn_left_ms, elapsed, static_cast<uint32_t>(h.mode_time_ms[static_cast<size_t>(h.mode)]))) {
            if (h.active() && h.state == HoleState::Open) spawn_bug(h, kNoType, units, events);
        }

        // Nachricht 0x213 (je Bild).
        if (h.age < kAgeCap) h.age += secs;
        if (h.alarm_hold < kAlarmHoldSeconds) {  // timer_step_43cf80
            h.alarm_hold += secs;
        } else {
            h.alarm -= secs * kAlarmDecay;
            if (h.alarm < h.influence) h.alarm = h.influence;
        }
        switch (h.state) {
            case HoleState::Closed:
                if (!h.dormant() && h.alarm > h.threshold) erupt(h, false);  // dispatch_123_cmp_43b3c0
                break;
            case HoleState::Erupting:
                // Im Original Effekte am Loch (random_child_effect_43b130), dann das Ereignis der Animation.
                h.erupt_left -= secs;
                if (!(h.erupt_left > 0.0f)) finish_erupt(h, units, events);
                break;
            case HoleState::Open:
                if (h.kind != HoleKind::SpawningPoint && !(h.flags & kHoleNoDirection)) near_check(h, units, secs);
                // timer_slot_sync_43b400: passiv <-> alarmiert nach der Zone; speziell bleibt.
                update_zone(h, units, secs);
                if (h.mode == HoleMode::Passive && h.zone_alert)
                    switch_mode(h, HoleMode::Alert);
                else if (h.mode == HoleMode::Alert && !h.zone_alert)
                    switch_mode(h, HoleMode::Passive);
                break;
            case HoleState::Destroyed:
                break;
        }
    }
}

bool Bugholes::spawn(UnitId hole, TypeId type, UnitList& units, game::EventQueue& events) {
    Bughole* h = find_mut(hole);
    if (!h || h->state == HoleState::Destroyed) return false;
    return spawn_bug(*h, type, units, events);
}
bool Bugholes::set_active(UnitId hole, bool active) {
    Bughole* h = find_mut(hole);
    if (!h) return false;
    if (active)
        h->flags &= ~static_cast<uint32_t>(kBugholeInactive);
    else
        h->flags |= kBugholeInactive;
    return true;
}
bool Bugholes::wake(UnitId hole) {
    // Nachricht 0x344: Schlaf aus, Modus speziell (timer_restart_slot_43b390(p, 2)), erupt_start_43afc0(p, x, 0).
    Bughole* h = find_mut(hole);
    if (!h || h->state == HoleState::Destroyed) return false;
    h->flags &= ~static_cast<uint32_t>(kBugholeDormant);
    switch_mode(*h, HoleMode::Special);
    erupt(*h, false);
    return true;
}
bool Bugholes::set_mode(UnitId hole, HoleMode mode) {
    Bughole* h = find_mut(hole);
    if (!h || h->state == HoleState::Destroyed) return false;
    switch_mode(*h, mode);
    return true;
}
int Bugholes::set_mode_by_id(int32_t id, HoleMode mode) {
    int n = 0;
    for (Bughole& h : holes_)
        if (h.id == id && h.state != HoleState::Destroyed) {
            switch_mode(h, mode);
            ++n;
        }
    return n;
}
bool Bugholes::set_dormant(UnitId hole, bool on) {
    Bughole* h = find_mut(hole);
    if (!h) return false;
    if (on)
        h->flags |= kBugholeDormant;
    else
        h->flags &= ~static_cast<uint32_t>(kBugholeDormant);
    return true;
}
bool Bugholes::destroy(UnitId hole) {
    Bughole* h = find_mut(hole);
    if (!h) return false;
    if (h->state != HoleState::Destroyed) cleanup(*h);
    return true;
}

void Bugholes::debug_lines(debug::Output& out) const {
    out.print("wanzenlöcher: %u lebend=%d grenze=%d", static_cast<unsigned>(holes_.size()), alive_bugs_, bug_limit_);
    for (const Bughole& h : holes_) {
        const size_t m = static_cast<size_t>(h.mode);
        char line[400];
        std::snprintf(line, sizeof line,
                      "loch: id=%u notiz=%s nr=%d art=%s zustand=%s modus=%s aktiv=%d schlaf=%d fern=%d "
                      "zeitgeber=%dms rest=%ums alarm=%.2f schwelle=%.2f erzeugt=%d kinder=%u mitte=%d/%d "
                      "modus_bugs=%d/%d arbeiter=%d/%d übrig=%d",
                      static_cast<unsigned>(h.unit), h.note.c_str(), h.id, hole_kind_name(h.kind),
                      hole_state_name(h.state), hole_mode_name(h.mode), h.active() ? 1 : 0, h.dormant() ? 1 : 0,
                      (h.flags & kHoleFar) ? 1 : 0, h.mode_time_ms[m], h.spawn_timer ? h.spawn_left_ms : 0u,
                      static_cast<double>(h.alarm), static_cast<double>(h.threshold), h.spawned,
                      static_cast<unsigned>(h.children.size()), h.centre_alive, h.centre_room, h.mode_alive,
                      h.mode_count[m], h.workers_alive, h.num_workers, h.total_left);
        out.line(line);
    }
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

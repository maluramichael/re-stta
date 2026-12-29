// Anlegen der Wanzenlöcher: misscont_spawn_uber_bugholes_4f1330 je Typ-9-Knoten, bughole_init_43ca20,
// bughole_init_43cba0 und die Datei bh_<Notiz>.txt (bughole_read_key_43bae0). Belege im Kopf von bugholes.cpp.
#include "mission/bugholes.h"

#include "core/files.h"
#include "core/log.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace restta::mission {

using game::units::Side;
using game::units::Unit;
using game::units::UnitHidden;
using game::units::UnitId;
using game::units::UnitKind;
using game::units::UnitList;
using game::units::UnitNoSelect;

// Zustand eines Laufs von create.
struct Bugholes::CreateRun {
    const nav::NavMesh& nav;
    std::span<const MissionBughole> bh_files;
    const LevelEntry& level;
    UnitList& units;
    game::EventQueue* events;
    Diagnostics* diag;
    std::vector<UnitId> adopted;  // schon einem Loch zugeordnete Einheiten
    int made = 0;
};

namespace {

constexpr int kMaxUberCandidates = 0x27;  // node_collect_4f1300
constexpr float kFeatureRadius = 150.0f;  // link_pair_43ce60: Einheit +0x88 = 0x43160000
constexpr float kDynamicRadius = 60.0f;   // reset_state_43ce30: Einheit +0x88 = 0x42700000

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

// Einheit Typ 0x22 am Knoten: vorhandene übernehmen (anderes System hat sie schon angelegt), sonst anlegen.
Unit& hole_unit_at(UnitList& units, const nav::NavNode& n, const std::vector<UnitId>& adopted,
                   game::EventQueue* events) {
    Unit* hole_unit = nullptr;
    units.for_each([&](Unit& u) {
        if (hole_unit || u.kind != UnitKind::Structure || u.type != kBugholeUnitType) return;
        for (const UnitId a : adopted)
            if (a == u.id) return;
        if (game::units::distance_xy(u.position, n.pos) < 0.5f) hole_unit = &u;
    });
    if (hole_unit) return *hole_unit;
    Unit u;
    u.kind = UnitKind::Structure;
    u.type = kBugholeUnitType;
    u.side = Side::Computer;
    u.flags = game::units::UnitNoSelect;
    u.label = n.note;
    u.place(n.pos, 0.0f);
    const UnitId id = units.add(std::move(u));
    if (events) events->push(game::EventKind::UnitCreated, id);
    return *units.find(id);
}

const BugholeFile* file_for(std::span<const MissionBughole> bh_files, const std::string& note) {
    for (const MissionBughole& f : bh_files)
        if (files::iequals(f.note, note)) return &f.file;
    return nullptr;
}

// Kandidaten eines Uber-Lochs: Nachbarknoten ohne Bit 26, höchstens 39 (node_collect_4f1300).
std::vector<nav::NodeIndex> uber_candidates(const nav::NavMesh& nav, nav::NodeIndex i) {
    std::vector<nav::NodeIndex> cand;
    for (const nav::LinkIndex l : nav.nodes()[i].links) {
        const nav::NodeIndex o = nav.link(l).other(i);
        if (!(nav.nodes()[o].flags & kNodeUberBughole) && static_cast<int>(cand.size()) < kMaxUberCandidates)
            cand.push_back(o);
    }
    return cand;
}

// bughole_init_43ca20: Richtung zum Richtungsknoten in der Ebene, normiert; ohne ihn Hopper-Loch.
void aim(Bughole& h, const BugholeSite& site, Diagnostics* diag) {
    if (site.direction_node) {
        h.direction_node = *site.direction_node;
        const vec3 d{site.direction_node->x - h.position.x, site.direction_node->y - h.position.y, 0.0f};
        const float len = std::sqrt(d.x * d.x + d.y * d.y);
        // ABWEICHUNG: Richtungsknoten genau auf dem Loch ergäbe im Original eine Division durch 0
        // (vec3_normalize_53ca50).
        h.direction = len > 0.0f ? vec3{d.x / len, d.y / len, 0.0f} : vec3{1.0f, 0.0f, 0.0f};
        return;
    }
    note(diag, "bughole.no_direction",
         "[BUGHOLE] Bughole with no direction node found...Creating Hopper Bughole (" + site.note + ")");
    h.direction = vec3{0.0f, 0.0f, 1.0f};
    h.direction_node = h.position;
    h.flags |= kHoleNoDirection;
}

void set_kind(Bughole& h, bool feature) {
    if (feature) {
        h.kind = HoleKind::Feature;  // link_pair_43ce60: offen, Radius 150, Netzobjekt "BUG"
        h.state = HoleState::Open;
        h.radius = kFeatureRadius;
    } else {
        h.kind = HoleKind::Dynamic;  // reset_state_43ce30: zu, Radius 60
        h.state = HoleState::Closed;
        h.radius = kDynamicRadius;
    }
}

// bughole_init_43cba0: Vorgaben aus dem Level.
void apply_level(Bughole& h, const LevelEntry& level) {
    h.influence_left_ms = kBugholeInfluencePeriodMs;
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
}

// Zeitgeber +0x20 mit der Zeit des Startmodus (timer_restart_43b2c0).
void start_spawn_timer(Bughole& h, Diagnostics* diag) {
    h.spawn_timer = h.mode_time_ms[static_cast<size_t>(h.mode)] != 0;
    h.spawn_left_ms = static_cast<uint32_t>(h.mode_time_ms[static_cast<size_t>(h.mode)]);
    if (!h.spawn_timer)
        note(diag, "bughole.timer_zero",
             "[BUGHOLE] Timer interval set to 0, not invalid but probably not a good thing. (" + h.note + ")");
}

void log_created(Bughole& h) {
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
}

// Datei: Zahl und Zeit je Modus (0x346, 0x345).
void apply_modes(Bughole& h, const BugholeFile& f) {
    for (size_t m = 0; m < 3; ++m) {
        if (f.modes[m].count) h.mode_count[m] = *f.modes[m].count;        // 0x346
        if (f.modes[m].time_ms) h.mode_time_ms[m] = *f.modes[m].time_ms;  // 0x345
    }
}

// Datei: Typverteilung (0x34a, 0x34b).
void apply_bug_types(Bughole& h, const BugholeFile& f) {
    if (f.replaces_bug_types) {  // 0x34a vor dem ersten bug_type
        h.weights = {};
        h.weight_sum = 0;
    }
    for (const BugholeBugType& t : f.bug_types) {  // 0x34b: Anteil setzen, Summe über alle 15 neu
        if (t.kind < 0 || t.kind >= 15) continue;
        h.weights[static_cast<size_t>(t.kind)] = t.percent;
        int32_t sum = 0;
        for (const int32_t w : h.weights) sum += w;
        h.weight_sum = sum;
    }
}

// Datei: einzelne Werte in der Reihenfolge von bughole_read_key_43bae0.
void apply_values(Bughole& h, const BugholeFile& f) {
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
}

void make_spawning_point(Bughole& h, const std::string& at, Diagnostics* diag) {
    if (h.kind == HoleKind::Feature) {
        note(diag, "bughole.designator", "[BUGHOLE] Cannot make a feature object bughole into a spawning point." + at);
        return;
    }
    h.kind = HoleKind::SpawningPoint;  // +0x10 = 2, +0xc = 2, Markierung weg, +0x124 = 0
    h.state = HoleState::Open;
    h.num_workers = 0;
}

void add_cage(Bughole& h, BugholeKey key, const std::string& at, Diagnostics* diag) {
    const uint32_t bit = key == BugholeKey::Cage           ? kHoleCage
                         : key == BugholeKey::HopperCage   ? kHoleHopperCage
                         : key == BugholeKey::TrainingCage ? kHoleTrainingCage
                                                           : kHoleQueen;
    if (h.kind != HoleKind::Dynamic) {
        note(diag, "bughole.designator",
             std::string("[BUGHOLE] Designator ") + designator_name(key) + " not on dynamic bughole" + at);
        return;
    }
    if (h.flags & bit) {
        note(diag, "bughole.designator",
             std::string("[BUGHOLE] Designator ") + designator_name(key) + " used twice" + at);
        return;
    }
    h.flags |= bit;  // Käfige verändern nur Aussehen und Größe des Objekts (fn_43c3a0)
}

}  // namespace

int Bugholes::create(const nav::NavMesh& nav, std::span<const MissionBughole> bh_files, const LevelEntry& level,
                     const BugholeWorld& world) {
    nav_ = &nav;
    // fn_4edb00 direkt vor misscont_spawn_uber_bugholes_4f1330: Zähler 0x5b851c = 0, Grenze 0x5b8520 = Level +0xc4.
    alive_bugs_ = 0;
    bug_limit_ = bug_limit_of(level);
    view_distance_ = level.view_distance;
    CreateRun run{nav, bh_files, level, world.units, world.events, world.diag, {}, 0};
    const auto& nodes = nav.nodes();
    for (nav::NodeIndex i = 0; i < nodes.size(); ++i) {
        const nav::NavNode& n = nodes[i];
        if (n.removed || n.type() != nav::kTypeBughole || !(n.flags & kNodeBughole)) continue;
        if (n.flags & kNodeUberBughole)
            create_uber(run, i);
        else
            create_at(run, i);
    }
    return run.made;
}

void Bugholes::create_at(CreateRun& run, nav::NodeIndex ni) {
    const nav::NavNode& n = run.nav.nodes()[ni];
    Unit& hole_unit = hole_unit_at(run.units, n, run.adopted, run.events);
    run.adopted.push_back(hole_unit.id);
    const BugholeSite site = site_at(run.nav, ni, hole_unit.position);
    const BugholeFile* file = file_for(run.bh_files, n.note);
    if (!file)
        note(run.diag, "bughole.no_file",
             "Knoten " + std::to_string(n.id) + " Notiz [" + n.note + "]: keine bh-Datei, Vorgaben des Levels");
    add(hole_unit, site, file, {run.level, run.diag});
    ++run.made;
}

void Bugholes::create_uber(CreateRun& run, nav::NodeIndex ni) {
    // Uber-Loch (misscont_spawn_uber_bugholes_4f1330). In den 25 Einsätzen trägt kein Typ-9-Knoten Bit 26.
    const nav::NavNode& n = run.nav.nodes()[ni];
    const std::optional<int32_t> k = parse_uber_note(n.note);
    if (!k) {
        note(run.diag, "misscont.uber_note",
             "[MISSCONT] Uber-bughole creation, failed to parse note string. Notiz [" + n.note + "]");
        return;
    }
    std::vector<nav::NodeIndex> cand = uber_candidates(run.nav, ni);
    // Vergleich vorzeichenlos wie im Original (negative Zahl: zu wenig Kandidaten).
    if (cand.size() < static_cast<uint32_t>(*k)) {
        note(run.diag, "misscont.uber_nodes", "[MISSCONT] Uber-bughole creation, less than minimum number of nodes.");
        return;
    }
    for (int32_t left = *k; left != 0; --left) {
        const uint32_t idx = static_cast<uint32_t>(rand_.next()) % static_cast<uint32_t>(cand.size());
        // ORIGINAL (Nachbau 0x4f1330): Jedes der k Löcher entsteht am Uber-Knoten selbst; der gezogene Kandidat
        // wird nur aus der Liste genommen.
        create_at(run, ni);
        cand.erase(cand.begin() + idx);
    }
}

BugholeSite Bugholes::site_at(const nav::NavMesh& nav, nav::NodeIndex ni, vec3 position) const {
    const nav::NavNode& n = nav.nodes()[ni];
    BugholeSite site;
    site.position = position;
    site.note = n.note;
    // bughole_init_43ca20 mit node_find_type9_43ce00: erster Nachbar vom Typ 9 ohne Bit 24.
    for (const nav::LinkIndex l : n.links) {
        const nav::NavNode& o = nav.nodes()[nav.link(l).other(ni)];
        if (o.removed || o.type() != nav::kTypeBughole || (o.flags & kNodeBughole)) continue;
        site.direction_node = o.pos;
        break;
    }
    site.feature = params_.is_feature ? params_.is_feature(n) : n.objects.size() >= 2;
    site.in_region = nav.region_at(site.position).has_value();
    return site;
}

Bughole& Bugholes::add(Unit& hole_unit, const BugholeSite& site, const BugholeFile* file, const BugholeRules& rules) {
    const LevelEntry& level = rules.level;
    Diagnostics* diag = rules.diag;
    bug_limit_ = bug_limit_of(level);
    view_distance_ = level.view_distance;
    Bughole h;
    h.unit = hole_unit.id;
    h.note = site.note;
    h.position = hole_unit.position;
    aim(h, site, diag);
    set_kind(h, site.feature);
    // bughole_init_43cba0
    h.in_region = false;
    if (!(h.flags & kHoleNoDirection)) {
        h.in_region = site.in_region;
        if (!h.in_region)
            note(diag, "bughole.outside",
                 format("[BUGHOLE] Bughole created outside BStar net: Pos[%f, %f].", h.position.x, h.position.y));
    }
    apply_level(h, level);
    // send_300_mission_text_43cf10: Datei bh_<Notiz>.txt
    if (file) apply_file(h, *file, diag);
    // spawn_marker_43ae40 und tree_sum_9c_43f780: Platz der Mitte aus der Zone (vermutet: nur dieses Loch).
    h.centre_room = h.centre_bugs;
    apply_swarm(h);
    start_spawn_timer(h, diag);
    // Ein Erzeugungspunkt hat kein Modell; ohne das Einheit-Bit 0x400000 findet ihn keine Zielwahl.
    if (h.kind == HoleKind::SpawningPoint) hole_unit.flags |= UnitHidden | UnitNoSelect;
    sync_shield(h, hole_unit);
    log_created(h);
    holes_.push_back(std::move(h));
    return holes_.back();
}

void Bugholes::apply_file(Bughole& h, const BugholeFile& f, Diagnostics* diag) const {
    // bughole_read_key_43bae0; die Werte gelten wie die letzte wirksame Zeile (bughole_file.h).
    apply_modes(h, f);
    apply_bug_types(h, f);
    apply_values(h, f);
    // Bezeichner in Dateireihenfolge. ABWEICHUNG möglich: Zahlen hinter einem Bezeichner (z.B. num_workers nach
    // spawning_point) wirken im Original danach; bughole_file.h hält nur den letzten Wert ohne Zeile.
    for (const BugholeDesignator& d : f.designators) apply_designator(h, d, diag);
}

void Bugholes::apply_designator(Bughole& h, const BugholeDesignator& d, Diagnostics* diag) const {
    const std::string at = " (Zeile " + std::to_string(d.line) + ", " + h.note + ")";
    switch (d.key) {
        case BugholeKey::SpawningPoint:
            make_spawning_point(h, at, diag);
            break;
        case BugholeKey::Cage:
        case BugholeKey::HopperCage:
        case BugholeKey::TrainingCage:
        case BugholeKey::Queen:
            add_cage(h, d.key, at, diag);
            break;
        case BugholeKey::Erupted:
            if (h.kind != HoleKind::Dynamic) {
                note(diag, "bughole.designator", "[BUGHOLE] Bughole text file contains erupted, not dynamic" + at);
                break;
            }
            erupt(h, EruptStart::Open);  // erupt_start_43afc0(p, 0, 1): sofort offen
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

int Bugholes::bug_limit_of(const LevelEntry& level) const {
    return params_.swarm.bugs_total.value_or(level.unknown_c4);
}

void Bugholes::apply_swarm(Bughole& h) const {
    const game::SwarmRules& s = params_.swarm;
    const auto ms = [](double seconds) { return static_cast<int32_t>(std::lround(seconds * 1000.0)); };
    constexpr auto kPassive = static_cast<size_t>(HoleMode::Passive), kAlert = static_cast<size_t>(HoleMode::Alert);
    if (s.nest_passive) h.mode_count[kPassive] = *s.nest_passive;
    if (s.nest_alert) h.mode_count[kAlert] = *s.nest_alert;
    if (s.passive_seconds) h.mode_time_ms[kPassive] = ms(*s.passive_seconds);
    if (s.alert_seconds) h.mode_time_ms[kAlert] = ms(*s.alert_seconds);
    if (s.nest_total) h.total_left = *s.nest_total;
    if (s.wake_radius && h.kind == HoleKind::Dynamic) h.radius = static_cast<float>(*s.wake_radius);
    if (s.nest_passive || s.nest_alert) {  // the nest holds what the mod asks for, not only the original's 40
        const int wanted = h.centre_room + h.num_workers + std::max(h.mode_count[kPassive], h.mode_count[kAlert]);
        h.max_children = std::clamp(wanted, kBugholeMaxChildren, kModMaxChildren);
    }
}

}  // namespace restta::mission

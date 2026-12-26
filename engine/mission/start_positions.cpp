// Startplatz des Strike-Teams (mission/start_positions.h; Tabelle und Belege in mission/start_positions_table.cpp),
// Absetzen nach der Tabelle und Debug-Befehl "start" (Deklarationen in mission/units.h). Paket w7-einsatzstart.
#include "mission/start_positions.h"

#include "core/files.h"
#include "nav/nav_mesh.h"

#include <cstdio>
#include <string>
#include <utility>

namespace restta::mission {

namespace {

// Ein Punkt (0, 0) gilt als "kein Punkt": Einträge mit Knoten lassen point leer. (0, 0) ist die Ecke der Karte, dort
// stand das Strike-Team ohne Landung (Befund Integration Welle 6).
bool has_point(const StartPlacement& s) {
    return s.point.x != 0.0f || s.point.y != 0.0f;
}

// z auf den Boden; ohne ground bleibt z. Leer, wenn ground außerhalb der Karte nichts liefert.
std::optional<vec3> on_ground(vec3 p, const GroundFn& ground) {
    if (!ground) return p;
    const std::optional<float> z = ground(p.x, p.y);
    if (!z) return std::nullopt;
    p.z = *z;
    return p;
}

std::string_view kind_name(StartKind k) {
    switch (k) {
        case StartKind::Unknown:
            return "unbekannt";
        case StartKind::ScriptLanding:
            return "skriptlandung";
        case StartKind::NavNode:
            return "knoten";
        case StartKind::Point:
            return "punkt";
        case StartKind::Dropship:
            return "schiff";
    }
    return "?";
}

std::string vec_text(vec3 v) {
    char b[80];
    std::snprintf(b, sizeof b, "%.2f,%.2f,%.2f", static_cast<double>(v.x), static_cast<double>(v.y),
                  static_cast<double>(v.z));
    return b;
}

// The row of the start table, as the command "start" shows it.
void print_entry(const StartPlacement* entry, debug::Output& out) {
    if (!entry) {
        out.print("art: -");
        out.print("quelle: keine Zeile in der Tabelle");
        return;
    }
    const StartPlacement& s = *entry;
    const std::string_view kind = kind_name(s.kind);
    out.print("art: %.*s", static_cast<int>(kind.size()), kind.data());
    out.print("knoten: %.*s", static_cast<int>(s.node.empty() ? 1 : s.node.size()),
              s.node.empty() ? "-" : s.node.data());
    out.print("punkt: %s", has_point(s) ? vec_text(s.point).c_str() : "-");
    out.print("formation: %.*s", static_cast<int>(s.formation.empty() ? 1 : s.formation.size()),
              s.formation.empty() ? "-" : s.formation.data());
    if (s.source)
        out.print("quelle: 0x%x", s.source);
    else
        out.print("quelle: vermutet");
}

// Where the team was put down, as far as it was.
void print_landing(const std::optional<StartLanding>& landing, const std::string& source, const StartPlacement* entry,
                   debug::Output& out) {
    if (landing && landing->landed) {
        out.print("lage: %s", vec_text(landing->position).c_str());
        out.print("blick: %s", vec_text(landing->facing).c_str());
        out.print("ort: %s", landing->how.empty() ? "-" : landing->how.c_str());
        out.print("abgesetzt: %s", source.empty() ? "-" : source.c_str());
    } else {
        out.print("lage: -");
        out.print("blick: %s", entry ? vec_text(entry->facing).c_str() : "-");
        out.print("abgesetzt: %s", landing ? "nein" : "-");
    }
}

}  // namespace

const StartPlacement* find_start_placement(std::string_view level) {
    for (const StartPlacement& s : start_placements())
        if (files::iequals(s.level, level)) return &s;
    return nullptr;
}

std::optional<ResolvedStart> resolve_start(const StartPlacement& start, const nav::NavMesh* nav,
                                           const GroundFn& ground) {
    if (start.kind == StartKind::Unknown) return std::nullopt;
    ResolvedStart r;
    r.facing = start.facing;
    r.formation = std::string(start.formation);
    // Knoten wie foreach_result_488110 (erster mit der Notiz, ohne Groß-/Kleinschreibung), Lage = Knoten +0x10.
    if (!start.node.empty() && nav) {
        const nav::NodeIndex n = nav->find_by_note(start.node);
        if (n != nav::kNoIndex) {
            if (const std::optional<vec3> p = on_ground(nav->node(n).pos, ground)) {
                r.position = *p;
                r.how = "knoten " + std::string(start.node);
                return r;
            }
        }
    }
    if (has_point(start)) {
        if (const std::optional<vec3> p = on_ground(start.point, ground)) {
            r.position = *p;
            r.how = start.node.empty() ? "punkt" : "ersatzpunkt";
            return r;
        }
    }
    return std::nullopt;
}

StartLanding land_at_start(game::units::UnitList& units, const StartPlacement& start, const nav::NavMesh* nav,
                           const GroundFn& ground, const ai::FormationFile* formations, std::string_view source) {
    StartLanding out;
    const std::optional<ResolvedStart> r = resolve_start(start, nav, ground);
    if (!r) {
        out.log_line = "Strike-Team nicht abgesetzt: kein Startplatz für " + std::string(start.level) + " (" +
                       std::string(kind_name(start.kind)) + ")";
        return out;
    }
    const ai::Formation* formation =
        formations && !r->formation.empty() ? find_formation(*formations, r->formation) : nullptr;
    out.units = land_strike_team(units, r->position, r->facing, formation, ground, nav);
    out.landed = true;
    out.position = r->position;
    out.facing = r->facing;
    out.how = r->how;
    if (formation) out.formation = formation->name;
    const std::string fname = formation ? formation->name : (r->formation.empty() ? "-" : r->formation + " fehlt");
    char line[256];
    std::snprintf(line, sizeof line, "Strike-Team abgesetzt: %d Einheiten bei (%.1f, %.1f, %.1f), Formation %s (%.*s)",
                  out.units, static_cast<double>(r->position.x), static_cast<double>(r->position.y),
                  static_cast<double>(r->position.z), fname.c_str(), static_cast<int>(source.size()), source.data());
    out.log_line = line;
    return out;
}

// Debug "start"

StartDebug::StartDebug(const game::units::UnitList& units, const nav::NavMesh* nav, std::string_view level)
    : units_(units), nav_(nav), level_(level), entry_(find_start_placement(level)) {
    if (debug::Registry* r = debug::active()) register_debug(*r);
}

void StartDebug::set_landing(const StartLanding& landing, std::string source) {
    landing_ = landing;
    landing_source_ = std::move(source);
}

void StartDebug::register_debug(debug::Registry& registry) {
    reg_ = debug::Registration(
        registry, registry.add("start",
                               "start: Startplatz des Strike-Teams (Tabelle mission/start_positions, Absetzen, Zahl "
                               "im Wegnetz)",
                               [this](const debug::Args& a, debug::Output& out) { return cmd_start(a, out); }));
}

debug::Outcome StartDebug::cmd_start(const debug::Args& args, debug::Output& out) const {
    (void)args;
    out.print("level: %s", level_.c_str());
    print_entry(entry_, out);
    print_landing(landing_, landing_source_, entry_, out);
    const StrikeTeamCheck c = check_strike_team(units_, nav_, {});
    out.print("strike-team: %d Einheiten, im wegnetz %d", c.units, c.in_nav);
    return debug::Outcome::done();
}

}  // namespace restta::mission

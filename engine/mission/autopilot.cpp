// Autopilot (Befehle und Regeln im Kopf von autopilot.h; Paket w9-autopilot). Auswahl und Befehle folgen
// ui/ingame/gestures.cpp und hud.cpp: dieselben mission::Command, dieselben Ereignisse (SelectionChanged, HudState),
// dieselbe Wahl dessen, was ein Spieler anklicken kann.
#include "mission/autopilot.h"

#include "core/debug_script.h"
#include "core/files.h"
#include "core/log.h"
#include "core/text.h"
#include "game/airstrike.h"
#include "game/cloak.h"
#include "game/medevac.h"
#include "game/micro_rockets.h"
#include "game/mines.h"
#include "game/sniper.h"
#include "game/specialists.h"
#include "game/weapon_table.h"
#include "game/weapons.h"
#include "mission/units.h"
#include "nav/nav_mesh.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace restta::mission {

namespace units = game::units;
using units::Unit;
using units::UnitId;

namespace {

std::optional<std::string_view> after(std::string_view word, std::string_view kind);

enum class EnemyKind : uint8_t { Bug, Fighter, Bughole, Structure };

// Art des Gegners, optional nur ein Typ ("type:25": Bugs dieses Typs, z.B. der Tanker).
struct Enemy {
    EnemyKind kind = EnemyKind::Bug;
    std::optional<units::TypeId> type;
};

// Bugs, die Soldaten im Verhalten Normal nie von selbst angreifen (field1c_not_10_1b in target_find_nearest_423260):
// Typ 0x10 (Fangbug) und 0x1b (Arbeiter). Sie greifen auch nicht an.
constexpr units::TypeId kTypeCaptureBug = 0x10;
constexpr units::TypeId kTypeWorkerBug = 0x1b;

std::optional<Enemy> enemy_from(std::string_view word) {
    if (files::iequals(word, "bug")) return Enemy{EnemyKind::Bug, std::nullopt};
    if (files::iequals(word, "fighter")) return Enemy{EnemyKind::Fighter, std::nullopt};
    if (files::iequals(word, "bughole")) return Enemy{EnemyKind::Bughole, std::nullopt};
    if (files::iequals(word, "structure")) return Enemy{EnemyKind::Structure, std::nullopt};
    if (const auto digits = after(word, "type")) {
        int32_t type = 0;
        if (text::parse_int(*digits, type) && type >= 0) return Enemy{EnemyKind::Bug, static_cast<units::TypeId>(type)};
    }
    return std::nullopt;
}

// Lebender, sichtbarer Gegner der Art.
bool is_enemy(const Unit& u, const Enemy& enemy) {
    if (!u.alive() || u.side != units::Side::Computer || u.has(units::UnitHidden)) return false;
    if (enemy.type && u.type != *enemy.type) return false;
    switch (enemy.kind) {
        case EnemyKind::Bug:
            return u.kind == units::UnitKind::Bug;
        case EnemyKind::Fighter:
            return u.kind == units::UnitKind::Bug && u.type != kTypeCaptureBug && u.type != kTypeWorkerBug;
        case EnemyKind::Bughole:
            return u.type == kTypeBughole;
        case EnemyKind::Structure:
            return u.kind == units::UnitKind::Structure;
    }
    return false;
}

struct Nearest {
    UnitId id = units::kNoUnit;
    float distance = 0.0f;
    int count = 0;  // lebende Gegner der Art
};

Nearest nearest_enemy(const units::UnitList& list, const Enemy& kind, vec3 centre) {
    Nearest n;
    list.for_each([&](const Unit& u) {
        if (!is_enemy(u, kind)) return;
        ++n.count;
        const float d = units::distance_xy(u.position, centre);
        if (n.id == units::kNoUnit || d < n.distance) {
            n.id = u.id;
            n.distance = d;
        }
    });
    return n;
}

// Von dort, wo die Auswahl steht, ohne Auswahl vom Strike-Team.
std::optional<vec3> selection_centre(const units::UnitList& list) {
    vec3 sum;
    int n = 0;
    list.for_each([&](const Unit& u) {
        if (!u.alive() || !u.selected()) return;
        sum = sum + u.position;
        ++n;
    });
    if (n > 0) return sum * (1.0f / static_cast<float>(n));
    const std::optional<vec2> c = strike_team_centre(list);
    if (!c) return std::nullopt;
    return vec3{c->x, c->y, 0.0f};
}

// Warum ein Spieler die Einheit nicht wählen kann; nullptr: er kann (wie selectable in ui/ingame/gestures.cpp).
const char* not_selectable(const Unit& u) {
    if (!u.alive()) return "tot";
    if (u.side != units::Side::Human) return "fremd";
    if (u.has(units::UnitHidden)) return "verborgen";
    if (u.has(units::UnitNoSelect)) return "nichtwählbar";
    return nullptr;
}

void append(std::string& list, UnitId id, const char* why = nullptr) {
    if (!list.empty()) list += ',';
    list += std::to_string(id);
    if (why) list += "(" + std::string(why) + ")";
}

std::string point_text(vec3 p) {
    char b[96];
    std::snprintf(b, sizeof b, "%.2f,%.2f,%.2f", static_cast<double>(p.x), static_cast<double>(p.y),
                  static_cast<double>(p.z));
    return b;
}

// "art:name" -> name, wenn die Art passt.
std::optional<std::string_view> after(std::string_view word, std::string_view kind) {
    if (word.size() <= kind.size() || word[kind.size()] != ':' || !files::iequals(word.substr(0, kind.size()), kind))
        return std::nullopt;
    return word.substr(kind.size() + 1);
}

// Kennung hinter "unit:". Fehler: keine Zahl oder nie vergeben.
Result<UnitId> unit_number(const units::UnitList& list, std::string_view digits) {
    int n = 0;
    if (!debug::parse_int(digits, n) || n <= 0 || static_cast<UnitId>(n) >= list.id_limit())
        return Error{"Einheit " + std::string(digits) + " gibt es nicht"};
    return static_cast<UnitId>(n);
}

std::optional<int> formation_number(const debug::Args& args, size_t i) {
    const std::optional<int> f = args.integer(i);
    if (!f || *f < 0 || *f >= kAutopilotFormations) return std::nullopt;
    return f;
}

constexpr const char* kSelectUsage = "select team|leader|special|rifles|unit:ID|label:NAME|squad:N[,...]";
constexpr const char* kOrderUsage =
    "order move X,Y [F]|attack ZIEL (nearest:ART@X,Y am Punkt)|attack X,Y|follow ZIEL|stop|hold|behaviour "
    "normal|stealth|aggressive|berserk|formation F|weapon 1|2|use ZIEL|heal ZIEL|repair ZIEL|"
    "airstrike ZIEL|airstrike X,Y|microrockets ZIEL|microrockets X,Y|mines X,Y|detonate|snipe|cloak|medevac unit:ID";

// Whether a player could click the unit; why says what stands against it.
bool clickable(const Unit& u, std::string& why) {
    if (!u.alive())
        why = "tot";
    else if (u.has(units::UnitHidden))
        why = "verborgen";
    else
        return true;
    return false;
}

// Strike team soldier whose weapon in hand is a special one (special) or is not (!special).
bool carries(const Unit& u, bool special) {
    if (!u.has(units::UnitStrikeTeam)) return false;
    const int slot = game::WeaponSystem::active_slot(u);
    if (slot < 0) return false;
    return game::is_special_weapon(u.weapons[static_cast<size_t>(slot)].type) == special;
}

}  // namespace

Autopilot::Autopilot(units::UnitList& units, CommandSink& sink, game::EventQueue& events, const nav::NavMesh* mesh,
                     GroundFn ground, bool dev)
    : units_(units), sink_(sink), events_(events), mesh_(mesh), ground_(std::move(ground)), dev_(dev) {}

Autopilot::~Autopilot() {
    if (dev_used_) log::warn("Entwicklerbefehl: im Einsatz benutzt, sein Ergebnis gilt als (dev), kein Abnahmelauf");
}

void Autopilot::register_debug(debug::Registry& reg) {
    const auto add = [&](const char* name, const std::string& usage, debug::Handler handler) {
        regs_.emplace_back(reg, reg.add(name, usage, std::move(handler)));
    };
    add("select", std::string(kSelectUsage) + ": Auswahl wie im HUD ersetzen",
        [this](const debug::Args& a, debug::Output& out) { return select(a, out); });
    add("order", std::string(kOrderUsage) + ": Befehl eines Spielers an die Auswahl",
        [this](const debug::Args& a, debug::Output& out) { return order(a, out); });
    add("team", "team: Soldaten des Strike-Teams (nur lesen)",
        [this](const debug::Args& a, debug::Output& out) { return team(a, out); });
    add("nearest",
        "nearest bug|fighter|type:N|bughole|structure [X,Y|sel] [RADIUS]: nächster lebender Gegner (nur lesen), vom "
        "Team "
        "oder mit sel von der Auswahl",
        [this](const debug::Args& a, debug::Output& out) { return nearest(a, out); });
    regs_.emplace_back(reg, debug::add_waitcmd(reg));
    if (!dev_) return;
    add("teleport", "teleport unit:ID X,Y: Einheit versetzen (Entwicklerbefehl, --dev)",
        [this](const debug::Args& a, debug::Output& out) { return teleport(a, out); });
    add("god", "god on|off: Strike-Team unverwundbar (Entwicklerbefehl, --dev)",
        [this](const debug::Args& a, debug::Output& out) { return god(a, out); });
}

bool Autopilot::locked(debug::Output& out) const {
    if (!input_open_ || input_open_()) return false;
    out.line("eingabe: gesperrt");
    out.line("einheiten: 0");
    return true;
}

Result<vec3> Autopilot::ground_point(std::string_view word) const {
    const std::vector<std::string_view> parts = text::split(word, ',');
    float x = 0.0f, y = 0.0f, z = 0.0f;
    if (parts.size() < 2 || parts.size() > 3 || !text::parse_float(parts[0], x) || !text::parse_float(parts[1], y) ||
        (parts.size() == 3 && !text::parse_float(parts[2], z)) || !std::isfinite(x) || !std::isfinite(y))
        return Error{"Punkt X,Y erwartet, nicht " + std::string(word)};
    const std::optional<float> ground = ground_ ? ground_(x, y) : std::nullopt;
    if (!ground) return Error{"Punkt " + std::string(word) + " liegt außerhalb der Karte"};
    return vec3{x, y, *ground};
}

Result<UnitId> Autopilot::target(std::string_view word, std::string& why) const {
    if (const auto digits = after(word, "unit")) return target_unit(*digits, why);
    if (const auto label = after(word, "label")) return target_label(*label, why);
    if (const auto kind_word = after(word, "nearest")) return target_nearest(*kind_word, why);
    return Error{"Ziel unit:ID, label:NAME oder nearest:ART erwartet, nicht " + std::string(word)};
}

Result<UnitId> Autopilot::target_unit(std::string_view digits, std::string& why) const {
    const Result<UnitId> id = unit_number(units_, digits);
    if (!id) return Error{id.error()};
    const Unit* u = units_.find(*id);
    if (!u) {
        why = "entfernt";
        return units::kNoUnit;
    }
    return clickable(*u, why) ? u->id : units::kNoUnit;
}

Result<UnitId> Autopilot::target_label(std::string_view label, std::string& why) const {
    UnitId found = units::kNoUnit;
    bool any = false;
    units_.for_each([&](const Unit& u) {
        if (found != units::kNoUnit || !files::iequals(u.label, label)) return;
        any = true;
        if (clickable(u, why)) found = u.id;
    });
    if (!any) return Error{"Label " + std::string(label) + " gibt es nicht"};
    if (found != units::kNoUnit) why.clear();  // eine frühere gleichen Labels war tot
    return found;
}

Result<UnitId> Autopilot::target_nearest(std::string_view kind_word, std::string& why) const {
    // ART@X,Y: the enemy a player clicks near that point, not the one next to the selection.
    const size_t at = kind_word.find('@');
    const std::optional<Enemy> kind = enemy_from(kind_word.substr(0, at));
    if (!kind) return Error{"nearest: bug, fighter, type:N, bughole oder structure, nicht " + std::string(kind_word)};
    std::optional<vec3> centre = selection_centre(units_);
    if (at != std::string_view::npos) {
        const Result<vec3> point = ground_point(kind_word.substr(at + 1));
        if (!point) return Error{point.error()};
        centre = *point;
    }
    if (!centre) {
        why = "niemand, von dem aus gesucht wird";
        return units::kNoUnit;
    }
    const Nearest found = nearest_enemy(units_, *kind, *centre);
    if (found.id == units::kNoUnit) why = "keins da";
    return found.id;
}

std::optional<std::string> Autopilot::add_selection(std::string_view item, std::vector<UnitId>& wanted) const {
    const auto want_if = [&](auto&& match) {
        units_.for_each([&](const Unit& u) {
            if (match(u)) wanted.push_back(u.id);
        });
    };
    if (files::iequals(item, "team")) {
        want_if([](const Unit& u) { return u.has(units::UnitStrikeTeam); });
    } else if (files::iequals(item, "leader")) {
        want_if([](const Unit& u) { return u.has(units::UnitLeader) && u.side == units::Side::Human; });
    } else if (files::iequals(item, "special") || files::iequals(item, "rifles")) {
        // Integration Welle 9: Soldaten nach der Waffe in der Hand, wie ein Spieler sie am Waffensymbol der Leiste
        // erkennt (special: Granatwerfer, Raketen, Fanggewehr, game::is_special_weapon; rifles: alle anderen).
        const bool special = files::iequals(item, "special");
        want_if([&](const Unit& u) { return carries(u, special); });
    } else if (const auto digits = after(item, "unit")) {
        const Result<UnitId> id = unit_number(units_, *digits);
        if (!id) return "select: " + id.error();
        wanted.push_back(*id);
    } else if (const auto label = after(item, "label")) {
        const size_t before = wanted.size();
        want_if([&](const Unit& u) { return files::iequals(u.label, *label); });
        if (wanted.size() == before) return "select: Label " + std::string(*label) + " gibt es nicht";
    } else if (const auto number = after(item, "squad")) {
        int squad = 0;
        if (!debug::parse_int(*number, squad) || squad < 0 || squad > 9)
            return std::string("select: squad:N mit N von 0 bis 9");
        // Wie Hud::select_squad.
        want_if([&](const Unit& u) { return u.squad == squad && u.side == units::Side::Human; });
    } else {
        return std::string(kSelectUsage);
    }
    return std::nullopt;
}

debug::Outcome Autopilot::select(const debug::Args& args, debug::Output& out) {
    if (args.size() != 1) return debug::Outcome::failed(kSelectUsage);
    std::vector<UnitId> wanted;
    for (const std::string_view raw : text::split(args[0], ',')) {
        if (const auto error = add_selection(text::trim(raw), wanted)) return debug::Outcome::failed(*error);
    }
    if (locked(out)) return debug::Outcome::done();

    std::sort(wanted.begin(), wanted.end());
    wanted.erase(std::unique(wanted.begin(), wanted.end()), wanted.end());
    units_.clear_selection();
    std::string chosen, skipped;
    for (const UnitId id : wanted) {
        const Unit* u = units_.find(id);
        const char* why = u ? not_selectable(*u) : "entfernt";
        if (why)
            append(skipped, id, why);
        else if (units_.select(id))
            append(chosen, id);
    }
    const size_t n = units_.selected().size();
    events_.push(game::EventKind::SelectionChanged, units::kNoUnit, units::kNoUnit, static_cast<int32_t>(n));
    out.print("gewählt: %zu", n);
    out.line("an: " + (chosen.empty() ? std::string("-") : chosen));
    if (!skipped.empty()) out.line("übergangen: " + skipped);
    return debug::Outcome::done();
}

void Autopilot::issue(const Command& cmd, debug::Output& out) {
    // Wer den Befehl bekommt, entscheidet apply_command; hier dieselben Regeln für die Ausgabe.
    const std::vector<UnitId> ids = units_.selected();
    std::string to, skipped;
    int n = 0;
    for (const UnitId id : ids) {
        const Unit* u = units_.find(id);
        if (!u || !u->alive())
            append(skipped, id, "tot");
        else if (u->side != units::Side::Human)
            append(skipped, id, "fremd");
        else if (u->has(units::UnitScripted))
            append(skipped, id, "skript");
        else {
            append(to, id);
            ++n;
        }
    }
    // Ohne Auswahl gibt auch ein Klick keinen Befehl (MissionGestures).
    if (!ids.empty()) sink_.issue(cmd);
    out.print("einheiten: %d", n);
    out.line("an: " + (to.empty() ? std::string("-") : to));
    if (!skipped.empty()) out.line("übergangen: " + skipped);
}

debug::Outcome Autopilot::order(const debug::Args& args, debug::Output& out) {
    using Handler = debug::Outcome (Autopilot::*)(const debug::Args&, debug::Output&);
    static constexpr std::pair<std::string_view, Handler> kVerbs[] = {
        {"formation", &Autopilot::formation},
        {"move", &Autopilot::move},
        {"attack", &Autopilot::attack},
        {"follow", &Autopilot::attack},
        {"stop", &Autopilot::stop},
        {"hold", &Autopilot::stop},
        {"behaviour", &Autopilot::behaviour},
        {"weapon", &Autopilot::weapon},
        {"use", &Autopilot::use},
        {"heal", &Autopilot::treat},
        {"repair", &Autopilot::treat},
        {"airstrike", &Autopilot::airstrike},
        {"mines", &Autopilot::mines},
        {"detonate", &Autopilot::mines},
        {"snipe", &Autopilot::snipe},
        {"cloak", &Autopilot::cloak},
        {"medevac", &Autopilot::medevac},
        {"microrockets", &Autopilot::microrockets},
    };
    for (const auto& [verb, handler] : kVerbs)
        if (files::iequals(args[0], verb)) return (this->*handler)(args, out);
    return debug::Outcome::failed(kOrderUsage);
}

debug::Outcome Autopilot::formation(const debug::Args& args, debug::Output& out) {
    const std::optional<int> f = formation_number(args, 1);
    if (args.size() != 2 || !f) return debug::Outcome::failed("order formation F mit F von 0 bis 7");
    if (locked(out)) return debug::Outcome::done();
    formation_ = *f;
    // Wie Hud::set_formation: Skripte lesen den Druck als HudState (C1M1D).
    game::GameEvent e;
    e.kind = game::EventKind::HudState;
    e.a = static_cast<int32_t>(1u << *f);
    events_.push(std::move(e));
    out.print("formation: %d", formation_);
    return debug::Outcome::done();
}

debug::Outcome Autopilot::move(const debug::Args& args, debug::Output& out) {
    if (args.size() < 2 || args.size() > 3) return debug::Outcome::failed(kOrderUsage);
    const Result<vec3> p = ground_point(args[1]);
    if (!p) return debug::Outcome::failed("order move: " + p.error());
    Command cmd;  // from_player = true, units leer: die gewählten
    cmd.kind = CommandKind::Move;
    cmd.point = *p;
    cmd.formation = formation_;
    if (args.size() == 3) {
        const std::optional<int> f = formation_number(args, 2);
        if (!f) return debug::Outcome::failed("order move: F von 0 bis 7");
        cmd.formation = *f;
    }
    if (locked(out)) return debug::Outcome::done();
    out.line("befehl: bewegen");
    out.line("punkt: " + point_text(cmd.point));
    out.line("formation: " + (cmd.formation < 0 ? std::string("-") : std::to_string(cmd.formation)));
    if (mesh_) out.line(mesh_->region_at(cmd.point) ? "im_wegnetz: ja" : "im_wegnetz: nein");
    issue(cmd, out);
    return debug::Outcome::done();
}

debug::Outcome Autopilot::attack(const debug::Args& args, debug::Output& out) {
    const bool hostile = files::iequals(args[0], "attack");
    if (args.size() != 2) return debug::Outcome::failed(kOrderUsage);
    Command cmd;
    cmd.kind = hostile ? CommandKind::Attack : CommandKind::Follow;
    std::string why;  // gesetzt: da ist nichts zum Anklicken
    if (hostile && args[1].find(':') == std::string::npos) {
        // Angriff auf den Boden (HUD-Befehl "attack" mit Klick ins Gelände).
        const Result<vec3> p = ground_point(args[1]);
        if (!p) return debug::Outcome::failed("order attack: " + p.error());
        cmd.point = *p;
    } else {
        const Result<UnitId> id = target(args[1], why);
        if (!id) return debug::Outcome::failed("order " + args[0] + ": " + id.error());
        if (const Unit* u = units_.find(*id)) {
            // Ein Klick auf eine eigene Einheit wählt sie, er greift nie an.
            if (hostile && u->side == units::Side::Human)
                return debug::Outcome::failed("order attack: " + args[1] + " ist eine eigene Einheit");
            cmd.target = u->id;
            cmd.point = u->position;
        }
    }
    if (locked(out)) return debug::Outcome::done();
    if (!why.empty()) {
        out.line("ziel: - (" + why + ")");
        out.line("einheiten: 0");
        return debug::Outcome::done();
    }
    out.line(hostile ? "befehl: angreifen" : "befehl: folgen");
    out.line("ziel: " + (cmd.target == units::kNoUnit ? point_text(cmd.point) : std::to_string(cmd.target)));
    issue(cmd, out);
    return debug::Outcome::done();
}

debug::Outcome Autopilot::stop(const debug::Args& args, debug::Output& out) {
    if (args.size() != 1) return debug::Outcome::failed(kOrderUsage);
    const bool halt = files::iequals(args[0], "stop");
    Command cmd;
    cmd.kind = halt ? CommandKind::Stop : CommandKind::Hold;
    if (locked(out)) return debug::Outcome::done();
    out.line(halt ? "befehl: halt" : "befehl: halten");
    issue(cmd, out);
    return debug::Outcome::done();
}

debug::Outcome Autopilot::behaviour(const debug::Args& args, debug::Output& out) {
    static constexpr std::pair<std::string_view, units::Behaviour> kModes[] = {
        {"normal", units::Behaviour::Normal},
        {"stealth", units::Behaviour::Stealth},
        {"aggressive", units::Behaviour::Aggressive},
        {"berserk", units::Behaviour::Berserk},
    };
    const auto* mode = std::find_if(std::begin(kModes), std::end(kModes),
                                    [&](const auto& m) { return files::iequals(args[1], m.first); });
    if (args.size() != 2 || mode == std::end(kModes))
        return debug::Outcome::failed("order behaviour normal|stealth|aggressive|berserk");
    Command cmd;
    cmd.kind = CommandKind::Behaviour;
    cmd.behaviour = mode->second;
    if (locked(out)) return debug::Outcome::done();
    out.line("befehl: modus " + std::string(mode->first));
    issue(cmd, out);
    return debug::Outcome::done();
}

// Integration Welle 9: wie die HUD-Knöpfe weapon_1/2 (Nachricht 0x246).
debug::Outcome Autopilot::weapon(const debug::Args& args, debug::Output& out) {
    const std::optional<int> n = args.integer(1);
    if (args.size() != 2 || !n || *n < 1 || *n > 2) return debug::Outcome::failed("order weapon 1|2");
    Command cmd;
    cmd.kind = CommandKind::Weapon;
    cmd.weapon = *n - 1;
    if (locked(out)) return debug::Outcome::done();
    out.print("befehl: waffe %d", *n);
    issue(cmd, out);
    return debug::Outcome::done();
}

// Sonderbefehl Heilen bzw. Reparatur wie Taste H und Klick auf die Figur: dasselbe Ereignis wie vom HUD, die
// Wirkung entscheidet game::SpecialistSystem.
debug::Outcome Autopilot::treat(const debug::Args& args, debug::Output& out) {
    if (args.size() != 2) return debug::Outcome::failed(kOrderUsage);
    const bool heal = files::iequals(args[0], "heal");
    const units::OrderKind kind = heal ? units::OrderKind::Heal : units::OrderKind::Repair;
    std::string why;
    const Result<UnitId> id = target(args[1], why);
    if (!id) return debug::Outcome::failed("order " + args[0] + ": " + id.error());
    if (locked(out)) return debug::Outcome::done();
    int n = 0;
    for (const UnitId s : units_.selected()) {
        const Unit* u = units_.find(s);
        if (u && u->alive() && u->side == units::Side::Human && !u->has(units::UnitScripted) &&
            game::treatment_of(u->type) == kind)
            ++n;
    }
    if (n > 0 && *id != units::kNoUnit) {
        game::GameEvent e;
        e.kind = game::EventKind::SpecialCommand;
        e.other = *id;
        e.a = heal ? game::kSpecialHeal : game::kSpecialRepair;
        e.b = 1;
        events_.push(std::move(e));
    }
    out.line(heal ? "befehl: heilen" : "befehl: reparieren");
    out.line("ziel: " + (*id == units::kNoUnit ? "- (" + why + ")" : std::to_string(*id)));
    out.print("einheiten: %d", *id == units::kNoUnit ? 0 : n);
    return debug::Outcome::done();
}

// Luftschlag wie Strg+A und Klick auf Figur oder Boden: das Ereignis des HUD für den gewählten Leutnant, Vorrat und
// Sperre prüft game::AirstrikeSystem.
debug::Outcome Autopilot::airstrike(const debug::Args& args, debug::Output& out) {
    if (args.size() != 2) return debug::Outcome::failed(kOrderUsage);
    game::GameEvent e;
    e.kind = game::EventKind::SpecialCommand;
    e.a = game::kSpecialAirstrike;
    e.b = 1;
    if (args[1].find(':') == std::string::npos) {
        const Result<vec3> p = ground_point(args[1]);
        if (!p) return debug::Outcome::failed("order airstrike: " + p.error());
        e.pos = *p;
    } else {
        std::string why;
        const Result<UnitId> id = target(args[1], why);
        if (!id) return debug::Outcome::failed("order airstrike: " + id.error());
        if (*id == units::kNoUnit) {
            out.line("ziel: - (" + why + ")");
            return debug::Outcome::done();
        }
        e.other = *id;
    }
    if (locked(out)) return debug::Outcome::done();
    for (const UnitId s : units_.selected())
        if (const Unit* u = units_.find(s); u && u->alive() && u->has(units::UnitLeader)) e.unit = s;
    out.line("befehl: luftschlag");
    out.print("einheiten: %d", e.unit == units::kNoUnit ? 0 : 1);
    if (e.unit != units::kNoUnit) events_.push(std::move(e));
    return debug::Outcome::done();
}

// Micro rockets like key Y and a click on a figure or on the ground: the event of the HUD for the selected Marauders,
// game::MicroRocketSystem does the rest.
debug::Outcome Autopilot::microrockets(const debug::Args& args, debug::Output& out) {
    if (args.size() != 2) return debug::Outcome::failed(kOrderUsage);
    game::GameEvent e;
    e.kind = game::EventKind::SpecialCommand;
    e.a = game::kSpecialMicroRockets;
    e.b = 1;
    if (args[1].find(':') == std::string::npos) {
        const Result<vec3> p = ground_point(args[1]);
        if (!p) return debug::Outcome::failed("order microrockets: " + p.error());
        e.pos = *p;
    } else {
        std::string why;
        const Result<UnitId> id = target(args[1], why);
        if (!id) return debug::Outcome::failed("order microrockets: " + id.error());
        if (*id == units::kNoUnit) {
            out.line("ziel: - (" + why + ")");
            return debug::Outcome::done();
        }
        e.other = *id;
    }
    if (locked(out)) return debug::Outcome::done();
    int n = 0;
    for (const UnitId s : units_.selected()) {
        const Unit* u = units_.find(s);
        if (!u || !u->alive() || u->has(units::UnitScripted) || !game::fires_rockets(u->type)) continue;
        e.unit = s;
        ++n;
    }
    out.line("befehl: mikroraketen");
    out.print("einheiten: %d", n);
    if (n > 0) events_.push(std::move(e));
    return debug::Outcome::done();
}

// Mines like key L and a click on the ground, or key D: the event of the HUD for the selected Combat Engineers,
// game::MineSystem does the rest.
debug::Outcome Autopilot::mines(const debug::Args& args, debug::Output& out) {
    const bool lay = files::iequals(args[0], "mines");
    if (args.size() != (lay ? 2u : 1u)) return debug::Outcome::failed(kOrderUsage);
    game::GameEvent e;
    e.kind = game::EventKind::SpecialCommand;
    e.a = lay ? game::kSpecialLayMines : game::kSpecialDetonateMines;
    e.b = 1;
    if (lay) {
        const Result<vec3> p = ground_point(args[1]);
        if (!p) return debug::Outcome::failed("order mines: " + p.error());
        e.pos = *p;
    }
    if (locked(out)) return debug::Outcome::done();
    int n = 0;
    for (const UnitId s : units_.selected()) {
        const Unit* u = units_.find(s);
        if (!u || !u->alive() || u->has(units::UnitScripted) || !game::lays_mines(u->type)) continue;
        e.unit = s;
        ++n;
    }
    out.line(lay ? "befehl: minen legen" : "befehl: minen zünden");
    out.print("einheiten: %d", n);
    if (n > 0) events_.push(std::move(e));
    return debug::Outcome::done();
}

// The scope like key N: the event of the HUD for a selected MISt, game::SniperSystem does the rest.
debug::Outcome Autopilot::snipe(const debug::Args& args, debug::Output& out) {
    if (args.size() != 1) return debug::Outcome::failed(kOrderUsage);
    if (locked(out)) return debug::Outcome::done();
    game::GameEvent e;
    e.kind = game::EventKind::SpecialCommand;
    e.a = game::kSpecialSnipe;
    e.b = 1;
    for (const UnitId s : units_.selected())
        if (const Unit* u = units_.find(s); u && u->alive() && !u->has(units::UnitScripted) && game::snipes(u->type))
            e.unit = s;
    const bool any = e.unit != units::kNoUnit;
    out.line("befehl: zielfernrohr");
    out.print("einheiten: %d", any ? 1 : 0);
    if (any) events_.push(std::move(e));
    return debug::Outcome::done();
}

// The cloak like key J: the event of the HUD for the selected MISt soldiers, game::CloakSystem does the rest.
debug::Outcome Autopilot::cloak(const debug::Args& args, debug::Output& out) {
    if (args.size() != 1) return debug::Outcome::failed(kOrderUsage);
    if (locked(out)) return debug::Outcome::done();
    game::GameEvent e;
    e.kind = game::EventKind::SpecialCommand;
    e.a = game::kSpecialCloak;
    e.b = 1;
    int n = 0;
    for (const UnitId s : units_.selected()) {
        const Unit* u = units_.find(s);
        if (!u || !u->alive() || u->has(units::UnitScripted) || !game::cloaks(u->type)) continue;
        e.unit = s;
        ++n;
    }
    out.line("befehl: tarnung");
    out.print("einheiten: %d", n);
    if (n > 0) events_.push(std::move(e));
    return debug::Outcome::done();
}

// The boat like Ctrl+H and a click on the body: the event of the HUD for a selected medic, game::MedevacSystem does the
// rest.
debug::Outcome Autopilot::medevac(const debug::Args& args, debug::Output& out) {
    const auto digits = args.size() == 2 ? after(args[1], "unit") : std::nullopt;
    if (!digits) return debug::Outcome::failed(kOrderUsage);
    const Result<UnitId> id = unit_number(units_, *digits);
    if (!id) return debug::Outcome::failed("order medevac: " + id.error());
    if (locked(out)) return debug::Outcome::done();
    game::GameEvent e;
    e.kind = game::EventKind::SpecialCommand;
    e.a = game::kSpecialMedevac;
    e.b = 1;
    e.other = *id;
    for (const UnitId s : units_.selected())
        if (const Unit* u = units_.find(s);
            u && u->alive() && !u->has(units::UnitScripted) && game::calls_medevac(u->type))
            e.unit = s;
    const Unit* body = units_.find(*id);
    const bool any = e.unit != units::kNoUnit && body && !body->alive() && !body->has(units::UnitHidden);
    out.line("befehl: medevac");
    out.print("einheiten: %d", any ? 1 : 0);
    if (any) events_.push(std::move(e));
    return debug::Outcome::done();
}

// Klick auf ein bedienbares Ziel (ein Tor, MissionGestures::left_click): braucht keine Auswahl, der Befehl geht ans
// Ziel.
debug::Outcome Autopilot::use(const debug::Args& args, debug::Output& out) {
    if (args.size() != 2) return debug::Outcome::failed(kOrderUsage);
    std::string why;
    const Result<UnitId> id = target(args[1], why);
    if (!id) return debug::Outcome::failed("order use: " + id.error());
    if (locked(out)) return debug::Outcome::done();
    const Unit* u = *id == units::kNoUnit ? nullptr : units_.find(*id);
    if (!u || !u->has(units::UnitUsable)) {
        // Ein Klick darauf bedient nichts.
        out.line("ziel: " + (u ? std::to_string(u->id) : std::string("-")) +
                 (u ? " (nicht bedienbar)" : " (" + (why.empty() ? std::string("keins da") : why) + ")"));
        out.line("einheiten: 0");
        return debug::Outcome::done();
    }
    Command cmd;
    cmd.kind = CommandKind::Use;
    cmd.target = u->id;
    cmd.point = u->position;
    sink_.issue(cmd);
    out.line("befehl: bedienen");
    out.line("ziel: " + std::to_string(u->id));
    out.line("einheiten: 1");
    return debug::Outcome::done();
}

debug::Outcome Autopilot::team(const debug::Args& args, debug::Output& out) const {
    if (!args.empty()) return debug::Outcome::failed("team ohne Argumente");
    int alive = 0, dead = 0, chosen = 0, moving = 0;
    units_.for_each([&](const Unit& u) {
        if (!u.has(units::UnitStrikeTeam)) return;
        const std::string_view order = order_name(u.order.kind);
        out.print("soldat: unit:%u lage=%s gesundheit=%.1f/%.1f auftrag=%.*s ziel=%u flags=%s", u.id,
                  point_text(u.position).c_str(), static_cast<double>(u.alive() ? u.health : 0.0f),
                  static_cast<double>(u.max_health), static_cast<int>(order.size()), order.data(), u.target,
                  unit_flag_names(u.flags).c_str());
        if (!u.alive()) {
            ++dead;
            return;
        }
        ++alive;
        if (u.selected()) ++chosen;
        // Auftrag Bewegen (schon vor dem ersten Tick) oder unterwegs (Anmarsch eines Angriffs oder Folgens).
        if (u.order.kind == units::OrderKind::Move || u.state == units::UnitState::Moving) ++moving;
    });
    out.print("lebend: %d", alive);
    out.print("tot: %d", dead);
    out.print("gewählt: %d", chosen);
    out.print("in_bewegung: %d", moving);
    const std::optional<vec2> c = strike_team_centre(units_);
    if (c)
        out.print("schwerpunkt: %.2f,%.2f", static_cast<double>(c->x), static_cast<double>(c->y));
    else
        out.line("schwerpunkt: -");
    if (dev_used_) out.line("dev: ja");
    return debug::Outcome::done();
}

debug::Outcome Autopilot::nearest(const debug::Args& args, debug::Output& out) const {
    if (args.empty() || args.size() > 3)
        return debug::Outcome::failed("nearest bug|fighter|type:N|bughole|structure [X,Y|sel] [RADIUS]");
    const std::optional<Enemy> kind = enemy_from(args[0]);
    if (!kind) return debug::Outcome::failed("nearest bug|fighter|type:N|bughole|structure [X,Y|sel] [RADIUS]");
    // Ein Wort ohne Komma am Ende ist der Radius ("nearest bug 40": steht ein Gegner so nah beim Team?), ein Spieler
    // sieht denselben Abstand auf dem Bildschirm.
    std::optional<float> radius;
    size_t used = args.size();
    float r = 0.0f;
    if (used >= 2 && args[used - 1].find(',') == std::string::npos && text::parse_float(args[used - 1], r) &&
        r > 0.0f) {
        radius = r;
        --used;
    }
    if (used > 2) return debug::Outcome::failed("nearest bug|fighter|type:N|bughole|structure [X,Y|sel] [RADIUS]");
    std::optional<vec3> centre;
    if (used == 2 && files::iequals(args[1], "sel")) {
        centre = selection_centre(units_);  // as order attack nearest:ART measures
    } else if (used == 2) {
        const Result<vec3> p = ground_point(args[1]);
        if (!p) return debug::Outcome::failed("nearest: " + p.error());
        centre = *p;
    } else if (const std::optional<vec2> c = strike_team_centre(units_)) {
        centre = vec3{c->x, c->y, 0.0f};
    }
    const Nearest n = centre ? nearest_enemy(units_, *kind, *centre) : Nearest{};
    const Unit* u = units_.find(n.id);
    if (!u) {
        out.line("kennung: -");
        out.print("anzahl: %d", n.count);
        if (radius) out.line("innerhalb: nein");
        return debug::Outcome::done();
    }
    out.print("kennung: %u", u->id);
    out.line("lage: " + point_text(u->position));
    out.print("abstand: %.1f", static_cast<double>(n.distance));
    out.print("gesundheit: %.1f/%.1f", static_cast<double>(u->health), static_cast<double>(u->max_health));
    out.print("typ: %d", static_cast<int>(u->type));
    out.print("anzahl: %d", n.count);
    if (radius) out.line(n.distance <= *radius ? "innerhalb: ja" : "innerhalb: nein");
    return debug::Outcome::done();
}

// Entwicklerbefehle (--dev)

debug::Outcome Autopilot::teleport(const debug::Args& args, debug::Output& out) {
    const auto digits = after(args[0], "unit");
    if (args.size() != 2 || !digits) return debug::Outcome::failed("teleport unit:ID X,Y");
    const Result<UnitId> id = unit_number(units_, *digits);
    if (!id) return debug::Outcome::failed("teleport: " + id.error());
    Unit* u = units_.find(*id);
    if (!u || !u->alive()) return debug::Outcome::failed("teleport: " + args[0] + " lebt nicht");
    const Result<vec3> p = ground_point(args[1]);
    if (!p) return debug::Outcome::failed("teleport: " + p.error());
    u->place(*p, u->yaw);
    dev_used_ = true;
    log::warn("Entwicklerbefehl: teleport unit:%u nach %s", u->id, point_text(*p).c_str());
    out.line("lage: " + point_text(*p));
    return debug::Outcome::done();
}

debug::Outcome Autopilot::god(const debug::Args& args, debug::Output& out) {
    const bool on = files::iequals(args[0], "on");
    if (args.size() != 1 || (!on && !files::iequals(args[0], "off"))) return debug::Outcome::failed("god on|off");
    int n = 0;
    if (on) {
        units_.for_each([&](Unit& u) {
            if (!u.alive() || !u.has(units::UnitStrikeTeam) || u.has(units::UnitInvulnerable)) return;
            u.flags |= units::UnitInvulnerable;
            god_.push_back(u.id);
            ++n;
        });
    } else {
        for (const UnitId id : god_) {
            if (Unit* u = units_.find(id)) {
                u->flags &= ~static_cast<uint32_t>(units::UnitInvulnerable);
                ++n;
            }
        }
        god_.clear();
    }
    dev_used_ = true;
    log::warn("Entwicklerbefehl: god %s (%d Einheiten)", on ? "on" : "off", n);
    out.print("einheiten: %d", n);
    return debug::Outcome::done();
}

}  // namespace restta::mission

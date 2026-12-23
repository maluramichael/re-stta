// Missionssteuerung (Kopf in controller.h).
#include "mission/controller.h"

#include "core/log.h"
#include "mission/script_registry.h"
#include "nav/nav_mesh.h"

#include <algorithm>
#include <array>
#include <cstdio>
#include <utility>

namespace restta::mission {

namespace {

using game::EventKind;
using game::GameEvent;
using game::units::kNoUnit;
using game::units::Unit;
using game::units::UnitId;

constexpr uint32_t kUnseen = 0xfffffffeu;  // Einheit noch ohne Region (Feld +0x9c = 0 im Original)

}  // namespace

std::string_view outcome_text(MissionOutcome outcome) {
    switch (outcome) {
        case MissionOutcome::Running:
            return "läuft";
        case MissionOutcome::Won:
            return "gewonnen";
        case MissionOutcome::Lost:
            return "verloren";
        case MissionOutcome::Aborted:
            return "abgebrochen";
        case MissionOutcome::Restart:
            return "neustart";
        case MissionOutcome::LieutenantDead:
            return "leutnant_tot";
    }
    return "?";
}

MissionController::MissionController(const LevelEntry& level, game::units::UnitList& units, game::EventQueue& events,
                                     MsvcRand& rng, Links links)
    : level_(level), units_(units), events_(events), rng_(rng), links_(std::move(links)) {
    status_.level = std::string(level.name);
    cursor_ = events_.next_seq();
    if (debug::Registry* r = debug::active()) register_debug(*r);
}

MissionController::~MissionController() = default;

bool MissionController::load_script() {
    set_script(make_script(level_.script_class));
    return script_ != nullptr;
}

void MissionController::set_script(std::unique_ptr<MissionScript> script) {
    script_ = std::move(script);
    status_.script = script_ ? std::string(script_->name()) : std::string();
}

void MissionController::create() {
    if (created_) return;
    created_ = true;
    cursor_ = events_.next_seq();
    if (script_) script_->create(*this);
}

void MissionController::tick(double seconds) {
    if (!created_ || destroyed_) return;
    run_defaults(seconds);
    check_nodes();
    read_events();
    if (script_) script_->tick(*this, seconds);
    status_.seconds += seconds;
}

namespace {

// Unit types the retry removes (list 0x584bd8: chameleon, cherrybomber, hopper, rhino, royal warrior, spitbug,
// warrior) and the radius around each living soldier of the team (15.0, grid_visit_cells_4a6e40).
constexpr std::array<game::units::TypeId, 7> kRetryRemovedTypes{15, 17, 19, 22, 23, 24, 26};
constexpr float kRetryRadius = 15.0f;

}  // namespace

void MissionController::resume_mission() {
    namespace u = game::units;
    if (status_.outcome != MissionOutcome::Lost && status_.outcome != MissionOutcome::LieutenantDead) return;
    std::vector<vec3> team;
    units_.for_each([&](u::Unit& unit) {
        if (unit.side != u::Side::Human || unit.platoon_slot < 0) return;
        if (unit.has(u::UnitLeader) && !unit.alive()) {
            unit.flags &= ~static_cast<uint32_t>(u::UnitDead);
            unit.health = unit.max_health;  // assumption: full health
            unit.state = u::UnitState::Idle;
            unit.anim = u::UnitAnim::Idle;
            unit.order = {};
            unit.target = u::kNoUnit;
            unit.killer = u::kNoUnit;
        }
        if (unit.alive()) team.push_back(unit.position);
    });
    std::vector<u::UnitId> gone;
    units_.for_each([&](u::Unit& unit) {
        // assumption: only living bugs, so that the corpses still count in the debriefing.
        if (!unit.alive() || std::ranges::find(kRetryRemovedTypes, unit.type) == kRetryRemovedTypes.end()) return;
        const bool near = std::ranges::any_of(team, [&](const vec3& at) {
            const vec3 d = unit.position - at;
            return dot(d, d) <= kRetryRadius * kRetryRadius;
        });
        if (near) gone.push_back(unit.id);
    });
    for (const u::UnitId id : gone) units_.remove(id);
    status_.outcome = MissionOutcome::Running;
    status_.outcome_reason.clear();
    ++status_.retries;
    char line[96];
    std::snprintf(line, sizeof line, "Mission control: retry %d, %zu bugs removed", status_.retries, gone.size());
    log(line);
    if (script_) script_->resurrect(*this);
}

void MissionController::destroy() {
    if (destroyed_) return;
    destroyed_ = true;
    if (script_ && created_) script_->destroy(*this);
}

// Vorgaben ohne Einhänger: Dialoge und Kamerafahrten enden nach ihrer Dauer.
void MissionController::run_defaults(double seconds) {
    for (size_t i = 0; i < dialogues_.size();) {
        dialogues_[i].left -= seconds;
        if (dialogues_[i].left > 1e-9) {
            ++i;
            continue;
        }
        GameEvent e;
        e.kind = EventKind::DialogueFinished;
        e.a = dialogues_[i].number;
        e.text = dialogues_[i].name;
        events_.push(std::move(e));
        dialogues_.erase(dialogues_.begin() + static_cast<std::ptrdiff_t>(i));
    }
    if (camera_left_) {
        *camera_left_ -= seconds;
        if (*camera_left_ <= 1e-9) {
            camera_left_.reset();
            GameEvent e;
            e.kind = EventKind::ScriptSignal;
            e.text = std::string(kSignalCamera);
            events_.push(std::move(e));
        }
    }
}

// Knotenauslöser (Kopf von controller.h): Region unter jeder lebenden Einheit, Wechsel in eine Region, deren
// Saatknoten kTriggerNodeFlag trägt, ergibt ScriptSignal "node:<Notiz>".
void MissionController::check_nodes() {
    if (!nav_) return;
    if (unit_nodes_.size() < units_.id_limit()) unit_nodes_.resize(units_.id_limit(), kUnseen);
    units_.for_each([&](const Unit& u) {
        // Integration Welle 9 (Befund w9-c1m6): nur bewegliche Einheiten. Das Original meldet 0x913 beim Knotenwechsel
        // bewegter Einheiten (vehicle_set_node_4a0bf0); die Festungsmauer von C1M6 löste sonst SS4 sofort aus.
        if (!u.alive() || u.kind == game::units::UnitKind::Object || u.kind == game::units::UnitKind::Structure) return;
        uint32_t node = nav::kNoIndex;
        if (const auto r = nav_->region_at(u.position)) node = nav_->region(*r).node;
        uint32_t& last = unit_nodes_[u.id];
        if (node == last) return;
        last = node;
        if (node == nav::kNoIndex) return;
        const nav::NavNode& n = nav_->node(node);
        if (!(n.flags & kTriggerNodeFlag) || n.note.empty()) return;
        GameEvent e;
        e.kind = EventKind::ScriptSignal;
        e.unit = u.id;
        e.a = n.id;
        e.pos = n.pos;
        e.text = std::string(kSignalNodePrefix) + n.note;
        events_.push(std::move(e));
    });
}

// Eigene Leser der Ereignisse: Tod des Leutnants, Ende eines Dialogs (MissionStatus::dialogue).
void MissionController::read_events() {
    events_.read(cursor_, [&](const GameEvent& e) {
        switch (e.kind) {
            case EventKind::UnitKilled: {
                const Unit* u = units_.find(e.unit);
                if (u && u->has(game::units::UnitLeader) && status_.outcome == MissionOutcome::Running) {
                    char line[96];
                    std::snprintf(line, sizeof line, "Missionssteuerung: Leutnant tot (Einheit %u)", e.unit);
                    log(line);
                    finish(MissionOutcome::LieutenantDead, "Lieutenant killed");
                }
                break;
            }
            case EventKind::DialogueFinished:
                if (status_.dialogue == e.text) {
                    status_.dialogue.clear();
                    status_.dialogue_number = -1;
                    status_.dialogue_def = DialogueDef{};
                }
                break;
            default:
                break;
        }
    });
}

MissionController::StrikeTeam MissionController::strike_team() const {
    StrikeTeam t;
    units_.for_each([&](const Unit& u) {
        if (!u.has(game::units::UnitStrikeTeam)) return;
        ++t.total;
        if (u.alive()) ++t.alive;
    });
    return t;
}

// ScriptHost

UnitId MissionController::spawn(const SpawnRequest& req) {
    if (links_.spawn) return links_.spawn(req);
    // Vorgabe ohne Engine: nackte Einheit ohne Werte aus dem Typkatalog.
    Unit u;
    u.type = req.type;
    u.side = req.side;
    u.label = req.label;
    u.model = req.model;
    u.flags = req.flags;
    if (req.type == game::units::kNoType && !req.model.empty())
        u.kind = game::units::UnitKind::Object;
    else
        u.kind = req.side == game::units::Side::Computer ? game::units::UnitKind::Bug : game::units::UnitKind::Soldier;
    u.place(req.position, req.yaw);
    const UnitId id = units_.add(std::move(u));
    events_.push(EventKind::UnitCreated, id);
    char line[160];
    std::snprintf(line, sizeof line, "Missionssteuerung: Einheit %u angelegt (Typ %d, %s) ohne Einhänger", id,
                  static_cast<int>(req.type), req.model.empty() ? req.type_name.c_str() : req.model.c_str());
    log(line);
    return id;
}

bool MissionController::remove(UnitId id) {
    if (links_.remove) return links_.remove(id);
    if (!units_.remove(id)) return false;
    events_.push(EventKind::UnitRemoved, id);
    return true;
}

std::optional<vec3> MissionController::node_position(std::string_view note) const {
    if (!nav_) return std::nullopt;
    const nav::NodeIndex n = nav_->find_by_note(note);
    if (n == nav::kNoIndex) return std::nullopt;
    return nav_->node(n).pos;
}

void MissionController::show_objective(int locale_line) {
    status_.objective_line = locale_line;
    status_.objective_text.clear();  // Vorbereitung Welle 8: ein Zieltext aus einer Zeile ersetzt den zusammengesetzten
    events_.push(EventKind::ObjectiveChanged, kNoUnit, kNoUnit, status_.objective, locale_line);
    if (links_.show_objective) {
        links_.show_objective(locale_line);
        return;
    }
    char line[96];
    std::snprintf(line, sizeof line, "Missionssteuerung: Zieltext Zeile %d ohne Einhänger", locale_line);
    log(line);
}

void MissionController::play_dialogue(int number, std::string_view name, const DialogueDef& def) {
    status_.dialogue = std::string(name);
    status_.dialogue_number = number;  // Vorbereitung Welle 7: Sprechkopf für das HUD
    status_.dialogue_def = def;
    GameEvent e;
    e.kind = EventKind::DialogueStarted;
    e.a = number;
    e.text = std::string(name);
    events_.push(std::move(e));
    if (links_.play_dialogue) {
        links_.play_dialogue(number, name, def);
        return;
    }
    dialogues_.push_back(PendingDialogue{number, std::string(name), kDefaultDialogueSeconds});
    char line[128];
    std::snprintf(line, sizeof line, "Missionssteuerung: Dialog %.*s ohne Einhänger, Ende nach %.1f s",
                  static_cast<int>(name.size()), name.data(), kDefaultDialogueSeconds);
    log(line);
}

void MissionController::play_music(int track) {
    if (links_.play_music) {
        links_.play_music(track);
        return;
    }
    char line[80];
    std::snprintf(line, sizeof line, "Missionssteuerung: Musik %d ohne Einhänger", track);
    log(line);
}

void MissionController::play_effect(int effect, std::optional<vec3> position) {
    if (links_.play_effect) {
        links_.play_effect(effect, position);
        return;
    }
    char line[80];
    std::snprintf(line, sizeof line, "Missionssteuerung: Effekt %d ohne Einhänger", effect);
    log(line);
}

void MissionController::camera_move(vec3 target_from, vec3 eye_from, vec3 target_to, vec3 eye_to, float seconds) {
    if (links_.camera_move) {
        links_.camera_move(target_from, eye_from, target_to, eye_to, seconds);
        return;
    }
    camera_left_ = static_cast<double>(seconds);
    char line[128];
    std::snprintf(line, sizeof line, "Missionssteuerung: Kamerafahrt %.1f s ohne Einhänger",
                  static_cast<double>(seconds));
    log(line);
}

void MissionController::camera_release() {
    camera_left_.reset();
    if (links_.camera_release) links_.camera_release();
}

void MissionController::set_hud_enabled(uint32_t buttons) {
    status_.hud_enabled = buttons;
    if (links_.set_hud_enabled) links_.set_hud_enabled(buttons);
}

void MissionController::log(std::string_view line) {
    if (links_.log) {
        links_.log(line);
        return;
    }
    restta::log::info("%.*s", static_cast<int>(line.size()), line.data());
}

// 0x924 an den Einsatz: der erste Ausgang gilt. Die Logzeile des Originals schreibt der Einsatz-Task (Kopf).
void MissionController::finish(MissionOutcome outcome, std::string_view reason) {
    if (outcome == MissionOutcome::Running || status_.outcome != MissionOutcome::Running) return;
    status_.outcome = outcome;
    status_.outcome_reason = std::string(reason);
    const std::string_view t = outcome_text(outcome);
    char line[160];
    std::snprintf(line, sizeof line, "Missionssteuerung: Ausgang %.*s (%.*s)", static_cast<int>(t.size()), t.data(),
                  static_cast<int>(reason.size()), reason.data());
    log(line);
}

std::string MissionController::locale_text(int line) const {
    return links_.locale_text ? links_.locale_text(line) : std::string();
}

// Debug

std::vector<std::string> MissionController::objectives_lines() const {
    std::vector<std::string> out;
    char buf[160];
    out.push_back("level: " + status_.level);
    out.push_back("skript: " + (status_.script.empty() ? std::string("-") : status_.script));
    out.push_back("ziel: " + std::to_string(status_.objective));
    out.push_back("zielzeile: " + std::to_string(status_.objective_line));
    out.push_back("dialog: " + (status_.dialogue.empty() ? std::string("-") : status_.dialogue));
    out.push_back("ausgang: " + std::string(outcome_text(status_.outcome)));
    out.push_back("grund: " + (status_.outcome_reason.empty() ? std::string("-") : status_.outcome_reason));
    std::snprintf(buf, sizeof buf, "zeit: %.2f", status_.seconds);
    out.push_back(buf);
    const StrikeTeam t = strike_team();
    std::snprintf(buf, sizeof buf, "strike_team: %d/%d", t.alive, t.total);
    out.push_back(buf);
    std::snprintf(buf, sizeof buf, "hud: 0x%08x", status_.hud_enabled);
    out.push_back(buf);
    if (script_) {
        const std::string s = script_->debug_state();
        size_t pos = 0;
        while (pos < s.size()) {
            const size_t nl = s.find('\n', pos);
            out.push_back(s.substr(pos, nl == std::string::npos ? std::string::npos : nl - pos));
            if (nl == std::string::npos) break;
            pos = nl + 1;
        }
    }
    return out;
}

void MissionController::register_debug(debug::Registry& registry) {
    debug_ = debug::Registration(
        registry, registry.add("objectives", "objectives: Ziele und Zustand des Missionsskripts (nur lesen)",
                               [this](const debug::Args& args, debug::Output& out) {
                                   (void)args;
                                   for (const std::string& l : objectives_lines()) out.line(l);
                                   return debug::Outcome::done();
                               }));
}

}  // namespace restta::mission

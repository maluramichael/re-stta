// Gemeinsame Grundklasse der Missionsskripte von Kapitel 2 und 3, siehe chapter_script.h.
#include "mission/scripts/chapter_script.h"

#include "mission/commands.h"
#include "mission/sequence_player.h"
#include "nav/nav_mesh.h"

#include <algorithm>
#include <cstdarg>
#include <cstdio>

namespace restta::mission::scripts {

using game::EventKind;
using game::GameEvent;
using game::units::kNoUnit;
using game::units::Side;
using game::units::TypeId;
using game::units::Unit;
using game::units::UnitId;
using game::units::UnitKind;

void ChapterScript::create(ScriptHost& host) {
    level_ = std::string(name());
    cursor_ = host.events().next_seq();
    created_ = true;
    on_create(host);
}

void ChapterScript::destroy(ScriptHost& host) {
    if (!created_) return;
    on_destroy(host);
    created_ = false;
}

void ChapterScript::tick(ScriptHost& host, double seconds) {
    if (!created_) return;
    host.events().read(cursor_, [&](const GameEvent& e) { dispatch(host, e); });
    if (countdown_ >= 0.0) {
        countdown_ -= seconds;
        if (countdown_ < 0.0) {
            countdown_ = -1.0;
            signal(host, countdown_mark_, 0);
            on_countdown(host);
        }
    }
    on_frame(host, seconds);
}

void ChapterScript::dispatch(ScriptHost& host, const GameEvent& e) {
    switch (e.kind) {
        case EventKind::ScriptSignal: {
            const std::string_view text = e.text;
            if (text.size() > kSignalNodePrefix.size() &&
                text.substr(0, kSignalNodePrefix.size()) == kSignalNodePrefix) {
                // 0x913 liest das Flag der Einheit auch ohne Einheit (Absturz im Original). ABWEICHUNG: ohne Wirkung.
                if (Unit* u = host.units().find(e.unit)) on_node(host, *u, text.substr(kSignalNodePrefix.size()));
            } else {
                on_event(host, e);
            }
            break;
        }
        case EventKind::DropshipLanded:
            if (landed_) break;
            landed_ = true;
            on_landed(host);
            break;
        case EventKind::UnitKilled:
            on_killed(host, e, host.units().find(e.unit));
            break;
        case EventKind::DialogueFinished:
            if (e.a >= 0 && e.a < static_cast<int>(dialogue_table().size()) && e.text == dialogue_name(e.a))
                on_dialogue_end(host, e.a);
            break;
        case EventKind::SequenceEnded: {
            const auto it = std::find(running_.begin(), running_.end(), e.a);
            if (it == running_.end()) break;
            running_.erase(it);
            on_sequence_end(host, e.a);
            break;
        }
        case EventKind::UnitRetrieved:
            if (e.unit != kNoUnit && !retrieved(e.unit)) retrieved_.push_back(e.unit);
            on_event(host, e);
            break;
        case EventKind::RetrievalCalled: {
            const bool first = !called_;
            called_ = true;
            on_retrieval_called(host, first);
            break;
        }
        default:
            on_event(host, e);
            break;
    }
}

std::string ChapterScript::debug_state() const {
    char buf[160];
    std::snprintf(buf, sizeof buf, "landung: %d\nruf: %d\nuhr: %.1f\nan_bord: %d\nsequenzen:", landed_ ? 1 : 0,
                  called_ ? 1 : 0, countdown_, static_cast<int>(retrieved_.size()));
    std::string out = buf;
    for (const int id : running_) out += " " + std::to_string(id);
    out += "\n" + state_lines();
    while (!out.empty() && out.back() == '\n') out.pop_back();
    return out;
}

bool ChapterScript::sequence_running(int id) const {
    return std::find(running_.begin(), running_.end(), id) != running_.end();
}

bool ChapterScript::retrieved(UnitId id) const {
    return std::find(retrieved_.begin(), retrieved_.end(), id) != retrieved_.end();
}

std::string ChapterScript::dialogue_name(int number) const {
    return level_ + "_Dialogue_" + std::to_string(number);
}

void ChapterScript::logf(ScriptHost& host, const char* fmt, ...) {
    char buf[256];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    host.log(buf);
}

void ChapterScript::log_dialogue_end(ScriptHost& host, int number) const {
    const ChapterDialogue& d = dialogue_table()[static_cast<size_t>(number)];
    logf(host, "%s: TalkingHead dialogue finished (soundID=%d) (STTH_DEF=%08x).", level_.c_str(), d.def.speech,
         static_cast<unsigned>(d.address));
}

void ChapterScript::play(ScriptHost& host, int number) const {
    if (number < 0 || number >= static_cast<int>(dialogue_table().size())) return;
    host.play_dialogue(number, dialogue_name(number), dialogue_table()[static_cast<size_t>(number)].def);
}

void ChapterScript::start(ScriptHost& host, int id, UnitId actor, UnitId actor2) {
    if (id < 0 || id >= static_cast<int>(sequence_table().size())) return;
    const ChapterSequence& s = sequence_table()[static_cast<size_t>(id)];
    if (!sequence_running(id)) running_.push_back(id);
    (void)mission::start_sequence(host.events(), id, s.path, s.camera ? game::kSequenceCamera : 0, actor, actor2);
}

void ChapterScript::stop(ScriptHost& host, int id) {
    const auto it = std::find(running_.begin(), running_.end(), id);
    if (it == running_.end()) return;
    running_.erase(it);
    host.events().push(EventKind::SequenceStop, kNoUnit, kNoUnit, id);
}

void ChapterScript::objective(ScriptHost& host, int locale_line) const {
    host.show_objective(locale_line);
}

void ChapterScript::objective_count(ScriptHost& host, int locale_line, int count, int suffix_line) const {
    const std::string head = host.locale_text(locale_line);
    if (head.empty()) {
        host.show_objective(locale_line);
        return;
    }
    host.status().objective_line = locale_line;
    host.show_objective_text(head + " (" + std::to_string(count) + " " + host.locale_text(suffix_line) + ")");
}

void ChapterScript::signal(ScriptHost& host, std::string_view text, int32_t a, int32_t b, UnitId unit, vec3 pos,
                           float value) {
    GameEvent e;
    e.kind = EventKind::ScriptSignal;
    e.text = std::string(text);
    e.a = a;
    e.b = b;
    e.unit = unit;
    e.pos = pos;
    e.value = value;
    host.events().push(std::move(e));
}

void ChapterScript::bughole(ScriptHost& host, int id, int32_t message, float value, vec3 pos) {
    GameEvent e;
    e.kind = EventKind::BugholeControl;
    e.a = id;
    e.b = message;
    e.value = value;
    e.pos = pos;
    host.events().push(std::move(e));
}

void ChapterScript::zone(ScriptHost& host, RetrievalAction action, std::string_view note, int32_t flags) {
    (void)mission::retrieval_zone(host.events(), action, note, node(host, note), flags);
}

void ChapterScript::countdown_start(ScriptHost& host, double seconds, std::string_view mark) {
    countdown_ = seconds;
    countdown_mark_ = std::string(mark);
    signal(host, mark, 1, 0, kNoUnit, {}, static_cast<float>(seconds));
}

void ChapterScript::countdown_stop(ScriptHost& host, std::string_view mark) {
    if (countdown_ < 0.0) return;
    countdown_ = -1.0;
    signal(host, mark, 0);
}

void ChapterScript::block_node(ScriptHost& host, std::string_view note, bool blocked) {
    nav::NavMesh* mesh = host.nav();
    if (!mesh) return;
    const nav::NodeIndex n = mesh->find_by_note(note);
    if (n == nav::kNoIndex) return;
    const std::vector<nav::LinkIndex> links = mesh->node(n).links;
    for (const nav::LinkIndex l : links) mesh->set_link_blocked(l, blocked);
}

vec3 ChapterScript::node(const ScriptHost& host, std::string_view note) {
    return host.node_position(note).value_or(vec3{});
}

int ChapterScript::team_in_field(ScriptHost& host) const {
    int count = 0;
    host.units().for_each([&](const Unit& u) {
        if (chapter_team_member(u) && !u.has(game::units::UnitHidden) && !retrieved(u.id)) ++count;
    });
    return count;
}

bool ChapterScript::human_mobile(const Unit& u) {
    return u.alive() && u.side == Side::Human && (u.kind == UnitKind::Soldier || u.kind == UnitKind::Vehicle);
}

void ChapterScript::move(ScriptHost& host, UnitId unit, vec3 point) {
    if (unit == kNoUnit) return;  // nie mit leerer Liste: apply_command nähme sonst die Auswahl des Spielers
    Command cmd;
    cmd.kind = CommandKind::Move;
    cmd.units = {unit};
    cmd.point = point;
    cmd.from_player = false;
    (void)apply_command(host.units(), cmd, order_serial_, &host.events());
}

void ChapterScript::halt(ScriptHost& host, UnitId unit) {
    if (unit == kNoUnit) return;
    Command cmd;
    cmd.kind = CommandKind::Stop;
    cmd.units = {unit};
    cmd.from_player = false;
    (void)apply_command(host.units(), cmd, order_serial_, &host.events());
}

void ChapterScript::place_by_leader(ScriptHost& host, UnitId unit, float offset) {
    Unit* u = host.units().find(unit);
    if (!u) return;
    UnitId leader = kNoUnit;
    host.units().for_each([&](const Unit& o) {
        if (leader == kNoUnit && o.alive() && o.has(game::units::UnitLeader) && o.id != unit) leader = o.id;
    });
    if (const Unit* l = host.units().find(leader))
        u->place({l->position.x + offset, l->position.y, l->position.z}, l->yaw);
}

void ChapterScript::join_team(ScriptHost& host, UnitId unit) {
    Unit* u = host.units().find(unit);
    if (!u || !u->alive()) return;
    u->flags &= ~static_cast<uint32_t>(game::units::UnitNoSelect | game::units::UnitScripted | game::units::UnitAsleep);
    u->flags |= game::units::UnitStrikeTeam;
}

UnitId ChapterScript::spawn_soldier(ScriptHost& host, int type, vec3 position, float yaw, std::string_view label,
                                    uint32_t flags) {
    SpawnRequest req;
    req.type = static_cast<TypeId>(type);
    req.side = Side::Human;
    req.position = position;
    req.yaw = yaw;
    req.label = std::string(label);
    req.flags = flags;
    const UnitId id = host.spawn(req);
    if (Unit* u = host.units().find(id)) u->kind = UnitKind::Soldier;
    return id;
}

void ChapterScript::finish_once(ScriptHost& host, MissionOutcome outcome, std::string_view reason) {
    if (finished_) return;
    finished_ = true;
    host.finish(outcome, reason);
}

void ChapterScript::win(ScriptHost& host) {
    finish_once(host, MissionOutcome::Won, "Mission completed");
}

void ChapterScript::lose(ScriptHost& host, int locale_line, std::string_view reason) {
    if (finished_) return;
    if (locale_line >= 0) host.set_result_text(locale_line);
    finish_once(host, MissionOutcome::Lost, reason);
}

}  // namespace restta::mission::scripts

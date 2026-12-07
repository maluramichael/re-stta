// Gemeinsames der Missionsskripte von Kapitel 2, siehe c2m_common.h.
#include "mission/scripts/c2m_common.h"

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

bool C2Door::command(bool open, float seconds) {
    if (state == State::Destroyed) return false;
    const bool opening = state == State::Open || state == State::Opening;
    if (opening == open) return false;
    state = open ? State::Opening : State::Closing;
    left = seconds;
    return true;
}

std::optional<bool> C2Door::step(float seconds) {
    if (state != State::Opening && state != State::Closing) return std::nullopt;
    left -= seconds;
    if (left > 0.0f) return std::nullopt;
    const bool open = state == State::Opening;
    state = open ? State::Open : State::Closed;
    return open;
}

void C2Script::create(ScriptHost& host) {
    level_ = std::string(name());
    cursor_ = host.events().next_seq();
    created_ = true;
    on_create(host);
}

void C2Script::destroy(ScriptHost& host) {
    if (!created_) return;
    on_destroy(host);
    created_ = false;
}

void C2Script::tick(ScriptHost& host, double seconds) {
    if (!created_) return;
    host.events().read(cursor_, [&](const GameEvent& e) {
        switch (e.kind) {
            case EventKind::ScriptSignal: {
                const std::string_view text = e.text;
                if (text.size() > kSignalNodePrefix.size() &&
                    text.substr(0, kSignalNodePrefix.size()) == kSignalNodePrefix) {
                    // 0x913 liest das Flag der Einheit auch ohne Einheit (Absturz im Original). ABWEICHUNG: ohne
                    // Wirkung.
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
            case EventKind::RetrievalCalled:
                // ABWEICHUNG: nur einmal. Das Original startet bei jedem 0x928 eine neue Instanz der Sequenz; in der
                // Engine ist die Kennung einer Sequenz je Einsatz eindeutig (13.27 b).
                if (called_) break;
                called_ = true;
                on_retrieval_called(host);
                break;
            default:
                on_event(host, e);
                break;
        }
    });
    if (countdown_ >= 0.0f) {
        countdown_ -= static_cast<float>(seconds);
        if (countdown_ < 0.0f) {
            countdown_ = -1.0f;
            signal(host, countdown_mark_, 0);
            on_countdown(host);
        }
    }
    on_frame(host, seconds);
}

std::string C2Script::debug_state() const {
    char buf[160];
    std::snprintf(buf, sizeof buf, "landung: %d\nruf: %d\nuhr: %.1f\nan_bord: %d\nsequenzen:", landed_ ? 1 : 0,
                  called_ ? 1 : 0, static_cast<double>(countdown_), static_cast<int>(retrieved_.size()));
    std::string out = buf;
    for (const int id : running_) out += " " + std::to_string(id);
    out += "\n" + state_lines();
    while (!out.empty() && out.back() == '\n') out.pop_back();
    return out;
}

bool C2Script::sequence_running(int id) const {
    return std::find(running_.begin(), running_.end(), id) != running_.end();
}

bool C2Script::retrieved(UnitId id) const {
    return std::find(retrieved_.begin(), retrieved_.end(), id) != retrieved_.end();
}

std::string C2Script::dialogue_name(int number) const {
    return level_ + "_Dialogue_" + std::to_string(number);
}

void C2Script::logf(ScriptHost& host, const char* fmt, ...) {
    char buf[256];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    host.log(buf);
}

void C2Script::log_dialogue_end(ScriptHost& host, int number) const {
    const C2Dialogue& d = dialogue_table()[static_cast<size_t>(number)];
    logf(host, "%s: TalkingHead dialogue finished (soundID=%d) (STTH_DEF=%08x).", level_.c_str(), d.def.speech,
         static_cast<unsigned>(d.address));
}

void C2Script::play(ScriptHost& host, int number) {
    const C2Dialogue& d = dialogue_table()[static_cast<size_t>(number)];
    host.play_dialogue(number, dialogue_name(number), d.def);
}

void C2Script::start(ScriptHost& host, int id, UnitId actor, UnitId actor2) {
    const C2Sequence& s = sequence_table()[static_cast<size_t>(id)];
    if (!sequence_running(id)) running_.push_back(id);
    (void)mission::start_sequence(host.events(), id, s.path, s.camera ? game::kSequenceCamera : 0, actor, actor2);
}

void C2Script::stop(ScriptHost& host, int id) {
    const auto it = std::find(running_.begin(), running_.end(), id);
    if (it == running_.end()) return;
    running_.erase(it);
    host.events().push(EventKind::SequenceStop, kNoUnit, kNoUnit, id);
}

void C2Script::objective(ScriptHost& host, int locale_line) {
    host.show_objective(locale_line);
}

void C2Script::objective_count(ScriptHost& host, int locale_line, int count, int suffix_line) {
    const std::string head = host.locale_text(locale_line);
    if (head.empty()) {
        host.show_objective(locale_line);
        return;
    }
    host.status().objective_line = locale_line;
    host.show_objective_text(head + " (" + std::to_string(count) + " " + host.locale_text(suffix_line) + ")");
}

void C2Script::signal(ScriptHost& host, std::string_view text, int32_t a, int32_t b, UnitId unit, vec3 pos,
                      float value) const {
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

void C2Script::zone(ScriptHost& host, RetrievalAction action, std::string_view note, int32_t flags) const {
    (void)mission::retrieval_zone(host.events(), action, note, node(host, note), flags);
}

void C2Script::countdown_start(ScriptHost& host, float seconds, std::string_view mark) {
    countdown_ = seconds;
    countdown_mark_ = std::string(mark);
    signal(host, mark, 1, 0, kNoUnit, {}, seconds);
}

void C2Script::countdown_stop(ScriptHost& host, std::string_view mark) {
    if (countdown_ < 0.0f) return;
    countdown_ = -1.0f;
    signal(host, mark, 0);
}

void C2Script::block_node(ScriptHost& host, std::string_view note, bool blocked) {
    nav::NavMesh* mesh = host.nav();
    if (!mesh) return;
    const nav::NodeIndex n = mesh->find_by_note(note);
    if (n == nav::kNoIndex) return;
    const std::vector<nav::LinkIndex> links = mesh->node(n).links;
    for (const nav::LinkIndex l : links) mesh->set_link_blocked(l, blocked);
}

vec3 C2Script::node(const ScriptHost& host, std::string_view note) {
    return host.node_position(note).value_or(vec3{});
}

int C2Script::team_outside(ScriptHost& host) const {
    int count = 0;
    host.units().for_each([&](const Unit& u) {
        if (u.alive() && u.has(game::units::UnitStrikeTeam) && !u.has(game::units::UnitHidden) && !retrieved(u.id))
            ++count;
    });
    return count;
}

bool C2Script::team_has_weapon(ScriptHost& host, TypeId first, TypeId last) {
    bool found = false;
    host.units().for_each([&](const Unit& u) {
        if (!u.alive() || !u.has(game::units::UnitStrikeTeam)) return;
        for (const game::units::WeaponState& w : u.weapons)
            if (w.type >= first && w.type <= last) found = true;
    });
    return found;
}

bool C2Script::human_mobile(const Unit& u) {
    return u.alive() && u.side == Side::Human && (u.kind == UnitKind::Soldier || u.kind == UnitKind::Vehicle);
}

bool C2Script::engineer(const Unit& u) {
    const auto role = [](TypeId t) { return t == 0x74 || t == 0x75; };  // ST_UNIT_TYPE_TERRAN_COMBATENG(_FEM)
    return role(u.type) || std::any_of(u.weapons.begin(), u.weapons.end(),
                                       [&](const game::units::WeaponState& w) { return role(w.type); });
}

void C2Script::move(ScriptHost& host, UnitId unit, vec3 point) {
    if (unit == kNoUnit) return;  // nie mit leerer Liste: apply_command nähme sonst die Auswahl des Spielers
    Command cmd;
    cmd.kind = CommandKind::Move;
    cmd.units = {unit};
    cmd.point = point;
    cmd.from_player = false;
    (void)apply_command(host.units(), cmd, order_serial_, &host.events());
}

void C2Script::halt(ScriptHost& host, UnitId unit) {
    if (unit == kNoUnit) return;
    Command cmd;
    cmd.kind = CommandKind::Stop;
    cmd.units = {unit};
    cmd.from_player = false;
    (void)apply_command(host.units(), cmd, order_serial_, &host.events());
}

void C2Script::place_by_leader(ScriptHost& host, UnitId unit, float offset) {
    Unit* u = host.units().find(unit);
    if (!u) return;
    UnitId leader = kNoUnit;
    host.units().for_each([&](const Unit& o) {
        if (leader == kNoUnit && o.alive() && o.has(game::units::UnitLeader) && o.id != unit) leader = o.id;
    });
    if (const Unit* l = host.units().find(leader))
        u->place({l->position.x + offset, l->position.y, l->position.z}, l->yaw);
}

void C2Script::join_team(ScriptHost& host, UnitId unit) {
    Unit* u = host.units().find(unit);
    if (!u || !u->alive()) return;
    u->flags &= ~static_cast<uint32_t>(game::units::UnitNoSelect | game::units::UnitScripted | game::units::UnitAsleep);
    u->flags |= game::units::UnitStrikeTeam;
}

UnitId C2Script::spawn_soldier(ScriptHost& host, int type, vec3 position, float yaw, std::string_view label,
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

void C2Script::win(ScriptHost& host) {
    if (finished_) return;
    finished_ = true;
    host.finish(MissionOutcome::Won, "Mission completed");
}

void C2Script::lose(ScriptHost& host, int locale_line, std::string_view reason) {
    if (finished_) return;
    finished_ = true;
    if (locale_line >= 0) host.set_result_text(locale_line);
    host.finish(MissionOutcome::Lost, reason);
}

}  // namespace restta::mission::scripts

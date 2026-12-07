// Gemeinsames der Missionsskripte von Kapitel 3 (Kopf in c3m_common.h).
#include "mission/scripts/c3m_common.h"

#include "core/files.h"
#include "mission/commands.h"
#include "mission/sequence_player.h"
#include "nav/nav_mesh.h"

#include <algorithm>
#include <cstdarg>
#include <cstdio>

namespace restta::mission::scripts {

using game::EventKind;
using game::GameEvent;
using game::units::Unit;
using game::units::UnitId;

std::string_view c3m_node_note(const GameEvent& e) {
    if (e.kind != EventKind::ScriptSignal) return {};
    const std::string_view text = e.text;
    if (text.size() <= kSignalNodePrefix.size() || text.substr(0, kSignalNodePrefix.size()) != kSignalNodePrefix)
        return {};
    return text.substr(kSignalNodePrefix.size());
}

bool c3m_team_member(const Unit& u) {
    return u.alive() && u.has(game::units::UnitStrikeTeam);
}

void C3mScript::begin(ScriptHost& host) {
    cursor_ = host.events().next_seq();
    created_ = true;
    finished_ = false;
    running_ = {};
    retrieved_.clear();
    order_serial_ = 0;
}

void C3mScript::tick(ScriptHost& host, double seconds) {
    if (!created_) return;
    host.events().read(cursor_, [&](const GameEvent& e) {
        if (e.kind == EventKind::UnitRetrieved && e.unit != game::units::kNoUnit && !retrieved(e.unit))
            retrieved_.push_back(e.unit);
        on_event(host, e);
    });
    on_frame(host, seconds);
}

bool C3mScript::retrieved(UnitId id) const {
    return std::find(retrieved_.begin(), retrieved_.end(), id) != retrieved_.end();
}

void C3mScript::say(ScriptHost& host, std::span<const C3mDialogue> table, int index) const {
    if (index < 0 || index >= static_cast<int>(table.size())) return;
    const std::string_view level = name();
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.*s_Dialogue_%d", static_cast<int>(level.size()), level.data(), index);
    host.play_dialogue(index, buf, table[static_cast<size_t>(index)].def);
}

void C3mScript::play_sequence(ScriptHost& host, int id, const C3mSequence& s, UnitId actor) {
    if (id < 0 || id >= kMaxSequences) return;
    running_[static_cast<size_t>(id)] = true;
    (void)mission::start_sequence(host.events(), id, s.path, s.camera ? game::kSequenceCamera : 0, actor);
}

bool C3mScript::sequence_ended(const GameEvent& e) {
    if (e.kind != EventKind::SequenceEnded || !sequence_running(e.a)) return false;
    running_[static_cast<size_t>(e.a)] = false;
    return true;
}

void C3mScript::zone(ScriptHost& host, RetrievalAction action, std::string_view note, int32_t flags) const {
    (void)mission::retrieval_zone(host.events(), action, note, host.node_position(note).value_or(vec3{}), flags);
}

namespace {

// Erster Nachbarknoten mit Notiz "RZone" der Tür; kNoIndex ohne.
nav::NodeIndex door_rzone(const nav::NavMesh& mesh, std::string_view door) {
    const nav::NodeIndex n = mesh.find_by_note(door);
    if (n == nav::kNoIndex) return nav::kNoIndex;
    for (const nav::LinkIndex l : mesh.node(n).links) {
        const nav::NodeIndex o = mesh.link(l).other(n);
        if (o != nav::kNoIndex && files::iequals(mesh.node(o).note, "RZone")) return o;  // 0x56ddcc
    }
    return nav::kNoIndex;
}

}  // namespace

vec3 C3mScript::door_position(ScriptHost& host, std::string_view door) {
    if (const nav::NavMesh* mesh = host.nav()) {
        const nav::NodeIndex z = door_rzone(*mesh, door);
        if (z != nav::kNoIndex) return mesh->node(z).pos;
    }
    return host.node_position(door).value_or(vec3{});
}

void C3mScript::door_zone(ScriptHost& host, RetrievalAction action, std::string_view door, int32_t flags) const {
    (void)mission::retrieval_zone(host.events(), action, door, door_position(host, door), flags);
}

void C3mScript::door_link_class(ScriptHost& host, std::string_view door, int cost_class) {
    nav::NavMesh* mesh = host.nav();
    if (!mesh) return;
    const nav::NodeIndex z = door_rzone(*mesh, door);
    if (z == nav::kNoIndex) return;
    const std::vector<nav::LinkIndex> links = mesh->node(z).links;
    for (const nav::LinkIndex l : links) {
        const nav::NodeIndex o = mesh->link(l).other(z);
        if (o != nav::kNoIndex && files::iequals(mesh->node(o).note, "RWall")) continue;  // 0x56ed5c
        mesh->set_link_class(l, cost_class);
    }
}

int C3mScript::team_in_field(ScriptHost& host) const {
    int n = 0;
    host.units().for_each([&](const Unit& u) {
        // An Bord (Flags 0x1000000/0x4000 im Original): UnitRetrieved gemeldet oder von der Rückholung verborgen.
        if (c3m_team_member(u) && !u.has(game::units::UnitHidden) && !retrieved(u.id)) ++n;
    });
    return n;
}

void C3mScript::order_move(ScriptHost& host, UnitId unit, vec3 point) {
    Command c;
    c.kind = CommandKind::Move;
    c.units = {unit};
    c.point = point;
    c.from_player = false;
    (void)apply_command(host.units(), c, order_serial_, &host.events());
}

void C3mScript::finish_once(ScriptHost& host, MissionOutcome outcome, std::string_view reason) {
    if (finished_) return;
    finished_ = true;
    host.finish(outcome, reason);
}

void C3mScript::show_count(ScriptHost& host, int before_line, int count, int after_line) const {
    std::string text = host.locale_text(before_line);
    text += ' ';
    text += std::to_string(count);
    text += ' ';
    text += host.locale_text(after_line);
    host.show_objective_text(text);
}

void C3mScript::signal(ScriptHost& host, std::string_view text, int32_t a, int32_t b, UnitId unit, vec3 pos,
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

void C3mScript::block_node_links(ScriptHost& host, std::string_view note, bool blocked) {
    nav::NavMesh* mesh = host.nav();
    if (!mesh) return;
    const nav::NodeIndex n = mesh->find_by_note(note);
    if (n == nav::kNoIndex) return;
    const std::vector<nav::LinkIndex> links = mesh->node(n).links;
    for (const nav::LinkIndex l : links) mesh->set_link_blocked(l, blocked);
}

void C3mScript::log_line(ScriptHost& host, const char* format, ...) {
    char buf[256];
    va_list args;
    va_start(args, format);
    std::vsnprintf(buf, sizeof buf, format, args);
    va_end(args);
    host.log(buf);
}

}  // namespace restta::mission::scripts

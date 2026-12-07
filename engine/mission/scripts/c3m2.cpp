// Missionsskript C3M2 (Paket w9-skripte-c3). Ablauf, Zielkette und Belege im Kopf von c3m2.h.
#include "mission/scripts/c3m2.h"

#include "core/files.h"
#include "mission/scripts/scripts.h"

#include <algorithm>
#include <cstdio>

namespace restta::mission::scripts {

namespace {

using game::EventKind;
using game::GameEvent;
using game::units::kNoUnit;
using game::units::Side;
using game::units::Unit;
using game::units::UnitId;
using game::units::UnitKind;

// Teleporter, die beim Betreten ihres Knotens aufleuchten, mit der Farbe (0x913, marker_spawn_color_4d73c0).
constexpr struct {
    int number;
    int colour;
} kTeleporters[] = {{1, 1}, {3, 2}, {4, 2}, {6, 4}, {7, 4}, {9, 1}};

std::string teleporter_note(int number) {
    return "TP" + std::to_string(number);
}

}  // namespace

// Nachricht 1: Logzeile 0x576154, Datenblock nullen, Sequenzen laden, Rückholzone (1, 0), Zustand 0, Gehirnbugs und
// Teleporter sammeln, Licht aus, erster Abstand für den Nachschub.
void C3m2Script::create(ScriptHost& host) {
    host.log("c3m2 start!");
    *this = C3m2Script{};
    begin(host);
    zone(host, RetrievalAction::Create, kC3m2NodeRZone, kRetrievalZoneCall);
    change_state(host, 0);
    size_t n = 0;
    host.units().for_each([&](const Unit& u) {
        if (u.side == Side::Computer && static_cast<int>(u.type) == c3m2_values().brain_type && n < brains_.size())
            brains_[n++] = u.id;
    });
    signal(host, kSignalC3m2Gate, 0);
    spawn_interval_ = next_interval(host);
}

void C3m2Script::destroy(ScriptHost& host) {
    host.log("c3m2 destroy!");
}  // 0x576164

void C3m2Script::on_event(ScriptHost& host, const GameEvent& e) {
    const C3m2Values& v = c3m2_values();
    switch (e.kind) {
        case EventKind::ScriptSignal:
            if (const std::string_view note = c3m_node_note(e); !note.empty()) on_node(host, e.unit, note);
            break;
        case EventKind::SequenceEnded:
            if (!sequence_ended(e)) break;
            if (e.a == kC3m2SeqDropship) bits_ |= kC3m2BitDropDone;  // 0x93a an sich selbst
            if (e.a == kC3m2SeqRetIn) bits_ |= kC3m2BitRetIn;
            if (e.a == kC3m2SeqRetOut) bits_ |= kC3m2BitRetOut;
            break;
        case EventKind::DropshipDone:
            host.log("Dropship complete!");
            break;  // 0x916, 0x56dd54
        case EventKind::RetrievalCalled:
            // 0x928. ABWEICHUNG: nur ein Rückholboot (Kennungen der Sequenzen sind je Einsatz eindeutig, 13.27 b).
            if (bits_ & kC3m2BitCalled) break;
            bits_ |= kC3m2BitCalled;
            play_sequence(host, kC3m2SeqRetIn, c3m2_sequences()[kC3m2SeqRetIn]);
            break;
        case EventKind::UnitKilled: {
            const Unit* u = host.units().find(e.unit);
            for (UnitId& b : brains_)
                if (b != kNoUnit && b == e.unit) b = kNoUnit;                 // 0x91c
            if (e.a == v.egg_type) signal(host, kSignalC3m2Bugholes, 0x343);  // 0x91b
            if (u && u->side == Side::Computer && u->kind == UnitKind::Bug) on_bug_killed(host, e.unit, e.a);
            break;
        }
        default:
            break;
    }
}

// 0x913 (nur Einheiten mit Flag 0x10000).
void C3m2Script::on_node(ScriptHost& host, UnitId unit, std::string_view note) {
    const Unit* u = host.units().find(unit);
    if (!u || u->side != Side::Human) return;
    for (int i = 0; i < kC3m2IslandCount; ++i) {
        if (files::iequals(note, c3m2_islands()[static_cast<size_t>(i)].temple)) {
            on_temple(host, i);
            return;
        }
    }
    for (const auto& t : kTeleporters) {
        if (files::iequals(note, teleporter_note(t.number))) {
            on_teleporter(host, t.number, t.colour);
            return;
        }
    }
}

void C3m2Script::on_temple(ScriptHost& host, int island) {
    const uint32_t bit = kC3m2BitTemple1 << island;
    if (bits_ & bit) return;
    bits_ |= bit;
    const C3m2Island& t = c3m2_islands()[static_cast<size_t>(island)];
    const C3m2Values& v = c3m2_values();
    const uint32_t all = kC3m2BitTemple1 | (kC3m2BitTemple1 << 1) | (kC3m2BitTemple1 << 2);
    if ((bits_ & all) == all) signal(host, kSignalC3m2Gate, 1);
    const std::optional<vec3> at = host.node_position(t.temple);
    host.play_effect(t.gong_effect, at);
    host.play_effect(v.gong_common_effect, at);
    for (const vec3& flame : t.flames) signal(host, kSignalC3m2Flames, island, 0, kNoUnit, flame);
    state_ = 3 + island;  // ohne c3m2_change_state_4d6d30, also ohne Logzeile
    // Der Teleporter der Insel (TP2, TP5, TP8) leuchtet einmal auf.
    on_teleporter(host, 2 + 3 * island, 0);
    gong_time_ = 0.0f;
}

void C3m2Script::on_teleporter(ScriptHost& host, int number, int colour) {
    bool& seen = revealed_[static_cast<size_t>(number)];
    if (seen) return;
    seen = true;
    const vec3 at = host.node_position(teleporter_note(number)).value_or(vec3{});
    host.play_effect(c3m2_values().teleport_effect, at);
    signal(host, kSignalC3m2Teleport, number, colour, kNoUnit, at);
}

// 0x91c: Bug in der Nähe eines Tempels getötet -> zweimal in die Nachschubliste, seine Insel liefert.
void C3m2Script::on_bug_killed(ScriptHost& host, UnitId unit, int type) {
    const Unit* u = host.units().find(unit);
    if (!u) return;
    const C3m2Values& v = c3m2_values();
    for (int i = 0; i < kC3m2IslandCount; ++i) {
        const C3m2Island& island = c3m2_islands()[static_cast<size_t>(i)];
        const std::optional<vec3> centre = host.node_position(island.range_node);
        // target_in_range_4f16d0: Abstand im Raum (vermutet).
        if (!centre || !(distance(*centre, u->position) < island.range)) continue;
        island_ = i;
        if (static_cast<int>(queue_.size()) < v.queue_limit) {
            reinforcing_ = true;
            queue_.push_back(type);
            spawn_time_ = 0.0f;
            queue_.push_back(type);
        }
    }
}

// Nachricht 8: Zeiten, Nachschub, Gong, Zustände.
void C3m2Script::on_frame(ScriptHost& host, double seconds) {
    const C3m2Values& v = c3m2_values();
    gong_time_ += static_cast<float>(seconds);
    spawn_time_ += static_cast<float>(seconds);
    if (reinforcing_ && spawn_interval_ < spawn_time_) reinforce(host);
    if (state_ >= 3 && state_ <= 5 && v.gong_seconds < gong_time_) {
        const int gong = state_;
        state_ = 2;
        // ORIGINAL: Ton nur, wenn der Knoten TP10 gefunden wird (nach dem dritten Gong dann an der Kamera,
        // global_5b7f18 +0x18). Das Wegnetz von c3m2 hat keinen Knoten TP10, der Ton fällt also aus (Datentest).
        if (std::optional<vec3> at = host.node_position(teleporter_note(10))) {
            if (gong == 5)
                if (const auto look = host.camera_look()) at = look->eye;
            host.play_effect(v.gong_end_effect, at);
        }
    }
    step(host);
    host.status().objective = state_;
}

float C3m2Script::next_interval(ScriptHost& host) const {
    const C3m2Values& v = c3m2_values();
    return static_cast<float>(host.rng().next()) * v.rand_unit * v.spawn_scale + v.spawn_base;
}

void C3m2Script::reinforce(ScriptHost& host) {
    spawn_time_ = 0.0f;
    spawn_interval_ = next_interval(host);
    if (queue_.empty()) {
        reinforcing_ = false;
        return;
    }
    if (brains_[static_cast<size_t>(island_)] != kNoUnit) spawn_bug(host, island_, queue_.back());
    queue_.pop_back();
    if (queue_.empty()) reinforcing_ = false;
}

void C3m2Script::spawn_bug(ScriptHost& host, int island, int type) {
    const C3m2Values& v = c3m2_values();
    const C3m2Island& t = c3m2_islands()[static_cast<size_t>(island)];
    // Marschziel: rand() & 3 wählt ISLEn, ISLnA, ISLEn, ISLEn.
    // ORIGINAL: Die Fälle 2 und 3 suchen ISLnB und ISLnC und fallen dann auf ISLEn durch (Sprungtabelle 0x4d6ac8).
    const std::string_view goal = (host.rng().next() & 3) == 1 ? t.goal_a : t.goal;
    if (type == v.rhino_type || type == v.brain_type || type == v.worker_type) type = v.bomber_type;
    vec3 pos = host.node_position(t.teleporter).value_or(vec3{});
    for (float* axis : {&pos.x, &pos.y}) {
        const bool minus = (host.rng().next() & 1) == 0;
        const float offset = static_cast<float>(host.rng().next()) * v.rand_unit;
        *axis += minus ? -offset : offset;
    }
    SpawnRequest req;
    req.type = static_cast<game::units::TypeId>(type);
    req.side = Side::Computer;
    req.position = pos;
    const UnitId id = host.spawn(req);
    if (id == kNoUnit) {
        host.log("C3M2: Unable to generate a new bug");  // 0x576194 (Anfang der Meldung)
        return;
    }
    host.play_effect(v.spawn_effect, pos);
    if (const auto p = host.node_position(goal)) order_move(host, id, *p);  // 0x317
}

void C3m2Script::change_state(ScriptHost& host, int state) {
    const std::span<const std::string_view> names = c3m2_state_names();
    const std::string_view n = state < static_cast<int>(names.size()) ? names[static_cast<size_t>(state)] : "";
    log_line(host, "C3M2 Changed State [%.*s]", static_cast<int>(n.size()), n.data());  // 0x576174
    state_ = state;
    step(host);
}

void C3m2Script::step(ScriptHost& host) {
    const C3m2Values& v = c3m2_values();
    switch (state_) {
        case 0:
            play_sequence(host, kC3m2SeqDropship, c3m2_sequences()[kC3m2SeqDropship]);
            change_state(host, 1);
            return;
        case 1:
            if (!(bits_ & kC3m2BitDropDone)) return;
            host.show_objective(v.landed_line);
            say(host, c3m2_dialogues(), 0);
            change_state(host, 2);
            return;
        case 2:
            if (!bugs_left(host)) bits_ |= kC3m2BitBugsDead;
            if (!(bits_ & kC3m2BitBugsDead)) return;
            say(host, c3m2_dialogues(), 1);
            host.show_objective(v.retrieval_line);
            zone(host, RetrievalAction::Activate, kC3m2NodeRZone);
            change_state(host, 6);
            return;
        case 6:
            if (!(bits_ & kC3m2BitRetIn)) return;
            zone(host, RetrievalAction::Unlock, kC3m2NodeRZone);
            change_state(host, 7);
            return;
        case 7:
            if (team_in_field(host) == 0 && !(bits_ & kC3m2BitTeamGone)) {
                bits_ |= kC3m2BitTeamGone;
                host.play_music(v.victory_music);
            }
            if (!(bits_ & kC3m2BitTeamGone)) return;
            play_sequence(host, kC3m2SeqRetOut, c3m2_sequences()[kC3m2SeqRetOut]);
            change_state(host, 8);
            return;
        case 8:
            if (!(bits_ & kC3m2BitRetOut)) return;
            change_state(host, 9);
            return;
        case 9:
            finish_once(host, MissionOutcome::Won, "Mission completed");
            return;
        case 10:
            finish_once(host, MissionOutcome::Lost, "Mission failed");
            return;
        default:
            return;
    }
}

bool C3m2Script::bugs_left(ScriptHost& host) const {
    const C3m2Values& v = c3m2_values();
    bool left = false;
    host.units().for_each([&](const Unit& u) {
        if (u.side != Side::Computer || !u.alive()) return;
        const int type = static_cast<int>(u.type);
        if (type == v.egg_type)
            left = true;
        else if (u.kind == UnitKind::Bug && type != v.chameleon_type && type != v.hopper_type)
            left = true;
    });
    return left;
}

std::string C3m2Script::debug_state() const {
    char buf[256];
    std::snprintf(buf, sizeof buf,
                  "c3m2_zustand: %d\nc3m2_bits: 0x%03x\nc3m2_insel: %d\nc3m2_nachschub: %d (%s)\n"
                  "c3m2_gehirnbugs: %u %u %u",
                  state_, bits_, island_, static_cast<int>(queue_.size()), reinforcing_ ? "an" : "aus", brains_[0],
                  brains_[1], brains_[2]);
    return buf;
}

std::unique_ptr<MissionScript> make_c3m2() {
    return std::make_unique<C3m2Script>();
}

}  // namespace restta::mission::scripts

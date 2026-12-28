// Missionsskript C1M1C (Paket w7-skripte-training, umgestellt in w8-training). Ablauf, Belege und Zielkette im Kopf
// von c1m1c.h.
//
// Logzeilen wörtlich wie das Original (bt_log ohne Zeilenumbruch). Die Zeilen "C1M1C: End dialog
// C1M1C_Dialogue_SSn ()" tragen im Original eine leere Klammer, sie stehen hier vollständig.
#include "mission/scripts/c1m1c.h"

#include "core/files.h"
#include "core/log.h"
#include "game/airstrike.h"
#include "game_data/platoon_layout.h"
#include "mission/commands.h"
#include "mission/retrieval.h"
#include "mission/scripts/c1m1a.h"
#include "mission/scripts/script_support.h"
#include "mission/scripts/scripts.h"
#include "mission/sequence_player.h"
#include "world/terrain_file.h"
#include "world/world.h"

#include <cstdio>
#include <string_view>

namespace restta::mission::scripts {

namespace {

std::string dialogue_name(int number) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "C1M1C_Dialogue_SS%d", number);
    return buf;
}

// Blickziel eines Kamerahalts wie in C1M1A (Quaternion dreht (0, 0, -1), Abstand kC1m1aCameraTargetDistance).
vec3 camera_target(vec3 eye, vec4 q) {
    q = normalize(q);
    const vec3 u{q.x, q.y, q.z};
    const vec3 v{0.0f, 0.0f, -1.0f};
    const vec3 t = 2.0f * cross(u, v);
    const vec3 forward = v + q.w * t + cross(u, t);
    return eye + forward * kC1m1aCameraTargetDistance;
}

bool in_range(int v, int first, int last) {
    return v >= first && v <= last;
}

}  // namespace

// Lebenslauf

// Create (Nachricht 1, "C1M1C: Create" 0x57be38): Datenblock nullen (0xda Dwords), Knoten Start, LZ, RZone, 18
// Verliererplätze ("loser1" bis "loser9", dahinter je 7 m in y), Zieltext 0x279, Reid, Rückholzone am Knoten RZone,
// Psycho-Arbeiter halb so schnell, Musik.
void C1m1cScript::create(ScriptHost& host) {
    const C1m1cValues& v = c1m1c_values();
    host.log("C1M1C: Create");  // 0x57be38
    *this = C1m1cScript{};
    cursor_ = host.events().next_seq();
    created_ = true;
    game::push_air_support(host.events(), false);                         // dispatch_738_then_723_4ae120(0)
    if (const auto p = host.node_position(kC1m1cNodeStart)) start_ = *p;  // 0x57be30, Netz "START" (_strcmpi)
    if (const auto p = host.node_position(kC1m1cNodeLz)) lz_ = *p;        // 0x5753e0
    if (const auto p = host.node_position(kC1m1cNodeRZone)) {             // 0x56ddcc
        rzone_ = *p;
        has_zone_ = true;
    }
    // Plätze 0 bis 8 aus den Knoten "loser1".."loser9" (format "%s%1d"); 9 bis 17 hinter dem Knoten der letzten Suche
    // ("loser9") je 7 m weiter in y. Fehlt ein Knoten, bleibt der Platz (0, 0, 0).
    std::optional<vec3> last;
    for (int k = 0; k < v.loser_count; ++k) {
        if (k < v.loser_nodes) {
            char note[16];
            std::snprintf(note, sizeof note, "%s%1d", std::string(kC1m1cLoserPrefix).c_str(), k + 1);
            last = host.node_position(note);
            if (last) losers_[static_cast<size_t>(k)] = *last;
        } else if (last) {
            const float dy = v.loser_spacing * static_cast<float>(k - v.loser_nodes + 1);
            losers_[static_cast<size_t>(k)] = {last->x, last->y + dy, last->z};
        }
    }
    host.show_objective(v.line_start);
    host.log("C1M1C: Create in game units");  // 0x57be58
    // c1m1c_find_special_units_4ea7f0 mit c1m1c_special_unit_reid_4ea820: Label "Reid" (Flag 0x10000), dann 0x225 mit
    // 1 (vermutet schlafen, UnitAsleep wie c1m7), 0x226 mit 0 und 0x41c mit 0x80000 (Bedeutung offen).
    host.log("C1M1C: Find Special Units");  // 0x57be78
    host.units().for_each([&](Unit& u) {
        if (u.side != Side::Human || !files::iequals(u.label, kC1m1aReidLabel)) return;
        host.log("C1M1C: Special unit Reid");  // 0x57be94
        reid_ = u.id;
        u.flags |= game::units::UnitAsleep;
    });
    host.log("C1M1C: Initialise Event icons");  // 0x57beb0
    // Zweite Suche nach "RZone" (+0x364), mit Treffer table_add_entry_4f2a80(Knoten, 1, 0): Zone angelegt, nicht aktiv.
    if (has_zone_)
        (void)retrieval_zone(host.events(), RetrievalAction::Create, kC1m1cNodeRZone, rzone_, kC1m1cZoneFlags);
    // computer_units_1c_scale_4eae80: Psycho-Arbeiter (+0xc4 -> +0x44 und +0x90 mal 0,5; vermutet die
    // Geschwindigkeit, hier Unit::max_speed).
    host.units().for_each([&](Unit& u) {
        if (u.side == Side::Computer && u.type == static_cast<game::units::TypeId>(v.psycho_worker))
            u.max_speed *= v.worker_speed_factor;
    });
    host.play_music(10);  // sound_stream_close_then_play_field_74_4f2330: Leveltabelle C1M1C +0x74 = 10
    host.status().objective = state_;
}

void C1m1cScript::destroy(ScriptHost& host) {
    host.log("C1M1C: Destroy");  // 0x57be48
}

void C1m1cScript::tick(ScriptHost& host, double seconds) {
    if (!created_) return;
    host.events().read(cursor_, [&](const GameEvent& e) { on_event(host, e); });
    on_frame(host, seconds);
    host.status().objective = state_;
}

// Nachrichten

void C1m1cScript::on_event(ScriptHost& host, const GameEvent& e) {
    switch (e.kind) {
        case EventKind::ScriptSignal:
            if (e.text.size() > kSignalNodePrefix.size() &&
                e.text.compare(0, kSignalNodePrefix.size(), kSignalNodePrefix) == 0)
                on_node(host, e.unit, std::string_view(e.text).substr(kSignalNodePrefix.size()));
            else if (e.text == kSignalC1m1cMessage)
                on_message(host, e.a);
            break;
        case EventKind::DialogueFinished:
            on_dialogue_finished(host, e);
            break;
        case EventKind::UnitKilled:
            on_unit_killed(host, e);
            break;
        case EventKind::UnitAwake:
            logf(host, "C1M1C: Terran awake UnitID=%u", e.unit);
            break;  // 0x57bd54
        case EventKind::BugCaptured:
            on_captured(host, e.unit);
            break;
        case EventKind::CaptureCollected:
            on_collected(host, e.unit);
            break;
        case EventKind::UnitRetrieved: {
            // Flags 0x1000000/0x4000 an der Einheit (MISSCONT bei offener Zone); nur Soldaten des Zugs.
            const Unit* u = host.units().find(e.unit);
            if (u && u->side == Side::Human && u->platoon_slot >= 0) retrieved_.insert(e.unit);
            break;
        }
        case EventKind::RetrievalState:
            if (e.a == 0) zone_state_ = e.b;  // C1M1C legt genau eine Zone an (Index 0)
            break;
        case EventKind::SequenceEnded:
            // 0xc13: nur die Logzeile. ABWEICHUNG: Kennung und 0 statt der Zeiger auf Task und Daten der Sequenz.
            logf(host, "C1M1C: Scripted Sequence Dying (pSSTask=%08x) (pSSDef=%08x)", static_cast<unsigned>(e.a),
                 0u);  // 0x57babc
            if (e.a == kC1m1cSequenceRetBoat && sequence_started_) sequence_ended_ = true;
            break;
        default:
            break;
    }
}

// 0x91a (a terran unit), 0x918 (the bughole) and 0x91c (a bug).
void C1m1cScript::on_unit_killed(ScriptHost& host, const GameEvent& e) {
    const C1m1cValues& v = c1m1c_values();
    const Unit* u = host.units().find(e.unit);
    if (u && u->side == Side::Human) {
        // 0x91a: Eintrag des Ausgeschiedenen als tot markieren (+0x164).
        for (C1m1cOut& o : outs_)
            if (o.unit == e.unit) o.dead = true;
        return;
    }
    if (e.a == v.bughole_type)
        bits_ |= kC1m1cBitBugholeDestroyed;  // 0x918
    else if (in_range(e.a, v.bug_first, v.bug_last))
        on_bug_killed(host, e.unit);
}

// 0x935 (L_4ea2f6): Rückholzone öffnen, Zustand 4, ohne SS10 und ohne Zieltext; 0x939 Resurrect.
void C1m1cScript::on_message(ScriptHost& host, int msg) {
    switch (msg) {
        case 0x935:
            open_zone(host);
            return;
        case 0x939:
            resurrect(host);
            return;
        default:
            return;
    }
}

// 0x91d (Bug gefangen): Logzeile, SS3 und Zieltext 0x27a, solange nichts abgeholt ist und SS3 noch nicht lief.
void C1m1cScript::on_captured(ScriptHost& host, UnitId unit) {
    const C1m1cValues& v = c1m1c_values();
    captured_.insert(unit);
    logf(host, "C1M1C: Bug unit Captured UnitID=%u", unit);  // 0x57bdbc
    if (!(bits_ & (kC1m1cBitPickup | kC1m1cBitSs3))) {
        bits_ |= kC1m1cBitSs3;
        play(host, 3);
        host.show_objective(v.line_captured);
    }
}

// 0x91f (Fangschiff hat den Bug abgeholt): Logzeile, beim ersten Mal Bit 1 (abgeholt), Zieltext 0x27b und SS9.
void C1m1cScript::on_collected(ScriptHost& host, UnitId unit) {
    const C1m1cValues& v = c1m1c_values();
    captured_.insert(unit);
    logf(host, "C1M1C: Bug unit pickup UnitID=%u", unit);  // 0x57bd74
    if (!(bits_ & kC1m1cBitPickup) && !(bits_ & kC1m1cBitSs9)) {
        bits_ |= kC1m1cBitPickup | kC1m1cBitSs9;
        host.show_objective(v.line_pickup);
        play(host, 9);
    }
}

// 0x91c: SS2 beim ersten toten Bug (solange nichts abgeholt ist); lebt kein anderer Psycho-Arbeiter mehr, Zieltext
// 0x27c und Bit 0x1000000.
void C1m1cScript::on_bug_killed(ScriptHost& host, UnitId unit) {
    const C1m1cValues& v = c1m1c_values();
    logf(host, "C1M1C: Bug unit killed UnitID=%u", unit);  // 0x57bd98
    if (!(bits_ & (kC1m1cBitPickup | kC1m1cBitSs2))) {
        bits_ |= kC1m1cBitSs2;
        play(host, 2);
    }
    // Liste der Partei "Computer" 0x56107c: Typ 0x1c, nicht dieser Bug, 0x21c verneint (gefangen zählt wie tot, Kopf).
    bool other = false;
    host.units().for_each([&](const Unit& u) {
        if (u.side == Side::Computer && u.id != unit && bug_active(u) &&
            u.type == static_cast<game::units::TypeId>(v.psycho_worker))
            other = true;
    });
    if (other) return;
    host.show_objective(v.line_workers);
    bits_ |= kC1m1cBitWorkersDead;
}

// 0x913 (Einheit der Partei Mensch): Spielfigur am Knoten START nach dem Berühren setzt Bit 0x200000. Jede Meldung geht
// im Original zusätzlich an zone_wall_mark_by_5b861c_4f0410 (Rückholzone); das übernimmt in der Engine die Rückholung
// (mission/retrieval.h, Hooks::inside), die Soldaten in der offenen Zone als UnitRetrieved meldet.
void C1m1cScript::on_node(ScriptHost& host, UnitId unit, std::string_view note) {
    const Unit* u = host.units().find(unit);
    if (!u || u->side != Side::Human || u->kind == UnitKind::Object) return;
    if (unit != reid_ && files::iequals(note, kC1m1cNodeStartCaps) && unit == leader(host) &&
        (bits_ & kC1m1cBitLeaderTouched))
        bits_ |= kC1m1cBitLeaderAtStart;
}

// 0x1717: Logzeile 0x57bd10, dann nach dem STTH_DEF.
void C1m1cScript::on_dialogue_finished(ScriptHost& host, const GameEvent& e) {
    const C1m1cDialogue* d = c1m1c_dialogue(e.a);
    if (!d) {
        for (const C1m1cDialogue& x : c1m1c_dialogues())
            if (e.text == dialogue_name(x.number)) d = &x;
    }
    logf(host, "C1M1C: TalkingHead dialogue finished (soundID=%d) (STTH_DEF=%08x).", e.b, d ? d->address : 0u);
    const auto end = [&] {
        dialog_timer_ = 0.0f;
        bits_ |= kC1m1cBitDialogEnded;
    };
    if (!d) {
        end();
        return;
    }
    if (d->number != 7) logf(host, "C1M1C: End dialog C1M1C_Dialogue_SS%d ()", d->number);  // 0x57bce4 bis 0x57bb2c
    switch (d->number) {
        case 1:
            // send_1213_to_5b7ffc_52cf50(0, 0.5) und die Sequenzteile (0x4eae20) ohne Gegenstück.
            host.camera_release();  // camera_control_end_4f1bc0
            end();
            return;
        case 4:
        case 5:
        case 6:
            if (!(bits_ & kC1m1cBitSs8)) {
                timer_ = 0.0f;
                bits_ |= kC1m1cBitOutEnded;
            }
            end();
            return;
        case 7:
            if (!(bits_ & kC1m1cBitSs7Ended)) {
                bits_ |= kC1m1cBitSs7Ended;
                host.log("C1M1C: End dialog C1M1C_Dialogue_SS7 ()");  // 0x57bbdc
                fail(host, c1m1c_values().line_failed_leader);
                bits_ |= kC1m1cBitLeaderTouched | kC1m1cBitLeaderAtStart;
            } else {
                bits_ &= ~static_cast<uint32_t>(kC1m1cBitSs7Ended);
            }
            end();
            return;
        default:
            end();
            return;
    }
}

// Nachricht 8.
void C1m1cScript::on_frame(ScriptHost& host, double seconds) {
    const C1m1cValues& v = c1m1c_values();
    timer_ = float32(seconds + timer_);
    // Ohne abgeholten Bug: hat keiner der Zugplätze 0 bis 5 im Spiel ein Fanggewehr (Typ 186, 187), ist die Übung
    // verloren (Ergebnistext 0x2b0). global_5b7e84 (vermutet "Einsatz läuft") gilt hier immer.
    if (!(bits_ & kC1m1cBitPickup) && !capture_rifle_left(host)) fail(host, v.line_failed_capture);
    // L_4e9f48: abgeholt, Wanzenloch und Arbeiter erledigt: SS10 (einmal), Zone öffnen, Zustand 4, Zieltext
    // locale_get_string_offset(0x277, 4) = 0x27c.
    if ((bits_ & kC1m1cBitPickup) && (bits_ & kC1m1cBitBugholeDestroyed) && (bits_ & kC1m1cBitWorkersDead) &&
        state_ != 4 && state_ != 5) {
        if (!(bits_ & kC1m1cBitSs10)) {
            bits_ |= kC1m1cBitSs10;
            play(host, 10);
        }
        open_zone(host);
        host.show_objective(v.line_retrieval_base + 1 + 4);
    }
    if ((bits_ & kC1m1cBitOutEnded) && timer_ > v.ss8_delay_seconds && !(bits_ & kC1m1cBitDialogBusy)) {
        bits_ = (bits_ & ~static_cast<uint32_t>(kC1m1cBitOutEnded)) | kC1m1cBitSs8;
        play(host, 8);
    }
    if (!(bits_ & kC1m1cBitBugholeDestroyed)) touch(host);
    if (bits_ & kC1m1cBitDialogEnded) {
        const double t = seconds + dialog_timer_;
        dialog_timer_ = float32(t);
        if (t > v.dialog_clear_seconds) {
            host.log("C1M1C: Dialog timer cleared");  // 0x57bde0
            dialog_timer_ = 0.0f;
            bits_ &= ~static_cast<uint32_t>(kC1m1cBitDialogBusy | kC1m1cBitDialogEnded);
        }
    }
    update(host);
}

// Whether one of the platoon places 0 to 5 in the game still carries a capture rifle.
bool C1m1cScript::capture_rifle_left(ScriptHost& host) const {
    const C1m1cValues& v = c1m1c_values();
    bool armed = false;
    host.units().for_each([&](const Unit& u) {
        if (armed || u.side != Side::Human || strike_team_place(u) < 0 || strike_team_place(u) >= v.capture_slots)
            return;
        if (is_out(u.id)) return;
        for (int w = 0; w < 2; ++w)
            if (in_range(static_cast<int>(u.weapons[static_cast<size_t>(w)].type), v.capture_first, v.capture_last))
                armed = true;
    });
    return armed;
}

// Zustände (0x4ea5d0)

void C1m1cScript::update(ScriptHost& host) {
    const C1m1cValues& v = c1m1c_values();
    switch (state_) {
        case 0:
            begin(host);
            return;
        case 1:
            if (!(bits_ & kC1m1cBitSs1) && timer_ > v.first_dialog_seconds) {
                bits_ |= kC1m1cBitSs1;
                play(host, 1);
            }
            return;
        case 4:
            ret_boat(host);
            return;
        case 5:
            if (timer_ > v.win_seconds) host.finish(MissionOutcome::Won, "Mission completed");  // 0x924 mit 1
            return;
        default:
            return;
    }
}

// State 0: alle 21 Zugplätze an den Start (Verliererplatz + 35 m in x, Blick (1, 0, 0), Nachricht 0x24b),
// Kamerafahrt camera_control_setup_4f18b0 in 25 s, HUD (owner_flag28_set_send_733_4ae210, Engine), Zustand 1.
void C1m1cScript::begin(ScriptHost& host) {
    const C1m1cValues& v = c1m1c_values();
    next_loser_ = 0;
    for (int slot = 0; slot < game_data::kMaxStrikePlaces; ++slot) {
        UnitId id = kNoUnit;
        host.units().for_each([&](const Unit& u) {
            if (id == kNoUnit && u.side == Side::Human && strike_team_place(u) == slot) id = u.id;
        });
        if (id == kNoUnit) continue;
        const vec3 p = loser(next_loser_++);
        move(host, id, {p.x + v.start_offset_x, p.y, p.z}, v.start_facing);
    }
    next_loser_ = 0;
    host.camera_move(camera_target(v.camera_eye_from, v.camera_rotation_from), v.camera_eye_from,
                     camera_target(v.camera_eye_to, v.camera_rotation_to), v.camera_eye_to, v.camera_seconds);
    state_ = 1;
    timer_ = 0.0f;
}

// c1m1c_units_touched_4ea910: Soldaten der Partei Mensch in Listenreihenfolge.
// ORIGINAL: Die Schleife endet an der ersten Einheit, deren Typ nicht zwischen 92 und 142 liegt (while statt if).
// ABWEICHUNG: Das Original schreibt bei jedem Treffer zusätzlich +0x160 des Eintrags 18 (hinter der Liste, in die
// Sequenzteile +0x358) und legt Einträge ohne Grenze an; hier höchstens 18 Einträge, der Schreibzugriff entfällt.
void C1m1cScript::touch(ScriptHost& host) {
    const C1m1cValues& v = c1m1c_values();
    const UnitId lead = leader(host);
    std::vector<UnitId> humans;
    host.units().for_each([&](const Unit& u) {
        if (u.side == Side::Human) humans.push_back(u.id);
    });
    for (const UnitId hid : humans) {
        Unit* h = host.units().find(hid);
        if (!h) continue;
        if (!in_range(static_cast<int>(h->type), v.terran_first, v.terran_last)) return;
        free_outs_at(host, hid, h->position);
        if (is_out(hid)) continue;
        const UnitId bid = touching_bug(host, *h);
        if (bid == kNoUnit) continue;
        logf(host, "C1M1C: Terran unit[ID=%u] touched by bug[ID=%u]", hid, bid);  // 0x57bed0
        if (hid == lead) {
            leader_touched(host, hid, humans);
            return;
        }
        soldier_touched(host, hid, *h);
    }
}

// Ein Soldat am Symbol eines Ausgeschiedenen befreit ihn (Symbol weg, +0x160 = 1).
void C1m1cScript::free_outs_at(ScriptHost& host, UnitId soldier, vec3 position) {
    const C1m1cValues& v = c1m1c_values();
    for (int k = 0; k < out_count_; ++k) {
        C1m1cOut& o = outs_[static_cast<size_t>(k)];
        if (length(o.pos - position) < v.marker_radius && o.unit != soldier) {
            if (o.icon) signal(host, kSignalC1m1cIcon, {.a = v.marker_icon, .unit = o.unit, .pos = o.pos});
            o.icon = false;
            o.pos = {};
            o.rescued = true;
        }
    }
}

// The first active bug in list order within the touch radius of the soldier, kNoUnit without one.
UnitId C1m1cScript::touching_bug(ScriptHost& host, const Unit& soldier) const {
    const C1m1cValues& v = c1m1c_values();
    std::vector<UnitId> bugs;
    host.units().for_each([&](const Unit& u) {
        if (u.side == Side::Computer && bug_active(u) && in_range(static_cast<int>(u.type), v.bug_first, v.bug_last))
            bugs.push_back(u.id);
    });
    for (const UnitId bid : bugs) {
        const Unit* b = host.units().find(bid);
        if (b && length(b->position - soldier.position) < v.touch_radius) return bid;
    }
    return kNoUnit;
}

// Spielfigur: SS7 (einmal), Zähler +0x148, beim zweiten Mal verloren; alle zurück an den Start.
void C1m1cScript::leader_touched(ScriptHost& host, UnitId lead, const std::vector<UnitId>& humans) {
    const C1m1cValues& v = c1m1c_values();
    if (!(bits_ & kC1m1cBitSs7)) {
        bits_ |= kC1m1cBitSs7;
        play(host, 7);
    }
    ++leader_touches_;
    bits_ |= kC1m1cBitLeaderTouched;
    if (leader_touches_ > 1) fail(host, v.line_failed_leader);
    if (out_count_ < static_cast<int>(outs_.size())) outs_[static_cast<size_t>(out_count_)].unit = lead;
    next_loser_ = 0;
    for (const UnitId id : humans) {
        Unit* u = host.units().find(id);
        if (!u) continue;
        const vec3 p = loser(next_loser_++);
        move(host, id, {p.x + v.start_offset_x, p.y, p.z}, {});  // 0x266
        u->flags &= ~static_cast<uint32_t>(game::units::UnitSelected);
    }
}

// Anderer Soldat: SS4, SS5 oder SS6 (Folge +0x140 mit rand), auf den nächsten Verliererplatz, Symbol.
void C1m1cScript::soldier_touched(ScriptHost& host, UnitId soldier, Unit& h) {
    const C1m1cValues& v = c1m1c_values();
    if (!(bits_ & kC1m1cBitDialogBusy)) play_out_dialogue(host);
    move(host, soldier, loser(next_loser_++), {});  // 0x266
    h.flags &= ~static_cast<uint32_t>(game::units::UnitSelected);
    const vec3 icon_pos{h.position.x, h.position.y, h.position.z + v.icon_height};
    if (out_count_ < static_cast<int>(outs_.size())) {
        C1m1cOut& o = outs_[static_cast<size_t>(out_count_)];
        o.icon = true;
        o.pos = h.position;
        o.unit = soldier;
        ++out_count_;
        signal(host, kSignalC1m1cIcon, {.a = v.marker_icon, .b = 1, .unit = soldier, .pos = icon_pos});
    }
}

// Next dialogue of the sequence SS4, SS5, SS6 (+0x140): one of the two others, chosen by rand.
void C1m1cScript::play_out_dialogue(ScriptHost& host) {
    const bool even = (host.rng().next() & 1) == 0;
    if (cycle_ == 4) {
        play(host, even ? 6 : 5);
        cycle_ = even ? 6 : 5;
    } else if (cycle_ == 5) {
        play(host, even ? 6 : 4);
        cycle_ = even ? 6 : 4;
    } else if (cycle_ == 6) {
        play(host, even ? 5 : 4);
        cycle_ = even ? 5 : 4;
    }
}

// Rückholzone öffnen (Nachricht 8 nach Abholen, Wanzenloch und Arbeitern bzw. 0x935): owner_flag28_bit7_4adea0(1)
// (HUD, Engine), rzone_foreach_others_4d4c70_4f0510 und global_5b861c_init_4f0570 (Wände der Zone, gehören der
// Rückholung), Symbol an der RZone (list_entry_add_flags_400_4f78f0), table_entry_flag4_set_4f2d00 (Activate),
// missioncont_unlock_rzone_4f3180 (Unlock), Zustand 4. Ohne Knoten RZone ruft das Original beides mit Eintrag 0.
void C1m1cScript::open_zone(ScriptHost& host) {
    signal(host, kSignalC1m1cZoneIcon, {.a = 1, .pos = rzone_});
    if (has_zone_) {
        (void)retrieval_zone(host.events(), RetrievalAction::Activate, kC1m1cNodeRZone, rzone_);
        (void)retrieval_zone(host.events(), RetrievalAction::Unlock, kC1m1cNodeRZone, rzone_);
    }
    state_ = 4;
}

// ret_boat_start_4eaef0: Sind alle Soldaten an Bord (unit_count_flag_filter_497ba0 zählt 0), SS11 (einmal, Zeit 0);
// nach 10 s die Sequenz des Rückholboots (table_instance_new_1f_51ba50 mit den Daten von "C1M1C_ret.SSE"), Zustand 5,
// Kartenobjekt "retBoat" verbergen.
void C1m1cScript::ret_boat(ScriptHost& host) {
    const C1m1cValues& v = c1m1c_values();
    if (bits_ & kC1m1cBitLeaderTouched) return;
    int left = 0;
    host.units().for_each([&](const Unit& u) {
        if (u.side == Side::Human && u.platoon_slot >= 0 && u.alive() && !is_out(u.id) && !retrieved(u.id)) ++left;
    });
    if (left != 0) return;
    if (!(bits_ & kC1m1cBitSs11)) {
        timer_ = 0.0f;
        bits_ |= kC1m1cBitSs11;
        play(host, 11);
    }
    if (timer_ > v.retboat_seconds && state_ != 5) {
        // Die Datei führt die Kamera (Komponente "CAM", Befehl 1 1), darum kSequenceCamera (Entscheidung 13.28).
        (void)start_sequence(host.events(), kC1m1cSequenceRetBoat, kC1m1cRetSse, game::kSequenceCamera);
        sequence_started_ = true;
        state_ = 5;
        timer_ = 0.0f;
        hide_ret_boat(host);
    }
}

// tree_find_by_key_field_ec_54a410(Objektbaum 0x5b7f14, "retBoat"): erstes Kartenobjekt, dessen Instanzname (+0x08,
// strncmp über 0x14 Zeichen, mit Groß-/Kleinschreibung, tree_find_by_key_54a3b0) "retBoat" ist; +0x20 |= 4. Der Baum
// wird in seiner Reihenfolge durchsucht, hier die Instanzen in Dateireihenfolge (vermutet gleich, die Karte c1m1c hat
// genau eines, Datentest). Ohne Welt (Tests) bleibt es beim Vermerk im Debug-Zustand.
void C1m1cScript::hide_ret_boat(ScriptHost& host) {
    ret_boat_hidden_ = 0;
    world::World* w = host.world();
    if (!w || !w->loaded()) return;
    const world::MapFile& map = w->map();
    for (size_t i = 0; i < map.instances.size(); ++i) {
        if (std::string_view(map.instances[i].name).substr(0, 0x14) != kC1m1cRetBoat) continue;
        w->set_instance_flags(static_cast<uint32_t>(i), world::kInstanceHidden, 0);
        ret_boat_hidden_ = 1;
        return;
    }
}

// deploy_units_from_slots_4eafd0 (Resurrect): Bits 0x300000 löschen, Ausgeschiedene außer Toten zurück ins Spiel,
// alle Soldaten an den Start (0x24b mit Blick (1, 0, 0)), Symbole löschen.
void C1m1cScript::resurrect(ScriptHost& host) {
    const C1m1cValues& v = c1m1c_values();
    bits_ &= ~static_cast<uint32_t>(kC1m1cBitLeaderTouched | kC1m1cBitLeaderAtStart);
    next_loser_ = 0;
    for (C1m1cOut& o : outs_)
        if (!o.dead) o.unit = kNoUnit;
    std::vector<UnitId> humans;
    host.units().for_each([&](const Unit& u) {
        if (u.side == Side::Human) humans.push_back(u.id);
    });
    for (const UnitId id : humans) {
        const vec3 p = loser(next_loser_++);
        move(host, id, {p.x + v.start_offset_x, p.y, p.z}, v.start_facing);
    }
    for (int k = 0; k < out_count_; ++k) {
        C1m1cOut& o = outs_[static_cast<size_t>(k)];
        if (o.icon) signal(host, kSignalC1m1cIcon, {.a = v.marker_icon, .unit = o.unit, .pos = o.pos});
        o.icon = false;
        o.pos = {};
        o.rescued = false;
    }
    out_count_ = 0;
}

// set_string_copy_4f25b0(locale_get_string(line)) als Ergebnistext, 0x924 mit 2.
void C1m1cScript::fail(ScriptHost& host, int line) {
    host.set_result_text(line);
    host.finish(MissionOutcome::Lost, "Mission failed");
}

// set_flag1000_4ea8e0: Sprechkopf (0x1713), Bit 0x1000 setzen, 0x2000 löschen.
void C1m1cScript::play(ScriptHost& host, int number) {
    if (const C1m1cDialogue* d = c1m1c_dialogue(number)) host.play_dialogue(number, dialogue_name(number), d->def);
    bits_ = (bits_ & ~static_cast<uint32_t>(kC1m1cBitDialogEnded)) | kC1m1cBitDialogBusy;
}

void C1m1cScript::move(ScriptHost& host, UnitId unit, vec3 point, vec3 facing) {
    Command c;
    c.kind = CommandKind::Move;
    c.units = {unit};
    c.point = point;
    c.facing = facing;
    c.from_player = false;
    apply_command(host.units(), c, serial_, &host.events());
}

// ABWEICHUNG: Mehr als 18 Plätze liest das Original hinter der Liste (+0x11c ...); hier bleibt es beim letzten Platz.
vec3 C1m1cScript::loser(int index) const {
    if (index < 0) index = 0;
    if (index >= static_cast<int>(losers_.size())) index = static_cast<int>(losers_.size()) - 1;
    return losers_[static_cast<size_t>(index)];
}

bool C1m1cScript::is_out(UnitId unit) const {
    if (unit == kNoUnit) return false;
    for (const C1m1cOut& o : outs_)
        if (o.unit == unit) return true;
    return false;
}

bool C1m1cScript::bug_active(const Unit& u) const {
    return u.alive() && !captured(u.id);
}

int C1m1cScript::slot_state(UnitId unit) const {
    for (const C1m1cOut& o : outs_)
        if (unit != kNoUnit && o.unit == unit) return o.rescued ? 4 : 2;
    return 1;
}

// HUD 0x71d (Spielfigur). Vermutet wie in C1M1A: der Leutnant, sonst der erste Soldat des Strike-Teams.
UnitId C1m1cScript::leader(ScriptHost& host) {
    UnitId lead = kNoUnit, first = kNoUnit;
    host.units().for_each([&](const Unit& u) {
        if (u.side != Side::Human || u.kind == UnitKind::Object) return;
        if (lead == kNoUnit && u.has(game::units::UnitLeader)) lead = u.id;
        if (first == kNoUnit && u.has(game::units::UnitStrikeTeam)) first = u.id;
    });
    return lead != kNoUnit ? lead : first;
}

std::string C1m1cScript::debug_state() const {
    char buf[768];
    int out = 0;
    for (const C1m1cOut& o : outs_) out += o.unit != kNoUnit ? 1 : 0;
    const char* boat = ret_boat_hidden_ < 0 ? "-" : ret_boat_hidden_ > 0 ? "verborgen" : "nicht gefunden";
    std::snprintf(buf, sizeof buf,
                  "c1m1c_zustand: %d\nc1m1c_bits: 0x%08x\nc1m1c_zeit: %.2f\nc1m1c_dialogzeit: %.2f\n"
                  "c1m1c_draußen: %d\nc1m1c_symbole: %d\nc1m1c_nächster_platz: %d\nc1m1c_spielfigur_berührt: %d\n"
                  "c1m1c_an_bord: %zu\nc1m1c_gefangen: %zu\nc1m1c_zone: %s\nc1m1c_zonenzustand: %d\n"
                  "c1m1c_sequenz: %s\nc1m1c_retboat: %s\nc1m1c_folge: %d\nc1m1c_reid: %u",
                  state_, bits_, timer_, dialog_timer_, out, out_count_, next_loser_, leader_touches_,
                  retrieved_.size(), captured_.size(), has_zone_ ? "RZone" : "-", zone_state_,
                  sequence_ended_     ? "beendet"
                  : sequence_started_ ? "läuft"
                                      : "-",
                  boat, cycle_, reid_);
    return buf;
}

std::unique_ptr<MissionScript> make_c1m1c() {
    return std::make_unique<C1m1cScript>();
}

}  // namespace restta::mission::scripts

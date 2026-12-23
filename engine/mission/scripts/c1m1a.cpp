// Missionsskript C1M1A (Paket w6-missionsskript). Ablauf und Belege im Kopf von c1m1a.h; Zielkette in
// docs/engine.md (Vorbereitung Welle 6) und docs/engine/architektur.md 16.
//
// Abbildung der Nachrichten des Originals (c1m1a_message_4e6b20) auf die Engine:
//   1 Create                      -> create()
//   2 Destroy                     -> destroy()
//   8 je Bild (Zeitgeber)         -> tick(): erst alle neuen Ereignisse, dann on_frame()
//   0x913 Knoten betreten         -> ScriptSignal "node:<Notiz>" (MissionController, mission/script.h)
//   0x915 Landung                 -> direkt aus begin_mission (das Original schickt sie sich selbst, synchron)
//   0x91a Terraner tot            -> UnitKilled einer Einheit der Partei Human (nur Logzeile)
//   0x91c Bug tot (a5 = Typ)      -> UnitKilled einer anderen Einheit, Typ in GameEvent::a
//   0x927 Terraner wach           -> UnitAwake (nur Logzeile)
//   0x931 Kamerafahrt zu Ende     -> ScriptSignal "camera"
//   0x93a Stop gedrückt           -> OrderIssued mit OrderKind::Stop (einmal je Befehl), dazu UnitStopped
//   0x1717 Sprechkopf zu Ende     -> DialogueFinished (a = SS-Nummer)
// ABWEICHUNG: Die Logzeilen "C1M1A: End dialog C1M1A_Dialogue_SSn (...)" für SS3 bis SS13 (0x57ac58 bis 0x57aa2c)
// tragen im Original in der Klammer einen Auszug des gesprochenen Dialogs. Der kommt nicht ins öffentliche Repo
// (Entscheidung 13.15, vom Orchestrator gesetzt); die Zeile ist bis zur Klammer gleich, die Klammer enthält "...".
// Ohne Gegenstück und darum nicht nachgebildet: 0x939 "Resurrect." (Testnachricht, reset_field74_after_4e8920_4e8d50),
// 0xc13 "Scripted Sequence Dying" und 0x1413 "Sound finished" (nur Logzeilen; SoundFinished der Engine kommt für jeden
// Ton, das Original bekommt vermutet nur die eigenen).
// The events of fn_4e7bd0 (trigger) are in c1m1a_trigger.cpp.
#include "mission/scripts/c1m1a.h"

#include "core/files.h"
#include "game/airstrike.h"
#include "mission/scripts/script_support.h"

#include <array>
#include <cmath>
#include <cstdio>

namespace restta::mission::scripts {

namespace {

using game::units::Behaviour;
using game::units::OrderKind;

std::string dialogue_name(int number) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "C1M1A_Dialogue_SS%d", number);
    return buf;
}

// Erste Zeile von locale_get_string_offset(0x261, n) (game_data::LocaleTable: Zeile a + 1 + b).
constexpr int kObjectiveBase = 0x261;
constexpr int objective_line(int n) {
    return kObjectiveBase + 1 + n;
}

vec3 rotate(vec4 q, vec3 v) {
    // v' = v + 2w (u x v) + 2 u x (u x v), u = (x, y, z)
    const vec3 u{q.x, q.y, q.z};
    const vec3 t = 2.0f * cross(u, v);
    return v + q.w * t + cross(u, t);
}

// Node with a stop exam (0x913 for SS4, SS5, SS7): the mode passed before (bits +0x04, 0 = none), the two objectives
// it counts in, the event it triggers and the dialogue bit that must be set.
struct StopNode {
    std::string_view note;
    uint32_t mode2;
    int objective, retry_objective;
    uint32_t issued;
    uint32_t needed;
};
constexpr std::array<StopNode, 3> kStopNodes{{
    {"SS4", 0, 2, 12, kBitStopIssuedSs4, kBitSs2},               // 0x56dd68
    {"SS5", kBit2Stealth, 4, 13, kBitStopIssuedSs5, kBitSs4},    // 0x56fc4c
    {"SS7", kBit2Aggressive, 6, 14, kBitStopIssuedSs7, kBitSs5}  // 0x56dd50
}};

bool stop_node_ready(const StopNode& s, uint32_t bits, uint32_t bits2, int objective) {
    const bool mode_passed = s.mode2 == 0 || (bits2 & s.mode2);
    const bool in_objective = objective == s.objective || objective == s.retry_objective;
    return mode_passed && in_objective && !(bits & kBitDialogBusy) && !(bits & s.issued) && (bits & s.needed);
}

// Log line "End dialog" per SS number (0x57acb4 to 0x57aa00); empty for numbers without one.
// ABWEICHUNG: Auszug in der Klammer gekürzt (13.15) für SS3 bis SS13.
std::string_view end_dialogue_line(int number) {
    static constexpr std::array<std::string_view, 15> kLines{
        "",
        "C1M1A: End dialog C1M1A_Dialogue_SS1 ()",     // 0x57acb4
        "C1M1A: End dialog C1M1A_Dialogue_SS2 ()",     // 0x57ac88
        "C1M1A: End dialog C1M1A_Dialogue_SS3 (...)",  // 0x57ac58
        "C1M1A: End dialog C1M1A_Dialogue_SS4 (...)",  // 0x57ac20
        "C1M1A: End dialog C1M1A_Dialogue_SS5 (...)",  // 0x57abec
        "",
        "C1M1A: End dialog C1M1A_Dialogue_SS7 (...)",   // 0x57abb4
        "C1M1A: End dialog C1M1A_Dialogue_SS8 (...)",   // 0x57ab68
        "C1M1A: End dialog C1M1A_Dialogue_SS9 (...)",   // 0x57ab38
        "C1M1A: End dialog C1M1A_Dialogue_SS10 (...)",  // 0x57ab04
        "C1M1A: End dialog C1M1A_Dialogue_SS11 (...)",  // 0x57aac4
        "C1M1A: End dialog C1M1A_Dialogue_SS12 (...)",  // 0x57aa7c
        "C1M1A: End dialog C1M1A_Dialogue_SS13 (...)",  // 0x57aa2c
        "C1M1A: End dialog C1M1A_Dialogue_SS14 ()",     // 0x57aa00
    };
    if (number < 0 || number >= static_cast<int>(kLines.size())) return {};
    return kLines[static_cast<size_t>(number)];
}

// Bits of a mode exam (states 4, 6, 8 of 0x4e7680): dialogue on passing, bit in +0x04, mode reached, mode number,
// popup bits (busy, next event, done; state 8 does not use them).
struct ModeExam {
    uint32_t pass, pass2, goal;
    int mode;
    uint32_t busy, next, done;
};
ModeExam mode_exam(int state) {
    if (state == 4)
        return {kBitSs9, kBit2Stealth, kBitStealth, 0, kBitExamTimer | kBitPopup1Active, kBitPopup1, kBitPopup1Active};
    if (state == 6)
        return {kBitSs10,   kBit2Aggressive, kBitAggressive, 2, kBitExamTimer | kBitPopup2Done,
                kBitPopup2, kBitPopup2Done};
    return {kBitSs9, kBit2Berserk, kBitBerserk, 3, kBitExamTimer | kBitPopup2Done, kBitPopup2, kBitPopup2Done};
}

// list_foreach_others_48d950 mit link_dir_cb_4e8850: alle Kanten des Knotens mit der Notiz sperren bzw. öffnen
// (link_set_dir_488240: 0 sperrt, 1 öffnet).
// foreach_others_cb4e8850_4e8870: ORIGINAL: mit 0 ohne Wirkung (Rückgabe vor dem Aufruf), Mauern werden also weder in
// begin_mission noch beim Neustart geschlossen (Test "mission: C1M1A Mauern ...").
void walls(ScriptHost& host, std::string_view note, int arg) {
    if (arg == 0) return;
    set_node_links(host, note, Links::Open);
}

// 0x915 mit dem Punkt des Knotens SS1 (aus c1m1a_begin_mission_4e7ab0, ohne Richtung): Logzeilen, dann
// dispatch_133_497b60("launch_v", Punkt, (1, 0, 0)) an UNIMAN und owner_flag28_set_send_733_4ae210 ans HUD.
void dropship_landed(ScriptHost& host, vec3 position) {
    host.log("C1M1A: Dropship landed");  // 0x57ae20
    logf(host, "C1M1A: Landing position  (%f,%f,%f)", static_cast<double>(position.x), static_cast<double>(position.y),
         static_cast<double>(position.z));  // 0x57adf8
    signal(host, kSignalLaunch, {.pos = position});
}

}  // namespace

int original_mode(Behaviour b) {
    switch (b) {
        case Behaviour::Stealth:
            return 0;
        case Behaviour::Normal:
            return 1;
        case Behaviour::Aggressive:
            return 2;
        case Behaviour::Berserk:
            return 3;
    }
    return 1;
}

vec3 camera_key_target(const C1m1aCameraKey& key, float distance) {
    const vec4 q = normalize(key.rotation);  // vec4_normalize_53cd80 in Create
    const vec3 forward = rotate(q, vec3{0.0f, 0.0f, -1.0f});
    return key.eye + forward * distance;
}

// Lebenslauf

// Create (Nachricht 1, Logzeile 0x57aef8): Datenblock nullen, RZone merken, +0x50 = 0xb, Musik des Levels, Einheiten
// im Spiel anlegen (Käfig, Arbeiter-Bug), Sonderfiguren und Klappziele, Ereignissymbol. Das Laden der Tongruppe
// 0x4000000 (sound_table_597c80_by_mask_4f4550) und die HUD-Schalter (owner_flag80000_set_4ae340 mit 1,
// owner_flag28_bit7/bit8 und 0x737 bis 0x739 mit 0) gehören der Engine (Ton des Einsatzes, HUD) und fehlen hier.
void C1m1aScript::create(ScriptHost& host) {
    host.log("C1M1A: Create");  // 0x57aef8
    *this = C1m1aScript{};      // rep stosd über 0x90 Byte
    cursor_ = host.events().next_seq();
    cursor_set_ = true;
    created_ = true;
    if (const auto rz = host.node_position("RZone")) rzone_ = *rz;  // foreach_result_488110, 0x56ddcc
    game::push_air_support(host.events(), false);                   // dispatch_738_then_723_4ae120(0)
    old_objective_ = 11;
    host.log("C1M1A: Play battle music");  // 0x57aedc
    host.play_music(c1m1a_values().battle_music);
    // c1m1a_create_in_game_units_4e8190
    host.log("C1M1A: Create in game units");  // 0x57b214
    {
        // c1m1a_create_bugcage_4e84e0: dynamisches Objekt, Spur "open" auf Bild 0 (geschlossen).
        SpawnRequest req;
        req.model = std::string(kC1m1aCagePath);
        req.side = Side::Computer;
        req.position = c1m1a_values().cage_position;
        req.flags = game::units::UnitNoSelect;
        cage_ = host.spawn(req);
    }
    respawn_worker_bug(host);
    find_special_units(host);
    // c1m1a_init_event_icons_4e82f0
    host.log("C1M1A: Initialise Event icons");  // 0x57b2e0
    if (const auto ss1 = host.node_position("SS1")) signal(host, kSignalEventIcon, {.pos = *ss1});
    host.status().objective = objective_;
}

void C1m1aScript::destroy(ScriptHost& host) {
    host.log("C1M1A: Destroy");  // 0x57af08 (Nachricht 2; Ton und Symbole räumt die Engine)
}

void C1m1aScript::tick(ScriptHost& host, double seconds) {
    if (!created_) return;
    if (!cursor_set_) {
        cursor_ = host.events().next_seq();
        cursor_set_ = true;
    }
    host.events().read(cursor_, [&](const GameEvent& e) { on_event(host, e); });
    on_frame(host, seconds);
    host.status().objective = objective_;
}

// Nachrichten

void C1m1aScript::on_event(ScriptHost& host, const GameEvent& e) {
    switch (e.kind) {
        case EventKind::ScriptSignal:
            if (e.text.size() > kSignalNodePrefix.size() &&
                e.text.compare(0, kSignalNodePrefix.size(), kSignalNodePrefix) == 0)
                on_node(host, e.unit, std::string_view(e.text).substr(kSignalNodePrefix.size()));
            else if (e.text == kSignalCamera)
                on_camera_end(host);
            break;
        case EventKind::DialogueFinished:
            on_dialogue_finished(host, e);
            break;
        case EventKind::UnitKilled:
            on_unit_killed(host, e);
            break;
        case EventKind::UnitAwake:
            logf(host, "C1M1A: Terran awake UnitID=%u", e.unit);
            break;  // 0x57adb0 (0x927)
        case EventKind::OrderIssued:
            on_order_issued(host, e);
            break;
        case EventKind::UnitStopped:
            if (e.unit == player_) stop_event_ = true;
            break;
        case EventKind::CameraRotated:
            // obj_value64_if_flags_481240 meldet den Rechtsklick nur, solange "Look" die Prüfung eingeschaltet hat.
            if (bits_ & kBitMouseLook) {
                rmb_pending_ = true;
                rmb_hold_ = e.value;
            }
            break;
        default:
            break;
    }
}

// 0x91a (a terran unit) and 0x91c (a bug of the type in GameEvent::a).
void C1m1aScript::on_unit_killed(ScriptHost& host, const GameEvent& e) {
    const Unit* u = host.units().find(e.unit);
    if (u && u->side == Side::Human) {
        logf(host, "C1M1A: Terran unit killed UnitID=%u", e.unit);  // 0x57ae38 (0x91a)
        return;
    }
    // 0x91c: Typ 0x1b und Zustand 8 (sonst ohne Wirkung und ohne Logzeile).
    if (e.a != c1m1a_values().worker_bug_type || objective_ != 8) return;
    logf(host, "C1M1A: Worker bug killed ID=%u", e.unit);  // 0x57ae60
    if (!(bits_ & kBitSs14) && (bits_ & kBitSs7)) trigger(host, kBitSs14);
    next_objective(host);
    show_objective(host, objective_);
}

// Move and stop buttons of the HUD (once per order).
void C1m1aScript::on_order_issued(ScriptHost& host, const GameEvent& e) {
    const Unit* u = host.units().find(e.unit);
    if (!u || u->side != Side::Human) return;
    const auto serial = static_cast<uint32_t>(e.b);
    if (e.a == static_cast<int32_t>(OrderKind::Move) && serial != last_move_serial_) {
        // c1m1a_log_move_pressed_4e8380 (HUD-Rückruf 0x305c, nur Logzeile); vermutet: jeder Bewegungsbefehl.
        last_move_serial_ = serial;
        host.log("C1M1A: Move pressed");  // 0x57b300
    } else if (e.a == static_cast<int32_t>(OrderKind::Stop) && serial != last_stop_serial_) {
        // c1m1a_dispatch_93a_4e8360 (HUD-Rückruf 0x3058) -> 0x93a an die Mission.
        last_stop_serial_ = serial;
        host.log("C1M1A: Stop pressed");  // 0x57ad98
        if (bits_ & kBitStopCheck) bits_ |= kBitStopped;
    }
}

// 0x913: Die Spielfigur betritt die Region eines Knotens mit Notiz (Vergleich _strcmpi). Das Original prüft zusätzlich
// Flag 0x10000 der Einheit (Bedeutung offen) und Bit 0x10000 nur über die Kennung +0x68.
void C1m1aScript::on_node(ScriptHost& host, UnitId unit, std::string_view note) {
    if (unit == kNoUnit || unit != player_) return;
    if (files::iequals(note, "SS2")) {  // 0x56ddb8
        if (objective_ == 2 && !(bits_ & kBitSs2) && (bits_ & kBitSs1)) trigger(host, kBitSs2);
        return;
    }
    for (const StopNode& s : kStopNodes) {
        if (!files::iequals(note, s.note)) continue;
        if (stop_node_ready(s, bits_, bits2_, objective_)) {
            trigger(host, s.issued);
            next_objective(host);
        }
        return;
    }
    if (files::iequals(note, "SS8")) {  // 0x56fc48
        if ((bits2_ & kBit2Berserk) && objective_ == 9) bits2_ |= kBit2Ss8;
        return;
    }
    on_look_node(host, note);
}

// Nodes "NoLook" and "Look" in objective 2: mouse look check off and on.
void C1m1aScript::on_look_node(ScriptHost& host, std::string_view note) {
    if (objective_ != 2) return;
    if (files::iequals(note, "NoLook")) {                 // 0x57aed4
        host.log("C1M1A: Mouse look checking disabled");  // 0x57aeac
        bits_ &= ~static_cast<uint32_t>(kBitMouseLook);
        rmb_pending_ = false;
        show_objective(host, 1);
    } else if (files::iequals(note, "Look")) {           // 0x57aea4
        host.log("C1M1A: Mouse look checking enabled");  // 0x57ae80
        signal(host, kSignalMouseLook, {.a = 1});        // obj_flag8_set_481270(1)
        bits_ |= kBitMouseLook;
    }
}

// 0x1717: Logzeile 0x57ace0, dann nach dem STTH_DEF. Alle Wege setzen am Ende Bit 1 und +0x5c = 0.
void C1m1aScript::on_dialogue_finished(ScriptHost& host, const GameEvent& e) {
    const C1m1aDialogue* d = c1m1a_dialogue(e.a);
    if (!d) {
        for (const C1m1aDialogue& x : c1m1a_dialogues())
            if (e.text == dialogue_name(x.number)) d = &x;
    }
    logf(host, "C1M1A: TalkingHead dialogue finished (soundID=%d) (STTH_DEF=%08x).", e.b, d ? d->address : 0u);
    if (!d) return;
    const std::string_view line = end_dialogue_line(d->number);
    if (!line.empty()) host.log(line);
    after_dialogue(host, d->number);
    dialog_timer_ = 0.0f;
    bits_ |= kBitDialogEnded;
}

// What the end of each dialogue does after its log line.
void C1m1aScript::after_dialogue(ScriptHost& host, int number) {
    switch (number) {
        case 1:
            host.camera_release();  // camera_control_end_4f1bc0
            // Danach 0x11f mit der Spielfigur an UNIMAN (Bedeutung offen, vermutet Auswahl) und 0x629 an die Kamera.
            signal(host, kSignalCameraYaw, {.value = c1m1a_values().camera_yaw_after_ss1});
            next_objective(host);
            timer_ = 0.0f;
            break;
        case 2:
            show_objective(host, objective_);
            break;
        case 3:
            start_exam();
            break;
        case 4:
            open_wall_and_exam(host, kC1m1aWall4);
            break;
        case 5:
            open_wall_and_exam(host, kC1m1aWall5);
            break;
        case 7:
            // c1m1a_open_bug_cage_4e8610, foreach_others_cb4e8850_1_4e8820 (Kanten um SS8 öffnen), Wall7 öffnen
            host.log("C1M1A: Open Bug cage");  // 0x57b374
            signal(host, kSignalCageOpen, {.unit = cage_});
            set_node_links(host, "SS8", Links::Open);
            open_wall_and_exam(host, kC1m1aWall7);
            break;
        case 8:
            if (!(bits_ & kBitCompleted)) trigger(host, kBitCompleted);
            break;
        case 11:
        case 12:
            restart_objective(host);
            lower_red_popups(host);
            break;
        case 13:
            lower_red_popups(host);
            bits_ |= kBitFailMission;
            halt_mission(host);
            break;
        default:
            break;
    }
}

// Opens the wall, shows the objective and starts the exam time (end of SS4, SS5, SS7).
void C1m1aScript::open_wall_and_exam(ScriptHost& host, std::string_view wall) {
    walls(host, wall, 1);
    show_objective(host, objective_);
    start_exam();
}

void C1m1aScript::start_exam() {
    bits_ |= kBitExamTimer;
    stop_timer_ = 0.0f;
}

// End of SS11 to SS13: the red popup targets go down when they were up.
void C1m1aScript::lower_red_popups(ScriptHost& host) {
    if (!(bits_ & kBitPopup1Active)) return;
    signal(host, kSignalPopTarget23b, {.a = c1m1a_values().poptarget_red});
    bits_ &= ~static_cast<uint32_t>(kBitPopup1Active);
}

// 0x931 "C1M1A: Camera Control End (%d)" (0x57ad64) mit dem Feld +0x68 der Kamerasteuerung; bei 2 die zweite Fahrt.
void C1m1aScript::on_camera_end(ScriptHost& host) {
    logf(host, "C1M1A: Camera Control End (%d)", camera_tag_);
    if (camera_tag_ != 2) return;
    camera_tag_ = 3;
    const auto keys = c1m1a_camera_keys();
    host.camera_move(camera_key_target(keys[1], kC1m1aCameraTargetDistance), keys[1].eye,
                     camera_key_target(keys[2], kC1m1aCameraTargetDistance), keys[2].eye,
                     c1m1a_values().second_camera_seconds);
}

// Nachricht 8: Zeitzähler, Ende-Zeit des Dialogs, Zustandsmaschine, Abbruch nach SS13.
void C1m1aScript::on_frame(ScriptHost& host, double seconds) {
    timer_ = float32(seconds + timer_);
    if (bits_ & kBitDialogEnded) {
        const double t = seconds + dialog_timer_;
        dialog_timer_ = float32(t);
        if (t > c1m1a_values().dialog_clear_seconds) {
            host.log("C1M1A: Dialog timer cleared");  // 0x57af50
            bits_ &= ~static_cast<uint32_t>(kBitDialogBusy | kBitDialogEnded);
            dialog_timer_ = 0.0f;
        }
    }
    update(host, seconds);
    stop_event_ = false;
    if (bits_ & kBitFailMission) {
        bits_ &= ~static_cast<uint32_t>(kBitFailMission);
        host.finish(MissionOutcome::Lost, "Mission failed");  // 0x924 mit 2
    }
}

// Zustandsmaschine (0x4e7680)

void C1m1aScript::update(ScriptHost& host, double seconds) {
    const int state = objective_;
    switch (state) {
        case 0:
            begin_mission(host);
            return;
        case 1:
            if (bits_ & kBitSs1) return;
            if (timer_ > c1m1a_values().first_dialog_seconds) trigger(host, kBitSs1);
            return;
        case 2:
            if (bits_ & kBitMouseLook) get_rmb_event(host);
            return;
        case 3:
        case 5:
        case 7:
            update_stop_exam(host, seconds, state);
            return;
        case 4:
        case 6:
        case 8:
            update_mode_exam(host, seconds, state);
            return;
        case 9:
            if ((bits_ & kBitDialogBusy) || !(bits2_ & kBit2Ss8) || (bits_ & kBitSs8) || !(bits_ & kBitSs14)) return;
            trigger(host, kBitSs8);
            return;
        default:
            return;  // 10 angehalten, 11 bis 14 warten auf Dialog bzw. Knoten
    }
}

// States 3, 5, 7: the player must stop within the exam time.
void C1m1aScript::update_stop_exam(ScriptHost& host, double seconds, int state) {
    // ORIGINAL: Zustand 7 prüft Bit 0x10000000 nicht; die Prüfzeit läuft dort schon während des Dialogs SS3
    // und beginnt beim Wert, den Zustand 6 hinterlassen hat (Test "mission: C1M1A Zustand 7 ...").
    if ((bits_ & kBitStopCheck) && (state == 7 || (bits_ & kBitExamTimer))) {
        if (stop_timer_over(seconds, c1m1a_values().stop_seconds)) {
            stop_timer_ = 0.0f;
            player_failed(host);
        } else if (bits_ & kBitStopped) {
            player_stopped(host);
        }
    }
    if (!(bits_ & kBitStopCheck)) return;
    if (speed_below_limit(host) || stop_event_) bits_ |= kBitStopped;
}

// States 4, 6, 8: the player must reach a behaviour mode within the exam time, then the popup targets.
void C1m1aScript::update_mode_exam(ScriptHost& host, double seconds, int state) {
    const C1m1aValues& v = c1m1a_values();
    const ModeExam m = mode_exam(state);
    if (bits_ & kBitExamTimer) {
        if (stop_timer_over(seconds, v.mode_seconds)) {
            stop_timer_ = 0.0f;
            player_failed(host);
        } else if (bits_ & kBitStopped) {
            trigger(host, m.pass);
            bits2_ |= m.pass2;
        }
    }
    if (!(bits_ & m.goal) && mode_is(host, m.mode)) trigger(host, m.goal);
    if (state == 8) {
        if ((bits_ & kBitExamTimer) || !(bits_ & kBitBerserk)) return;
        if (!mode_is(host, 3)) player_failed(host);
        return;
    }
    if (!(bits_ & m.busy) && (bits_ & m.goal) && !mode_is(host, m.mode)) trigger(host, m.next);
    if (!(bits_ & m.done)) return;
    if (timer_ > v.popup_fail_seconds) player_failed(host);
}

// set_flag1_send_1713_4e8340: Sprechkopf mit dem STTH_DEF (Nachricht 0x1713), dann Bit 0.
void C1m1aScript::play(ScriptHost& host, int number) {
    if (const C1m1aDialogue* d = c1m1a_dialogue(number)) host.play_dialogue(number, dialogue_name(number), d->def);
    bits_ |= kBitDialogBusy;
}

// MissionStatus::objective vorher nachziehen, damit ObjectiveChanged (Steuerung) das neue Ziel trägt.
void C1m1aScript::show_objective(ScriptHost& host, int n) const {
    host.status().objective = objective_;
    host.show_objective(objective_line(n));
}

std::string C1m1aScript::objective_text(const ScriptHost& host, int n) {
    return host.locale_text(objective_line(n));
}

// Schritte

// c1m1a_begin_mission_4e7ab0
void C1m1aScript::begin_mission(ScriptHost& host) {
    host.log("C1M1A: Begin mission");                                             // 0x57af70
    if (const auto ss1 = host.node_position("SS1")) dropship_landed(host, *ss1);  // 0x915 an sich selbst
    // Spielfigur: Nachricht 0x71d an das HUD (0x5b7f08). Vermutet: der Leutnant bzw. die erste Einheit des
    // Strike-Teams; danach 0x423 mit 1 an sie (Bedeutung offen).
    player_ = kNoUnit;
    for (const uint32_t want :
         {static_cast<uint32_t>(game::units::UnitLeader), static_cast<uint32_t>(game::units::UnitStrikeTeam), 0u}) {
        host.units().for_each([&](const Unit& u) {
            if (player_ != kNoUnit || !u.alive() || u.side != Side::Human) return;
            if (u.kind == game::units::UnitKind::Object) return;
            if (want == 0 || u.has(want)) player_ = u.id;
        });
        if (player_ != kNoUnit) break;
    }
    // c1m1a_enable_major_reid_4e87f0: Flags +0x18 &= 0xef3fffff der Einheit +0x64. Vermutet: wecken und zeigen.
    host.log("C1M1A: Enable Major Reid");  // 0x57b410
    if (Unit* r = host.units().find(reid_))
        r->flags &= ~static_cast<uint32_t>(game::units::UnitAsleep | game::units::UnitHidden);
    set_node_links(host, "SS8", Links::Blocked);  // foreach_others_cb4e8850_0_4e88b0: Kanten um SS8 sperren
    walls(host, kC1m1aWall4, 0);
    walls(host, kC1m1aWall5, 0);
    walls(host, kC1m1aWall7, 0);
    // obj_5b7f08_set3058/305c: Stop- und Bewegungsknopf des HUD melden sich beim Skript (hier über OrderIssued).
    camera_tag_ = 2;  // Kamerasteuerung +0x68 = 2, +0 = 0xc0
    const auto keys = c1m1a_camera_keys();
    host.camera_move(camera_key_target(keys[0], kC1m1aCameraTargetDistance), keys[0].eye,
                     camera_key_target(keys[1], kC1m1aCameraTargetDistance), keys[1].eye,
                     c1m1a_values().first_camera_seconds);
    objective_ = 1;
    show_objective(host, 1);
}

// c1m1a_next_objective_4e8710
void C1m1aScript::next_objective(ScriptHost& host) {
    logf(host, "C1M1A: Curr objective %d (%s)", objective_, objective_text(host, objective_).c_str());  // 0x57b3f0
    switch (objective_) {
        case 1:
            objective_ = 2;
            break;
        case 2:
        case 12:
            objective_ = 3;
            break;
        case 3:
            objective_ = 4;
            break;
        case 4:
        case 13:
            objective_ = 5;
            break;
        case 5:
            objective_ = 6;
            break;
        case 6:
        case 14:
            objective_ = 7;
            break;
        case 7:
            objective_ = 8;
            break;
        case 8:
            objective_ = 9;
            break;
        default:
            break;
    }
    logf(host, "C1M1A: Next objective %d (%s)", objective_, objective_text(host, objective_).c_str());  // 0x57b3d0
}

// c1m1a_player_failed_objective_4e8680
void C1m1aScript::player_failed(ScriptHost& host) {
    logf(host, "C1M1A: Player failed in objective %d (%s)", objective_,
         objective_text(host, objective_).c_str());  // 0x57b3a4
    uint32_t mask = 0;
    switch (failed_count_) {
        case 0:
            mask = kBitSs11;
            break;
        case 1:
            mask = kBitSs12;
            break;
        case 2:
            mask = kBitSs13;
            break;
        default:
            break;
    }
    if (mask) trigger(host, mask);
    const int n = failed_count_++;
    if (n >= 2) {
        objective_ = 10;
        return;
    }
    old_objective_ = objective_;
    objective_ = 11;
}

// c1m1a_player_stopped_4e83f0
void C1m1aScript::player_stopped(ScriptHost& host) {
    host.log("C1M1A: Player stopped");  // 0x57b318
    timer_ = 0.0f;
    stop_timer_ = 0.0f;
    bits_ &= 0xaffeffffu;
    const int n = stop_count_++;
    uint32_t mask = 0;
    if (n == 0)
        mask = kBitSs4;
    else if (n == 1)
        mask = kBitSs5;
    else if (n == 2)
        mask = kBitSs7;
    else
        return;
    trigger(host, mask);
    next_objective(host);
}

// c1m1a_get_rmb_event_4e8480. ORIGINAL: Solange ein Dialog läuft, schreibt das Original die Logzeile in jedem Bild.
void C1m1aScript::get_rmb_event(ScriptHost& host) {
    if (!rmb_pending_) return;
    logf(host, "C1M1A: GetRMBEvent TRUE  (Hold=%f)", static_cast<double>(rmb_hold_));  // 0x57b330
    if (bits_ & kBitDialogBusy) return;
    trigger(host, kBitSs9);
    bits_ &= ~static_cast<uint32_t>(kBitMouseLook);
    rmb_pending_ = false;
    signal(host, kSignalMouseLook, {.a = 0});  // obj_flag8_set_481270(0)
}

// fn_4e8920: letztes Ziel +0x50 neu starten.
void C1m1aScript::restart_objective(ScriptHost& host) {
    logf(host, "C1M1A: Restart last objective %d (%s)", old_objective_,
         objective_text(host, old_objective_).c_str());  // 0x57b42c
    for (const C1m1aRestart& r : c1m1a_restarts()) {
        if (old_objective_ != r.first && old_objective_ != r.second) continue;
        // entity_position_dir_set_497c80: Spielfigur an Start und Richtung. Vermutet: der Weg wird verworfen.
        if (Unit* u = host.units().find(player_)) {
            u->place(r.position, std::atan2(r.facing.y, r.facing.x));
            u->velocity = {};
            u->order = game::units::UnitOrder{};
            u->state = game::units::UnitState::Idle;
        }
        signal(host, kSignalCameraYaw, {.value = r.camera_yaw});
        walls(host, r.wall, 0);
        bits_ &= r.keep_bits;
        if (r.objective == 14) {
            host.log("C1M1A: Close Bug cage");  // 0x57b454 (c1m1a_close_bug_cage_4e8a90)
            signal(host, kSignalCageClose, {.unit = cage_});
            respawn_worker_bug(host);
        }
        stop_count_ = r.stop_count;
        objective_ = r.objective;
        break;
    }
    show_objective(host, 1);
}

// c1m1a_halt_mission_4e8d70
void C1m1aScript::halt_mission(ScriptHost& host) {
    host.log("C1M1A: Halt mission");  // 0x57b488
    objective_ = 10;
    halted_objective_ = old_objective_;
}

// c1m1a_respawn_worker_bug_4e8c30: alten Bug löschen (send_114), neuen Typ 0x1b für "Computer" anlegen.
void C1m1aScript::respawn_worker_bug(ScriptHost& host) {
    host.log("C1M1A: Respawn Worker bug");  // 0x57b46c
    if (worker_ != kNoUnit && host.units().find(worker_)) {
        host.remove(worker_);
    }
    worker_ = kNoUnit;
    SpawnRequest req;
    req.type = static_cast<game::units::TypeId>(c1m1a_values().worker_bug_type);
    req.side = Side::Computer;
    req.position = c1m1a_values().worker_bug_position;
    worker_ = host.spawn(req);
}

// c1m1a_find_special_units_4e81b0: Rückruf c1m1a_special_unit_reid_4e82a0 für alle Einheiten (Label "Reid"), Zahl
// der Klappziele je Farbe (Nachricht 0x135 an UNIMAN), dann 0x241 mit 0 und 0x242 mit dem Kennwert an Rot und Blau.
void C1m1aScript::find_special_units(ScriptHost& host) {
    const C1m1aValues& v = c1m1a_values();
    host.log("C1M1A: Find Special Units");  // 0x57b2a0
    host.units().for_each([&](const Unit& u) {
        if (!files::iequals(u.label, kC1m1aReidLabel)) return;
        host.log("C1M1A: Special unit Reid");  // 0x57b2bc
        reid_ = u.id;
    });
    const auto count = [&](int type) {
        int n = 0;
        host.units().for_each([&](const Unit& u) { n += u.type == static_cast<game::units::TypeId>(type) ? 1 : 0; });
        return n;
    };
    popup_red_ = count(v.poptarget_red);
    popup_green_ = count(v.poptarget_green);
    popup_blue_ = count(v.poptarget_blue);
    logf(host, "C1M1A: No Red   popup targets %d", popup_red_);    // 0x57b27c
    logf(host, "C1M1A: No Green popup targets %d", popup_green_);  // 0x57b258
    logf(host, "C1M1A: No Blue  popup targets %d", popup_blue_);   // 0x57b234
    signal(host, kSignalPopTarget241, {.a = v.poptarget_red});
    signal(host, kSignalPopTarget241, {.a = v.poptarget_blue});
    signal(host, kSignalPopTarget242, {.a = v.poptarget_red, .value = v.poptarget_red_param});
    signal(host, kSignalPopTarget242, {.a = v.poptarget_blue, .value = v.poptarget_blue_param});
}

// c1m1a_timer_over (text_4e.cpp): Prüfzeit +0x44 weiterzählen, als float speichern, ungerundet vergleichen.
bool C1m1aScript::stop_timer_over(double seconds, double limit) {
    const double s = seconds + stop_timer_;
    stop_timer_ = float32(s);
    return s > limit;
}

// speed_sq_below_limit_4e83a0: Geschwindigkeit der Spielfigur im Quadrat unter 0,125; ohne Figur nein. Einheit m/s
// (Unit::velocity); ob das Original dieselbe Einheit rechnet, ist vermutet.
bool C1m1aScript::speed_below_limit(ScriptHost& host) const {
    const Unit* u = host.units().find(player_);
    if (!u) return false;
    const vec3 s = u->velocity;
    const float sq = s.x * s.x + s.y * s.y + s.z * s.z;
    return !(sq >= c1m1a_values().stop_speed_sq);  // NaN zählt als darunter (TEST AH,1 nach FCOMP)
}

// send_255_equals_4e88e0: Verhaltensmodus der Spielfigur gleich mode; ohne Figur nein.
bool C1m1aScript::mode_is(ScriptHost& host, int mode) const {
    const Unit* u = host.units().find(player_);
    return u && original_mode(u->behaviour) == mode;
}

std::string C1m1aScript::debug_state() const {
    char buf[512];
    std::snprintf(buf, sizeof buf,
                  "c1m1a_bits: 0x%08x\nc1m1a_bits2: 0x%x\nc1m1a_zeit: %.2f\nc1m1a_prüfzeit: %.2f\n"
                  "c1m1a_dialogzeit: %.2f\nc1m1a_anhalten: %d\nc1m1a_fehlversuche: %d\nc1m1a_altes_ziel: %d\n"
                  "c1m1a_spielfigur: %u\nc1m1a_reid: %u\nc1m1a_arbeiter: %u\nc1m1a_käfig: %u\n"
                  "c1m1a_klappziele: rot %d grün %d blau %d\nc1m1a_kamera: %d",
                  bits_, bits2_, timer_, stop_timer_, dialog_timer_, stop_count_, failed_count_, old_objective_,
                  player_, reid_, worker_, cage_, popup_red_, popup_green_, popup_blue_, camera_tag_);
    return buf;
}

std::unique_ptr<MissionScript> make_c1m1a() {
    return std::make_unique<C1m1aScript>();
}

}  // namespace restta::mission::scripts

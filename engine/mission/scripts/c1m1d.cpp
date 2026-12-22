// Missionsskript C1M1D (Paket w7-skripte-training, umgestellt in w8-training). Ablauf, Belege und Zielkette im Kopf
// von c1m1d.h.
//
// Logzeilen wörtlich wie das Original (bt_log ohne Zeilenumbruch).
// ABWEICHUNG: Die Logzeilen "C1M1D: End dialog C1M1D_Dialogue_SSn (...)" für SS2 bis SS17 (0x57c554 bis 0x57c148)
// tragen im Original in der Klammer einen Auszug des gesprochenen Dialogs. Der kommt nicht ins öffentliche Repo
// (Entscheidung 13.15); die Zeile ist bis zur Klammer gleich, die Klammer enthält "...". SS1 hat eine leere Klammer.
#include "mission/scripts/c1m1d.h"

#include "core/files.h"
#include "core/log.h"
#include "game/airstrike.h"
#include "mission/commands.h"
#include "mission/scripts/c1m1a.h"
#include "mission/scripts/scripts.h"

#include <cstdarg>
#include <cstdio>
#include <vector>

namespace restta::mission::scripts {

namespace {

using game::EventKind;
using game::GameEvent;
using game::units::kNoUnit;
using game::units::Side;
using game::units::Unit;
using game::units::UnitId;
using game::units::UnitKind;

void log_line(ScriptHost& host, const char* fmt, ...) RESTTA_PRINTF(2, 3);
void log_line(ScriptHost& host, const char* fmt, ...) {
    char buf[256];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    host.log(buf);
}

std::string dialogue_name(int number) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "C1M1D_Dialogue_SS%d", number);
    return buf;
}

// Dialog zum Ereignisbit von c1m1d_event_4ebe80 (Bit 0x4 = SS1 ... 0x40000 = SS17).
int dialogue_of_bit(uint32_t bit) {
    int n = 1;
    for (uint32_t b = kC1m1dBitSs1; b <= kC1m1dBitSs17; b <<= 1, ++n)
        if (b == bit) return n;
    return 0;
}

// Blickziel der festen Kamera: Augpunkt plus Blickrichtung (Quaternion dreht (0, 0, -1), Sichtraum wie
// world/camera.h) mal Abstand (Annahme wie C1M1A, kC1m1aCameraTargetDistance).
vec3 camera_target(vec3 eye, vec4 q) {
    q = normalize(q);  // vec4_normalize_53cd80 in Create
    const vec3 u{q.x, q.y, q.z};
    const vec3 v{0.0f, 0.0f, -1.0f};
    const vec3 t = 2.0f * cross(u, v);
    const vec3 forward = v + q.w * t + cross(u, t);
    return eye + forward * kC1m1aCameraTargetDistance;
}

// Einheit auf Platz slot des Strike-Teams (Zugplatz +0x1f4 + 4 * slot), kNoUnit ohne.
UnitId slot_unit(const ScriptHost& host, int slot) {
    UnitId id = kNoUnit;
    const_cast<ScriptHost&>(host).units().for_each([&](const Unit& u) {
        if (id == kNoUnit && u.side == Side::Human && strike_team_place(u) == slot) id = u.id;
    });
    return id;
}

}  // namespace

// ---------------------------------------------------------------- Lebenslauf

// Create (Nachricht 1, "C1M1D: Create" 0x57c6f4): Datenblock nullen (0x1d Dwords), RZone, Quaternion normieren,
// Musik, Sonderfigur Reid, Ereignissymbole.
void C1m1dScript::create(ScriptHost& host) {
    host.log("C1M1D: Create");  // 0x57c6f4
    *this = C1m1dScript{};
    cursor_ = host.events().next_seq();
    created_ = true;
    game::push_air_support(host.events(), false);                   // dispatch_738_then_723_4ae120(0)
    if (const auto rz = host.node_position("RZone")) rzone_ = *rz;  // 0x56ddcc
    host.log("C1M1D: Play battle music");                           // 0x57c6d8
    host.play_music(10);  // sound_stream_close_then_play_field_74_4f2330: Leveltabelle C1M1D +0x74 = 10
    host.log("C1M1D: Create in game units");  // 0x57c96c (log_create_units, sonst nichts)
    // c1m1d_find_special_units_4ec3b0 mit c1m1d_special_unit_reid_4ec3e0: Label "Reid" (Flag 0x10000), Flags
    // &= 0xef1fffff (0x800000 gewählt, vermutet; die übrigen Bits ohne Gegenstück).
    host.log("C1M1D: Find Special Units");  // 0x57c98c
    host.units().for_each([&](Unit& u) {
        if (u.side != Side::Human || !files::iequals(u.label, kC1m1aReidLabel)) return;
        host.log("C1M1D: Special unit Reid");  // 0x57c9a8
        reid_ = u.id;
        u.flags &= ~static_cast<uint32_t>(game::units::UnitSelected);
    });
    host.log("C1M1D: Initialise Event icons");  // 0x57c9c4 (+0x4c = -1)
    host.status().objective = state_;
}

void C1m1dScript::destroy(ScriptHost& host) {
    host.log("C1M1D: Destroy");  // 0x57c704
}

void C1m1dScript::tick(ScriptHost& host, double seconds) {
    if (!created_) return;
    host.events().read(cursor_, [&](const GameEvent& e) { on_event(host, e); });
    on_frame(host, seconds);
    host.status().objective = state_;
}

// ---------------------------------------------------------------- Nachrichten

void C1m1dScript::on_event(ScriptHost& host, const GameEvent& e) {
    switch (e.kind) {
        case EventKind::HudState:
            // +0x3060 des HUD (form_n bzw. "Group %d stored"); siehe Kopf von c1m1d.h zur Erwartung an das HUD.
            hud_bits_ |= static_cast<uint32_t>(e.a);
            break;
        case EventKind::DropshipLanded:
            // 0x915: nur die Logzeile; das Skript zählt keine Schiffe, darum nur die erste Landung (13.27 c).
            if (!landed_) {
                landed_ = true;
                host.log("C1M1D: Dropship landed");  // 0x57c6c0
            }
            break;
        case EventKind::SequenceEnded:
            // 0xc13: nur die Logzeile. ABWEICHUNG: Kennung und 0 statt der Zeiger auf Task und Daten der Sequenz.
            log_line(host, "C1M1D: Scripted Sequence Dying (pSSTask=%08x) (pSSDef=%08x)", static_cast<unsigned>(e.a),
                     0u);  // 0x57c604
            break;
        case EventKind::ScriptSignal:
            if (e.text == kSignalCamera) {
                log_line(host, "C1M1D: Camera Control End (%d)", 0);  // 0x57c664 (Feld +0x68 der Kamera, vermutet 0)
            } else if (e.text == kSignalC1m1dMessage && e.a == 0x939) {
                host.log("C1M1D: Resurrect.");  // 0x57c684
                resurrect(host);
            }
            break;
        case EventKind::DialogueFinished:
            on_dialogue_finished(host, e);
            break;
        case EventKind::UnitKilled: {
            const Unit* u = host.units().find(e.unit);
            if (u && u->side == Side::Human) log_line(host, "C1M1D: Terran unit killed UnitID=%u", e.unit);  // 0x57c698
            break;
        }
        case EventKind::UnitAwake:
            log_line(host, "C1M1D: Terran awake UnitID=%u", e.unit);
            break;  // 0x57c644
        default:
            break;
    }
}

// 0x1717: Logzeile 0x57c5c0, dann nach dem STTH_DEF (nur bei global_5b7e84 ungleich 0, vermutet "Einsatz läuft",
// hier immer). Anweisungen starten die Prüfzeit, Lob schaltet weiter, SS14 meldet den Sieg, SS17 die Niederlage.
void C1m1dScript::on_dialogue_finished(ScriptHost& host, const GameEvent& e) {
    const C1m1dDialogue* d = c1m1d_dialogue(e.a);
    if (!d) {
        for (const C1m1dDialogue& x : c1m1d_dialogues())
            if (e.text == dialogue_name(x.number)) d = &x;
    }
    log_line(host, "C1M1D: TalkingHead dialogue finished (soundID=%d) (STTH_DEF=%08x).", e.b, d ? d->address : 0u);
    if (!d) return;
    const auto end = [&] {
        dialog_timer_ = 0.0f;
        bits_ |= kC1m1dBitDialogEnded;
    };
    if (d->number == 1) {
        host.log("C1M1D: End dialog C1M1D_Dialogue_SS1 ()");  // 0x57c594
        host.camera_release();                                // camera_control_end_4f1bc0
        state_ = 2;
        timer_ = 0.0f;
        end();
        return;
    }
    // ABWEICHUNG: Auszug in der Klammer gekürzt (13.15), 0x57c554 bis 0x57c148.
    log_line(host, "C1M1D: End dialog C1M1D_Dialogue_SS%d (...)", d->number);
    switch (d->number) {
        case 2:
        case 4:
        case 6:
        case 7:
        case 9:
        case 11:
        case 12:
        case 13:
            exam_started();
            end();
            return;
        case 3:
        case 5:
        case 8:
        case 10:  // L_4eb6d9: advance_state_44_4ec9d0
            advance(host);
            timer_ = 0.0f;
            end();
            return;
        case 14:
            if (!(bits_ & kC1m1dBitCompleted)) trigger(host, kC1m1dBitCompleted);
            end();
            return;
        case 15:
        case 16:
            timer_ = 0.0f;
            end();
            return;
        case 17:
            bits_ |= kC1m1dBitFail;
            halt_mission(host);
            end();
            return;
        default:
            end();
            return;
    }
}

// Nachricht 8: Zeit +0x3c, Dialogzeit +0x54, Zustand, Abbruch nach SS17.
void C1m1dScript::on_frame(ScriptHost& host, double seconds) {
    const C1m1dValues& v = c1m1d_values();
    timer_ = static_cast<float>(seconds + static_cast<double>(timer_));
    if (bits_ & kC1m1dBitDialogEnded) {
        const double t = seconds + static_cast<double>(dialog_timer_);
        dialog_timer_ = static_cast<float>(t);
        if (t > static_cast<double>(v.dialog_clear_seconds)) {
            host.log("C1M1D: Dialog timer cleared");  // 0x57c714
            dialog_timer_ = 0.0f;
            bits_ &= ~static_cast<uint32_t>(kC1m1dBitDialogBusy | kC1m1dBitDialogEnded);
        }
    }
    update(host);
    if (bits_ & kC1m1dBitFail) {
        bits_ &= ~static_cast<uint32_t>(kC1m1dBitFail);
        host.finish(MissionOutcome::Lost, "Mission failed");  // 0x924 mit 2
    }
}

// ---------------------------------------------------------------- Zustände (0x4eb8a0)

void C1m1dScript::condition(bool ok) {
    if (ok)
        bits_ |= kC1m1dBitCondition;
    else
        bits_ &= ~static_cast<uint32_t>(kC1m1dBitCondition);
}

bool C1m1dScript::exam(ScriptHost& host, uint32_t instruction, uint32_t praise, float limit) {
    const C1m1dValues& v = c1m1d_values();
    if (!(bits_ & instruction) && timer_ > v.instruction_seconds) trigger(host, instruction);
    const uint32_t b = bits_;
    if (!(b & instruction)) return false;
    if (b & kC1m1dBitExam) {
        if (timer_ <= limit) {
            if (b & kC1m1dBitCondition) trigger(host, praise);
        } else {
            fail_step(host);
        }
    }
    return true;
}

void C1m1dScript::update(ScriptHost& host) {
    const C1m1dValues& v = c1m1d_values();
    switch (state_) {
        case 0:
            begin_mission(host);
            return;
        case 1:
            if (!(bits_ & kC1m1dBitSs1) && timer_ > v.first_dialog_seconds) trigger(host, kC1m1dBitSs1);
            return;
        case 2:  // Trupp 1 wählen
            if (!exam(host, kC1m1dBitSs2, kC1m1dBitSs3, v.exam_seconds)) return;
            condition(squad_selected(host, 1));
            return;
        case 3:  // Trupp 1 in Spearhead
            if (!exam(host, kC1m1dBitSs4, kC1m1dBitSs5, v.exam_seconds)) return;
            if (!squad_selected(host, 1)) {
                condition(false);
                take_hud();
                return;
            }
            if (hud(v.hud_spearhead)) condition(true);
            return;
        case 4:  // Trupp 2 wählen
            if (!exam(host, kC1m1dBitSs6, kC1m1dBitSs3, v.exam_seconds)) return;
            condition(squad_selected(host, 2));
            return;
        case 5:  // Trupp 2 in ArrowHead
            if (!exam(host, kC1m1dBitSs7, kC1m1dBitSs8, v.exam_seconds)) return;
            if (!squad_selected(host, 2)) {
                condition(false);
                take_hud();
                return;
            }
            if (hud(v.hud_arrowhead)) condition(true);
            return;
        case 6:
        case 7: {  // beide Trupps in ihrer Formation
            if (!(bits_ & kC1m1dBitSs9) && timer_ > v.instruction_seconds) trigger(host, kC1m1dBitSs9);
            const uint32_t b = bits_;
            if (!(b & kC1m1dBitSs9)) return;
            if (b & kC1m1dBitExam) {
                if (timer_ <= v.exam_seconds) {
                    if ((b & kC1m1dBitSquad1Set) && (b & kC1m1dBitSquad2Set) && !(b & kC1m1dBitSs10))
                        trigger(host, kC1m1dBitSs10);
                } else {
                    fail_step(host);
                }
            }
            if (!(bits_ & kC1m1dBitSquad1Set) && squad_selected(host, 1) && hud(v.hud_arrowhead)) {
                host.log("C1M1D: Squad1 set");  // 0x57c748
                bits_ |= kC1m1dBitSquad1Set;
            }
            if (!(bits_ & kC1m1dBitSquad2Set) && squad_selected(host, 2) && hud(v.hud_spearhead)) {
                host.log("C1M1D: Squad2 set");  // 0x57c734
                bits_ |= kC1m1dBitSquad2Set;
            }
            return;
        }
        case 8:  // Sprengtrupp ins Zielfeld (30 s)
            if (!exam(host, kC1m1dBitSs11, kC1m1dBitSs3, v.rect_exam_seconds)) return;
            condition(false);
            if (specials_in_rect(host)) condition(true);
            return;
        case 9:  // die drei wählen und als Trupp 7 speichern
            if (!exam(host, kC1m1dBitSs12, kC1m1dBitSs5, v.exam_seconds)) return;
            if (!specials_selected(host)) {
                condition(false);
                return;
            }
            if (hud(v.hud_group7)) condition(true);
            return;
        case 10:  // Trupp 7 in ExtendedLine
            if (!exam(host, kC1m1dBitSs13, kC1m1dBitSs14, v.exam_seconds)) return;
            if (!specials_selected(host)) {
                condition(false);
                return;
            }
            if (hud(v.hud_extended_line)) condition(true);
            return;
        default:
            return;  // 11 angehalten
    }
}

// ---------------------------------------------------------------- Ereignisse (0x4ebe80)

void C1m1dScript::trigger(ScriptHost& host, uint32_t ev) {
    if (ev == kC1m1dBitCompleted) {
        host.log("C1M1D: Mission completed");  // 0x57c7ac
        bits_ |= kC1m1dBitCompleted;
        host.finish(MissionOutcome::Won, "Mission completed");  // 0x924 mit 1
        state_ = 11;
        timer_ = 0.0f;
        return;
    }
    const int n = dialogue_of_bit(ev);
    if (n == 0) return;
    log_line(host, "C1M1D: Play SS%d dialogue", n);  // 0x57c950 bis 0x57c790
    // Anweisungen löschen die Bedingung und die HUD-Bits und zeigen den Zieltext der Übung; Lob löscht die Prüfzeit.
    // SS1 und die Fehlversuche SS15 bis SS17 setzen nur ihr Bit.
    switch (ev) {
        case kC1m1dBitSs2:
        case kC1m1dBitSs4:
        case kC1m1dBitSs6:
        case kC1m1dBitSs7:
        case kC1m1dBitSs9:
        case kC1m1dBitSs11:
        case kC1m1dBitSs12:
        case kC1m1dBitSs13:
            bits_ = (bits_ & ~static_cast<uint32_t>(kC1m1dBitCondition)) | ev;
            take_hud();
            play(host, n);
            show_objective(host, state_);
            break;
        case kC1m1dBitSs3:
        case kC1m1dBitSs5:
        case kC1m1dBitSs8:
        case kC1m1dBitSs10:
        case kC1m1dBitSs14:
            bits_ = (bits_ & ~static_cast<uint32_t>(kC1m1dBitExam)) | ev;
            play(host, n);
            break;
        default:  // SS1, SS15, SS16, SS17
            bits_ |= ev;
            play(host, n);
            break;
    }
    timer_ = 0.0f;
}

// set_flag1_send_1713_4e8340: Sprechkopf (0x1713 an 0x5b82c8), dann Bit 0.
void C1m1dScript::play(ScriptHost& host, int number) {
    if (const C1m1dDialogue* d = c1m1d_dialogue(number)) host.play_dialogue(number, dialogue_name(number), d->def);
    bits_ |= kC1m1dBitDialogBusy;
}

// send_72b_4add70(locale_get_string_offset(0x283, n), 1): Zeile 0x283 + 1 + n.
void C1m1dScript::show_objective(ScriptHost& host, int n) {
    host.status().objective = state_;
    host.show_objective(c1m1d_values().objective_base + 1 + n);
}

void C1m1dScript::exam_started() {
    timer_ = 0.0f;
    bits_ |= kC1m1dBitExam;
}

// ---------------------------------------------------------------- Schritte

// c1m1d_begin_mission_4ebe00: Trupps, Sonderfiguren, Reid, HUD (owner_flag28_set_send_733_4ae210, Engine),
// set_input_locked_52cfe0(1) (Engine), feste Kamera (camera_control_setup_4f18b0 von 0x57c0f8/0x57c108 nach demselben
// Halt in 1 s), Zustand 1, Zieltext 0x283 + 1 + 1.
void C1m1dScript::begin_mission(ScriptHost& host) {
    const C1m1dValues& v = c1m1d_values();
    host.log("C1M1D: Begin mission");  // 0x57c75c
    deploy_squads(host);
    collect_specials(host);
    host.log("C1M1D: Enable Major Reid");  // 0x57ca4c (c1m1d_enable_major_reid_4ecb20: Flags &= 0xef3fffff)
    // Gleiche Maske wie c1m1a_enable_major_reid_4e87f0; vermutet wecken und zeigen, 0x800000 gewählt.
    if (Unit* r = host.units().find(reid_))
        r->flags &=
            ~static_cast<uint32_t>(game::units::UnitAsleep | game::units::UnitHidden | game::units::UnitSelected);
    const vec3 target = camera_target(v.camera_eye, v.camera_rotation);
    host.camera_move(target, v.camera_eye, target, v.camera_eye, v.camera_seconds);
    state_ = 1;
    show_objective(host, 1);
}

// c1m1d_deploy_squads_4ec690: Plätze 0 bis 5 nach 0x57c0a8, 6 bis 11 nach 0x57c0b8; je Soldat Nachricht 0x24b
// (Ziel, Blick (0, -1, 0)), 0x423 mit 1 (Bedeutung offen) und Flag 0x800000 (gewählt). Nach dem ersten Soldaten
// eines Trupps y += Radius * 2.25, nach jedem x -= Radius * 1.75 (Radius +0x2c, vermutet Unit::radius).
void C1m1dScript::deploy_squads(ScriptHost& host) {
    const C1m1dValues& v = c1m1d_values();
    host.log("C1M1D: Deploy squad");  // 0x57ca34
    for (int squad = 0; squad < 2; ++squad) {
        vec3 p = squad == 0 ? v.squad1_start : v.squad2_start;
        for (int i = 0; i < v.squad_size; ++i) {
            const UnitId id = slot_unit(host, squad * v.squad_size + i);
            Unit* u = host.units().find(id);
            if (!u) continue;
            log_line(host,
                     squad == 0 ? "C1M1D: Deploying squad 1 trooper (%3u)" : "C1M1D: Deploying squad 2 trooper (%3u)",
                     id);  // 0x57ca0c, 0x57c9e4
            Command c;
            c.kind = CommandKind::Move;
            c.units = {id};
            c.point = p;
            c.facing = v.deploy_facing;
            c.from_player = false;
            apply_command(host.units(), c, serial_, &host.events());
            host.units().select(id);
            if (i == 0) p.y += u->radius * v.spacing_y;
            p.x -= u->radius * v.spacing_x;
        }
    }
    host.events().push(EventKind::SelectionChanged, kNoUnit, kNoUnit,
                       static_cast<int32_t>(host.units().selected().size()));
}

// collect_state_aa_ad_units_4ec460: Platz 6, dann je Waffenplatz 0 und 1 mit Typ 0xaa bis 0xad die Soldaten der Plätze
// 0 bis 5 und 6 bis 11 (Platz 6 kann so zweimal vorkommen).
// ABWEICHUNG: Das Original schreibt ohne Grenze ab +0x60 weiter; ab dem vierten Eintrag überschriebe es den Zähler der
// Fehlversuche +0x6c und +0x70. Hier höchstens drei Einträge (vermutet: mit den Zügen der Installation nie erreicht).
void C1m1dScript::collect_specials(ScriptHost& host) {
    const C1m1dValues& v = c1m1d_values();
    specials_ = {};
    size_t n = 0;
    const auto add = [&](UnitId id) {
        if (n < specials_.size()) specials_[n] = id;
        ++n;
    };
    if (const UnitId first = slot_unit(host, v.special_slot); first != kNoUnit) add(first);
    for (int slot = 0; slot < 2 * v.squad_size; ++slot) {
        const Unit* u = host.units().find(slot_unit(host, slot));
        if (!u) continue;
        for (int w = 0; w < 2; ++w) {
            const int t = static_cast<int>(u->weapons[static_cast<size_t>(w)].type);
            if (t >= v.missile_first && t <= v.missile_last) add(u->id);
        }
    }
}

// c1m1d_stage_advance_4ec8c0: HUD-Bits löschen, Fehlversuch nach dem Zähler (SS15, SS16, SS17); unter zwei
// Fehlversuchen die Übung wiederholen (Prüfzeit, Bedingung und Anweisungsbit löschen, Zustand 6/7 auch die Trupps).
void C1m1dScript::fail_step(ScriptHost& host) {
    take_hud();
    if (fail_count_ == 0)
        trigger(host, kC1m1dBitSs15);
    else if (fail_count_ == 1)
        trigger(host, kC1m1dBitSs16);
    else if (fail_count_ == 2)
        trigger(host, kC1m1dBitSs17);
    const int n = fail_count_++;
    if (n < 2) {
        uint32_t keep = ~static_cast<uint32_t>(kC1m1dBitExam | kC1m1dBitCondition);
        switch (state_) {
            case 2:
                keep &= ~static_cast<uint32_t>(kC1m1dBitSs2);
                break;
            case 3:
                keep &= ~static_cast<uint32_t>(kC1m1dBitSs4);
                break;
            case 4:
                keep &= ~static_cast<uint32_t>(kC1m1dBitSs6);
                break;
            case 5:
                keep &= ~static_cast<uint32_t>(kC1m1dBitSs7);
                break;
            case 6:
            case 7:
                keep &= ~static_cast<uint32_t>(kC1m1dBitSs9 | kC1m1dBitSquad1Set | kC1m1dBitSquad2Set);
                break;
            case 8:
                keep &= ~static_cast<uint32_t>(kC1m1dBitSs11);
                break;
            case 9:
                keep &= ~static_cast<uint32_t>(kC1m1dBitSs12);
                break;
            case 10:
                keep &= ~static_cast<uint32_t>(kC1m1dBitSs13);
                break;
            default:
                break;
        }
        bits_ &= keep;
    }
    timer_ = 0.0f;
}

// advance_state_44_4ec9d0: HUD-Bits löschen, Bedingung löschen, nächste Übung (6 und 7 nach 8).
void C1m1dScript::advance(ScriptHost& host) {
    (void)host;
    take_hud();
    bits_ &= ~static_cast<uint32_t>(kC1m1dBitCondition);
    switch (state_) {
        case 2:
            state_ = 3;
            break;
        case 3:
            state_ = 4;
            break;
        case 4:
            state_ = 5;
            break;
        case 5:
            state_ = 6;
            break;
        case 6:
        case 7:
            state_ = 8;
            break;
        case 8:
            state_ = 9;
            break;
        case 9:
            state_ = 10;
            break;
        default:
            break;
    }
}

// clear_state_bits_4ecb50 (Resurrect): Übung +0x48 wiederholen, Fehlversuche 0.
void C1m1dScript::resurrect(ScriptHost& host) {
    (void)host;
    state_ = halted_state_;
    fail_count_ = 0;
    uint32_t keep = ~static_cast<uint32_t>(kC1m1dBitExam | kC1m1dBitCondition);
    switch (state_) {
        case 2:
            keep &= ~static_cast<uint32_t>(kC1m1dBitSs2);
            break;
        case 3:
            keep &= ~static_cast<uint32_t>(kC1m1dBitSs4);
            break;
        case 4:
            keep &= ~static_cast<uint32_t>(kC1m1dBitSs6);
            break;
        case 5:
            keep &= ~static_cast<uint32_t>(kC1m1dBitSs7);
            break;
        case 6:
        case 7:
            keep &= ~static_cast<uint32_t>(kC1m1dBitSs9 | kC1m1dBitSquad1Set | kC1m1dBitSquad2Set);
            break;
        case 8:
            keep &= ~static_cast<uint32_t>(kC1m1dBitSs11);
            break;
        case 9:
            keep &= ~static_cast<uint32_t>(kC1m1dBitSs12);
            break;
        case 10:
            keep &= ~static_cast<uint32_t>(kC1m1dBitSs13);
            break;
        default:
            break;
    }
    bits_ &= keep;
}

// c1m1d_halt_mission_4ecbd0
void C1m1dScript::halt_mission(ScriptHost& host) {
    host.log("C1M1D: Halt mission");  // 0x57ca68
    halted_state_ = state_;
    state_ = 11;
}

// group_flag_800000_consistent_4ec850: alle Soldaten des Trupps gewählt, alle übrigen der 21 Plätze nicht. Ein Trupp
// ohne Soldaten gilt als gewählt (wie im Original).
bool C1m1dScript::squad_selected(const ScriptHost& host, int squad) const {
    const int size = c1m1d_values().squad_size;
    const int first = (squad - 1) * size;
    bool ok = true;
    const_cast<ScriptHost&>(host).units().for_each([&](const Unit& u) {
        if (u.side != Side::Human || strike_team_place(u) < 0 || strike_team_place(u) > 20) return;
        const bool in = strike_team_place(u) >= first && strike_team_place(u) < first + size;
        if (in != u.selected()) ok = false;
    });
    return ok;
}

// three_units_flag_800000_4ec550: die drei Sonderfiguren gewählt und genau drei Einheiten des Spielers gewählt (Flag
// 0x10000, ohne 0x1004000 und 0xc8; vermutet: Mensch, lebend, kein Objekt).
bool C1m1dScript::specials_selected(const ScriptHost& host) const {
    int found = 0;
    for (const UnitId id : specials_) {
        const Unit* u = const_cast<ScriptHost&>(host).units().find(id);
        if (!u) continue;
        if (!u->selected()) return false;
        ++found;
    }
    if (found != 3) return false;
    int selected = 0;
    const_cast<ScriptHost&>(host).units().for_each([&](const Unit& u) {
        if (u.side == Side::Human && u.alive() && u.kind != UnitKind::Object && u.selected()) ++selected;
    });
    return selected == 3;
}

// three_units_in_rect_4ec5f0: die drei Sonderfiguren mit x in [270, 310] und y in [180, 200] (Grenzen eingeschlossen).
bool C1m1dScript::specials_in_rect(const ScriptHost& host) const {
    const C1m1dValues& v = c1m1d_values();
    int found = 0;
    for (const UnitId id : specials_) {
        const Unit* u = const_cast<ScriptHost&>(host).units().find(id);
        if (!u) continue;
        const vec3 p = u->position;
        if (p.x < v.rect_min.x || p.x > v.rect_max.x || p.y < v.rect_min.y || p.y > v.rect_max.y) return false;
        ++found;
    }
    return found == 3;
}

std::string C1m1dScript::debug_state() const {
    char buf[512];
    std::snprintf(buf, sizeof buf,
                  "c1m1d_zustand: %d\nc1m1d_bits: 0x%08x\nc1m1d_hud_bits: 0x%x\nc1m1d_zeit: %.2f\n"
                  "c1m1d_dialogzeit: %.2f\nc1m1d_fehlversuche: %d\nc1m1d_reid: %u\nc1m1d_sonderfiguren: %u %u %u\n"
                  "c1m1d_gelandet: %s",
                  state_, bits_, hud_bits_, static_cast<double>(timer_), static_cast<double>(dialog_timer_),
                  fail_count_, reid_, specials_[0], specials_[1], specials_[2], landed_ ? "ja" : "nein");
    return buf;
}

std::unique_ptr<MissionScript> make_c1m1d() {
    return std::make_unique<C1m1dScript>();
}

}  // namespace restta::mission::scripts

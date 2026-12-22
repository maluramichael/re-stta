// Missionsskript C1M1B (Paket w7-skripte-training, umgestellt in w8-training). Ablauf, Belege und Zielkette im Kopf
// von c1m1b.h.
//
// Logzeilen wörtlich wie das Original (bt_log ohne Zeilenumbruch). Die Zeilen "C1M1B: End dialog
// C1M1B_Dialogue_SSn ()" tragen im Original eine leere Klammer, sie stehen hier vollständig.
#include "mission/scripts/c1m1b.h"

#include "core/files.h"
#include "core/log.h"
#include "game/airstrike.h"
#include "game/weapons.h"
#include "mission/scripts/c1m1a.h"
#include "mission/scripts/scripts.h"

#include <cmath>
#include <cstdarg>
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
    std::snprintf(buf, sizeof buf, "C1M1B_Dialogue_SS%d", number);
    return buf;
}

bool is_popup_type(int type) {
    const C1m1bValues& v = c1m1b_values();
    return type == v.popup_blue || type == v.popup_green || type == v.popup_red;
}

bool in_pair(const int (&pair)[2], int v) {
    return v == pair[0] || v == pair[1];
}

}  // namespace

// ---------------------------------------------------------------- Lebenslauf

// Create (Nachricht 1, "C1M1B: Create" 0x57b954): Datenblock nullen (0x89 Dwords), Knoten LZ und RZone, Zustand 0,
// Merker löschen, Symbole an den Klappzielen (0x4e99a0), Musik, Zahl der Klappziele über 0x135 an UNIMAN.
void C1m1bScript::create(ScriptHost& host) {
    host.log("C1M1B: Create");  // 0x57b954
    *this = C1m1bScript{};
    cursor_ = host.events().next_seq();
    created_ = true;
    game::push_air_support(host.events(), false);                     // dispatch_738_then_723_4ae120(0)
    if (const auto lz = host.node_position(kC1m1bNodeLz)) lz_ = *lz;  // foreach_result_488110, 0x5753e0
    if (const auto rz = host.node_position("RZone")) rzone_ = *rz;    // 0x56ddcc
    state_ = kC1m1bStateLaunch;
    // computer_types_2a_2c_collect_4e99a0: Symbol der Taktikkarte (Art 0xe) an jedem Klappziel der Partei Computer.
    // ABWEICHUNG: Das Original legt höchstens 20 Symbole ab (+0xdc, +0x12c) und prüft die Grenze nicht; hier eine
    // Liste.
    host.units().for_each([&](const Unit& u) {
        if (u.side != Side::Computer || !is_popup_type(u.type)) return;
        target_icons_.push_back(u.id);
        signal(host, kSignalC1m1bIcon, 0xe, 1, 0.0f, u.id, u.position);
    });
    host.log("C1M1B: Play music");  // 0x57b940
    host.play_music(10);            // sound_stream_close_then_play_field_74_4f2330: Leveltabelle C1M1B +0x74 = 10
    // Zahl der Klappziele: Nachricht 0x135 (Typ) an UNIMAN für 0x2a, 0x2b, 0x2c.
    const C1m1bValues& v = c1m1b_values();
    for (const int type : {v.popup_blue, v.popup_green, v.popup_red}) {
        host.units().for_each([&](const Unit& u) {
            if (u.type == static_cast<game::units::TypeId>(type)) ++targets_;
        });
    }
    log_line(host, "Number of popup targets to destroy = %d", targets_);  // 0x57b914
    host.status().objective = state_;
}

void C1m1bScript::destroy(ScriptHost& host) {
    host.log("C1M1B: Destroy");  // 0x57b904 (Ton, Zeitgeber und Symbole räumt die Engine)
}

void C1m1bScript::tick(ScriptHost& host, double seconds) {
    if (!created_) return;
    host.events().read(cursor_, [&](const GameEvent& e) { on_event(host, e); });
    on_frame(host, seconds);
    host.status().objective = state_;
}

// ---------------------------------------------------------------- Nachrichten

void C1m1bScript::on_event(ScriptHost& host, const GameEvent& e) {
    switch (e.kind) {
        case EventKind::ScriptSignal:
            if (e.text.size() > kSignalNodePrefix.size() &&
                e.text.compare(0, kSignalNodePrefix.size(), kSignalNodePrefix) == 0) {
                on_node(host, e.unit, std::string_view(e.text).substr(kSignalNodePrefix.size()));
            } else if (e.text == game::kSignalPopWrongWeapon) {
                on_wrong_weapon(host, e.b);
            } else if (e.text == kSignalC1m1bMessage && e.a == 0x939) {
                on_restart(host);
            }
            break;
        case EventKind::DialogueFinished:
            on_dialogue_finished(host, e);
            break;
        case EventKind::UnitKilled: {
            const Unit* u = host.units().find(e.unit);
            if (u && u->side == Side::Human) {
                log_line(host, "C1M1B: Terran unit killed UnitID=%u", e.unit);  // 0x57b8dc (0x91a)
                break;
            }
            if (is_popup_type(e.a)) on_target_killed(host, e.unit);
            break;
        }
        case EventKind::UnitAwake:
            log_line(host, "C1M1B: Terran awake UnitID=%u", e.unit);
            break;  // 0x57b8bc
        case EventKind::SequenceEnded:
            // 0xc13 (0x4e8df0 L_4e9538): nur die Logzeile. ABWEICHUNG: statt der Zeiger auf Task und Daten der Sequenz
            // stehen Kennung und 0 in der Zeile (Zeiger gibt es in der Engine nicht).
            log_line(host, "C1M1B: Scripted Sequence Dying (pSSTask=%08x) (pSSDef=%08x)", static_cast<unsigned>(e.a),
                     0u);  // 0x57b844
            break;
        default:
            break;
    }
}

// 0x913: Einheit der Partei Mensch (Flag 0x10000 und Besitzer gleich dem Spieler) betritt einen Knoten (_strcmpi).
void C1m1bScript::on_node(ScriptHost& host, UnitId unit, std::string_view note) {
    const Unit* u = host.units().find(unit);
    if (!u || u->side != Side::Human || u->kind == UnitKind::Object) return;
    if (files::iequals(note, kC1m1bNodeSs2)) return;  // 0x56ddb8: erkannt, ohne Wirkung
    if (files::iequals(note, kC1m1bNodeSs13)) {
        if (!ss13_) {
            ss13_ = true;
            play(host, 13);
        }
        return;
    }
    if (!files::iequals(note, kC1m1bNodeLz)) return;
    if (state_ == kC1m1bStateReturn) {
        if (!lz_return_) {
            lz_return_ = true;
            play(host, 6);
        }
    } else if (!lz_entered_) {
        lz_entered_ = true;
    }
}

// 0x1717 ohne Logzeile "TalkingHead dialogue finished" (C1M1B schreibt sie nicht), dann nach dem STTH_DEF.
void C1m1bScript::on_dialogue_finished(ScriptHost& host, const GameEvent& e) {
    const C1m1bDialogue* d = c1m1b_dialogue(e.a);
    if (!d) {
        for (const C1m1bDialogue& x : c1m1b_dialogues())
            if (e.text == dialogue_name(x.number)) d = &x;
    }
    if (!d) return;
    log_line(host, "C1M1B: End dialog C1M1B_Dialogue_SS%d ()", d->number);  // 0x57b818 bis 0x57b608
    switch (d->number) {
        case 1:
            // timer_ms_add_e0_537530(self, 6000): Nachricht 6 nach 6 s.
            ss2_pending_ = true;
            ss2_left_ = c1m1b_values().ss2_delay_ms / 1000.0;
            break;
        case 6:
            bits_ |= kC1m1bBitLzReached;
            break;
        case 7:
        case 8:
        case 9:
            state_ = kC1m1bStateFailed;
            break;
        default:
            break;
    }
}

// 0x23e: Zahl der Klappziele zählt herunter, Symbol am Ziel löschen (das Original vergleicht x und y der Lage).
void C1m1bScript::on_target_killed(ScriptHost& host, UnitId unit) {
    --targets_;
    for (size_t i = 0; i < target_icons_.size(); ++i)
        if (target_icons_[i] == unit) {
            const Unit* u = host.units().find(unit);
            signal(host, kSignalC1m1bIcon, 0xe, 0, 0.0f, unit, u ? u->position : vec3{});
            target_icons_.erase(target_icons_.begin() + static_cast<std::ptrdiff_t>(i));
            break;
        }
    if (targets_ != 0 || state_ == kC1m1bStateReturn) return;
    targets_done(host);
}

// L_4e9303: Zustand 2, SS12, Symbol am Landepunkt (Art 0xf, blinkt über list_entry_set_flag200_4f9cb0).
void C1m1bScript::targets_done(ScriptHost& host) {
    state_ = kC1m1bStateReturn;
    play(host, 12);
    lz_icon_ = true;
    signal(host, kSignalC1m1bIcon, 0xf, 1, 0.0f, kNoUnit, lz_);
}

// 0x932: Waffe passt nicht zum Klappziel. Gewehre zeigen Zieltext 0x271 mit SS10, Raketen 0x272 mit SS11, je Art
// einmal (Merker +0x80, +0x84, +0x88; Leicht- und Smart-Gewehr teilen sich die Folge, aber nicht den Merker).
void C1m1bScript::on_wrong_weapon(ScriptHost& host, int weapon) {
    const C1m1bValues& v = c1m1b_values();
    int slot = -1;
    if (in_pair(v.wrong_light_rifle, weapon))
        slot = 0;
    else if (in_pair(v.wrong_smart_rifle, weapon))
        slot = 1;
    else if (in_pair(v.wrong_missile, weapon))
        slot = 2;
    if (slot < 0 || wrong_[static_cast<size_t>(slot)]) return;
    wrong_[static_cast<size_t>(slot)] = true;
    if (slot == 2) {
        host.show_objective(v.line_missile);
        play(host, 11);
    } else {
        host.show_objective(v.line_rifle);
        play(host, 10);
    }
}

// 0x929 "C1M1B: SGM_ST_MISSCONT_EVENT_TACTMAP_TIMER_EXPIRED." (0x57b884): SS7, SS8 oder SS9 nach dem Zähler +0x220.
void C1m1bScript::on_timer_expired(ScriptHost& host) {
    host.log("C1M1B: SGM_ST_MISSCONT_EVENT_TACTMAP_TIMER_EXPIRED.");
    if (restarts_ == 0)
        play(host, 7);
    else if (restarts_ == 1)
        play(host, 8);
    else if (restarts_ == 2)
        play(host, 9);
}

// 0x939: Zähler +0x220 weiter, neue Landung (0x4e9760); sind schon alle Klappziele zerstört, gleich Zustand 2.
void C1m1bScript::on_restart(ScriptHost& host) {
    ++restarts_;
    launch(host);
    if (targets_ != 0 || state_ == kC1m1bStateReturn) return;
    targets_done(host);
}

// Nachricht 6 (Zeitgeber 6000 ms nach SS1): Zieltext 0x270 und SS2.
void C1m1bScript::on_ss2_timer(ScriptHost& host) {
    host.show_objective(c1m1b_values().line_ss2);
    play(host, 2);
}

// Nachricht 8: Zeit +0xbc, dann der Zustand (0x4e9810). Die Zeitgeber der Engine (Nachricht 6, Taktikkarte) laufen
// hier vor dem Zustand; im Original kommen sie als eigene Nachrichten (Reihenfolge zu Nachricht 8 vermutet).
void C1m1bScript::on_frame(ScriptHost& host, double seconds) {
    timer_ = static_cast<float>(seconds + static_cast<double>(timer_));
    if (ss2_pending_) {
        ss2_left_ -= seconds;
        if (ss2_left_ <= 1e-9) {
            ss2_pending_ = false;
            on_ss2_timer(host);
        }
    }
    if (timer_running_) {
        timer_left_ -= seconds;
        if (timer_left_ <= 1e-9) {
            timer_left_ = 0.0;
            timer_running_ = false;
            on_timer_expired(host);
        }
    }
    step(host);
}

// ---------------------------------------------------------------- Zustände (0x4e9810)

void C1m1bScript::step(ScriptHost& host) {
    const C1m1bValues& v = c1m1b_values();
    switch (state_) {
        case kC1m1bStateLaunch:
            launch(host);
            return;
        case kC1m1bStateTargets: {
            // Restzeit der Taktikkarte (sound_get_volume_4f9dd0, 0xb21), Vergleich double <= Grenze.
            const double left = timer_running_ ? timer_left_ : 0.0;
            for (size_t i = 0; i < warned_.size(); ++i) {
                if (left <= v.warn_seconds[i] && !warned_[i]) {
                    warned_[i] = true;
                    play(host, 3 + static_cast<int>(i));
                }
            }
            return;
        }
        case kC1m1bStateReturn:
            if (bits_ & kC1m1bBitLzReached) completed(host);
            return;
        case kC1m1bStateFailed:
            // set_string_copy_4f25b0(locale_get_string(0x276)), 0x924 mit 2 an den Einsatz.
            host.set_result_text(v.line_failed);
            host.finish(MissionOutcome::Lost, "Mission failed");
            state_ = kC1m1bStateDone;
            return;
        default:
            return;
    }
}

// c1m1b_launch_v_start_4e9760: Landung, HUD (owner_flag28_set_send_733_4ae210), Zustand 1, Zieltext 0x273,
// prog0_setup_48ec20 an UNIMAN (Bedeutung offen), Merker +0x04..+0x90 löschen, Bits 0, set_input_locked_52cfe0(1)
// (Bedeutung offen, Eingabe gehört der Engine), 0x93b an sich selbst (synchron).
void C1m1bScript::launch(ScriptHost& host) {
    const C1m1bValues& v = c1m1b_values();
    const vec3 f = v.launch_facing;
    signal(host, kSignalLaunch, 0, 0, std::atan2(f.y, f.x), kNoUnit, lz_);  // dispatch_133_497b60("launch_v", LZ, f)
    state_ = kC1m1bStateTargets;
    host.show_objective(v.line_launch);
    lz_entered_ = false;
    warned_ = {};
    ss13_ = false;
    wrong_ = {};
    lz_return_ = false;
    bits_ = 0;
    begin(host);
}

// 0x93b: SS1, Zeitgeber der Taktikkarte mit 600 s (set_view_params_4f9ce0(600.0, 0, 0, 1, 0xffff0000)) anzeigen und
// starten (send_b28_then_b1e_4f9eb0(1), send_b1d_via_5b7efc_4f9d90, send_b23_then_b1f_1_4f9e00).
void C1m1bScript::begin(ScriptHost& host) {
    play(host, 1);
    const float s = c1m1b_values().timer_seconds;
    timer_running_ = true;
    timer_left_ = s;
    signal(host, kSignalC1m1bTimer, 0, 0, s);
}

// c1m1b_mission_completed_4e9930 (mit 0x80): Logzeile, 0x924 mit 1, Zustand 3, Zeit 0, Bit 0x80.
void C1m1bScript::completed(ScriptHost& host) {
    host.log("C1M1B: Mission completed");  // 0x57b964
    host.finish(MissionOutcome::Won, "Mission completed");
    state_ = kC1m1bStateDone;
    timer_ = 0.0f;
    bits_ |= kC1m1bBitLzReached;
}

// set_flag1_send_1713_4e9980: Sprechkopf mit dem STTH_DEF, Bit 0.
void C1m1bScript::play(ScriptHost& host, int number) {
    if (const C1m1bDialogue* d = c1m1b_dialogue(number)) host.play_dialogue(number, dialogue_name(number), d->def);
    bits_ |= kC1m1bBitDialog;
}

void C1m1bScript::signal(ScriptHost& host, std::string_view text, int32_t a, int32_t b, float value, UnitId unit,
                         vec3 pos) {
    GameEvent e;
    e.kind = EventKind::ScriptSignal;
    e.text = std::string(text);
    e.a = a;
    e.b = b;
    e.value = value;
    e.unit = unit;
    e.pos = pos;
    host.events().push(std::move(e));
}

std::string C1m1bScript::debug_state() const {
    char buf[512];
    std::snprintf(buf, sizeof buf,
                  "c1m1b_zustand: %d\nc1m1b_bits: 0x%08x\nc1m1b_klappziele: %d\nc1m1b_restzeit: %.1f\n"
                  "c1m1b_zeitgeber: %s\nc1m1b_zeit: %.2f\nc1m1b_warnungen: %d%d%d\nc1m1b_falsche_waffe: %d%d%d\n"
                  "c1m1b_landepunkt: %.1f,%.1f,%.1f\nc1m1b_neustarts: %d",
                  state_, bits_, targets_, timer_left_, timer_running_ ? "läuft" : "steht", static_cast<double>(timer_),
                  warned_[0] ? 1 : 0, warned_[1] ? 1 : 0, warned_[2] ? 1 : 0, wrong_[0] ? 1 : 0, wrong_[1] ? 1 : 0,
                  wrong_[2] ? 1 : 0, static_cast<double>(lz_.x), static_cast<double>(lz_.y), static_cast<double>(lz_.z),
                  restarts_);
    return buf;
}

std::unique_ptr<MissionScript> make_c1m1b() {
    return std::make_unique<C1m1bScript>();
}

}  // namespace restta::mission::scripts

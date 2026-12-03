// Missionsskript C1M6 (Paket w7-skripte-c1m6). Ablauf und Belege im Kopf von c1m6.h.
//
// Zielkette (Zustand +0x00, gewechselt über c1m6_change_state_4e3580 mit Logzeile "C1M6 Changed State [n]"; jeder
// Wechsel löscht Bit 0x8000 und ruft die Zustandsmaschine sofort für den neuen Zustand):
//   Zustand  wartet auf                                      Auslöser                           danach
//   1        (Create) Sequenz sDROP abspielen                sofort                             2
//   2        Ende von sDROP (0xc13 -> 0x940, Bit 1)          Sequenz                            3
//   3        Knoten SS1 (Bit 2): Dialog 1                    Spieler                            4
//   4        Zeitgeber 15 s                                  Zeit                               5, Ziel 0x2b7
//   5        Fang (0x91f Typ 0x10, Bit 4): Dialog 6          Fangwaffe                          6, Ziel 0x2b8
//            Knoten SS2 (Bit 8)                              Spieler                            7
//            Knoten SS3 (Bit 0x20): Sequenz s3, Sprache 0x9f Spieler                            9
//            Knoten SS4 (Bit 0x80): Sequenz s4               Spieler                            0xc
//   6        Knoten SS2                                      Spieler                            7
//   7        Knoten SS9 (Bit 0x10): Dialog 7, Ziel 0x2b9     Spieler                            8
//   8        Knoten SS3: Sequenz s3 / Knoten SS4: Sequenz s4 Spieler                            9 / 0xc
//   9        Ende von s3 (Bit 0x40)                          Sequenz                            10, Ziel 0x2bc
//   10       Zeitgeber 9 s: Ton 0x9e an 0x579e78             Zeit                               0xb
//   0xb      Knoten SS4: Ton aus, Sequenz s4                 Spieler                            0xc
//   0xc      Ende von s4 (Bit 0x100; s4 legt Colonel Owen an Sequenz                            0xd, Ziel 0x2bf
//            und meldet ihn mit 0x93d als Rolle 2)
//   0xd      Zeitgeber 23,3 s: Wanzenlöcher Modus 2 (0x93a)  Zeit                               0xe
//   0xe      Owen an SS3 (Bit 0x200): Dialog 3               Bewegung                           0xf
//            Owen tot (Bit 0x10000): Dialog 3, 0x93b         Bugs                               0x10
//   0xf      45 s: Dialog 4, Owen 0x277, 0x93b; oder Owen tot Zeit, Bugs                         0x10
//   0x10     Zeitgeber 120 s: Dialog 5, Rückholzone frei     Zeit                               0x11, Ziel 0x2c3
//   0x11     Zeitgeber 20 s und keine Einheit in der Zone:   Zeit                               0x12
//            Zone gesperrt, Sequenz RET_IN, 0x93c (auch über 0x935: Rückholung angefordert)
//   0x12     kein Soldat des Zugs mehr im Feld (Rückholung   Steuerung (Rückholung)             0x13, Musik 8
//            über das Ende von RET_IN): Sequenz RET_OUT
//   0x13     22 s: 0x924 mit 1                                Zeit                               Sieg
// Fangwaffen weg (0x91a: kein Soldat der Plätze 0 bis 5 trägt mehr Waffentyp 0xba oder 0xbb, solange kein Bug
// gefangen ist): Dialog 7, Ziel 0x2b9, Zustand 8. Eine eigene Niederlage hat das Skript nicht: Zustand 0 schickt 0x924
// mit 2, wird aber von keinem Weg gesetzt (ORIGINAL); verloren wird über die Steuerung (Leutnant tot).
//
// Abbildung der Nachrichten des Originals auf die Engine:
//   1 Create, 2 Destroy           -> create(), destroy()
//   6 Zeitgeber in ms             -> eigener Zähler in Sekunden, vor Nachricht 8 im selben Tick (MsTimers vor
//                                    FrameTimers, architektur.md 3)
//   8 je Bild                     -> tick(): erst alle neuen Ereignisse, dann on_frame()
//   0x913 Knoten betreten         -> ScriptSignal "node:<Notiz>"; das Original prüft Flag 0x10000 der Einheit, hier
//                                    lebende Einheit der Partei Human (vermutet: Terraner)
//   0x91a Terraner tot            -> UnitKilled der Partei Human
//   0x1717 Sprechkopf zu Ende     -> DialogueFinished (a = eigene Nummer)
//   0x915, 0x916, 0x91f, 0x935, 0x93d, 0x93e, 0xc13 -> ScriptSignal kSignalC1m6Message (c1m6.h)
//   0x93a, 0x93b, 0x93c, 0x940    -> schickt das Original sich selbst; hier direkte Aufrufe
// Ohne Gegenstück und darum nicht nachgebildet: 0x92c (Instanz der Klasse 0xf4 zur Landungssequenz, Bedeutung offen),
// 0x939 "Resurrect" (löscht nur Bit 0x200000), 0x93f (Abfrage der Rolle 0 durch Sequenz s4), 0x914, 0x936 an sich selbst
// (ohne Fall im Handler), das Vorladen von sechs Modellen in Create (retboat, Dropship, MedEvacBoat, captureboat,
// PodDoor_A, FortDoor_A; lädt die Modellbibliothek bei Bedarf), Tongruppe 0x400 (Ton des Einsatzes), die HUD-Schalter
// (dispatch_73a_then_723_4ae1c0 mit 1, owner_flag28 Bits 7 und 8 mit 0, dispatch_723_if_marked_4a7270) und 0x27f an die
// Einheit +0x110 in Zustand 10 (+0x110 setzt kein Weg).
#include "mission/scripts/c1m6.h"

#include "core/files.h"
#include "core/log.h"
#include "nav/nav_mesh.h"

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
    std::snprintf(buf, sizeof buf, "C1M6_Dialogue_%d", number);
    return buf;
}

}  // namespace

// ---------------------------------------------------------------- Lebenslauf

// Create (Nachricht 1): Datenblock nullen (0x50 Wörter), Sequenzen laden, Sequenz initialize starten, Zustand 1 (startet
// sDROP und wechselt nach 2), Wanzenlöcher nach Modus sammeln, Festungsmauern, Marken an SS3 und (166, 461), Rückholzone,
// Zieltext 0x2b3.
void C1m6Script::create(ScriptHost& host) {
    *this = C1m6Script{};
    cursor_ = host.events().next_seq();
    created_ = true;
    const C1m6Values& v = c1m6_values();
    sequence(host, kC1m6SeqInit, kNoUnit);  // table_instance_new_1f_51ba50(+0x10, 0, self) -> +0x2c
    // c1m6_change_state_1_4e3560: +0x0c = 0, Zustand 1.
    bits_ = 0;
    change_state(host, 1);
    // collect_type_22_by_34e_4e3430: Wanzenlöcher nach ihrer Antwort auf 0x34e in drei Listen (Modus 2 höchstens 5,
    // Modus 3 höchstens 15, Modus 4 eines); hier hält sie das Wanzenloch-System (Marke kSignalC1m6Bugholes). Dazu
    // Festungsmauern (Typ 0x41) Flags &= 0xff9fffff.
    signal(host, kSignalC1m6Fortwalls, 0);
    const auto ss3 = host.node_position("SS3");  // 0x56dd80
    signal(host, kSignalC1m6Marker, kC1m6MarkerIcon, 1, 0.0f, kNoUnit, ss3.value_or(vec3{}));
    signal(host, kSignalC1m6Marker, kC1m6MarkerSs3, 1, 0.0f, kNoUnit, ss3.value_or(vec3{}));
    signal(host, kSignalC1m6Marker, kC1m6MarkerPoint, 1, 0.0f, kNoUnit, v.marker_point);
    if (const auto rz = host.node_position(kC1m6RZone)) {  // 0x56ddcc
        rzone_ = *rz;
        signal(host, kSignalC1m6RetrievalZone, 1, 1, 0.0f, kNoUnit, rzone_);  // table_add_entry_4f2a80(Knoten, 1, 0)
    }
    host.show_objective(v.objective_line);  // send_72b_4add70(locale_get_string(0x2b3))
    host.status().objective = state_;
}

// Destroy (Nachricht 2): Tongruppe 0x400 frei, Sequenzen frei, Zeitgeber löschen (Engine); hier nur der Ton 0x9e.
void C1m6Script::destroy(ScriptHost& host) {
    if (beacon_playing_) signal(host, kSignalC1m6Sound, c1m6_values().beacon_sound, 0);
    beacon_playing_ = false;
}

void C1m6Script::tick(ScriptHost& host, double seconds) {
    if (!created_) return;
    host.events().read(cursor_, [&](const GameEvent& e) { on_event(host, e); });
    on_frame(host, seconds);
    host.status().objective = state_;
}

// ---------------------------------------------------------------- Nachrichten

void C1m6Script::on_event(ScriptHost& host, const GameEvent& e) {
    switch (e.kind) {
        case EventKind::ScriptSignal:
            if (e.text.size() > kSignalNodePrefix.size() &&
                e.text.compare(0, kSignalNodePrefix.size(), kSignalNodePrefix) == 0)
                on_node(host, e.unit, std::string_view(e.text).substr(kSignalNodePrefix.size()));
            else if (e.text == kSignalC1m6Message)
                on_message(host, e);
            break;
        case EventKind::UnitKilled: {
            const Unit* u = host.units().find(e.unit);
            if (u && u->side == Side::Human) on_terran_killed(host, e.unit);
            break;
        }
        case EventKind::DialogueFinished: on_dialogue_finished(host, e); break;
        default: break;
    }
}

void C1m6Script::on_message(ScriptHost& host, const GameEvent& e) {
    const C1m6Values& v = c1m6_values();
    switch (e.a) {
        case 0x915: host.play_music(v.battle_music); break;   // sound_stream_close_then_play_field_74_4f2330
        case 0x916: host.log("Dropship complete!"); break;    // 0x56dd54
        case 0x91f:
            // Bug gefangen (entry_ba_message_50de30, Fangwaffe): nur Typ 0x10 und nur einmal.
            if (e.b == v.capture_type && !(bits_ & kC1m6BitCaptured)) {
                signal(host, kSignalC1m6Platoon, 0xb0);  // slot_default_b0_4b1680(Zug)
                bits_ |= kC1m6BitCaptured;
                signal(host, kSignalC1m6Marker, kC1m6MarkerPoint, 0);
            }
            break;
        case 0x935:
            signal(host, kSignalC1m6RetrievalZone, 4, 0, 0.0f, kNoUnit, rzone_);  // table_entry_flag4_set_4f2d00
            change_state(host, 0x11);
            break;
        case 0x93d:
            if (e.b >= 0 && e.b < 3) roles_[e.b] = e.unit;  // +0xe8 + 4 b
            break;
        case 0x93e: say(host, 2); break;  // dazu dispatch_723_if_marked_4a7270 (HUD)
        case 0xc13: on_sequence_end(host, e.b); break;
        default: break;
    }
}

// 0x913: Knoten betreten.
void C1m6Script::on_node(ScriptHost& host, UnitId unit, std::string_view note) {
    const Unit* u = host.units().find(unit);
    if (!u || !u->alive() || u->side != Side::Human || u->kind == game::units::UnitKind::Object) return;
    const auto is = [&](std::string_view n) { return files::iequals(note, n); };
    if (is("SS1")) {  // 0x5690b8
        bits_ |= kC1m6BitSs1;
    } else if (is("SS2")) {  // 0x56ddb8
        bits_ |= kC1m6BitSs2;
        signal(host, kSignalC1m6Marker, kC1m6MarkerPoint, 0);
    } else if (is("SS9")) {  // 0x579f80
        bits_ |= kC1m6BitSs9;
        signal(host, kSignalC1m6Marker, kC1m6MarkerPoint, 0);
    } else if (is("SS3")) {  // 0x56dd80
        const bool owen = unit == roles_[2] && roles_[2] != kNoUnit;
        if (!(bits_ & kC1m6BitSs3)) {
            signal(host, kSignalC1m6Marker, kC1m6MarkerIcon, 0);
            signal(host, kSignalC1m6Marker, kC1m6MarkerSs3, 0);
            ss3_unit_ = unit;
            bits_ |= kC1m6BitSs3;
            if ((bits_ & kC1m6BitSs4) && owen) bits_ |= kC1m6BitOwenAtSs3;
            signal(host, kSignalC1m6Marker, kC1m6MarkerPoint, 0);
        } else if ((bits_ & kC1m6BitSs4) && owen) {
            bits_ |= kC1m6BitOwenAtSs3;
        }
    } else if (is("SS4")) {  // 0x56dd68
        ss4_unit_ = unit;
        bits_ |= kC1m6BitSs4 | kC1m6BitSs4b;
    }
}

// 0x91a: Owen tot setzt 0x10000; ohne Fang prüft das Original, ob noch ein Soldat der Plätze 0 bis 5 eine Fangwaffe
// trägt.
void C1m6Script::on_terran_killed(ScriptHost& host, UnitId unit) {
    if (unit == roles_[2] && roles_[2] != kNoUnit) bits_ |= kC1m6BitOwenDead;
    if ((bits_ & kC1m6BitCaptured) || (bits_ & kC1m6BitNoCapture)) return;
    if (!capture_weapon_left(host, unit)) capture_failed(host);
}

// 0xc13: Ende einer Sequenz.
void C1m6Script::on_sequence_end(ScriptHost& host, int32_t seq) {
    switch (seq) {
        case kC1m6SeqDrop: bits_ |= kC1m6BitDropDone; break;  // 0x940 an sich selbst, +0x30 = 0
        case kC1m6SeqS3:
            host.play_music(c1m6_values().battle_music);  // sound_stream_close_then_play_field_74_4f2330
            bits_ |= kC1m6BitS3Done;
            break;
        case kC1m6SeqS4: bits_ |= kC1m6BitS4Done; break;
        case kC1m6SeqRetIn:
            signal(host, kSignalC1m6RetrievalZone, 3, 0, 0.0f, kNoUnit, rzone_);  // missioncont_unlock_rzone_4f3180
            bits_ |= kC1m6BitRetInDone;
            break;
        case kC1m6SeqRetOut: bits_ |= kC1m6BitRetOutDone; break;
        default: break;
    }
}

// 0x1717: nur das Ende von Dialog 1 gibt die Kamera frei; immer +0x134 = 0 und Bit 0x80000.
void C1m6Script::on_dialogue_finished(ScriptHost& host, const GameEvent& e) {
    int number = e.a;
    if (!c1m6_dialogue(number)) {
        number = 0;
        for (const C1m6Dialogue& d : c1m6_dialogues())
            if (e.text == dialogue_name(d.number)) number = d.number;
    }
    if (number == 1) host.camera_release();  // camera_control_end_4f1bc0
    dialog_timer_ = 0.0f;
    bits_ |= kC1m6BitDialogEnded;
}

// Nachricht 6 (Zeitgeber) vor Nachricht 8: +0xf8 zählt, Zustandsmaschine, Dialogpause 2 s mit vorgemerktem Dialog.
void C1m6Script::on_frame(ScriptHost& host, double seconds) {
    if (timer_active_) {
        timer_left_ -= seconds;
        if (timer_left_ <= 0.0) {
            timer_active_ = false;  // +0x4c = 0
            bits_ |= kC1m6BitTimer;
        }
    }
    owen_timer_ = static_cast<float>(seconds + static_cast<double>(owen_timer_));
    update(host);
    if (bits_ & kC1m6BitDialogEnded) {
        const double t = seconds + static_cast<double>(dialog_timer_);
        dialog_timer_ = static_cast<float>(t);
        if (t > static_cast<double>(c1m6_values().dialog_clear_seconds)) {
            const uint32_t old = bits_;
            dialog_timer_ = 0.0f;
            bits_ &= ~static_cast<uint32_t>(kC1m6BitDialogBusy | kC1m6BitDialogEnded);
            if (old & kC1m6BitDialogQueued) {
                bits_ &= ~static_cast<uint32_t>(kC1m6BitDialogQueued);
                say(host, queued_);
            }
        }
    }
}

// ---------------------------------------------------------------- Zustandsmaschine (0x4e35f0)

void C1m6Script::update(ScriptHost& host) {
    const C1m6Values& v = c1m6_values();
    switch (state_) {
        case 0:
            // ORIGINAL: Kein Weg setzt Zustand 0 (Create wechselt sofort nach 1).
            if (!(bits_ & kC1m6BitFinished)) {
                host.finish(MissionOutcome::Lost, "Mission failed");  // 0x924 mit 2
                state_ = return_state_;
                bits_ |= kC1m6BitFinished;
            }
            return;
        case 1:
            sequence(host, kC1m6SeqDrop, kNoUnit);  // +0x30
            change_state(host, 2);
            return;
        case 2:
            if (bits_ & kC1m6BitDropDone) change_state(host, 3);
            return;
        case 3:
            if (bits_ & kC1m6BitSs1) {
                say(host, 1);
                change_state(host, 4);
            }
            return;
        case 4:
            if (bits_ & kC1m6BitTimer) {
                change_state(host, 5);
                return;
            }
            start_timer(v.timers.state4_ms);
            return;
        case 5:
            if (bits_ & kC1m6BitCaptured) {
                signal(host, kSignalC1m6Marker, kC1m6MarkerSs3, 2);
                say(host, 6);
                change_state(host, 6);  // 0x936 an sich selbst davor: ohne Fall im Handler
            }
            if (bits_ & kC1m6BitSs2) {
                bits_ |= kC1m6BitNoCapture;
                change_state(host, 7);
            }
            if (bits_ & kC1m6BitSs3) {
                sequence(host, kC1m6SeqS3, ss3_unit_);  // +0x38
                signal(host, kSignalC1m6Sound, v.speech, 1);  // sound_stream_close_all_4f5230, Sprache 0x9f
                change_state(host, 9);
            }
            if (bits_ & kC1m6BitSs4) {
                if (beacon_playing_) signal(host, kSignalC1m6Sound, v.beacon_sound, 0);
                beacon_playing_ = false;
                sequence(host, kC1m6SeqS4, ss4_unit_);  // +0x3c
                change_state(host, 0xc);
            }
            return;
        case 6:
            if (bits_ & kC1m6BitSs2) {
                bits_ |= kC1m6BitNoCapture;
                change_state(host, 7);
            }
            [[fallthrough]];
        case 7:
            if (bits_ & kC1m6BitSs9) capture_failed(host);
            [[fallthrough]];
        case 8:
            if (bits_ & kC1m6BitSs3) {
                sequence(host, kC1m6SeqS3, ss3_unit_);
                change_state(host, 9);
                return;
            }
            if (!(bits_ & kC1m6BitSs4)) return;
            sequence(host, kC1m6SeqS4, ss4_unit_);
            change_state(host, 0xc);
            return;
        case 9:
            if (bits_ & kC1m6BitS3Done) change_state(host, 10);
            return;
        case 10:
            if (bits_ & kC1m6BitTimer) {
                host.play_effect(v.beacon_sound, v.beacon_position);  // -> +0x118
                beacon_playing_ = true;
                change_state(host, 0xb);
                return;
            }
            start_timer(v.timers.state10_ms);
            return;
        case 0xb:
            if (bits_ & kC1m6BitSs4) {
                if (beacon_playing_) signal(host, kSignalC1m6Sound, v.beacon_sound, 0);
                beacon_playing_ = false;
                sequence(host, kC1m6SeqS4, ss4_unit_);
                change_state(host, 0xc);
            }
            return;
        case 0xc:
            if (bits_ & kC1m6BitS4Done) change_state(host, 0xd);
            return;
        case 0xd:
            if (bits_ & kC1m6BitTimer) {
                bugholes(host, 2);  // 0x93a an sich selbst
                owen_timer_ = 0.0f;
                change_state(host, 0xe);
                return;
            }
            start_timer(v.timers.state13_ms);
            return;
        case 0xe:
            if (bits_ & kC1m6BitOwenAtSs3) {
                say(host, 3);
                owen_timer_ = 0.0f;
                change_state(host, 0xf);
                bits_ &= ~static_cast<uint32_t>(kC1m6BitTimer);
                return;
            }
            if (bits_ & kC1m6BitOwenDead) {
                signal(host, kSignalC1m6Fortwalls, 1);
                say(host, 3);
                bugholes(host, 3);  // 0x93b
                change_state(host, 0x10);
            }
            return;
        case 0xf:
            if (owen_timer_ > v.owen_wait_seconds) {
                play(host, 4);  // ORIGINAL: send_1713_530c70 direkt, ohne Bit 0x40000
                signal(host, kSignalC1m6UnitMessage, 0x277, 0x28, 0.0f, roles_[2]);
                signal(host, kSignalC1m6Fortwalls, 1);
                bugholes(host, 3);
                change_state(host, 0x10);
                return;
            }
            if (bits_ & kC1m6BitOwenDead) {
                signal(host, kSignalC1m6Fortwalls, 1);
                bugholes(host, 3);
                change_state(host, 0x10);
            }
            return;
        case 0x10:
            if (bits_ & kC1m6BitTimer) {
                say(host, 5);
                bits_ &= ~static_cast<uint32_t>(kC1m6BitTimer);
                signal(host, kSignalC1m6RetrievalZone, 4, 0, 0.0f, kNoUnit, rzone_);
                change_state(host, 0x11);
                return;
            }
            start_timer(v.timers.state16_ms);
            return;
        case 0x11:
            if (!(bits_ & kC1m6BitTimer)) {
                start_timer(v.timers.state17_ms);
                return;
            }
            if (units_in_zone(host) <= 0) {
                // table_active_id_4f3350 + misscont_lock_rzone_4f3290: die aktive Zone sperren.
                signal(host, kSignalC1m6RetrievalZone, 2, 0, 0.0f, kNoUnit, rzone_);
                sequence(host, kC1m6SeqRetIn, ss3_unit_);  // +0x40 mit der Einheit an SS3
                bugholes(host, 4);                          // 0x93c
                change_state(host, 0x12);
            }
            return;
        case 0x12:
            if (strike_team_in_field(host) == 0) bits_ |= kC1m6BitRetrieved;  // check_units_set_flag2000_4e3db0
            if (bits_ & kC1m6BitRetrieved) {
                if (!(bits_ & kC1m6BitOwenDead)) signal(host, kSignalC1m6Platoon, 0xac);  // slot_default_ac_4b1650
                owen_timer_ = 0.0f;
                sequence(host, kC1m6SeqRetOut, kNoUnit);  // +0x44
                change_state(host, 0x13);
                host.play_music(v.victory_music);  // sound_stream_close_then_play_8_4f2350
            }
            return;
        case 0x13:
        case 0x14:
            if (owen_timer_ <= v.victory_seconds) return;
            if (!(bits_ & kC1m6BitFinished)) {
                host.finish(MissionOutcome::Won, "Mission completed");  // 0x924 mit 1
                bits_ |= kC1m6BitFinished;
            }
            return;
        default: return;
    }
}

// c1m6_change_state_4e3580
void C1m6Script::change_state(ScriptHost& host, int state) {
    log_line(host, "C1M6 Changed State [%d]", state);  // 0x57a040
    state_ = state;
    bits_ &= ~static_cast<uint32_t>(kC1m6BitTimer);
    const auto table = c1m6_state_table();
    state_value_ = (state >= 0 && static_cast<size_t>(state) < table.size()) ? table[static_cast<size_t>(state)] : 0;
    // ABWEICHUNG: Das Original ruft fn_4e35f0 ohne Grenze rekursiv; die Ketten enden nach wenigen Schritten, hier mit
    // einer Grenze gegen Endlosschleifen.
    if (depth_ < 16) {
        ++depth_;
        update(host);
        --depth_;
    }
    if (state_ == 5 || state_ == 6 || state_ == 10 || state_ == 13 || state_ == 17)
        host.show_objective(c1m6_values().objective_base + 1 + state_);  // locale_get_string_offset(0x2b1, Zustand)
    host.status().objective = state_;
}

// flag_40000_set_138_4e3e10: Läuft ein Dialog (Bit 0x40000), wird der neue vorgemerkt (Bit 0x100000, +0x138; ein
// zweiter überschreibt den ersten), sonst gespielt.
void C1m6Script::say(ScriptHost& host, int number) {
    if (bits_ & kC1m6BitDialogBusy) {
        bits_ |= kC1m6BitDialogQueued;
        queued_ = number;
    } else {
        play(host, number);
    }
    bits_ |= kC1m6BitDialogBusy;
}

void C1m6Script::play(ScriptHost& host, int number) {
    if (const C1m6Dialogue* d = c1m6_dialogue(number)) host.play_dialogue(number, dialogue_name(number), d->def);
}

// timer_ms_add_e0_537530: nur, wenn kein Zeitgeber läuft (+0x4c == 0).
void C1m6Script::start_timer(int ms) {
    if (timer_active_) return;
    timer_active_ = true;
    timer_left_ = static_cast<double>(ms) / 1000.0;
}

void C1m6Script::sequence(ScriptHost& host, int32_t seq, UnitId actor) {
    signal(host, kSignalC1m6Sequence, seq, 0, 0.0f, actor);
}

// 0x91a ohne Fangwaffe und Zustand 7 mit SS9: Dialog 7, Marke SS3 erledigt, Ziel 0x2b9, Zustand 8.
void C1m6Script::capture_failed(ScriptHost& host) {
    bits_ |= kC1m6BitNoCapture;
    say(host, 7);
    signal(host, kSignalC1m6Marker, kC1m6MarkerSs3, 2);
    host.show_objective(c1m6_values().capture_failed_line);  // send_72b_4add70(locale_get_string(0x2b9))
    change_state(host, 8);
}

// 0x93a (Modus 2), 0x93b (Modus 3, dazu Hüpfer 0x13 und Wagenbugs 0x10 des Computers löschen und Löcher mit Modus 0
// oder 1 0x35c), 0x93c (Modus 4, laufen zu +0xfc).
void C1m6Script::bugholes(ScriptHost& host, int mode) {
    const C1m6Values& v = c1m6_values();
    // ORIGINAL: +0xfc bis +0x104 setzt nur Create (0); Modus 4 läuft also zu (0, 0, 0) (vermutet: Rest).
    signal(host, kSignalC1m6Bugholes, mode, 1);
    if (mode != 3) return;
    std::vector<UnitId> gone;
    host.units().for_each([&](const Unit& u) {
        if (u.side != Side::Computer) return;
        if (u.type == static_cast<game::units::TypeId>(v.hopper_type) ||
            u.type == static_cast<game::units::TypeId>(v.capture_type))
            gone.push_back(u.id);  // 0x114 an UNIMAN
    });
    for (const UnitId id : gone) host.remove(id);
    signal(host, kSignalC1m6Bugholes, 0, 2);
}

// unit_count_flag_filter_497ba0(Partei, 0x1004000, 0x10000000): lebende, nicht zurückgeholte Soldaten des Zugs. Hier
// lebende, sichtbare Einheiten mit UnitStrikeTeam (die Rückholung blendet sie aus oder entfernt sie).
int C1m6Script::strike_team_in_field(ScriptHost& host) const {
    int n = 0;
    host.units().for_each([&](const Unit& u) {
        if (u.alive() && u.has(game::units::UnitStrikeTeam) && !u.has(game::units::UnitHidden)) ++n;
    });
    return n;
}

// table_value_not_positive_4f2cc0: Wert +8 des Eintrags der Zone (MISSCONT). Vermutet: Zahl der Bugs in der Zone (der
// Eintrag startet bei Wert > 0 den Alarm 0x32b, table_entries_update_4f2ea0); hier lebende Einheiten des Computers
// (ohne Strukturen und Objekte) in der Region des Knotens RZone. Ohne Wegnetz 0.
int C1m6Script::units_in_zone(ScriptHost& host) const {
    nav::NavMesh* mesh = host.nav();
    if (!mesh) return 0;
    const nav::NodeIndex rz = mesh->find_by_note(kC1m6RZone);
    if (rz == nav::kNoIndex) return 0;
    int n = 0;
    host.units().for_each([&](const Unit& u) {
        if (!u.alive() || u.side != Side::Computer || u.kind == game::units::UnitKind::Structure ||
            u.kind == game::units::UnitKind::Object)
            return;
        const auto r = mesh->region_at(u.position);
        if (r && mesh->region(*r).node == rz) ++n;
    });
    return n;
}

// Schleife in 0x91a über die Zugplätze +500 bis +0x208 (Plätze 0 bis 5): lebender Soldat außer dem gerade getöteten
// mit Waffentyp 0xba oder 0xbb in Waffenplatz 0 oder 1 (+0x88, +0x8c).
bool C1m6Script::capture_weapon_left(ScriptHost& host, UnitId dying) const {
    const C1m6Values& v = c1m6_values();
    bool found = false;
    host.units().for_each([&](const Unit& u) {
        if (found || u.id == dying || !u.alive() || !u.has(game::units::UnitStrikeTeam)) return;
        if (strike_team_place(u) < 0 || strike_team_place(u) > 5) return;
        for (int w = 0; w < 2; ++w) {
            const int t = static_cast<int>(u.weapons[static_cast<size_t>(w)].type);
            if (t == v.capture_weapon_a || t == v.capture_weapon_b) found = true;
        }
    });
    return found;
}

void C1m6Script::signal(ScriptHost& host, std::string_view text, int32_t a, int32_t b, float value, UnitId unit,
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

std::string C1m6Script::debug_state() const {
    char buf[512];
    std::snprintf(buf, sizeof buf,
                  "c1m6_zustand: %d\nc1m6_wert_08: %d\nc1m6_bits: 0x%08x\nc1m6_zeitgeber: %s %.2f\nc1m6_zeit: %.2f\n"
                  "c1m6_dialogzeit: %.2f\nc1m6_vorgemerkt: %d\nc1m6_rollen: %u %u %u\nc1m6_ss3: %u\nc1m6_ss4: %u",
                  state_, state_value_, bits_, timer_active_ ? "läuft" : "aus", timer_left_,
                  static_cast<double>(owen_timer_), static_cast<double>(dialog_timer_), queued_, roles_[0], roles_[1],
                  roles_[2], ss3_unit_, ss4_unit_);
    return buf;
}

std::unique_ptr<MissionScript> make_c1m6_script() { return std::make_unique<C1m6Script>(); }

std::unique_ptr<MissionScript> make_c1m6() { return make_c1m6_script(); }

}  // namespace restta::mission::scripts

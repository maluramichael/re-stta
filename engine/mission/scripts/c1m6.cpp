// Missionsskript C1M6 (Paket w7-skripte-c1m6, seit w8-c1m6 auf den gemeinsamen Ereignissen). Ablauf und Belege im Kopf
// von c1m6.h.
//
// Zielkette (Zustand +0x00, gewechselt über c1m6_change_state_4e3580 mit Logzeile "C1M6 Changed State [n]"; jeder
// Wechsel löscht Bit 0x8000 und ruft die Zustandsmaschine sofort für den neuen Zustand):
//   Zustand  wartet auf                                      Auslöser (Ereignis der Engine)     danach
//   1        (Create) Sequenz sDROP starten                  sofort                             2
//   2        Ende von sDROP (0xc13 -> 0x940, Bit 1)          SequenceEnded a = 1                3
//   3        Knoten SS1 (Bit 2): Dialog 1                    Spieler (node:SS1)                 4
//   4        Zeitgeber 15 s                                  Zeit                               5, Ziel 0x2b7
//   5        Fang (0x91f Typ 0x10, Bit 4): Dialog 6          CaptureCollected a = 0x10          6, Ziel 0x2b8
//            Knoten SS2 (Bit 8)                              Spieler                            7
//            Knoten SS3 (Bit 0x20): Sequenz s3, Musik 0x9f   Spieler                            9
//            Knoten SS4 (Bit 0x80): Sequenz s4               Spieler                            0xc
//   6        Knoten SS2                                      Spieler                            7
//   7        Knoten SS9 (Bit 0x10): Dialog 7, Ziel 0x2b9     Spieler                            8
//   8        Knoten SS3: Sequenz s3 / Knoten SS4: Sequenz s4 Spieler                            9 / 0xc
//   9        Ende von s3 (Bit 0x40)                          SequenceEnded a = 2                10, Ziel 0x2bc
//   10       Zeitgeber 9 s: Ton 0x9e an 0x579e78             Zeit                               0xb
//   0xb      Knoten SS4: Ton aus, Sequenz s4                 Spieler                            0xc
//   0xc      Ende von s4 (Bit 0x100); s4 legt Colonel Owen   SequenceMessage 0x93d b = 2,       0xd, Ziel 0x2bf
//            an und meldet ihn mit 0x93d als Rolle 2         SequenceEnded a = 3
//   0xd      Zeitgeber 23,3 s: Wanzenlöcher Modus 2 (0x93a)  Zeit                               0xe
//   0xe      Owen an SS3 (Bit 0x200): Dialog 3               Bewegung (node:SS3 durch Owen)     0xf
//            Owen tot (Bit 0x10000): Dialog 3, 0x93b         UnitKilled Owen                    0x10
//   0xf      45 s: Dialog 4, Owen 0x277, 0x93b; oder Owen tot Zeit, UnitKilled                   0x10
//   0x10     Zeitgeber 120 s: Dialog 5, Zone aktiv           Zeit                               0x11, Ziel 0x2c3
//   0x11     Zeitgeber 20 s und Zone frei (Zähler +8 = 0,    Zeit, RetrievalState               0x12
//            Landefläche ohne Terraner): Zone gesperrt,
//            Sequenz RET_IN (Rückholboot), 0x93c
//   0x12     Ende von RET_IN: Zone offen; kein Soldat des    SequenceEnded a = 4, UnitRetrieved 0x13, Musik 8
//            Zugs mehr im Feld: Sequenz RET_OUT
//   0x13     22 s: 0x924 mit 1                               Zeit                               Sieg
// Fangwaffen weg (0x91a: kein Soldat der Plätze 0 bis 5 trägt mehr Waffentyp 0xba oder 0xbb, solange kein Bug
// abgeholt ist): Dialog 7, Ziel 0x2b9, Zustand 8. Eine eigene Niederlage hat das Skript nicht: Zustand 0 schickt 0x924
// mit 2, wird aber von keinem Weg gesetzt (ORIGINAL); verloren wird über die Steuerung (Leutnant tot).
//
// Abbildung der Nachrichten des Originals auf die Ereignisse der Engine (13.27):
//   1 Create, 2 Destroy           -> create(), destroy()
//   6 Zeitgeber in ms             -> eigener Zähler in Sekunden, vor Nachricht 8 im selben Tick
//   8 je Bild                     -> tick(): erst alle neuen Ereignisse, dann on_frame()
//   0x913 Knoten betreten         -> ScriptSignal "node:<Notiz>", nur lebende Soldaten der Partei Human (siehe on_node)
//   0x915 Landung                 -> DropshipLanded, nur die erste (13.27 c; C1M6 hat ein Landungsschiff, sDROP)
//   0x916 Landungsschiff fertig   -> DropshipDone
//   0x91a Terraner tot            -> UnitKilled der Partei Human
//   0x91f Bug abgeholt            -> CaptureCollected (a = Typ). 0x91d (BugCaptured) hat im Original keinen Fall.
//   0x928 "call retrieval"        -> RetrievalCalled hat im Original keinen Fall (re_sw_4e33ec[0x12] = 5): ohne Wirkung
//   0x935, 0x939 bis 0x940        -> SequenceMessage (a = Nummer); das Skript schickt sich 0x93a bis 0x93c und 0x940
//                                    selbst, hier direkte Aufrufe derselben Funktion
//   0xc13 Skriptsequenz endet     -> SequenceEnded (a = Index in c1m6_sequences())
//   0x1717 Sprechkopf zu Ende     -> DialogueFinished (a = eigene Nummer)
//   Rückholzone (MISSCONT)        -> RetrievalZone über mission::retrieval_zone; Zustand über RetrievalState;
//   Einsteigen
//                                    über UnitRetrieved
// Ohne Gegenstück und darum nicht nachgebildet: 0x92c (Instanz der Klasse 0xf4 zur Landungssequenz +0x30, Bedeutung
// offen), 0x93f (Abfrage der Rolle 0 durch Sequenz s4, Rückgabewert; Ereignisse haben keine Antwort), 0x936 an
// global_5b7ec8 in Zustand 5 (Bedeutung offen), 0x914 an sich selbst (ohne Fall), das Vorladen von sechs Modellen in
// Create (retboat, Dropship, MedEvacBoat, captureboat, PodDoor_A, FortDoor_A; lädt die Modellbibliothek bei Bedarf),
// Tongruppe 0x400 (Ton des Einsatzes), die HUD-Schalter (dispatch_73a_then_723_4ae1c0 mit 1, owner_flag28 Bits 7 und 8
// mit 0, dispatch_723_if_marked_4a7270) und 0x27f an die Einheit +0x110 in Zustand 10 (+0x110 setzt kein Weg; 0x27f
// setzt den Zustand der KI zurück, 0x40b7a6).
#include "mission/scripts/c1m6.h"

#include "core/files.h"
#include "core/log.h"
#include "mission/scripts/c1m26_events.h"
#include "mission/scripts/script_support.h"
#include "mission/scripts/scripts.h"
#include "mission/sequence_player.h"

#include <algorithm>
#include <cstdio>
#include <vector>

namespace restta::mission::scripts {

namespace {

// 0x4e3430 and 0x4e3d70 walk the human list only. The engine's two switches have the inverse polarity.
void fortwalls(ScriptHost& host, Links state) {
    host.units().for_each([&](Unit& u) {
        if (u.side != Side::Human || u.type != c1m6_values().fortwall_type) return;
        constexpr uint32_t kMask = game::units::UnitPassable | game::units::UnitNoAvoid;
        if (state == Links::Open)
            u.flags |= kMask;
        else
            u.flags &= ~kMask;
    });
}

std::string dialogue_name(int number) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "C1M6_Dialogue_%d", number);
    return buf;
}

}  // namespace

// Lebenslauf

// Create (Nachricht 1): Datenblock nullen (0x50 Wörter), Sequenzen laden, Sequenz initialize starten, Zustand 1
// (startet sDROP und wechselt nach 2), Wanzenlöcher nach Modus sammeln, Festungsmauern, Marken an SS3 und (166, 461),
// Rückholzone, Zieltext 0x2b3.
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
    // Modus 3 höchstens 15, Modus 4 eines); hier hält sie das Wanzenloch-System (BugholeControl, c1m6.h). Dazu
    // Festungsmauern (Typ 0x41) Flags &= 0xff9fffff.
    fortwalls(host, Links::Open);
    const auto ss3 = host.node_position("SS3");  // 0x56dd80
    signal(host, kSignalC1m6Marker, {.a = kC1m6MarkerIcon, .b = 1, .pos = ss3.value_or(vec3{})});
    signal(host, kSignalC1m6Marker, {.a = kC1m6MarkerSs3, .b = 1, .pos = ss3.value_or(vec3{})});
    signal(host, kSignalC1m6Marker, {.a = kC1m6MarkerPoint, .b = 1, .pos = v.marker_point});
    // foreach_result_488110("RZone") -> +0x13c; nur mit Knoten table_add_entry_4f2a80(Knoten, 1, 0).
    if (const auto rz = host.node_position(kC1m6RZone)) {
        rzone_ = *rz;
        rzone_found_ = true;
        zone(host, RetrievalAction::Create);
    }
    host.show_objective(v.objective_line);  // send_72b_4add70(locale_get_string(0x2b3))
    host.status().objective = state_;
}

// Destroy (Nachricht 2): Tongruppe 0x400 frei, Sequenzen frei, Zeitgeber löschen (Engine); hier nur der Ton 0x9e.
void C1m6Script::destroy(ScriptHost& host) {
    stop_beacon(host);
}

void C1m6Script::tick(ScriptHost& host, double seconds) {
    if (!created_) return;
    host.events().read(cursor_, [&](const GameEvent& e) { on_event(host, e); });
    on_frame(host, seconds);
    host.status().objective = state_;
}

// Nachrichten

void C1m6Script::on_event(ScriptHost& host, const GameEvent& e) {
    switch (e.kind) {
        case EventKind::ScriptSignal:
            if (const std::string_view note = c1_node_note(e.text); !note.empty()) on_node(host, e.unit, note);
            break;
        case EventKind::UnitKilled: {
            const Unit* u = host.units().find(e.unit);
            if (u && u->side == game::units::Side::Human) on_terran_killed(host, e.unit);
            break;
        }
        case EventKind::DialogueFinished:
            on_dialogue_finished(host, e);
            break;
        case EventKind::SequenceEnded: {
            // 0xc13 vergleicht die Definition (a5) mit +0x14 bis +0x28; hier Kennung und Pfad aus der eigenen Tabelle.
            const C1m6Sequence* q = c1m6_sequence(e.a);
            if (q && (e.text.empty() || files::iequals(e.text, q->path))) on_sequence_end(host, e.a);
            break;
        }
        case EventKind::SequenceMessage:
            on_message(host, e.a, e.b, e.unit);
            break;
        case EventKind::DropshipLanded:
            // 0x915: sound_stream_close_then_play_field_74_4f2330 (Kampfmusik der Leveltabelle). Nur die erste Landung.
            if (!landed_) {
                landed_ = true;
                host.play_music(c1m6_values().battle_music);
            }
            break;
        case EventKind::DropshipDone:
            host.log("Dropship complete!");
            break;  // 0x916, 0x56dd54
        case EventKind::CaptureCollected:
            on_capture_collected(host, e.a);
            break;
        case EventKind::RetrievalState:
            zone_state_ = e.b;
            zone_count_ = e.value;  // Zähler +8 (seit w8-rueckholung in value, retrieval.h)
            break;
        case EventKind::UnitRetrieved:
            if (std::find(retrieved_.begin(), retrieved_.end(), e.unit) == retrieved_.end())
                retrieved_.push_back(e.unit);
            break;
        default:
            break;  // u. a. BugCaptured (0x91d) und RetrievalCalled (0x928): ohne Fall im Original
    }
}

// Nachrichten 0x935 und 0x939 bis 0x940 (von den Objekten der Sequenzen über SequenceMessage bzw. vom Skript selbst).
void C1m6Script::on_message(ScriptHost& host, int32_t msg, int32_t b, UnitId unit) {
    switch (msg) {
        case 0x935:
            // ORIGINAL: Kein Absender in der Exe gefunden (kein push 0x935, kein Datenwort 0x935; nur Vergleiche in
            // 0x4c1869, 0x4c3df5, 0x4e280d). Zone aktiv, Zustand 0x11.
            zone(host, RetrievalAction::Activate);  // table_entry_flag4_set_4f2d00
            change_state(host, 0x11);
            break;
        case 0x939:
            bits_ &= ~static_cast<uint32_t>(kC1m6BitFinished);
            break;  // clear_flag200000_4e3e60 ("Resurrect")
        case 0x93a:
            bugholes(host, 2);
            break;
        case 0x93b:
            bugholes(host, 3);
            break;
        case 0x93c:
            bugholes(host, 4);
            break;
        case 0x93d:
            if (b >= 0 && b < 3) roles_[b] = unit;  // +0xe8 + 4 b (a5 = Rolle, data +0x10 = Kennung)
            break;
        case 0x93e:
            say(host, 2);
            break;  // flag_40000_set_138_4e3e10(0x579ef0), dazu dispatch_723_if_marked_4a7270 (HUD)
        case 0x940:
            bits_ |= kC1m6BitDropDone;
            break;
        default:
            break;  // 0x93f: Abfrage mit Rückgabewert (+0xe8)
    }
}

// 0x913: Knoten betreten. Das Original prüft das Typflag 0x10000 (Terraner), das nach units/st_db_attr.txt auch die
// Festungsmauern tragen; die Nachricht entsteht dort aber nur beim Knotenwechsel einer bewegten Einheit
// (vehicle_set_node_4a0bf0). Die Steuerung der Engine meldet auch stehende Strukturen und Geschützstände: in C1M6
// löste die Mauer (549, 1151) beim ersten Tick SS4 aus, die Sequenz s4 lief damit mit der Mauer als Darsteller
// (Probelauf Welle 9). Darum hier nur lebende Soldaten der Partei Human.
void C1m6Script::on_node(ScriptHost& host, UnitId unit, std::string_view note) {
    const Unit* u = host.units().find(unit);
    if (!u || !u->alive() || u->side != game::units::Side::Human || u->kind != game::units::UnitKind::Soldier) return;
    const auto is = [&](std::string_view n) { return files::iequals(note, n); };
    if (is("SS1")) {  // 0x5690b8
        bits_ |= kC1m6BitSs1;
    } else if (is("SS2")) {  // 0x56ddb8
        bits_ |= kC1m6BitSs2;
        signal(host, kSignalC1m6Marker, {.a = kC1m6MarkerPoint, .b = 0});
    } else if (is("SS9")) {  // 0x579f80
        bits_ |= kC1m6BitSs9;
        signal(host, kSignalC1m6Marker, {.a = kC1m6MarkerPoint, .b = 0});
    } else if (is("SS3")) {  // 0x56dd80
        const bool owen = unit == roles_[2] && roles_[2] != kNoUnit;
        if (!(bits_ & kC1m6BitSs3)) {
            signal(host, kSignalC1m6Marker, {.a = kC1m6MarkerIcon, .b = 0});
            signal(host, kSignalC1m6Marker, {.a = kC1m6MarkerSs3, .b = 0});
            ss3_unit_ = unit;
            bits_ |= kC1m6BitSs3;
            if ((bits_ & kC1m6BitSs4) && owen) bits_ |= kC1m6BitOwenAtSs3;
            signal(host, kSignalC1m6Marker, {.a = kC1m6MarkerPoint, .b = 0});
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

// 0x91f (L_4e2f14): gefangener Bug abgeholt (Klasse 0xba, entry_ba_message_50de30), nur Typ 0x10 und nur einmal.
void C1m6Script::on_capture_collected(ScriptHost& host, int32_t type) {
    if (type != c1m6_values().capture_type || (bits_ & kC1m6BitCaptured)) return;
    host.status().platoon_medals |= kAwardCapture;  // slot_default_b0_4b1680(Zug)
    bits_ |= kC1m6BitCaptured;
    signal(host, kSignalC1m6Marker, {.a = kC1m6MarkerPoint, .b = 0});  // list_delete_by_key_4f9c20(+0x130)
}

// 0xc13: Ende einer Sequenz.
void C1m6Script::on_sequence_end(ScriptHost& host, int32_t seq) {
    switch (seq) {
        case kC1m6SeqDrop:
            on_message(host, 0x940, 0, kNoUnit);
            break;  // 0x940 an sich selbst, +0x30 = 0
        case kC1m6SeqS3:
            host.play_music(c1m6_values().battle_music);  // sound_stream_close_then_play_field_74_4f2330
            bits_ |= kC1m6BitS3Done;
            break;
        case kC1m6SeqS4:
            bits_ |= kC1m6BitS4Done;
            break;  // dazu dispatch_723_if_marked_4a7270 (HUD)
        case kC1m6SeqRetIn:
            zone(host, RetrievalAction::Unlock);  // missioncont_unlock_rzone_4f3180(+0x13c)
            bits_ |= kC1m6BitRetInDone;
            break;
        case kC1m6SeqRetOut:
            bits_ |= kC1m6BitRetOutDone;
            break;
        default:
            break;
    }
}

// 0x1717: nur das Ende von Dialog 1 (0x579ed8) gibt die Kamera frei; immer +0x134 = 0 und Bit 0x80000.
void C1m6Script::on_dialogue_finished(ScriptHost& host, const GameEvent& e) {
    int number = e.a;
    if (!c1m6_dialogue(number)) {
        number = 0;
        for (const C1m6Dialogue& d : c1m6_dialogues())
            if (e.text == dialogue_name(d.number)) number = d.number;
    }
    if (number == 1) host.camera_release();  // camera_control_end_4f1bc0
    dialog_timer_ = 0.0;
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
    owen_timer_ = float32(owen_timer_ + seconds);
    update(host);
    if (bits_ & kC1m6BitDialogEnded) {
        const double t = seconds + dialog_timer_;  // compared unrounded, stored as float
        dialog_timer_ = float32(t);
        if (t > c1m6_values().dialog_clear_seconds) {
            const uint32_t old = bits_;
            dialog_timer_ = 0.0;
            bits_ &= ~static_cast<uint32_t>(kC1m6BitDialogBusy | kC1m6BitDialogEnded);
            if (old & kC1m6BitDialogQueued) {
                bits_ &= ~static_cast<uint32_t>(kC1m6BitDialogQueued);
                say(host, queued_);
            }
        }
    }
}

// Zustandsmaschine (0x4e35f0)

void C1m6Script::update(ScriptHost& host) {
    if (state_ <= 4)
        update_opening(host);
    else if (state_ == 5)
        update_capture(host);
    else if (state_ <= 8)
        update_search(host);
    else if (state_ <= 0xc)
        update_beacon(host);
    else if (state_ <= 0xf)
        update_owen(host);
    else
        update_retrieval(host);
}

void C1m6Script::update_opening(ScriptHost& host) {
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
            start_timer(c1m6_values().timers.state4_ms);
            return;
        default:
            return;
    }
}

void C1m6Script::update_capture(ScriptHost& host) {
    const C1m6Values& v = c1m6_values();
    if (bits_ & kC1m6BitCaptured) {
        signal(host, kSignalC1m6Marker, {.a = kC1m6MarkerSs3, .b = 2});
        say(host, 6);
        change_state(host, 6);  // 0x936 an global_5b7ec8 davor: Bedeutung offen
    }
    if (bits_ & kC1m6BitSs2) {
        bits_ |= kC1m6BitNoCapture;
        change_state(host, 7);
    }
    if (bits_ & kC1m6BitSs3) {
        sequence(host, kC1m6SeqS3, ss3_unit_);  // +0x38
        // ORIGINAL: only state 5 plays this sample. States 6 to 8 start the same sequence without it.
        host.events().push({.kind = EventKind::SequenceSample, .a = v.speech});
        change_state(host, 9);
    }
    if (bits_ & kC1m6BitSs4) {
        stop_beacon(host);
        sequence(host, kC1m6SeqS4, ss4_unit_);  // +0x3c
        change_state(host, 0xc);
    }
}

void C1m6Script::update_search(ScriptHost& host) {
    switch (state_) {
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
        default:
            return;
    }
}

void C1m6Script::update_beacon(ScriptHost& host) {
    const C1m6Values& v = c1m6_values();
    switch (state_) {
        case 9:
            if (bits_ & kC1m6BitS3Done) change_state(host, 10);
            return;
        case 10:
            if (bits_ & kC1m6BitTimer) {
                host.events().push({.kind = EventKind::BeaconSound, .a = v.beacon_sound, .pos = v.beacon_position});
                beacon_playing_ = true;
                change_state(host, 0xb);
                return;
            }
            start_timer(v.timers.state10_ms);
            return;
        case 0xb:
            if (bits_ & kC1m6BitSs4) {
                stop_beacon(host);
                sequence(host, kC1m6SeqS4, ss4_unit_);
                change_state(host, 0xc);
            }
            return;
        case 0xc:
            if (bits_ & kC1m6BitS4Done) change_state(host, 0xd);
            return;
        default:
            return;
    }
}

void C1m6Script::update_owen(ScriptHost& host) {
    const C1m6Values& v = c1m6_values();
    switch (state_) {
        case 0xd:
            if (bits_ & kC1m6BitTimer) {
                on_message(host, 0x93a, 0, kNoUnit);  // input_dispatch(self, 0x93a)
                owen_timer_ = 0.0;
                change_state(host, 0xe);
                return;
            }
            start_timer(v.timers.state13_ms);
            return;
        case 0xe:
            if (bits_ & kC1m6BitOwenAtSs3) {
                say(host, 3);
                owen_timer_ = 0.0;
                change_state(host, 0xf);
                bits_ &= ~static_cast<uint32_t>(kC1m6BitTimer);
                return;
            }
            if (bits_ & kC1m6BitOwenDead) {
                fortwalls(host, Links::Blocked);
                say(host, 3);
                on_message(host, 0x93b, 0, kNoUnit);
                change_state(host, 0x10);
            }
            return;
        case 0xf:
            if (owen_timer_ > v.owen_wait_seconds) {
                play(host, 4);  // ORIGINAL: send_1713_530c70 direkt, ohne Bit 0x40000
                // 0x277 an Owen (erster Wert 0x28, zweiter Owens Kennung) als UnitControl (13.73, c1m6.h).
                if (host.units().find(roles_[2]))
                    host.events().push(game::EventKind::UnitControl, roles_[2], kNoUnit, kC1m6OwenMessage,
                                       kC1m6OwenMessageValue);
                fortwalls(host, Links::Blocked);
                on_message(host, 0x93b, 0, kNoUnit);
                change_state(host, 0x10);
                return;
            }
            if (bits_ & kC1m6BitOwenDead) {
                fortwalls(host, Links::Blocked);
                on_message(host, 0x93b, 0, kNoUnit);
                change_state(host, 0x10);
            }
            return;
        default:
            return;
    }
}

void C1m6Script::update_retrieval(ScriptHost& host) {
    const C1m6Values& v = c1m6_values();
    switch (state_) {
        case 0x10:
            if (bits_ & kC1m6BitTimer) {
                say(host, 5);
                bits_ &= ~static_cast<uint32_t>(kC1m6BitTimer);
                zone(host, RetrievalAction::Activate);  // table_entry_flag4_set_4f2d00(+0x13c)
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
            if (!zone_occupied()) {
                // misscont_lock_rzone_4f3290(table_active_id_4f3350()): die aktive Zone sperren (C1M6 hat nur RZone).
                zone(host, RetrievalAction::Lock);
                sequence(host, kC1m6SeqRetIn, ss3_unit_);  // +0x40 mit der Einheit an SS3 (+0x108)
                on_message(host, 0x93c, 0, kNoUnit);
                change_state(host, 0x12);
            }
            return;
        case 0x12:
            if (strike_team_in_field(host) == 0) bits_ |= kC1m6BitRetrieved;  // check_units_set_flag2000_4e3db0
            if (bits_ & kC1m6BitRetrieved) {
                if (!(bits_ & kC1m6BitOwenDead))
                    host.status().platoon_medals |= kAwardPlatoonHero;  // slot_default_ac_4b1650
                owen_timer_ = 0.0;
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
        default:
            return;
    }
}

// Stops sound 0x9e if it plays (sample_stop_4f4c70 on +0x118).
void C1m6Script::stop_beacon(ScriptHost& host) {
    if (beacon_playing_) host.events().push({.kind = EventKind::BeaconSound, .a = -1});
    beacon_playing_ = false;
}

// c1m6_change_state_4e3580
void C1m6Script::change_state(ScriptHost& host, int state) {
    logf(host, "C1M6 Changed State [%d]", state);  // 0x57a040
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

// table_instance_new_1f_51ba50(Definition, Darsteller, self): SequenceStart mit dem Index der Tabelle als Kennung.
void C1m6Script::sequence(ScriptHost& host, int32_t seq, UnitId actor) {
    if (const C1m6Sequence* q = c1m6_sequence(seq))
        (void)start_sequence(host.events(), q->index, q->path, q->flags, actor);
}

// Rückholzone über MISSCONT: ohne Knoten "RZone" (+0x13c == 0) bleiben alle Aufrufe ohne Wirkung wie im Original
// (table_entry_flag4_set_4f2d00 und Freunde prüfen die Kennung).
void C1m6Script::zone(ScriptHost& host, RetrievalAction action) {
    if (!rzone_found_) return;
    const int32_t flags = action == RetrievalAction::Create ? kC1m6ZoneFlags : 0;
    (void)retrieval_zone(host.events(), action, kC1m6RZone, rzone_, flags);
}

// 0x91a ohne Fangwaffe und Zustand 7 mit SS9: Dialog 7, Marke SS3 erledigt, Ziel 0x2b9, Zustand 8.
void C1m6Script::capture_failed(ScriptHost& host) {
    bits_ |= kC1m6BitNoCapture;
    say(host, 7);
    signal(host, kSignalC1m6Marker, {.a = kC1m6MarkerSs3, .b = 2});
    host.show_objective(c1m6_values().capture_failed_line);  // send_72b_4add70(locale_get_string(0x2b9))
    change_state(host, 8);
}

// 0x93a (Modus 2), 0x93b (Modus 3, dazu Hüpfer 0x13 und Wagenbugs 0x10 des Computers löschen und Löcher mit Modus 0
// oder 1 0x35c), 0x93c (Modus 4, je Loch 0x113 an UNIMAN mit Richtung zu +0xfc; vermutet: neue Einheit).
void C1m6Script::bugholes(ScriptHost& host, int mode) {
    const C1m6Values& v = c1m6_values();
    // ORIGINAL: +0xfc bis +0x104 setzt nur Create (0); Modus 4 blickt also nach (0, 0, 0).
    send_bughole_control(host.events(), mode, {kC1HoleWake});
    send_bughole_control(host.events(), mode, {kC1HoleActivate});
    if (mode == kC1m6UnitAtHoleId)
        send_bughole_control(host.events(), mode, {kC1HoleUnitAtHole, static_cast<float>(kC1m6UnitAtHoleType)});
    if (mode != 3) return;
    std::vector<UnitId> gone;
    host.units().for_each([&](const Unit& u) {
        if (u.side != game::units::Side::Computer) return;
        if (u.type == static_cast<game::units::TypeId>(v.hopper_type) ||
            u.type == static_cast<game::units::TypeId>(v.capture_type))
            gone.push_back(u.id);  // 0x114 an UNIMAN
    });
    for (const UnitId id : gone) host.remove(id);
    for (const int32_t id : {0, 1}) send_bughole_control(host.events(), id, {kC1HoleRetreat});
}

// unit_count_flag_filter_497ba0(Partei, 0x1004000, 0x10000000): lebende, nicht zurückgeholte Soldaten des Zugs. Hier
// lebende Einheiten mit UnitStrikeTeam, die weder UnitRetrieved gemeldet noch UnitHidden haben (die Rückholung setzt
// beides, retrieval.h).
int C1m6Script::strike_team_in_field(ScriptHost& host) const {
    int n = 0;
    host.units().for_each([&](const Unit& u) {
        if (!u.alive() || !u.has(game::units::UnitStrikeTeam) || u.has(game::units::UnitHidden)) return;
        if (std::find(retrieved_.begin(), retrieved_.end(), u.id) != retrieved_.end()) return;
        ++n;
    });
    return n;
}

// !table_value_not_positive_4f2cc0(+0x13c): Wert +8 des Eintrags der Zone ist größer 0. Der Zähler kommt von
// rzone_table_update_4f2b10 (Einheiten mit Flag 0x10000 in der Region; nach w8-rueckholung Terraner, auch das
// Strike-Team: das Rückholboot landet erst, wenn die Landefläche frei ist). Die Engine meldet ihn mit RetrievalState
// (value = Zähler, Ergänzung w8-rueckholung); dazu gilt der Zustand Blocked (table_entry_set_state_4f3020 Zustand 2 =
// aktiv, Leutnant nah, Wert > 0) als besetzt, falls value fehlt. Ohne Meldung gilt die Zone als frei.
bool C1m6Script::zone_occupied() const {
    return zone_count_ > 0.0f || zone_state_ == static_cast<int32_t>(RetrievalZoneState::Blocked);
}

// Schleife in 0x91a über die Zugplätze +500 bis +0x208 (Plätze 0 bis 5): lebender Soldat außer dem gerade getöteten
// mit Waffentyp 0xba oder 0xbb in Waffenplatz 0 oder 1 (+0x88, +0x8c).
bool C1m6Script::capture_weapon_left(ScriptHost& host, UnitId dying) {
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

std::string C1m6Script::debug_state() const {
    char buf[640];
    std::snprintf(buf, sizeof buf,
                  "c1m6_zustand: %d\nc1m6_wert_08: %d\nc1m6_bits: 0x%08x\nc1m6_zeitgeber: %s %.2f\nc1m6_zeit: %.2f\n"
                  "c1m6_dialogzeit: %.2f\nc1m6_vorgemerkt: %d\nc1m6_rollen: %u %u %u\nc1m6_ss3: %u\nc1m6_ss4: %u\n"
                  "c1m6_gelandet: %d\nc1m6_zone: %s %d %.0f\nc1m6_an_bord: %zu",
                  state_, state_value_, bits_, timer_active_ ? "läuft" : "aus", timer_left_, owen_timer_, dialog_timer_,
                  queued_, roles_[0], roles_[1], roles_[2], ss3_unit_, ss4_unit_, landed_ ? 1 : 0,
                  rzone_found_ ? "RZone" : "-", zone_state_, static_cast<double>(zone_count_), retrieved_.size());
    return buf;
}

std::unique_ptr<MissionScript> make_c1m6_script() {
    return std::make_unique<C1m6Script>();
}

std::unique_ptr<MissionScript> make_c1m6() {
    return make_c1m6_script();
}

}  // namespace restta::mission::scripts

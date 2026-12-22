// Missionsskript C1M7 (Paket w7-skripte-c1m6). Ablauf und Belege im Kopf von c1m7.h.
//
// Zielkette (Zustand +0x64, Ereignisbits +0x00; "Zeit" ist +0x48, die Zeit seit dem letzten Ereignis):
//   Zustand  wartet auf                                   Auslöser                              danach
//   0        erstes Bild                                  Begin mission, 0x915 an sich: Landung  1, Ziel 1 (0x2c9)
//            ("Dropship landed", launch_v am Knoten LZ, Blick (0, 1, 0)), Kamera Halt 4 (4 s)
//   1        4 s: Halt 5 (1 s); 5,25 s: Kamera frei      Zeit in Zustand (+0x60)                1
//   1        SS1: Knoten SS1 oder Zeit > 90 s             Spieler, Zeit                          1
//   1        SS2: Knoten SS2 oder Zeit > 20 s nach SS1    Spieler, Zeit (ohne laufenden Dialog)  1
//   1        Ende von SS2                                 Sprechkopf                             2, Ziel 2 (0x2ca)
//   2        Zeit > 20 s: Absturz (SS3, Ton 0x30f)        Zeit                                   2
//   2        Zeit > 15 s: SS4, DeSilva sichtbar; Ende     Zeit, Sprechkopf                       2
//            von SS4: Peilsender DeSilva (Marke, Ton 0x31f)
//   2        Knoten SS5 nach SS4: Tanker, Mauern offen,   Spieler                                2
//            Sequenz SS5 mit der Felswand
//   2        Knoten SS6 nach SS5: Rettung DeSilva,        Spieler                                2
//            Sequenz SS6; Ende der Sequenz: DeSilva frei, Ziel 1
//   2        SS7: Knoten SS7 oder Zeit > 40 s nach SS6    Spieler, Zeit                          2
//   2        SS7B: Zeit > 17 s nach SS7; Ende von SS7B:   Zeit, Sprechkopf                       3, Ziel 3 (0x2cb)
//            Peilsender Zim
//   2, 3     Knoten SS8 nach SS7B: Spucker greifen Sigma 5 an                                   unverändert
//   3        keine Spucker mehr nahe 0x574c68/0x574c78:   Bugs tot (Waffen)                      3
//            Prepare to haul brain (Kamera Halt 1, Sigma 5 läuft zu den Zielen), Found Zim
//   3        Sigma 5 steht an den Zielen: Haul the brain  Bewegung                               3
//   3        Zeit > 17 s nach dem Bergen: SS8 (Rückholung frei)                                  3
//   je Bild  Bergen läuft: 7 s Halt 2, 30 s Kamera frei (Shot finished); Ausblende am Ausgang
//   3        Ende von SS8: 0x917 an sich (Rückholboot gelandet), Begleiter laufen, Zustand 5   5
//   5        5 s: Leuchtfeuer 2 und 3; Kamera nahe Begleiterziel 0: SS9                         5
//   5        kein Soldat des Zugs mehr im Feld ("Player troopers retrieved"):                   6
//            Retrieval escort leave (Siegesmusik 8, Begleiter zur RZone)
//   6        vier Begleiter in der RZone (je "Escort retrieved", entfernt), dann 4 s           7: Sieg
//            "C1M7: Mission completed", 0x924 mit 1
// Niederlage: Tod von DeSilva (0x91a mit +0x88): "Mission failed - special character killed.", 0x924 mit 2, Halt.
// Leutnant tot (0x919): nur Logzeile und Halt; den Ausgang setzt die Steuerung (MissionOutcome::LieutenantDead).
//
// Abbildung der Nachrichten des Originals auf die Ereignisse der Engine (13.27):
//   1 Create, 2 Destroy           -> create(), destroy()
//   8 je Bild                     -> tick(): erst alle neuen Ereignisse, dann on_frame()
//   0x913 Knoten betreten         -> ScriptSignal "node:<Notiz>" (mission/script.h), nur Soldaten der Partei Human
//                                    (das Original prüft Flag 0x10000 und die Partei des Menschen, send_11b_49adc0;
//                                    siehe on_node)
//   0x915 Landung                 -> direkt aus begin_mission (das Original schickt sie sich selbst, synchron); ein
//                                    DropshipLanded der Engine liest das Skript nicht (C1M7 hat kein Landungsschiff)
//   0x917 Rückholboot gelandet    -> direkt nach dem Ende von SS8 (an sich selbst) und RetrievalBoatLanded
//   0x918 Wanzenloch zerstört     -> UnitKilled mit Typ 0x22 (Welle aus dem Label "W_N" des Knotens, vermutet; das
//                                    Original bekommt die Welle von cleanup_spawn_effects_43b540)
//   0x919 Leutnant tot            -> UnitKilled einer Einheit mit UnitLeader
//   0x91a Terraner tot            -> UnitKilled der Partei Human
//   0x91c Bug tot (a5 = Typ)      -> UnitKilled einer anderen Einheit, Typ in GameEvent::a
//   0x927 Terraner wach           -> UnitAwake
//   0xc13 Skriptsequenz endet     -> SequenceEnded (a = Index in c1m7_sequences())
//   0x1717 Sprechkopf zu Ende     -> DialogueFinished (a = eigene Nummer)
//   0x928 "call retrieval"        -> ohne Fall im Original; die Zone (Schalter 0x3) holt ohne Ruf an Bord
//   Rückholzone (MISSCONT)        -> RetrievalZone über mission::retrieval_zone; Einsteigen über UnitRetrieved
// Kamerahalte (camera_control_setup_4f18b0) und ihre Freigabe (camera_control_end_4f1bc0, 13.24):
//   Halt 4 (Landung, begin_mission) und Halt 5 (Zustand 1 nach 4 s): frei nach 5,25 s in Zustand 1 (0x4d1032).
//   Halt 1 (Prepare haul) und Halt 2 (2nd shot): frei mit "Camera shot for hauling sequence finished" (0x4d18be), also
//     30 s nach der zweiten Einstellung, bei Deckkraft 0 von Zim am Ausgang oder am Ende des Dialogs SS8.
//   Halt 3 (Retrieval escort leave, 0x4d3485): das Original gibt ihn nie frei (bis zum Ende des Einsatzes).
//   ABWEICHUNG: Die Engine gibt einen noch gehaltenen Halt beim Sieg, beim Anhalten (DeSilva oder Leutnant tot) und im
//   Destroy frei, damit keine Fahrt die Eingabe über das Ende des Ablaufs hinaus sperrt.
// Ohne Gegenstück und darum nicht nachgebildet: 0x10 (c1m7_nodes_aim_at_units_4d2af0, Seile der Sigma-5-Soldaten),
// 0x939 "Resurrect." (Testnachricht), 0x1413 "Sound finished" (nur Logzeile), die Lichter und Rauchwolken der
// Leuchtfeuer je Bild (icon_timers_tick_4_4d2950, spawn_effects_table_4d3070: brauchen rand() und Lichtlisten der
// Engine), die Sprites für Seil und Funken (load_rope_fx01_sprites_4d2c60), die Nachricht 0x161d an 0x5b7ef0 und
// fn_48f060 (Gruppe "Prog_0" zu 0x574cb8) in begin_mission (Bedeutung offen), die HUD-Schalter in Create
// (owner_flag28 Bits 7 und 8, 0x737 bis 0x73b mit 0) und die Eingabesperre bei der Landung (set_input_locked_52cfe0).
#include "mission/scripts/c1m7.h"

#include "core/files.h"
#include "core/log.h"
#include "game/airstrike.h"
#include "mission/commands.h"
#include "mission/sequence_player.h"
#include "nav/nav_mesh.h"

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace restta::mission::scripts {

namespace {

using game::EventKind;
using game::GameEvent;
using game::units::kNoUnit;
using game::units::Side;
using game::units::Unit;
using game::units::UnitId;

// Logzeile wie bt_log (ohne Zeilenumbruch).
void log_line(ScriptHost& host, const char* fmt, ...) RESTTA_PRINTF(2, 3);
void log_line(ScriptHost& host, const char* fmt, ...) {
    char buf[256];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    host.log(buf);
}

std::string dialogue_name(const C1m7Dialogue& d) {
    return "C1M7_Dialogue_" + std::string(d.tag);
}

vec3 rotate(vec4 q, vec3 v) {
    const vec3 u{q.x, q.y, q.z};
    const vec3 t = 2.0f * cross(u, v);
    return v + q.w * t + cross(u, t);
}

float dist_sq(vec3 a, vec3 b) {
    const vec3 d = a - b;
    return d.x * d.x + d.y * d.y + d.z * d.z;
}

// Gieren aus einer Blickrichtung (Unit::yaw, 0 = +x).
float yaw_of(vec3 dir) {
    return std::atan2(dir.y, dir.x);
}

// Welle eines Wanzenlochs aus der Notiz seines Knotens ("1_3" -> 1); 0 ohne.
int bughole_wave(std::string_view label) {
    int w = 0;
    for (const char c : label) {
        if (c < '0' || c > '9') break;
        w = w * 10 + (c - '0');
    }
    return w;
}

// Platz im Zug zu Gruppe und Platz in der Gruppe (Zugplätze 0..20 wie 0x5b7e90 +0x94 +500 .. +0x248).
struct SlotGroup {
    const char* fmt;
    int first, count;
};
constexpr SlotGroup kSlotGroups[] = {
    {"C1M7: Squad1 Slot=%d UnitID=%d set to non-passive", 0, 6},       // 0x575850, +500..+0x20c
    {"C1M7: Squad2 Slot=%d UnitID=%d set to non-passive", 6, 6},       // 0x57581c, +0x20c..+0x224
    {"C1M7: Squad3 Slot=%d UnitID=%d set to non-passive", 12, 6},      // 0x5757e8, +0x224..+0x23c
    {"C1M7: Specialist Slot=%d UnitID=%d set to non-passive", 18, 3},  // 0x5757b0, +0x23c..+0x248
};

}  // namespace

vec3 c1m7_camera_target(const C1m7CameraKey& key, float distance) {
    const vec4 q = normalize(key.rotation);  // vec4_normalize_53cd80 in Create
    return key.eye + rotate(q, vec3{0.0f, 0.0f, -1.0f}) * distance;
}

// ---------------------------------------------------------------- Lebenslauf

// Create (Nachricht 1, Logzeile 0x5752b8): Datenblock nullen (rep stosd 0x54 Wörter), Rückholzone, Tongruppe 0x800
// (gehört dem Ton des Einsatzes), drei Sequenzen laden, Musik, Einheiten im Spiel, Truppen suchen, Marken, Schutz.
void C1m7Script::create(ScriptHost& host) {
    host.log("C1M7: Create");  // 0x5752b8
    *this = C1m7Script{};
    cursor_ = host.events().next_seq();
    created_ = true;
    set_retrieval_zone(host);
    game::push_air_support(host.events(), false);  // dispatch_738_then_723_4ae120(0)
    host.log("C1M7: Play battle music");           // 0x57523c (sound_stream_close_then_play_field_74_4f2330)
    host.play_music(c1m7_values().battle_music);
    create_in_game_units(host);
    find_troopers(host);
    init_event_icons(host);
    init_list_entries(host);
    protect_sigma5(host);
    protect_escorts(host);
    wall_links(host, false);
    host.status().objective = state_;
}

// Destroy (Nachricht 2, 0x57522c): Peilsender-Ton stoppen; Sequenzen, Marken und Leuchtfeuer räumt die Engine.
void C1m7Script::destroy(ScriptHost& host) {
    host.log("C1M7: Destroy");  // 0x57522c
    if (beacon_playing_) signal(host, kSignalC1m7StopSound, c1m7_values().beacon_sound);
    for (int m = 0; m < 4; ++m) signal(host, kSignalC1m7Marker, m, -1);
    camera_end(host);  // ABWEICHUNG: gehaltener Halt frei (Kopf)
}

void C1m7Script::tick(ScriptHost& host, double seconds) {
    if (!created_) return;
    host.events().read(cursor_, [&](const GameEvent& e) { on_event(host, e); });
    on_frame(host, seconds);
    host.status().objective = state_;
}

// ---------------------------------------------------------------- Nachrichten

void C1m7Script::on_event(ScriptHost& host, const GameEvent& e) {
    switch (e.kind) {
        case EventKind::ScriptSignal:
            if (e.text.size() > kSignalNodePrefix.size() &&
                e.text.compare(0, kSignalNodePrefix.size(), kSignalNodePrefix) == 0)
                on_node(host, e.unit, std::string_view(e.text).substr(kSignalNodePrefix.size()));
            break;
        case EventKind::DialogueFinished:
            on_dialogue_finished(host, e);
            break;
        case EventKind::UnitKilled:
            on_unit_killed(host, e);
            break;
        case EventKind::UnitAwake:
            log_line(host, "C1M7: Terran awake UnitID=%u", e.unit);
            break;  // 0x575100 (0x927)
        case EventKind::SequenceEnded: {
            const C1m7Sequence* q = c1m7_sequence(e.a);
            if (q && (e.text.empty() || files::iequals(e.text, q->path))) on_sequence_end(host, e.a);
            break;
        }
        case EventKind::RetrievalBoatLanded:
            // ABWEICHUNG: Das Original setzt bei jeder 0x917 die Begleiter in Marsch und Zustand 5 (L_4d077f, ohne
            // Prüfung). C1M7 schickt sich 0x917 schon am Ende von SS8; ein späteres Boot der Engine würde Zustand 6
            // auf 5 zurücksetzen. Darum wirkt RetrievalBoatLanded nur, solange Bit 0x800000 fehlt.
            if (!(bits_ & kC1m7BitBoatLanded)) on_boat_landed(host);
            break;
        case EventKind::UnitRetrieved:
            if (std::find(retrieved_.begin(), retrieved_.end(), e.unit) == retrieved_.end())
                retrieved_.push_back(e.unit);
            break;
        default:
            break;  // u. a. DropshipLanded (Landung über begin_mission) und RetrievalCalled (0x928 ohne Fall)
    }
}

// 0x913: Knoten betreten. Das Original prüft, dass die Mission läuft (global_5b7e84_get), Flag 0x10000 der Einheit
// und die Partei des Menschen. Die Nachricht entsteht dort nur beim Knotenwechsel einer bewegten Einheit
// (vehicle_set_node_4a0bf0), die Steuerung der Engine meldet auch stehende Strukturen (die Munitionslager tragen das
// Typflag Terraner); darum hier nur lebende Soldaten der Partei Human (wie C1M6).
void C1m7Script::on_node(ScriptHost& host, UnitId unit, std::string_view note) {
    if (!running(host)) return;
    const Unit* u = host.units().find(unit);
    if (!u || !u->alive() || u->side != Side::Human || u->kind != game::units::UnitKind::Soldier) return;
    const auto is = [&](std::string_view n) { return files::iequals(note, n); };
    if (is("SS1")) {  // 0x5690b8
        if (!(bits_ & kC1m7BitSs1)) trigger(host, kC1m7BitSs1);
    } else if (is("SS2")) {  // 0x56ddb8
        if (!(bits_ & kC1m7BitSs2) && (bits_ & kC1m7BitSs1)) trigger(host, kC1m7BitSs2);
    } else if (is("SS3") || is("SS4")) {  // 0x56dd80, 0x56dd68: ohne Wirkung (eigener Vergleich im Original)
    } else if (is("SS5")) {               // 0x56fc4c
        if (!(bits_ & kC1m7BitTanker) && (bits_ & kC1m7BitSs4)) trigger(host, kC1m7BitTanker);
    } else if (is("SS6")) {  // 0x570d4c
        if (!(bits_ & kC1m7BitRescue) && (bits_ & kC1m7BitTanker)) trigger(host, kC1m7BitRescue);
    } else if (is("SS7")) {  // 0x56dd50
        if (!(bits_ & kC1m7BitSs7) && (bits_ & kC1m7BitRescue)) trigger(host, kC1m7BitSs7);
    } else if (is("SS8")) {  // 0x56fc48
        if (!(bits_ & kC1m7BitSpitters) && (bits_ & kC1m7BitSs7b)) trigger(host, kC1m7BitSpitters);
    } else if (is(kC1m7RZone)) {
        // Begleiter in der Rückholzone (Zustand 6, in_table_a8_4d35f0): zählen und löschen (0x114 an UNIMAN).
        if (state_ != 6) return;
        bool escort = false;
        for (const UnitId id : escorts_) escort = escort || (id != kNoUnit && id == unit);
        if (!escort) return;
        log_line(host, "C1M7: Escort retrieved UnitID=%u", unit);  // 0x5751ec
        ++escorts_retrieved_;
        host.remove(unit);
    }
}

// 0x1717: Logzeile 0x575038, dann nach dem STTH_DEF. Alle Wege setzen am Ende Bit 1 und +0x7c = 0.
void C1m7Script::on_dialogue_finished(ScriptHost& host, const GameEvent& e) {
    const C1m7Dialogue* d = c1m7_dialogue(e.a);
    if (!d) {
        for (const C1m7Dialogue& x : c1m7_dialogues())
            if (e.text == dialogue_name(x)) d = &x;
    }
    log_line(host, "C1M7: TalkingHead dialogue finished (soundID=%d) (STTH_DEF=%08x).", e.b,
             d ? d->address : 0u);  // 0x575038
    if (!running(host)) return;
    const auto end = [&] {
        dialog_timer_ = 0.0f;
        bits_ |= kC1m7DialogEnded;
    };
    if (!d) {
        end();
        return;
    }
    const C1m7Values& v = c1m7_values();
    switch (d->number) {
        case kC1m7Ss1:
            host.log("C1M7: End dialog C1M7_Dialogue_SS1 (DeSilva report)");  // 0x575000
            event_timer_ = 0.0f;
            end();
            return;
        case kC1m7Ss2:
            host.log("C1M7: End dialog C1M7_Dialogue_SS2 (Barrie report)");  // 0x574fcc
            state_ = 2;
            show_objective(host, 2);
            event_timer_ = 0.0f;
            end();
            return;
        case kC1m7Ss4: {
            host.log("C1M7: End dialog C1M7_Dialogue_SS4 (DeSilva distress call)");  // 0x574f90
            host.log("C1M7: DeSilva activates beacon");                              // 0x574f70
            const auto ss6 = host.node_position("SS6");
            signal(host, kSignalC1m7Marker, kC1m7MarkerDeSilvaIcon, 2, 0.0f, kNoUnit, ss6.value_or(vec3{}));
            signal(host, kSignalC1m7Marker, kC1m7MarkerDeSilvaMap, 2, 0.0f, kNoUnit, ss6.value_or(vec3{}));
            // sound_entry_find_play_4b48b0(.., 0x31f, "SS6"): Ton am Knoten SS6, Griff nach +0x80.
            host.play_effect(v.beacon_sound, ss6);
            beacon_playing_ = true;
            end();
            return;
        }
        case kC1m7Ss6:
            host.log("C1M7: End dialog C1M7_Dialogue_SS6 (DeSilva rescued)");  // 0x574f38
            end();
            return;
        case kC1m7Ss7:
            host.log("C1M7: End dialog C1M7_Dialogue_SS7 (Zim distress call)");  // 0x574f00
            end();
            return;
        case kC1m7Ss7b:
            host.log("C1M7: End dialog C1M7_Dialogue_SS7B (Barrie responds to Zim distress call)");  // 0x574eb4
            host.log("C1M7: Barrie activates beacon");                                               // 0x574e94
            signal(host, kSignalC1m7Marker, kC1m7MarkerZimMap, 2, 0.0f, kNoUnit, v.zim_beacon.p);
            state_ = 3;
            show_objective(host, 3);
            end();
            return;
        case kC1m7Ss8: {
            host.log("C1M7: End dialog C1M7_Dialogue_SS8 (Cleared for retrieval)");  // 0x574e58
            if (!(bits_ & kC1m7BitShotDone)) trigger(host, kC1m7BitShotDone);
            // 0x917 an sich selbst mit dem Punkt der RZone (synchron, input_dispatch).
            if (host.node_position(kC1m7RZone)) on_boat_landed(host);
            end();
            return;
        }
        default:
            end();
            return;  // SS9 und unbekannte: nur Zähler
    }
}

// 0x915 (aus c1m7_begin_mission_4d1380 mit dem Punkt des Knotens "LZ"): Logzeilen, Landung mit Blick (0, 1, 0),
// send_733_flag0_4adf00 (HUD, Wert 0x3fe66666 = 1,8; Bedeutung offen), Eingabe gesperrt, Zustand 1, Ziel 1.
void C1m7Script::on_dropship_landed(ScriptHost& host, vec3 position) {
    host.log("C1M7: Dropship landed");  // 0x575168
    log_line(host, "C1M7: Landing point (%f,%f,%f)", static_cast<double>(position.x), static_cast<double>(position.y),
             static_cast<double>(position.z));  // 0x575148
    signal(host, kSignalC1m7Launch, 0, 0, yaw_of(c1m7_values().landing_facing), kNoUnit, position);
    state_ = 1;
    show_objective(host, 1);
}

// 0x917: Rückholboot gelandet. Ohne Bit 0x800000 das Ereignis, dann Begleiter, Zustand 5.
void C1m7Script::on_boat_landed(ScriptHost& host) {
    if (!(bits_ & kC1m7BitBoatLanded)) trigger(host, kC1m7BitBoatLanded);
    enable_escorts(host);
    state_ = 5;
}

// 0xc13 "C1M7: Scripted Sequence Dying (pSSTask=%08x) (pSSDef=%08x)" (0x574dec): Zeiger des Originals gibt es nicht,
// die Zeile trägt die Kennung der Sequenz und die Lage ihres Pfads in der Exe. Nur das Ende von SS6 wirkt: DeSilva
// frei, Ziel 1.
void C1m7Script::on_sequence_end(ScriptHost& host, int32_t seq) {
    const C1m7Sequence* q = c1m7_sequence(seq);
    log_line(host, "C1M7: Scripted Sequence Dying (pSSTask=%08x) (pSSDef=%08x)", static_cast<unsigned>(seq),
             q ? q->path_address : 0u);
    if (seq != kC1m7SeqSs6) return;
    release_desilva(host);
    show_objective(host, 1);
}

void C1m7Script::on_unit_killed(ScriptHost& host, const GameEvent& e) {
    const Unit* u = host.units().find(e.unit);
    const C1m7Values& v = c1m7_values();
    if (u && u->side == Side::Human) {
        // 0x91a
        log_line(host, "C1M7: Terran unit killed UnitID=%u", e.unit);  // 0x5750c4
        if (e.unit == desilva_ && desilva_ != kNoUnit) {
            host.log("C1M7: Mission failed - special character killed.");  // 0x575090
            // set_string_copy_4f25b0(locale_get_string(0x2d0)): Text der Niederlage (Ergebnistext der
            // Nachbesprechung); 0x924 mit 2 an den Einsatz.
            host.set_result_text(v.fail_line);
            host.finish(MissionOutcome::Lost, "Mission failed - special character killed");
            finished_ = true;
            halt_mission(host);
            return;
        }
        // 0x919 vom Einsatz-Task (fn_4edb00) beim Tod des Leutnants: nur Logzeile und Halt.
        if (u->has(game::units::UnitLeader)) {
            host.log("C1M7: Lieutenant killed.");  // 0x575120
            halt_mission(host);
        }
        return;
    }
    // 0x91c: Bug tot, a = Typ.
    if (e.a == v.spitbug_type) {
        host.log("C1M7: Spit bug killed");  // 0x5750e8
        return;
    }
    // 0x918 (cleanup_spawn_effects_43b540 an den Einsatz): Ersatz über den Tod des Wanzenlochs; die Zähler je Welle
    // (0x5b8374 +8, +0xc) zählt hier die UnitList. Welle aus der Notiz des Knotens (vermutet).
    if (e.a == v.bughole_type && u) {
        const int wave = bughole_wave(u->label);
        log_line(host, "C1M7: Bug hole destroyed wave=%d", wave);  // 0x5751c8
        const auto left = [&](int w) {
            int n = 0;
            host.units().for_each([&](const Unit& x) {
                if (x.id != e.unit && x.alive() && x.type == static_cast<game::units::TypeId>(v.bughole_type) &&
                    bughole_wave(x.label) == w)
                    ++n;
            });
            return n;
        };
        if (!(bits_ & kC1m7BitWave1) && left(1) == 0) {
            host.log("C1M7: Bug hole wave 1 destroyed");  // 0x5751a4
            bits_ |= kC1m7BitWave1;
        } else if (!(bits_ & kC1m7BitWave2) && left(2) == 0) {
            host.log("C1M7: Bug hole wave 2 destroyed");  // 0x575180
            bits_ |= kC1m7BitWave2;
        }
    }
}

// Nachricht 8: Zeitzähler, Ende-Zeit des Dialogs, Zustände, Bergen.
void C1m7Script::on_frame(ScriptHost& host, double seconds) {
    const C1m7Values& v = c1m7_values();
    event_timer_ = static_cast<float>(seconds + static_cast<double>(event_timer_));
    if (bits_ & kC1m7DialogEnded) {
        const double t = seconds + static_cast<double>(dialog_timer_);
        dialog_timer_ = static_cast<float>(t);
        if (t > static_cast<double>(v.dialog_clear_seconds)) {
            host.log("C1M7: Dialog timer cleared");  // 0x575210
            dialog_timer_ = 0.0f;
            bits_ &= ~static_cast<uint32_t>(kC1m7DialogBusy | kC1m7DialogEnded);
        }
    }
    update(host, seconds);
    if (bits_ & kC1m7BitHaul) {
        const double t = seconds + static_cast<double>(haul_timer_);
        haul_timer_ = static_cast<float>(t);
        if (!(bits_ & kC1m7BitSecondShot) && t > static_cast<double>(v.second_shot_seconds)) {
            haul_timer_ = 0.0f;
            trigger(host, kC1m7BitSecondShot);
        }
        // ORIGINAL: Nach der zweiten Einstellung beginnt +0x54 bei 0; "Shot finished" kommt 30 s danach.
        if (!(bits_ & kC1m7BitShotDone) && haul_timer_ > v.shot_end_seconds) trigger(host, kC1m7BitShotDone);
        units_fade(host);
    }
}

// ---------------------------------------------------------------- Zustandsmaschine (0x4d0f80)

void C1m7Script::update(ScriptHost& host, double seconds) {
    const C1m7Values& v = c1m7_values();
    switch (state_) {
        case 0:
            begin_mission(host);
            return;
        case 1: {
            if (!(bits_ & kC1m7BitCameraDone)) {
                const double t = seconds + static_cast<double>(camera_timer_);
                camera_timer_ = static_cast<float>(t);
                if (t > static_cast<double>(v.camera2_seconds)) {
                    if (!(bits_ & kC1m7BitCamera2)) {
                        bits_ |= kC1m7BitCamera2;
                        camera_shot(host, 5, v.second_camera_seconds);  // 0x574d04 / 0x574d60, Feld +0x68 = 5
                        make_strike_team_non_passive(host);
                    } else if (t > static_cast<double>(v.camera_end_seconds)) {
                        bits_ |= kC1m7BitCameraDone;
                        camera_end(host);  // camera_control_end_4f1bc0 (0x4d1032)
                    }
                }
            }
            if (!(bits_ & kC1m7BitSs1) && (bits_ & kC1m7BitCameraDone) && event_timer_ > v.ss1_seconds)
                trigger(host, kC1m7BitSs1);
            if (!(bits_ & (kC1m7DialogBusy | kC1m7BitSs2)) && (bits_ & kC1m7BitSs1) && event_timer_ > v.ss2_seconds)
                trigger(host, kC1m7BitSs2);
            return;
        }
        case 2:
            if (!(bits_ & (kC1m7DialogBusy | kC1m7BitCrash)) && (bits_ & kC1m7BitSs2) && event_timer_ > v.ss2_seconds)
                trigger(host, kC1m7BitCrash);
            if (!(bits_ & kC1m7BitSs4) && (bits_ & kC1m7BitCrash) && event_timer_ > v.ss4_seconds)
                trigger(host, kC1m7BitSs4);
            if (!(bits_ & kC1m7BitSs7) && (bits_ & kC1m7BitRescue) && event_timer_ > v.ss7_seconds)
                trigger(host, kC1m7BitSs7);
            if (!(bits_ & kC1m7BitSs7b) && (bits_ & kC1m7BitSs7) && event_timer_ > v.ss7b_seconds)
                trigger(host, kC1m7BitSs7b);
            return;
        case 3:
            if (!(bits_ & kC1m7BitPrepareHaul) && (bits_ & kC1m7BitSs7) && (bits_ & kC1m7BitSpitters)) {
                const double t = seconds + static_cast<double>(zone_timer_);
                zone_timer_ = static_cast<float>(t);
                if (zone_query(host) == 0) trigger(host, kC1m7BitPrepareHaul);
                if (zone_timer_ > v.zone_timer_seconds) zone_timer_ = 0.0f;
            }
            if (!(bits_ & kC1m7BitFoundZim) && (bits_ & kC1m7BitPrepareHaul)) trigger(host, kC1m7BitFoundZim);
            if (!(bits_ & kC1m7BitHaul) && (bits_ & kC1m7BitPrepareHaul) && sigma5_in_place(host))
                trigger(host, kC1m7BitHaul);
            if (!(bits_ & kC1m7BitSs8) && (bits_ & kC1m7BitHaul) && event_timer_ > v.ss7b_seconds)
                trigger(host, kC1m7BitSs8);
            return;
        case 4:
            state_ = 5;
            return;  // ORIGINAL: kein Weg setzt 4 (0x917 springt von 3 nach 5)
        case 5: {
            if (!(bits_ & kC1m7BitFlares)) {
                const double t = seconds + static_cast<double>(flare_timer_);
                flare_timer_ = static_cast<float>(t);
                if (t > static_cast<double>(v.flares_seconds)) trigger(host, kC1m7BitFlares);
            }
            if (!(bits_ & kC1m7BitSs9) && (bits_ & kC1m7BitFlares) && camera_near_escort_target(host))
                trigger(host, kC1m7BitSs9);
            if (!(bits_ & kC1m7BitEscortsDone) && (bits_ & kC1m7BitBoatLanded) && player_troopers_left(host) == 0) {
                host.log("C1M7: Player troopers retrieved");  // 0x5753bc
                if (!(bits_ & kC1m7BitEscortLeave)) trigger(host, kC1m7BitEscortLeave);
                state_ = 6;
            }
            return;
        }
        case 6:
            if (!(bits_ & kC1m7BitEscortsRetrieved) && (bits_ & kC1m7BitEscortLeave) && escorts_retrieved_ == 4) {
                host.log("C1M7: Retrieval escort troopers retrieved");  // 0x575390
                bits_ |= kC1m7BitEscortsRetrieved | kC1m7BitEscortsDone;
            }
            if (!(bits_ & kC1m7BitCompleted) && (bits_ & kC1m7BitEscortsDone) && event_timer_ > v.complete_seconds)
                trigger(host, kC1m7BitCompleted);
            return;
        default:
            return;  // 7: angehalten bzw. gewonnen
    }
}

// ---------------------------------------------------------------- Ereignisse (0x4d1470)

void C1m7Script::trigger(ScriptHost& host, uint32_t ev) {
    const C1m7Values& v = c1m7_values();
    switch (ev) {
        case kC1m7BitSs1:
            host.log("C1M7: Play SS1 dialogue");  // 0x57574c
            bits_ |= ev;
            play(host, kC1m7Ss1);
            break;
        case kC1m7BitSs2:
            host.log("C1M7: Play SS2 dialogue");  // 0x575730
            bits_ |= ev;
            play(host, kC1m7Ss2);
            break;
        case kC1m7BitCrash:
            // Ton 0x30f an der Kamera (global_5b7f18_get + 0x18) und Effekt 0x637 (Kamerawackeln vermutet: Art 0xf2
            // fehlt, Felder 1,5, 2,0, 1, 250, 0x32) an 0x5b7ecc; hier Ton am Hörer und Marke.
            host.log("C1M7: Play SS3 crash sound");  // 0x575714
            bits_ |= ev;
            host.play_effect(v.crash_sound);
            break;
        case kC1m7BitSs4:
            host.log("C1M7: Play SS4 dialogue");  // 0x5756f8
            bits_ |= ev;
            play(host, kC1m7Ss4);
            // 0x228 mit 1 an DeSilva: sichtbar (Visible, unit_message_427ad0 L_427cfa).
            if (Unit* u = host.units().find(desilva_)) u->flags &= ~static_cast<uint32_t>(game::units::UnitHidden);
            break;
        case kC1m7BitTanker:
            host.log("C1M7: Tanker triggered (SS5)");  // 0x5756d8
            bits_ |= ev;
            wall_links(host, true);
            sequence(host, kC1m7SeqSs5, rockwall_);  // 0x4d164a
            break;
        case kC1m7BitRescue:
            host.log("C1M7: Rescue DeSilva triggered (SS6)");  // 0x5756b0
            bits_ |= ev;
            sequence(host, kC1m7SeqSs6, desilva_);  // 0x4d1687
            // Die Kartenmarke +0x74 legt Create immer an (nie -1), der Zweig läuft also immer.
            host.log("C1M7: DeSilva deactivates beacon");  // 0x57568c
            signal(host, kSignalC1m7Marker, kC1m7MarkerDeSilvaIcon, 0);
            signal(host, kSignalC1m7Marker, kC1m7MarkerDeSilvaMap, 0);
            if (beacon_playing_) {
                signal(host, kSignalC1m7StopSound, v.beacon_sound);  // sample_stop_4f4c70(+0x80), +0x80 = -1
                beacon_playing_ = false;
            }
            break;
        case kC1m7BitSs7:
            host.log("C1M7: Play SS7 dialogue (Zim distress call)");  // 0x575618
            bits_ |= ev;
            play(host, kC1m7Ss7);
            clear_sigma5_flags(host);
            break;
        case kC1m7BitSs7b:
            host.log("C1M7: Play SS7B dialogue (Barrie responds to Zim distress call)");  // 0x575648
            bits_ |= ev;
            play(host, kC1m7Ss7b);
            break;
        case kC1m7BitSpitters:
            host.log("C1M7: Spitters attacking Sigma5 triggered");  // 0x5755ec
            bits_ |= ev;
            spitters_attack(host);
            return;  // ohne +0x48 = 0
        case kC1m7BitFoundZim:
            host.log("C1M7: Found Zima and Sigma5 troopers");  // 0x5755c4
            bits_ |= ev;
            // Marke +0x78 ist seit Create angelegt (nie -1), der Zweig läuft immer.
            host.log("C1M7: Zim deactivates beacon");  // 0x5755a4
            signal(host, kSignalC1m7Marker, kC1m7MarkerZimMap, 0);
            return;
        case kC1m7BitPrepareHaul:
            host.log("C1M7: Prepare to haul brain");  // 0x575584
            bits_ |= ev;
            // units_collect_21c_4f1740 (Bedeutung offen), Kamera Halt 1 (7 s), Sigma 5 nicht mehr passiv, aufbrechen.
            camera_shot(host, 1, v.haul_camera_seconds);
            make_sigma5_non_passive(host);
            enable_sigma5(host);
            break;
        case kC1m7BitHaul:
            host.log("C1M7: Haul the brain away (SS8)");  // 0x575530
            bits_ |= ev;
            sigma5_begins_hauling(host);
            break;
        case kC1m7BitSecondShot:
            host.log("C1M7: Set 2nd camera shot for hauling sequence");  // 0x575554
            bits_ |= ev;
            camera_shot(host, 2, v.haul_camera_seconds);
            make_sigma5_non_passive(host);
            return;
        case kC1m7BitShotDone:
            host.log("C1M7: Camera shot for hauling sequence finished");  // 0x5754fc
            bits_ |= ev;
            // units_set_flag_800000_4f17d0 (Bedeutung offen), camera_control_end_4f1bc0 (0x4d18be).
            camera_end(host);
            return;
        case kC1m7BitSs8:
            host.log("C1M7: Play SS8 dialogue (Cleared for retrieval)");  // 0x5754a4
            bits_ |= ev;
            play(host, kC1m7Ss8);
            zone(host, RetrievalAction::Activate);  // table_entry_flag4_set_4f2d00(+0x13c)
            break;
        case kC1m7BitFlares: {
            host.log("C1M7: Create flares for retrieval");  // 0x5754d8
            bits_ |= ev;
            create_flares(host, 2, 3);
            // net_object_add_489930 an den Punkten 2 und 3 (Radius 2, leere Notiz), tree_rebuild_4897a0.
            if (nav::NavMesh* mesh = host.nav()) {
                for (int i = 2; i <= 3; ++i) mesh->add_dynamic_object(c1m7_flares()[i].p, v.flare_net_radius, "");
            }
            return;
        }
        case kC1m7BitSs9:
            host.log("C1M7: Play SS9 dialogue (Rouch necks dialogue)");  // 0x575454 (Schreibfehler wie im Original)
            bits_ |= ev;
            play(host, kC1m7Ss9);
            return;
        case kC1m7BitBoatLanded:
            host.log("C1M7: Retrieval boat landed");  // 0x575484
            bits_ |= ev;
            return;
        case kC1m7BitEscortLeave:
            host.log("C1M7: Retrieval escort leave");  // 0x575434
            bits_ |= ev;
            zone(host, RetrievalAction::Deactivate);      // table_entry_deactivate_4f2da0(+0x13c)
            camera_shot(host, 3, v.haul_camera_seconds);  // c1m7_set_5b859c_mode80_4d3460, ohne Freigabe (Kopf)
            make_escorts_non_passive(host);
            send_escorts_to_retrieval_zone(host);
            host.log("C1M7: Play victory music");  // 0x575418
            host.play_music(v.victory_music);
            break;
        case kC1m7BitCompleted:
            host.log("C1M7: Mission completed");  // 0x5753fc
            bits_ |= ev;
            // 0x924 mit 1 an den Einsatz (dritter Wert 3, Bedeutung offen; C1M6 schickt 0).
            host.finish(MissionOutcome::Won, "Mission completed");
            finished_ = true;
            state_ = 7;
            camera_end(host);  // ABWEICHUNG: Halt 3 frei (Kopf)
            break;
        default:
            return;
    }
    event_timer_ = 0.0f;
}

// set_flag1_send_1713_4e8340: Sprechkopf mit dem STTH_DEF (Nachricht 0x1713), dann Bit 0.
void C1m7Script::play(ScriptHost& host, int number) {
    if (const C1m7Dialogue* d = c1m7_dialogue(number)) host.play_dialogue(number, dialogue_name(*d), d->def);
    bits_ |= kC1m7DialogBusy;
}

// send_72b_4add70(locale_get_string_offset(0x2c7, n)): Zeile 0x2c7 + 1 + n.
void C1m7Script::show_objective(ScriptHost& host, int n) {
    host.status().objective = state_;
    host.show_objective(c1m7_values().objective_base + 1 + n);
}

// ---------------------------------------------------------------- Schritte

// c1m7_begin_mission_4d1380
void C1m7Script::begin_mission(ScriptHost& host) {
    const C1m7Values& v = c1m7_values();
    host.log("C1M7: Begin mission");                                                  // 0x5753e4
    on_dropship_landed(host, host.node_position(kC1m7LandingZone).value_or(vec3{}));  // 0x915 an sich selbst
    host.play_effect(v.landing_sound);
    find_drip_nodes(host);
    camera_shot(host, 4, v.landing_camera_seconds);  // Feld +0x68 = 4
    make_strike_team_non_passive(host);
}

// c1m7_create_in_game_units_4d0bc0: DeSilva, Felswand (Typ 0x45 bei (50, 50, 50) für die Sequenz SS5),
// Leuchtfeuer 0 und 1, Gehirn.
void C1m7Script::create_in_game_units(ScriptHost& host) {
    const C1m7Values& v = c1m7_values();
    host.log("C1M7: Create in game units");  // 0x5752c8
    {
        // c1m7_create_naomi_desilva_4d3620: fn_4f2740(0x86, 0x6d, 0, Name, 0x574ba8, 0x574bb8, Mensch, 0, 1, 0),
        // Label "DeSilva" (strcpy_at_100_49b310). Den Anzeigenamen (0x575b5c) liefert die Engine, er kommt nicht ins
        // Repo (13.10).
        SpawnRequest req;
        req.type = static_cast<game::units::TypeId>(v.desilva_type);
        req.side = Side::Human;
        req.position = v.desilva_position.p;
        req.yaw = yaw_of(v.desilva_facing.p);
        req.label = std::string(kC1m7DeSilva);
        desilva_ = host.spawn(req);
    }
    {
        // dispatch_113_49ade0 mit Typ 0x45, Partei Computer, Lage 0x574c28, Richtung 0x574c38 -> +0x84.
        SpawnRequest req;
        req.type = static_cast<game::units::TypeId>(v.rockwall_type);
        req.side = Side::Computer;
        req.position = v.rockwall_position.p;
        req.yaw = yaw_of(v.rockwall_facing.p);
        req.flags = game::units::UnitNoSelect;
        rockwall_ = host.spawn(req);
    }
    create_flares(host, 0, 1);
    {
        // c1m7_create_captured_brain_4d26f0: dynamisches Objekt capturedbrain.pow an 0x574c08 (Maßstab aus der Anzeige
        // mal 0,4, const_55c34c; nur Zeichnen).
        SpawnRequest req;
        req.model = std::string(kC1m7BrainPath);
        req.position = v.brain_position.p;
        req.flags = game::units::UnitNoSelect;
        brain_ = host.spawn(req);
    }
}

// c1m7_find_troopers_cb_4d0cf0 für jede Einheit (Nachricht 0x12b an UNIMAN): DeSilva über den Typ, Zim über das Label,
// "Troop%i" über die ersten 5 Zeichen und sscanf, "Escort" in Reihenfolge der Einheiten.
void C1m7Script::find_troopers(ScriptHost& host) {
    const C1m7Values& v = c1m7_values();
    std::vector<UnitId> ids;
    host.units().for_each([&](const Unit& u) {
        if (u.side == Side::Human && u.kind != game::units::UnitKind::Object) ids.push_back(u.id);
    });
    for (const UnitId id : ids) {
        Unit* u = host.units().find(id);
        if (!u) continue;
        if (u->type == static_cast<game::units::TypeId>(v.desilva_type)) {
            desilva_ = id;
            u->flags |= game::units::UnitAsleep;  // 0x225 mit 1 (SetDormant, L_427bf8)
            unit_message(host, id, 0x41c, 0xc0000);
            unit_message(host, id, 0x226, 1);
            u->flags |= game::units::UnitHidden;  // 0x228 mit 0 (Visible aus, L_427cfa)
            continue;
        }
        if (files::iequals(u->label, kC1m7Zim)) {
            zim_ = id;
            continue;
        }
        if (u->label.size() >= kC1m7Troop.size() &&
            files::iequals(std::string_view(u->label).substr(0, kC1m7Troop.size()), kC1m7Troop)) {
            // crt_sscanf("Troop%i"): Zahl nach "Troop" mit Basis wie %i ("Troop01" ist 1, oktal); +0x8c + i * 4
            // (i = 1..5 -> +0x90..+0xa0, i = 0 ist der Platz von Zim). ABWEICHUNG: Das Original schreibt ohne
            // Grenzprüfung; Nummern außerhalb 0..5 werden übergangen.
            const int i = static_cast<int>(std::strtol(u->label.c_str() + kC1m7Troop.size(), nullptr, 0));
            log_line(host, "C1M7: Found Sigma5 trooper <%s> UnitID=%u", u->label.c_str(), id);  // 0x575314
            if (i == 0)
                zim_ = id;
            else if (i >= 1 && i <= 5)
                troops_[i - 1] = id;
            continue;
        }
        if (files::iequals(u->label, kC1m7Escort)) {
            // ABWEICHUNG: höchstens vier Begleiter (+0xa8..+0xb4); das Original zählt +0xb8 ohne Grenze weiter.
            if (escort_count_ >= 4) continue;
            escorts_[escort_count_++] = id;
            log_line(host, "C1M7: Found Escort trooper UnitID=%u", id);  // 0x5752e4
        }
    }
}

// c1m7_init_event_icons_4d0e50: Symbol Art 2 an SS6 (+0x6c), Art 0 an RZone (+0x70).
void C1m7Script::init_event_icons(ScriptHost& host) {
    host.log("C1M7: Initialise Event icons");  // 0x575354
    signal(host, kSignalC1m7Marker, kC1m7MarkerDeSilvaIcon, 1, 0.0f, kNoUnit,
           host.node_position("SS6").value_or(vec3{}));
    signal(host, kSignalC1m7Marker, kC1m7MarkerRZoneIcon, 1, 0.0f, kNoUnit, rzone_);
}

// c1m7_init_list_entries_74_4d0ec0: Kartenmarken an SS6 (+0x74) und 0x574ca8 (+0x78).
void C1m7Script::init_list_entries(ScriptHost& host) {
    signal(host, kSignalC1m7Marker, kC1m7MarkerDeSilvaMap, 1, 0.0f, kNoUnit,
           host.node_position("SS6").value_or(vec3{}));
    signal(host, kSignalC1m7Marker, kC1m7MarkerZimMap, 1, 0.0f, kNoUnit, c1m7_values().zim_beacon.p);
}

// c1m7_set_retrieval_zone_4d0f30: Knoten "RZone" merken (+0x13c, Lage +0x38), table_add_entry_4f2a80(Knoten, 1, 1)
// (Schalter 0x3, kC1m7ZoneFlags). ABWEICHUNG: Ohne Knoten liest das Original die Lage aus einem Nullzeiger; hier gibt
// es dann keine Zone.
void C1m7Script::set_retrieval_zone(ScriptHost& host) {
    host.log("C1M7: Set retrieval zone");  // 0x575374
    if (const auto rz = host.node_position(kC1m7RZone)) {
        rzone_ = *rz;
        rzone_found_ = true;
    }
    zone(host, RetrievalAction::Create);
}

// c1m7_protect_sigma5_4d1d40: 0x423 mit 1 an Zim und die fünf Soldaten (vermutet: unverwundbar).
void C1m7Script::protect_sigma5(ScriptHost& host) {
    host.log("C1M7: Protect Sigma 5");  // 0x575780
    const auto protect = [&](UnitId id) {
        if (Unit* u = host.units().find(id)) u->flags |= game::units::UnitInvulnerable;
    };
    protect(zim_);
    for (const UnitId id : troops_) protect(id);
}

// c1m7_protect_escorts_4d1dc0
void C1m7Script::protect_escorts(ScriptHost& host) {
    host.log("C1M7: Protect escorts");  // 0x575798
    for (const UnitId id : escorts_)
        if (Unit* u = host.units().find(id)) u->flags |= game::units::UnitInvulnerable;
}

// c1m7_make_strike_team_non_passive_4d1e10: 0x260 an jede Einheit der 21 Zugplätze, Logzeile je Gruppe.
void C1m7Script::make_strike_team_non_passive(ScriptHost& host) {
    host.log("C1M7: Make Strike team non-passive");  // 0x575884
    for (const SlotGroup& g : kSlotGroups) {
        for (int i = 0; i < g.count; ++i) {
            UnitId id = kNoUnit;
            host.units().for_each([&](const Unit& u) {
                if (id == kNoUnit && u.has(game::units::UnitStrikeTeam) && strike_team_place(u) == g.first + i)
                    id = u.id;
            });
            if (id == kNoUnit) continue;
            log_line(host, g.fmt, i, id);
            unit_message(host, id, 0x260);
        }
    }
}

// c1m7_make_sigma5_non_passive_4d33e0
void C1m7Script::make_sigma5_non_passive(ScriptHost& host) {
    host.log("C1M7: Make Sigma5 non-passive");  // 0x575aac
    if (alive(host, zim_)) unit_message(host, zim_, 0x260);
    for (const UnitId id : troops_)
        if (host.units().find(id)) unit_message(host, id, 0x260);
}

// c1m7_escorts_non_passive_4d34a0
void C1m7Script::make_escorts_non_passive(ScriptHost& host) {
    host.log("C1M7: Make Escorts non-passive");  // 0x575acc
    for (const UnitId id : escorts_)
        if (host.units().find(id)) unit_message(host, id, 0x260);
}

// c1m7_enable_sigma5_4d1c00: Zim und die Soldaten aufwecken (0x225 mit 0), Steuerblock 0x20 mit 4, Laufen (0x266) zu
// 0x574be8 bzw. 0x574b28 + i, nicht mehr passiv (0x260). Flags +0x18 &= 0xefbfffff | 0x200000: Bedeutung offen.
void C1m7Script::enable_sigma5(ScriptHost& host) {
    host.log("C1M7: Enable Sigma5");  // 0x575768
    const auto enable = [&](UnitId id, vec3 target) {
        Unit* u = host.units().find(id);
        if (!u) return;
        unit_message(host, id, game::kUnitControlCostClass, 4);
        u->flags &= ~static_cast<uint32_t>(game::units::UnitAsleep);
        move(host, id, target);
        unit_message(host, id, 0x260);
    };
    enable(zim_, c1m7_values().zim_target.p);
    for (int i = 0; i < 5; ++i) enable(troops_[i], c1m7_sigma5_targets()[static_cast<size_t>(i)].p);
}

// c1m7_enable_escorts_4d2180: aufwecken, sichtbar (0x228 mit 1), laufen zu 0x574ab8 + i.
void C1m7Script::enable_escorts(ScriptHost& host) {
    host.log("C1M7: Enable escorts");  // 0x5758a8
    for (int i = 0; i < escort_count_; ++i) {
        Unit* u = host.units().find(escorts_[i]);
        if (!u) continue;
        u->flags &= ~static_cast<uint32_t>(game::units::UnitAsleep | game::units::UnitHidden);
        move(host, escorts_[i], c1m7_escort_targets()[static_cast<size_t>(i)].p);
    }
}

// c1m7_send_escorts_to_retrieval_zone_4d2230
void C1m7Script::send_escorts_to_retrieval_zone(ScriptHost& host) {
    host.log("C1M7: Send escorts to retrieval zone");  // 0x5758c0
    for (int i = 0; i < escort_count_; ++i)
        if (host.units().find(escorts_[i])) move(host, escorts_[i], rzone_);
}

// c1m7_sigma5_begins_hauling_brain_4d22b0: 0x232 mit der Richtung (0, 1, 0) an die Soldaten; Ton 0x183 an Soldat 0,
// 0x18c an Soldat 1, y von Soldat 1 nach +0xfc.
// ABWEICHUNG: 0x232 startet im Original eine Trage-Animation, die die Soldaten in die Richtung bewegt (L_427ea6 mit
// wounded_pow_load_42bef0; ihr Tempo ist offen). Die Engine hat sie nicht, ohne Ersatz stünden Sigma 5 und das Gehirn
// still. Hier läuft jeder in der Richtung bis zur y-Lage des Ausgangs von Zim (0x574bf8), so langsam, dass der Weg die
// Kamerafahrt des Bergens dauert (30 s, 0x55c3bc; vermutet). Für den Sieg ohne Bedeutung.
void C1m7Script::sigma5_begins_hauling(ScriptHost& host) {
    const C1m7Values& v = c1m7_values();
    host.log("C1M7: Sigma5 begins hauling brain to exit");  // 0x5758e8
    for (int i = 0; i < 5; ++i) {
        Unit* u = host.units().find(troops_[i]);
        if (!u) continue;
        unit_message(host, troops_[i], 0x232, 0, 0.0f, v.haul_direction.p);
        const float way = v.zim_exit.p.y - u->position.y;
        if (way > 0.0f) {
            u->max_speed = way / v.shot_end_seconds;
            move(host, troops_[i], vec3{u->position.x, v.zim_exit.p.y, u->position.z});
        }
        if (i == 0) host.play_effect(v.haul_sound_a, u->position);
        if (i == 1) {
            brain_y_ = u->position.y;
            host.play_effect(v.haul_sound_b, u->position);
        }
    }
}

// clear_unit_flags_ee7fffff_4d1bb0: Flags +0x18 &= 0xee7fffff an Zim und den Soldaten (direkt, keine Nachricht). Das
// löscht Bit 0x1000000 (schlafen, gesetzt von 0x225 in unit_message_427ad0) und die Bits 0x10000000 und 0x800000
// (Bedeutung offen, Marke kSignalC1m7UnitFlags).
void C1m7Script::clear_sigma5_flags(ScriptHost& host) {
    const auto clear = [&](UnitId id) {
        Unit* u = host.units().find(id);
        if (!u) return;
        u->flags &= ~static_cast<uint32_t>(game::units::UnitAsleep);
        signal(host, kSignalC1m7UnitFlags, static_cast<int32_t>(0xee7fffffu), 0, 0.0f, id);
    };
    clear(zim_);
    for (const UnitId id : troops_) clear(id);
}

// fn_4d2330: Modell flare.pow (Maßstab 2) je Punkt first..last, Licht (Radius 60, Farbe 0xffffc8ff) und Partikel
// (Punkt + (0, 0, 1,5625), Richtung 0x574c58) über die Marke.
void C1m7Script::create_flares(ScriptHost& host, int first, int last) {
    for (int i = first; i <= last; ++i) {
        const vec3 p = c1m7_flares()[static_cast<size_t>(i)].p;
        SpawnRequest req;
        req.model = std::string(kC1m7FlarePath);
        req.position = p;
        req.flags = game::units::UnitNoSelect;
        flares_[i] = host.spawn(req);
        signal(host, kSignalC1m7Flare, i, 0, 60.0f, flares_[i], p);
    }
}

// c1m7_find_drip_nodes_4d31d0 mit c1m7_drip_node_found_4d3200: Tropfgeräusch 0x329 an jedem Knoten "Drip", 1,5 m
// darüber.
void C1m7Script::find_drip_nodes(ScriptHost& host) {
    host.log("C1M7: Find Drip Nodes");  // 0x575a44
    nav::NavMesh* mesh = host.nav();
    if (!mesh) return;
    const C1m7Values& v = c1m7_values();
    mesh->for_each_by_note(kC1m7Drip, [&](nav::NodeIndex n) {
        host.log("C1M7: Drip Node found");  // 0x575a5c
        vec3 p = mesh->node(n).pos;
        p.z += v.drip_z;
        host.play_effect(v.drip_sound, p);
        return true;
    });
}

// c1m7_wall_links_4d32d0: alle Kanten der Knoten "Wall" sperren (0) bzw. öffnen (1) (links_dir_ptr_4d3310 mit
// link_set_dir_488240).
void C1m7Script::wall_links(ScriptHost& host, bool enable) {
    log_line(host, "C1M7: %s Wall links", enable ? "Enabling" : "Disabling");  // 0x575a7c, 0x575aa0, 0x575a94
    nav::NavMesh* mesh = host.nav();
    if (!mesh) return;
    mesh->for_each_by_note(kC1m7Wall, [&](nav::NodeIndex n) {
        const std::vector<nav::LinkIndex> links = mesh->node(n).links;
        for (const nav::LinkIndex l : links) mesh->set_link_blocked(l, !enable);
        return true;
    });
}

// c1m7_spitters_attack_sigma_4d34f0: Spucker (Typ 0x18, Computer) höchstens 110 m (Quadrat 12100) um 0x574c98 laufen
// je nach x zum Knoten "Right" (x größer) bzw. "Left" (Nachricht 0x317; hier Befehl Move, vermutet).
void C1m7Script::spitters_attack(ScriptHost& host) {
    const C1m7Values& v = c1m7_values();
    const vec3 left = host.node_position(kC1m7Left).value_or(vec3{});
    const vec3 right = host.node_position(kC1m7Right).value_or(vec3{});
    int n_left = 0, n_right = 0;
    std::vector<std::pair<UnitId, bool>> moves;
    host.units().for_each([&](const Unit& u) {
        if (u.side != Side::Computer || u.type != static_cast<game::units::TypeId>(v.spitbug_type)) return;
        if (dist_sq(v.spitter_centre.p, u.position) > v.spitter_dist_sq) return;
        const bool r = v.spitter_centre.p.x < u.position.x;
        (r ? n_right : n_left)++;
        moves.emplace_back(u.id, r);
    });
    for (const auto& [id, r] : moves) {
        unit_message(host, id, 0x317, 0, 0.0f, r ? right : left);
        move(host, id, r ? right : left);
    }
    log_line(host, "C1M7: Left  spitters attack Sigma5 = %d", n_left);   // 0x575b18
    log_line(host, "C1M7: Right spitters attack Sigma5 = %d", n_right);  // 0x575aec
}

// release_npc_88_c0_4d3270: DeSilva wach (0x225 mit 0), Flags |= 0xc00000, Zugplatz (unit_slot_assign_4f1fa0 mit
// +0xc0), Bit 0 in +0x04. Vermutet: sie gehört danach zum Strike-Team.
void C1m7Script::release_desilva(ScriptHost& host) {
    Unit* u = host.units().find(desilva_);
    if (!u) return;
    u->flags &= ~static_cast<uint32_t>(game::units::UnitAsleep | game::units::UnitHidden);
    u->flags |= game::units::UnitStrikeTeam;
    bits2_ |= 1u;
}

// c1m7_units_fade_421_4d2570 mit c1m7_light_fade_4d27d0: Zim und die Soldaten blenden am Ausgang (y 1260) über 15 m aus
// (0x421, Deckkraft (1260 - y) / 15, unter 0 auf 0). Zim bei Deckkraft unter 0 löst 0x40000 aus, über y 1230 einmal
// Ton 0x183. Das Gehirn folgt der y-Bewegung von Soldat 1 und schickt Zim zum Ausgang, sobald es 17 m vor y 1258 ist.
// ABWEICHUNG: Die Engine zeichnet noch keine Deckkraft je Einheit (UnitControl 0x421 ohne Leser); bei Deckkraft 0 wird
// die Einheit bzw. das Gehirn verborgen, damit sie nicht am Ausgang stehen bleiben.
void C1m7Script::units_fade(ScriptHost& host) {
    const C1m7Values& v = c1m7_values();
    if (Unit* z = host.units().find(zim_)) {
        const float f = v.exit_y - z->position.y;
        if (f < v.ss4_seconds) {  // 0x55c4e4 (15) ist hier eine Strecke
            float a = f * v.fade_scale;
            if (a < 0.0f) {
                a = 0.0f;
                if (!(bits_ & kC1m7BitShotDone)) trigger(host, kC1m7BitShotDone);
            }
            if (a != zim_fade_) unit_message(host, zim_, 0x421, 0, a);
            zim_fade_ = a;
            if (a <= 0.0f) z->flags |= game::units::UnitHidden;
        }
        if (!(bits_ & kC1m7BitExitSound) && z->position.y > v.exit_sound_y) {
            bits_ |= kC1m7BitExitSound;
            host.play_effect(v.haul_sound_a, z->position);
        }
    }
    float troop1_y = 0.0f;
    for (int i = 0; i < 5; ++i) {
        Unit* u = host.units().find(troops_[i]);
        if (!u) continue;
        const float f = v.exit_y - u->position.y;
        if (f < v.ss4_seconds) {
            float a = f * v.fade_scale;
            if (a < 0.0f) a = 0.0f;
            if (a != fade_[i]) unit_message(host, troops_[i], 0x421, 1, a);
            fade_[i] = a;
            if (a <= 0.0f) u->flags |= game::units::UnitHidden;
        }
        if (i == 1) troop1_y = u->position.y;
    }
    // c1m7_light_fade_4d27d0(Gehirn, y von Soldat 1 - +0xfc).
    if (Unit* b = host.units().find(brain_)) {
        b->place(vec3{b->position.x, b->position.y + (troop1_y - brain_y_), b->position.z}, b->yaw);
        const float f = v.brain_exit_y - b->position.y;
        if (f < v.ss7b_seconds) {                              // 0x55c6b8 (17) als Strecke
            brain_fade_ = std::max(0.0f, f * (1.0f / 17.0f));  // 0x55c8a0
            if (brain_fade_ <= 0.0f) b->flags |= game::units::UnitHidden;
            if (!(bits_ & kC1m7BitZimExit)) send_zim_to_exit(host);
        }
    }
    brain_y_ = troop1_y;
}

// c1m7_send_zim_to_exit_4d2900
void C1m7Script::send_zim_to_exit(ScriptHost& host) {
    host.log("C1M7: Send Zim to exit");  // 0x575964
    bits_ |= kC1m7BitZimExit;
    if (host.units().find(zim_)) move(host, zim_, c1m7_values().zim_exit.p);
}

// camera_control_setup_4f18b0(Augpunkt, Drehung, ...) mit einem Halt; ohne zweiten Halt (Nullzeiger) bzw. mit gleichem
// Halt bleibt die Kamera stehen.
void C1m7Script::camera_shot(ScriptHost& host, int key, float seconds) {
    const C1m7CameraKey& k = c1m7_camera_keys()[static_cast<size_t>(key)];
    const vec3 target = c1m7_camera_target(k, kC1m7CameraTargetDistance);
    host.camera_move(target, k.eye, target, k.eye, seconds);
    camera_held_ = true;  // hält bis camera_release (13.24)
}

// camera_control_end_4f1bc0: Kamera zurück, Eingabe frei; ohne gehaltenen Halt ohne Wirkung.
void C1m7Script::camera_end(ScriptHost& host) {
    if (!camera_held_) return;
    camera_held_ = false;
    host.camera_release();
}

// table_instance_new_1f_51ba50(Definition, Darsteller, self): SequenceStart mit dem Index der Tabelle als Kennung.
void C1m7Script::sequence(ScriptHost& host, int32_t seq, UnitId actor) {
    if (const C1m7Sequence* q = c1m7_sequence(seq))
        (void)start_sequence(host.events(), q->index, q->path, q->flags, actor);
}

// Rückholzone über MISSCONT (Knoten "RZone", Lage +0x38); ohne Knoten keine Zone.
void C1m7Script::zone(ScriptHost& host, RetrievalAction action) {
    if (!rzone_found_) return;
    const int32_t flags = action == RetrievalAction::Create ? kC1m7ZoneFlags : 0;
    (void)retrieval_zone(host.events(), action, kC1m7RZone, rzone_, flags);
}

// c1m7_halt_mission_4d36f0: Zeit und Zustand merken, Zustand 7.
void C1m7Script::halt_mission(ScriptHost& host) {
    host.log("C1M7: Halt mission");  // 0x575b9c
    halted_timer_ = event_timer_;
    halted_state_ = state_;
    state_ = 7;
    camera_end(host);  // ABWEICHUNG: gehaltener Halt frei (Kopf)
}

// grid_zone_query_4d1f90: lebende Spucker (Typ 0x18) im Umkreis von 40 m um 0x574c68 und 0x574c78 (Raster der Welt,
// global_5b7ff4_get mit Radius 0x42200000); Zahl nach +0xc4. 0 ohne Zim. Die Rückrufe 0x4d2040/0x4d20e0 schicken
// Spucker nahe 0x574c88 zusätzlich zu Zufallspunkten (0x33d, rand()); das fehlt hier.
// Verborgene zählen nicht: Ein vom Fangschiff abgeholter Bug bleibt in der Engine lebend und verborgen in der Liste
// (ProjectileSystem::collect), im Original ist er aus der Welt (vermutet 0x114 mit der Nachricht 2 der Klasse 0xba).
// Sonst bliebe die Zone nach einem Schuss mit dem Fanggewehr für immer besetzt.
int C1m7Script::zone_query(ScriptHost& host) {
    if (!host.units().find(zim_)) return 0;
    const C1m7Values& v = c1m7_values();
    spitters_near_ = 0;
    for (const vec3 c : {v.zone_a.p, v.zone_b.p}) {
        for (const UnitId id : host.units().within_xy(c, v.zone_radius, game::units::side_mask(Side::Computer))) {
            const Unit* u = host.units().find(id);
            if (u && !u->has(game::units::UnitHidden) && u->type == static_cast<game::units::TypeId>(v.spitbug_type))
                ++spitters_near_;
        }
    }
    return spitters_near_ != 0 ? 1 : 0;
}

// c1m7_check_velocity_distance_4d2470: jeder vorhandene Sigma-5-Soldat steht (Geschwindigkeit im Quadrat höchstens
// 0,125) und ist höchstens 4 m (Quadrat 16) von seinem Ziel entfernt. ABWEICHUNG: Das Original ruft send_11a ohne
// Kennung (Register aus dem Aufrufer, je Durchlauf derselbe Soldat, vermutet Fehler); hier je Soldat sein Ziel. Die
// Logzeilen "Velocity" und "Distance" (0x575948, 0x57592c) schreibt es in jedem Bild; hier nicht (Log würde je Tick
// zehn Zeilen bekommen).
bool C1m7Script::sigma5_in_place(ScriptHost& host) const {
    const C1m7Values& v = c1m7_values();
    for (int i = 0; i < 5; ++i) {
        const Unit* u = host.units().find(troops_[i]);
        if (!u) continue;
        const vec3 s = u->velocity;
        if (s.x * s.x + s.y * s.y + s.z * s.z > v.stop_speed_sq) return false;
        if (dist_sq(u->position, c1m7_sigma5_targets()[static_cast<size_t>(i)].p) > v.target_dist_sq) return false;
    }
    return true;
}

// near_574ab8_4d3360: Kamera (global_5b7f18 +0x18, Augpunkt) höchstens 40 m (Quadrat 1600) von Begleiterziel 0, über
// ScriptHost::camera_look (Augpunkt). ABWEICHUNG nur ohne Kamera (Tests): Ersatz ist die erste lebende, sichtbare
// Einheit des Strike-Teams, der die Kamera in der Engine folgt (13.9).
bool C1m7Script::camera_near_escort_target(ScriptHost& host) const {
    if (const auto look = host.camera_look())
        return dist_sq(look->eye, c1m7_escort_targets()[0].p) <= c1m7_values().escort_near_dist_sq;
    bool near = false;
    bool found = false;
    host.units().for_each([&](const Unit& u) {
        if (found || !u.alive() || !u.has(game::units::UnitStrikeTeam) || u.has(game::units::UnitHidden)) return;
        found = true;
        near = dist_sq(u.position, c1m7_escort_targets()[0].p) <= c1m7_values().escort_near_dist_sq;
    });
    return near;
}

// unit_count_flag_filter_497ba0(Partei, 0x1004000, 0x10000000): lebende Soldaten der 21 Zugplätze im Feld, die noch
// nicht zurückgeholt sind. Hier: lebende Einheiten mit UnitStrikeTeam, die weder UnitRetrieved gemeldet noch
// UnitHidden haben (die Rückholung setzt beides, retrieval.h).
int C1m7Script::player_troopers_left(ScriptHost& host) const {
    int n = 0;
    host.units().for_each([&](const Unit& u) {
        if (!u.alive() || !u.has(game::units::UnitStrikeTeam) || u.has(game::units::UnitHidden)) return;
        if (std::find(retrieved_.begin(), retrieved_.end(), u.id) != retrieved_.end()) return;
        ++n;
    });
    return n;
}

// Nachricht 0x266 an eine Einheit: Auftrag Art 3 mit Zielpunkt im KI-Zustand der Terraner (0x415314, Sprungtabelle
// 0x4163d0 Eintrag 0x17); vermutet laufen. Als Befehl Move des Skripts (mission/commands.h, from_player = false), nie
// mit leerer Liste (apply_command nähme sonst die Auswahl des Spielers).
void C1m7Script::move(ScriptHost& host, UnitId unit, vec3 point) {
    if (unit == kNoUnit) return;
    Command cmd;
    cmd.kind = CommandKind::Move;
    cmd.units = {unit};
    cmd.point = point;
    cmd.from_player = false;
    apply_command(host.units(), cmd, order_serial_, &host.events());
}

void C1m7Script::unit_message(ScriptHost& host, UnitId unit, int32_t msg, int32_t value, float f, vec3 pos) {
    if (unit == kNoUnit) return;
    GameEvent e;
    e.kind = EventKind::UnitControl;
    e.unit = unit;
    e.a = msg;
    e.b = value;
    e.value = f;
    e.pos = pos;
    host.events().push(std::move(e));
}

void C1m7Script::signal(ScriptHost& host, std::string_view text, int32_t a, int32_t b, float value, UnitId unit,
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

// global_5b7e84_get() != 0: der Einsatz läuft noch (vermutet: Zeiger der Steuerung, nach 0x924 bzw. dem Tod des
// Leutnants leer). Hier: kein eigener Ausgang und MissionStatus::outcome läuft.
bool C1m7Script::running(ScriptHost& host) const {
    return !finished_ && host.status().outcome == MissionOutcome::Running;
}

bool C1m7Script::alive(ScriptHost& host, UnitId id) const {
    const Unit* u = host.units().find(id);
    return u && u->alive();
}

std::string C1m7Script::debug_state() const {
    char buf[768];
    std::snprintf(buf, sizeof buf,
                  "c1m7_zustand: %d\nc1m7_bits: 0x%08x\nc1m7_bits2: 0x%x\nc1m7_zeit: %.2f\nc1m7_dialogzeit: %.2f\n"
                  "c1m7_desilva: %u\nc1m7_zim: %u\nc1m7_sigma5: %u %u %u %u %u\nc1m7_begleiter: %d (%u %u %u %u)\n"
                  "c1m7_begleiter_zurück: %d\nc1m7_spucker_nahe: %d\nc1m7_felswand: %u\nc1m7_gehirn: %u\n"
                  "c1m7_kamerahalt: %d\nc1m7_zone: %s\nc1m7_an_bord: %zu",
                  state_, bits_, bits2_, static_cast<double>(event_timer_), static_cast<double>(dialog_timer_),
                  desilva_, zim_, troops_[0], troops_[1], troops_[2], troops_[3], troops_[4], escort_count_,
                  escorts_[0], escorts_[1], escorts_[2], escorts_[3], escorts_retrieved_, spitters_near_, rockwall_,
                  brain_, camera_held_ ? 1 : 0, rzone_found_ ? "RZone" : "-", retrieved_.size());
    return buf;
}

std::unique_ptr<MissionScript> make_c1m7_script() {
    return std::make_unique<C1m7Script>();
}

std::unique_ptr<MissionScript> make_c1m7() {
    return make_c1m7_script();
}

}  // namespace restta::mission::scripts

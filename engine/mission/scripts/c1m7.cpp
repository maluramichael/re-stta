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
// The events of fn_4d1470 (trigger) are in c1m7_trigger.cpp, what the script does to units in c1m7_units.cpp.
#include "mission/scripts/c1m7.h"

#include "core/files.h"
#include "game/airstrike.h"
#include "mission/scripts/script_support.h"
#include "mission/scripts/scripts.h"
#include "nav/nav_mesh.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <vector>

namespace restta::mission::scripts {

namespace {

std::string dialogue_name(const C1m7Dialogue& d) {
    return "C1M7_Dialogue_" + std::string(d.tag);
}

vec3 rotate(vec4 q, vec3 v) {
    const vec3 u{q.x, q.y, q.z};
    const vec3 t = 2.0f * cross(u, v);
    return v + q.w * t + cross(u, t);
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

// Node of 0x913 that triggers an event: the note, the event and the event that must have come before (0 = none).
// SS3 (0x56dd80) and SS4 (0x56dd68) are compared in the original too, but without effect.
struct NodeEvent {
    std::string_view note;
    uint32_t event;
    uint32_t needed;
};
constexpr std::array<NodeEvent, 6> kNodeEvents{{
    {"SS1", kC1m7BitSs1, 0},                  // 0x5690b8
    {"SS2", kC1m7BitSs2, kC1m7BitSs1},        // 0x56ddb8
    {"SS5", kC1m7BitTanker, kC1m7BitSs4},     // 0x56fc4c
    {"SS6", kC1m7BitRescue, kC1m7BitTanker},  // 0x570d4c
    {"SS7", kC1m7BitSs7, kC1m7BitRescue},     // 0x56dd50
    {"SS8", kC1m7BitSpitters, kC1m7BitSs7b},  // 0x56fc48
}};

// c1m7_init_list_entries_74_4d0ec0: Kartenmarken an SS6 (+0x74) und 0x574ca8 (+0x78).
void init_list_entries(ScriptHost& host) {
    signal(host, kSignalC1m7Marker,
           {.a = kC1m7MarkerDeSilvaMap, .b = 1, .pos = host.node_position("SS6").value_or(vec3{})});
    signal(host, kSignalC1m7Marker, {.a = kC1m7MarkerZimMap, .b = 1, .pos = c1m7_values().zim_beacon.p});
}

// c1m7_find_drip_nodes_4d31d0 mit c1m7_drip_node_found_4d3200: Tropfgeräusch 0x329 an jedem Knoten "Drip", 1,5 m
// darüber.
void find_drip_nodes(ScriptHost& host) {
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

}  // namespace

vec3 c1m7_camera_target(const C1m7CameraKey& key, float distance) {
    const vec4 q = normalize(key.rotation);  // vec4_normalize_53cd80 in Create
    return key.eye + rotate(q, vec3{0.0f, 0.0f, -1.0f}) * distance;
}

// Lebenslauf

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
    wall_links(host, Links::Blocked);
    host.status().objective = state_;
}

// Destroy (Nachricht 2, 0x57522c): Peilsender-Ton stoppen; Sequenzen, Marken und Leuchtfeuer räumt die Engine.
void C1m7Script::destroy(ScriptHost& host) {
    host.log("C1M7: Destroy");  // 0x57522c
    if (beacon_playing_) host.events().push({.kind = EventKind::BeaconSound, .a = -1});
    for (int m = 0; m < 4; ++m) signal(host, kSignalC1m7Marker, {.a = m, .b = -1});
    camera_end(host);  // ABWEICHUNG: gehaltener Halt frei (Kopf)
}

void C1m7Script::tick(ScriptHost& host, double seconds) {
    if (!created_) return;
    host.events().read(cursor_, [&](const GameEvent& e) { on_event(host, e); });
    on_frame(host, seconds);
    host.status().objective = state_;
}

// Nachrichten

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
            logf(host, "C1M7: Terran awake UnitID=%u", e.unit);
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
    for (const NodeEvent& n : kNodeEvents) {
        if (!files::iequals(note, n.note)) continue;
        if (!(bits_ & n.event) && (n.needed == 0 || (bits_ & n.needed))) trigger(host, n.event);
        return;
    }
    if (files::iequals(note, kC1m7RZone)) escort_in_zone(host, unit);
}

// Begleiter in der Rückholzone (Zustand 6, in_table_a8_4d35f0): zählen und löschen (0x114 an UNIMAN).
void C1m7Script::escort_in_zone(ScriptHost& host, UnitId unit) {
    if (state_ != 6) return;
    bool escort = false;
    for (const UnitId id : escorts_) escort = escort || (id != kNoUnit && id == unit);
    if (!escort) return;
    logf(host, "C1M7: Escort retrieved UnitID=%u", unit);  // 0x5751ec
    ++escorts_retrieved_;
    host.remove(unit);
}

// 0x1717: Logzeile 0x575038, dann nach dem STTH_DEF. Alle Wege setzen am Ende Bit 1 und +0x7c = 0.
void C1m7Script::on_dialogue_finished(ScriptHost& host, const GameEvent& e) {
    const C1m7Dialogue* d = c1m7_dialogue(e.a);
    if (!d) {
        for (const C1m7Dialogue& x : c1m7_dialogues())
            if (e.text == dialogue_name(x)) d = &x;
    }
    logf(host, "C1M7: TalkingHead dialogue finished (soundID=%d) (STTH_DEF=%08x).", e.b,
         d ? d->address : 0u);  // 0x575038
    if (!running(host)) return;
    if (d) after_dialogue(host, d->number);
    dialog_timer_ = 0.0f;
    bits_ |= kC1m7DialogEnded;
}

// What the end of each dialogue does (SS9 and unknown ones only count the time).
void C1m7Script::after_dialogue(ScriptHost& host, int number) {
    const C1m7Values& v = c1m7_values();
    switch (number) {
        case kC1m7Ss1:
            host.log("C1M7: End dialog C1M7_Dialogue_SS1 (DeSilva report)");  // 0x575000
            event_timer_ = 0.0f;
            break;
        case kC1m7Ss2:
            host.log("C1M7: End dialog C1M7_Dialogue_SS2 (Barrie report)");  // 0x574fcc
            state_ = 2;
            show_objective(host, 2);
            event_timer_ = 0.0f;
            break;
        case kC1m7Ss4: {
            host.log("C1M7: End dialog C1M7_Dialogue_SS4 (DeSilva distress call)");  // 0x574f90
            host.log("C1M7: DeSilva activates beacon");                              // 0x574f70
            const auto ss6 = host.node_position("SS6");
            signal(host, kSignalC1m7Marker, {.a = kC1m7MarkerDeSilvaIcon, .b = 2, .pos = ss6.value_or(vec3{})});
            signal(host, kSignalC1m7Marker, {.a = kC1m7MarkerDeSilvaMap, .b = 2, .pos = ss6.value_or(vec3{})});
            // sound_entry_find_play_4b48b0(.., 0x31f, "SS6"): Ton am Knoten SS6, Griff nach +0x80.
            if (ss6) {
                host.events().push({.kind = EventKind::BeaconSound, .a = v.beacon_sound, .pos = *ss6});
                beacon_playing_ = true;
            }
            break;
        }
        case kC1m7Ss6:
            host.log("C1M7: End dialog C1M7_Dialogue_SS6 (DeSilva rescued)");  // 0x574f38
            break;
        case kC1m7Ss7:
            host.log("C1M7: End dialog C1M7_Dialogue_SS7 (Zim distress call)");  // 0x574f00
            break;
        case kC1m7Ss7b:
            host.log("C1M7: End dialog C1M7_Dialogue_SS7B (Barrie responds to Zim distress call)");  // 0x574eb4
            host.log("C1M7: Barrie activates beacon");                                               // 0x574e94
            signal(host, kSignalC1m7Marker, {.a = kC1m7MarkerZimMap, .b = 2, .pos = v.zim_beacon.p});
            state_ = 3;
            show_objective(host, 3);
            break;
        case kC1m7Ss8:
            host.log("C1M7: End dialog C1M7_Dialogue_SS8 (Cleared for retrieval)");  // 0x574e58
            if (!(bits_ & kC1m7BitShotDone)) trigger(host, kC1m7BitShotDone);
            // 0x917 an sich selbst mit dem Punkt der RZone (synchron, input_dispatch).
            if (host.node_position(kC1m7RZone)) on_boat_landed(host);
            break;
        default:
            break;  // SS9 und unbekannte: nur Zähler
    }
}

// 0x915 (aus c1m7_begin_mission_4d1380 mit dem Punkt des Knotens "LZ"): Logzeilen, Landung mit Blick (0, 1, 0),
// send_733_flag0_4adf00 (HUD, Wert 0x3fe66666 = 1,8; Bedeutung offen), Eingabe gesperrt, Zustand 1, Ziel 1.
void C1m7Script::on_dropship_landed(ScriptHost& host, vec3 position) {
    host.log("C1M7: Dropship landed");  // 0x575168
    logf(host, "C1M7: Landing point (%f,%f,%f)", static_cast<double>(position.x), static_cast<double>(position.y),
         static_cast<double>(position.z));  // 0x575148
    signal(host, kSignalC1m7Launch, {.pos = position, .value = yaw_of(c1m7_values().landing_facing)});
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
    logf(host, "C1M7: Scripted Sequence Dying (pSSTask=%08x) (pSSDef=%08x)", static_cast<unsigned>(seq),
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
        logf(host, "C1M7: Terran unit killed UnitID=%u", e.unit);  // 0x5750c4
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
        logf(host, "C1M7: Bug hole destroyed wave=%d", wave);  // 0x5751c8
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
    event_timer_ = float32(seconds + event_timer_);
    if (bits_ & kC1m7DialogEnded) {
        const double t = seconds + dialog_timer_;
        dialog_timer_ = float32(t);
        if (t > v.dialog_clear_seconds) {
            host.log("C1M7: Dialog timer cleared");  // 0x575210
            dialog_timer_ = 0.0f;
            bits_ &= ~static_cast<uint32_t>(kC1m7DialogBusy | kC1m7DialogEnded);
        }
    }
    update(host, seconds);
    if (bits_ & kC1m7BitHaul) {
        const double t = seconds + haul_timer_;
        haul_timer_ = float32(t);
        if (!(bits_ & kC1m7BitSecondShot) && t > v.second_shot_seconds) {
            haul_timer_ = 0.0f;
            trigger(host, kC1m7BitSecondShot);
        }
        // ORIGINAL: Nach der zweiten Einstellung beginnt +0x54 bei 0; "Shot finished" kommt 30 s danach.
        if (!(bits_ & kC1m7BitShotDone) && haul_timer_ > v.shot_end_seconds) trigger(host, kC1m7BitShotDone);
        units_fade(host);
    }
}

// Zustandsmaschine (0x4d0f80)

void C1m7Script::update(ScriptHost& host, double seconds) {
    switch (state_) {
        case 0:
            begin_mission(host);
            return;
        case 1:
            update_landing(host, seconds);
            return;
        case 2:
            update_crash_and_rescue(host);
            return;
        case 3:
            update_sigma5(host, seconds);
            return;
        case 4:
            state_ = 5;
            return;  // ORIGINAL: kein Weg setzt 4 (0x917 springt von 3 nach 5)
        case 5:
            update_retrieval(host, seconds);
            return;
        case 6:
            update_escorts_leave(host);
            return;
        default:
            return;  // 7: angehalten bzw. gewonnen
    }
}

// State 1: camera after the landing, then SS1 and SS2.
void C1m7Script::update_landing(ScriptHost& host, double seconds) {
    const C1m7Values& v = c1m7_values();
    if (!(bits_ & kC1m7BitCameraDone)) landing_camera(host, seconds);
    if (!(bits_ & kC1m7BitSs1) && (bits_ & kC1m7BitCameraDone) && event_timer_ > v.ss1_seconds)
        trigger(host, kC1m7BitSs1);
    if (!(bits_ & (kC1m7DialogBusy | kC1m7BitSs2)) && (bits_ & kC1m7BitSs1) && event_timer_ > v.ss2_seconds)
        trigger(host, kC1m7BitSs2);
}

// State 1: second shot after 4 s, camera free after 5.25 s (time in the state +0x60).
void C1m7Script::landing_camera(ScriptHost& host, double seconds) {
    const C1m7Values& v = c1m7_values();
    const double t = seconds + camera_timer_;
    camera_timer_ = float32(t);
    if (!(t > v.camera2_seconds)) return;
    if (!(bits_ & kC1m7BitCamera2)) {
        bits_ |= kC1m7BitCamera2;
        camera_shot(host, 5, v.second_camera_seconds);  // 0x574d04 / 0x574d60, Feld +0x68 = 5
        make_strike_team_non_passive(host);
    } else if (t > v.camera_end_seconds) {
        bits_ |= kC1m7BitCameraDone;
        camera_end(host);  // camera_control_end_4f1bc0 (0x4d1032)
    }
}

// State 2: crash, SS4, SS7 and SS7B after their times.
void C1m7Script::update_crash_and_rescue(ScriptHost& host) {
    const C1m7Values& v = c1m7_values();
    if (!(bits_ & (kC1m7DialogBusy | kC1m7BitCrash)) && (bits_ & kC1m7BitSs2) && event_timer_ > v.ss2_seconds)
        trigger(host, kC1m7BitCrash);
    if (!(bits_ & kC1m7BitSs4) && (bits_ & kC1m7BitCrash) && event_timer_ > v.ss4_seconds) trigger(host, kC1m7BitSs4);
    if (!(bits_ & kC1m7BitSs7) && (bits_ & kC1m7BitRescue) && event_timer_ > v.ss7_seconds) trigger(host, kC1m7BitSs7);
    if (!(bits_ & kC1m7BitSs7b) && (bits_ & kC1m7BitSs7) && event_timer_ > v.ss7b_seconds) trigger(host, kC1m7BitSs7b);
}

// State 3: no spitters near the zone, Sigma 5 hauls the brain, SS8.
void C1m7Script::update_sigma5(ScriptHost& host, double seconds) {
    const C1m7Values& v = c1m7_values();
    if (!(bits_ & kC1m7BitPrepareHaul) && (bits_ & kC1m7BitSs7) && (bits_ & kC1m7BitSpitters)) {
        const double t = seconds + zone_timer_;
        zone_timer_ = float32(t);
        if (zone_query(host) == 0) trigger(host, kC1m7BitPrepareHaul);
        if (zone_timer_ > v.zone_timer_seconds) zone_timer_ = 0.0f;
    }
    if (!(bits_ & kC1m7BitFoundZim) && (bits_ & kC1m7BitPrepareHaul)) trigger(host, kC1m7BitFoundZim);
    if (!(bits_ & kC1m7BitHaul) && (bits_ & kC1m7BitPrepareHaul) && sigma5_in_place(host)) trigger(host, kC1m7BitHaul);
    if (!(bits_ & kC1m7BitSs8) && (bits_ & kC1m7BitHaul) && event_timer_ > v.ss7b_seconds) trigger(host, kC1m7BitSs8);
}

// State 5: flares 2 and 3, SS9 near the escort target, all troopers retrieved.
void C1m7Script::update_retrieval(ScriptHost& host, double seconds) {
    const C1m7Values& v = c1m7_values();
    if (!(bits_ & kC1m7BitFlares)) {
        const double t = seconds + flare_timer_;
        flare_timer_ = float32(t);
        if (t > v.flares_seconds) trigger(host, kC1m7BitFlares);
    }
    if (!(bits_ & kC1m7BitSs9) && (bits_ & kC1m7BitFlares) && camera_near_escort_target(host))
        trigger(host, kC1m7BitSs9);
    if (!(bits_ & kC1m7BitEscortsDone) && (bits_ & kC1m7BitBoatLanded) && player_troopers_left(host) == 0) {
        host.log("C1M7: Player troopers retrieved");  // 0x5753bc
        if (!(bits_ & kC1m7BitEscortLeave)) trigger(host, kC1m7BitEscortLeave);
        state_ = 6;
    }
}

// State 6: four escorts in the zone, then the victory after 4 s.
void C1m7Script::update_escorts_leave(ScriptHost& host) {
    const C1m7Values& v = c1m7_values();
    if (!(bits_ & kC1m7BitEscortsRetrieved) && (bits_ & kC1m7BitEscortLeave) && escorts_retrieved_ == 4) {
        host.log("C1M7: Retrieval escort troopers retrieved");  // 0x575390
        bits_ |= kC1m7BitEscortsRetrieved | kC1m7BitEscortsDone;
    }
    if (!(bits_ & kC1m7BitCompleted) && (bits_ & kC1m7BitEscortsDone) && event_timer_ > v.complete_seconds)
        trigger(host, kC1m7BitCompleted);
}

// set_flag1_send_1713_4e8340: Sprechkopf mit dem STTH_DEF (Nachricht 0x1713), dann Bit 0.
void C1m7Script::play(ScriptHost& host, int number) {
    if (const C1m7Dialogue* d = c1m7_dialogue(number)) host.play_dialogue(number, dialogue_name(*d), d->def);
    bits_ |= kC1m7DialogBusy;
}

// send_72b_4add70(locale_get_string_offset(0x2c7, n)): Zeile 0x2c7 + 1 + n.
void C1m7Script::show_objective(ScriptHost& host, int n) const {
    host.status().objective = state_;
    host.show_objective(c1m7_values().objective_base + 1 + n);
}

// Schritte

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

// c1m7_init_event_icons_4d0e50: Symbol Art 2 an SS6 (+0x6c), Art 0 an RZone (+0x70).
void C1m7Script::init_event_icons(ScriptHost& host) {
    host.log("C1M7: Initialise Event icons");  // 0x575354
    signal(host, kSignalC1m7Marker,
           {.a = kC1m7MarkerDeSilvaIcon, .b = 1, .pos = host.node_position("SS6").value_or(vec3{})});
    signal(host, kSignalC1m7Marker, {.a = kC1m7MarkerRZoneIcon, .b = 1, .pos = rzone_});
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

// c1m7_wall_links_4d32d0: alle Kanten der Knoten "Wall" sperren (0) bzw. öffnen (1) (links_dir_ptr_4d3310 mit
// link_set_dir_488240).
void C1m7Script::wall_links(ScriptHost& host, Links links) {
    const bool enable = links == Links::Open;
    logf(host, "C1M7: %s Wall links", enable ? "Enabling" : "Disabling");  // 0x575a7c, 0x575aa0, 0x575a94
    nav::NavMesh* mesh = host.nav();
    if (!mesh) return;
    mesh->for_each_by_note(kC1m7Wall, [&](nav::NodeIndex n) {
        const std::vector<nav::LinkIndex> of_node = mesh->node(n).links;
        for (const nav::LinkIndex l : of_node) mesh->set_link_blocked(l, !enable);
        return true;
    });
}

// camera_control_setup_4f18b0(Augpunkt, Drehung, ...) mit einem Halt; ohne zweiten Halt (Nullzeiger) bzw. mit gleichem
// Halt bleibt die Kamera stehen.
void C1m7Script::camera_shot(ScriptHost& host, int key, double seconds) {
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

// global_5b7e84_get() != 0: der Einsatz läuft noch (vermutet: Zeiger der Steuerung, nach 0x924 bzw. dem Tod des
// Leutnants leer). Hier: kein eigener Ausgang und MissionStatus::outcome läuft.
bool C1m7Script::running(ScriptHost& host) const {
    return !finished_ && host.status().outcome == MissionOutcome::Running;
}

std::string C1m7Script::debug_state() const {
    char buf[768];
    std::snprintf(buf, sizeof buf,
                  "c1m7_zustand: %d\nc1m7_bits: 0x%08x\nc1m7_bits2: 0x%x\nc1m7_zeit: %.2f\nc1m7_dialogzeit: %.2f\n"
                  "c1m7_desilva: %u\nc1m7_zim: %u\nc1m7_sigma5: %u %u %u %u %u\nc1m7_begleiter: %d (%u %u %u %u)\n"
                  "c1m7_begleiter_zurück: %d\nc1m7_spucker_nahe: %d\nc1m7_felswand: %u\nc1m7_gehirn: %u\n"
                  "c1m7_kamerahalt: %d\nc1m7_zone: %s\nc1m7_an_bord: %zu",
                  state_, bits_, bits2_, event_timer_, dialog_timer_, desilva_, zim_, troops_[0], troops_[1],
                  troops_[2], troops_[3], troops_[4], escort_count_, escorts_[0], escorts_[1], escorts_[2], escorts_[3],
                  escorts_retrieved_, spitters_near_, rockwall_, brain_, camera_held_ ? 1 : 0,
                  rzone_found_ ? "RZone" : "-", retrieved_.size());
    return buf;
}

std::unique_ptr<MissionScript> make_c1m7_script() {
    return std::make_unique<C1m7Script>();
}

std::unique_ptr<MissionScript> make_c1m7() {
    return make_c1m7_script();
}

}  // namespace restta::mission::scripts

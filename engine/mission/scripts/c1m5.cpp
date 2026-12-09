// Missionsskript C1M5 (Paket w7-skripte-c1m4, umgestellt in w8-c1m4). Ablauf, Zielkette und Belege im Kopf von c1m5.h.
//
// Abbildung der Nachrichten des Originals (fn_4b6d20) auf die Engine (Entscheidung 13.27):
//   1 Create, 2 Destroy, 8 je Bild -> create(), destroy(), tick() (erst Ereignisse, dann on_frame())
//   0x913 Knoten betreten         -> ScriptSignal "node:<Notiz>" (MissionController), pos = Lage des Knotens
//   0x915 Landungsschiff gelandet -> DropshipLanded (Musik, +0x10 = 1, +0x04 = 0); nur die erste Landung zählt (13.27
//   c;
//                                    eine zweite setzte Ablauf und Zeit zurück, ein Zählen der Schiffe ist nicht
//                                    belegt)
//   0x916 Landungsschiff fertig   -> DropshipDone (Logzeile)
//   0x91a Terraner tot            -> UnitKilled einer Einheit der Partei Human
//   0x91c Bug tot (a5 = Typ)      -> UnitKilled einer anderen Einheit, Typ in GameEvent::a
//   0x91f Bug abgeholt (a5 = Typ) -> CaptureCollected (Fanggerät, Klasse 0xba, entry_ba_message_50de30); Fall 0 der
//                                    Bytetabelle 0x4b7da0 (Index Nachricht - 0x91f). 0x91d (BugCaptured) hat keinen
//                                    Fall.
//   0x928 Rückholung gerufen      -> RetrievalCalled (Fall 1 der Bytetabelle)
//   0x93a, 0x93b                  -> SequenceMessage (Befehle der Sequenzen ss2 und ss4)
//   0xc13 Sequenz zu Ende         -> SequenceEnded mit a = C1m5Sequence
// Ohne Gegenstück und darum nicht nachgebildet: 0x92c (Fall 2: Objekt der Klasse 0xf4 an der Landungsschiff-Instanz
// +0x44, Wirkung offen), 0x935 (Fall 3: Ziel 6 und Zone RDoor aktiv; kein Absender gefunden), 0x936 (schickt das Skript
// sich selbst bei SS1 und 0x91f, ohne Fall im Handler), 0x939 (MISSCONT nach dem Tod des Leutnants,
// state2_clear_flags_4b8200; in der Engine endet der Einsatz mit dem Tod des Leutnants), Fall 8 von +0x10 (Nachricht 2
// an sich selbst; setzt niemand). 0x917 (Rückholboot gelandet) hat keinen Fall: die Zone öffnet am Ende von Ret-in.
// Rückholzonen RDoor und CDoor wie in C1M4: RetrievalZone an mission::Retrieval (Name = Notiz der Tür, Lage = Knoten
// RZone daneben), den Zähler der Zone CDoor (table_value_not_positive_4f2cc0) zählt das Skript je Tick selbst.
#include "mission/scripts/c1m5.h"

#include "core/files.h"
#include "core/log.h"
#include "mission/scripts/c1m26_events.h"
#include "mission/scripts/scripts.h"
#include "mission/sequence_player.h"
#include "nav/nav_mesh.h"

#include <algorithm>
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

constexpr std::string_view kRZone = "RZone";  // 0x56ddcc
constexpr std::string_view kRWall = "RWall";  // 0x56ed5c
// Erster Platz des Strike-Teams im Zug (misscont_create_units_4f00e0: Einträge 0x24 bis 0x38; mission/units.h).
constexpr int kPlatoonStrikeTeamFirst = 36;

bool starts_with(std::string_view s, std::string_view p) {
    return s.size() >= p.size() && s.substr(0, p.size()) == p;
}

// Flag 0x10000 der Einheit (Knotenauslöser), vermutet wie in C1M4: menschliche, bewegliche Einheiten.
bool human_mobile(const Unit& u) {
    return u.side == Side::Human && (u.kind == UnitKind::Soldier || u.kind == UnitKind::Vehicle);
}

// Zähler der Zonen und Rückholung: Mitglieder des Strike-Teams (vermutet, Einzelheiten in c1m4.cpp).
bool zone_member(const Unit& u) {
    return u.alive() && u.has(game::units::UnitStrikeTeam);
}

nav::NodeIndex linked_rzone(const nav::NavMesh& mesh, nav::NodeIndex n) {
    if (n == nav::kNoIndex) return nav::kNoIndex;
    for (const nav::LinkIndex l : mesh.node(n).links) {
        const nav::NodeIndex o = mesh.link(l).other(n);
        if (o != nav::kNoIndex && files::iequals(mesh.node(o).note, kRZone)) return o;
    }
    return nav::kNoIndex;
}

// rzone_table_update_4f2b10: Region mit Saatknoten "RZone" bzw. "RWall" (dann dessen erste RZone).
nav::NodeIndex zone_at(const nav::NavMesh& mesh, vec3 p) {
    const auto r = mesh.region_at(p);
    if (!r) return nav::kNoIndex;
    const nav::NodeIndex seed = mesh.region(*r).node;
    if (seed == nav::kNoIndex) return nav::kNoIndex;
    const std::string& note = mesh.node(seed).note;
    if (files::iequals(note, kRZone)) return seed;
    if (files::iequals(note, kRWall)) return linked_rzone(mesh, seed);
    return nav::kNoIndex;
}

std::string dialogue_name(int number) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "C1M5_Dialogue_%d", number);
    return buf;
}

// Befehl aus SequenceMessage: Nummer des Originals, sonst (a = 0) der Befehl der .sse.
int sequence_message(const GameEvent& e) {
    if (e.a == kC1m5MsgEngineerTalk || e.a == kC1m5MsgCivsShipLand) return e.a;
    if (e.a != 0) return 0;
    if (files::iequals(e.text, kC1m5CmdEngineerTalk)) return kC1m5MsgEngineerTalk;
    if (files::iequals(e.text, kC1m5CmdCivsShipLand)) return kC1m5MsgCivsShipLand;
    return 0;
}

}  // namespace

// ---------------------------------------------------------------- Lebenslauf

// Create (Nachricht 1): Logzeilen 0x56f090 und 0x56f04c, Datenblock nullen (0x4b Wörter), Zeitgeber, Spieler nach
// +0x84, Tongruppe 0x200, sechs Objekte (0x4b7dc0), Sequenzen laden, +0x88 = 1, Modelle vorladen (retboat, Dropship,
// MedEvacBoat, captureboat: Engine), Sequenzen Initialise (mit der Kapsel) und DropShip starten, Wanzenlöcher 0x35b,
// erster Ton 0x95, Symbole, Zonen RDoor und CDoor, Zieltext 0 (Locale 0x2a7). Nicht nachgebildet (Engine):
// dispatch_73a_then_723_4ae1c0(1) und owner_flag28_bit8/bit7(0) (HUD).
void C1m5Script::create(ScriptHost& host) {
    host.log(
        "C1M5: Mission Created - Objectives are LOCATE_JOE_SMITH,LOCATE_ENGINEER,LOCATE_FAMILY,CAPTURE_HOPPER,"
        "GOTO_RZONE,FINISHED_MISSION,");                                             // 0x56f090
    host.log("C1M5: Mission Created - SS are Dropship SS2,SS3,SS4,Ret-in,Ret-out");  // 0x56f04c
    *this = C1m5Script{};
    cursor_ = host.events().next_seq();
    created_ = true;
    for (float& r : sent_rate_) r = -1.0f;
    const C1m5Values& v = c1m5_values();
    create_objects(host);
    busy_ = true;                                                   // +0x88 = 1 bis zum Ende der Sequenz DropShip
    start_sequence(host, C1m5Sequence::Initialise, capsule_);       // +0x40 mit der Kennung der Kapsel
    start_sequence(host, C1m5Sequence::DropShip);                   // +0x44
    send_bughole_control(host.events(), 2, {kC1HoleImmune, 1.0f});  // computer_state2_send_35b_4b8030
    host.play_effect(v.ambient_effect, c1m5_ambient_points()[0].pos);
    sound_timer_ = 0.0f;
    sounds_started_ = 1;
    signal(host, kSignalC1m5Icon, 0, 1, 0.0f, kNoUnit, v.icon_ss1.pos);  // Art 0 an 0x56ed98, Liste +0x110
    signal(host, kSignalC1m5Icon, 1, 0, 0.0f, kNoUnit, v.icon_ss2.pos);  // Art 2 an 0x56ed88, verborgen
    ss4_pos_ = host.node_position(kC1m5NodeSs4).value_or(vec3{});
    signal(host, kSignalC1m5Icon, 2, 0, 0.0f, kNoUnit, ss4_pos_);      // Art 2 an SS4, verborgen
    signal(host, kSignalC1m5Icon, 3, 0, 0.0f, kNoUnit, v.marker.pos);  // Liste +0x11c an 0x56ed78
    zones_[0].door = kC1m5NodeRDoor;
    zones_[1].door = kC1m5NodeCDoor;
    if (nav::NavMesh* mesh = host.nav()) {
        for (Zone& z : zones_) {
            z.node = linked_rzone(*mesh, mesh->find_by_note(z.door));
            if (z.node != nav::kNoIndex) z.pos = mesh->node(z.node).pos;
        }
    }
    zones_[0].flags = kC1m5ZoneRetrieval;  // table_add_entry_4f2a80(Zone, 1, 0)
    zones_[1].flags = kC1m5ZoneFlag80;     // table_add_entry_4f2a80(Zone, 0, 0), table_set_flag80_4f33e0
    for (int z = 0; z < 2; ++z) zone_action(host, z, RetrievalAction::Create);
    flag_fc_ = 0;
    ss4_reached_ = 0;
    show_objective(host, 0);  // locale_get_string(0x2a7)
}

// Destroy (Nachricht 2): Logzeile 0x56f114, Töne stoppen, Pioniere, Familie und Kapsel abmelden (0x114 an UNIMAN),
// Tongruppe 0x200 frei, Sequenzen freigeben, Zeitgeber löschen.
void C1m5Script::destroy(ScriptHost& host) {
    host.log("C1M5: Mission Destroyed");  // 0x56f114
    const auto drop = [&](UnitId& id) {
        if (id != kNoUnit && host.units().find(id)) host.remove(id);
        id = kNoUnit;
    };
    for (UnitId& e : engineers_) drop(e);
    drop(civilian_);
    drop(child_);
    drop(capsule_);
}

void C1m5Script::tick(ScriptHost& host, double seconds) {
    if (!created_) return;
    host.events().read(cursor_, [&](const GameEvent& e) { on_event(host, e); });
    on_frame(host, seconds);
    host.status().objective = objective_;
}

// ---------------------------------------------------------------- Nachrichten

void C1m5Script::on_event(ScriptHost& host, const GameEvent& e) {
    const C1m5Values& v = c1m5_values();
    switch (e.kind) {
        case EventKind::ScriptSignal:
            if (e.text.size() > kSignalNodePrefix.size() && starts_with(e.text, kSignalNodePrefix))
                on_node(host, e.unit, std::string_view(e.text).substr(kSignalNodePrefix.size()), e.pos);
            break;
        case EventKind::SequenceEnded:
            if (e.a >= 0 && e.a < kC1m5SequenceCount) on_sequence_end(host, static_cast<C1m5Sequence>(e.a));
            break;
        case EventKind::SequenceMessage:
            if (const int m = sequence_message(e)) on_sequence_command(host, m);
            break;
        case EventKind::DropshipLanded:
            if (landed_) break;
            landed_ = true;
            host.play_music(v.battle_music);  // 0x915: sound_stream_close_then_play_field_74_4f2330
            state_ = 1;
            time_ = 0.0f;
            break;
        case EventKind::DropshipDone:
            host.log("Dropship complete!");  // 0x56dd54 (0x916)
            break;
        case EventKind::RetrievalCalled:
            on_retrieval_called(host);
            break;
        case EventKind::RetrievalState:
            if (e.a >= 0 && e.a < static_cast<int32_t>(zones_.size())) zones_[static_cast<size_t>(e.a)].state = e.b;
            break;
        case EventKind::UnitRetrieved:
            if (e.unit != kNoUnit && std::find(retrieved_.begin(), retrieved_.end(), e.unit) == retrieved_.end())
                retrieved_.push_back(e.unit);
            break;
        case EventKind::CaptureCollected:
            // 0x91f mit a5 == 0x13 (Hopper): 0x936 an sich selbst (ohne Fall), Bit 1.
            if (e.a == v.hopper_type) bits_ |= kC1m5BitHopperCaptured;
            break;
        case EventKind::UnitKilled: {
            const Unit* u = host.units().find(e.unit);
            if (u && u->side == Side::Human) {
                on_terran_killed(host, e.unit);
            } else if (e.a == v.hopper_type) {
                spawn_hopper(host);  // 0x91c mit a5 == 0x13: neuer Hopper (dispatch_113_computer_4b80b0)
            }
            break;
        }
        default:
            break;
    }
}

// 0x913: Einheit mit Flag 0x10000 (human_mobile), sonst ohne Wirkung. Rückgabe des Originals ohne die Weitergabe an
// message_on_2_release_notify_538140 ist für die Engine ohne Bedeutung.
void C1m5Script::on_node(ScriptHost& host, UnitId unit, std::string_view note, vec3 node_pos) {
    const C1m5Values& v = c1m5_values();
    const Unit* u = host.units().find(unit);
    if (!u || !human_mobile(*u)) return;
    const bool engineer = u->type == static_cast<game::units::TypeId>(v.engineer_type);
    if (files::iequals(note, kC1m5NodeSs1)) {
        if (ss1_ || busy_) return;
        ss1_ = true;
        signal(host, kSignalC1m5Icon, 0, 0);  // list_remove_by_key_494b10(+0x100), list_delete_by_key_4f9c20(+0x110)
        signal(host, kSignalC1m5Icon, 1, 1, 0.0f, kNoUnit, v.icon_ss2.pos);  // list_set_flag1, flag20/200 (+0x114)
        host.log("[c1m5] Unit entering Fort Smith!");                        // 0x56eefc
        play(host, 0);                                                       // 0x56edf0
        objective_ = 1;
        show_objective(host, objective_);
        // Wanzenlöcher (Computer, Typ 0x22) mit Antwort 3 auf 0x34e: 0x344 (wecken), dann 0x342.
        send_bughole_control(host.events(), 3, {kC1HoleWake});
        send_bughole_control(host.events(), 3, {kC1HoleActivate});
    } else if (files::iequals(note, kC1m5NodeSs2)) {
        if (ss2_ || busy_) return;
        if (!ss1_) {
            ss1_ = true;
            signal(host, kSignalC1m5Icon, 0, 0);
        }
        busy_ = true;
        ss2_ = true;
        signal(host, kSignalC1m5Icon, 1, 0);
        signal(host, kSignalC1m5Icon, 2, 1, 0.0f, kNoUnit, ss4_pos_);
        host.log("[c1m5] Unit entering SS2 (found engineers) !");          // 0x56eecc
        start_sequence(host, C1m5Sequence::Ss2, engineers_[0], capsule_);  // +0x4c mit +0x98 und +0xcc
        show_actors(host, C1m5Sequence::Ss2, kC1m5EngineerCount);
        seq_active_ = true;
        objective_ = 2;
        show_objective(host, objective_);
    } else if (files::iequals(note, kC1m5NodeSs3)) {
        if (engineer || !ss2_ || ss3_ || family_ || busy_) return;
        host.log("[c1m5] Unit entering SS3 (see flare)!");  // 0x56eea4
        busy_ = true;
        seq_active_ = true;
        ss3_ = true;
        start_sequence(host, C1m5Sequence::Ss3);  // +0x50
        set_rate(host, C1m5Sequence::Ss3, v.flare_rate);
        // Ton 0x94 an der Fackel (Eintrag Flare01 der Sequenz ss3, +0x44). ABWEICHUNG: Die Engine liest keine
        // Sequenzen; der Ton liegt am Knoten SS3, den die Einheit betreten hat (vermutet nahe der Fackel).
        host.play_effect(v.flare_effect, node_pos);
    } else if (files::iequals(note, kC1m5NodeSs4)) {
        if (engineer || objective_ != 2 || seq_active_) return;
        ss4_reached_ = 1;
        objective_ = 3;
        show_objective(host, objective_);
    }
}

// 0x91a mit der Kennung der toten Einheit.
void C1m5Script::on_terran_killed(ScriptHost& host, UnitId unit) {
    const C1m5Values& v = c1m5_values();
    last_killed_ = unit;
    for (size_t i = 0; i < engineers_.size(); ++i) {
        if (engineers_[i] != unit || unit == kNoUnit) continue;
        // Eintrag Eng0i der Sequenz ss2 lösen (+0x90 = 0, Bits +0x40 = 4).
        send_sequence_binding(host.events(), BindingKind::Detach, kSignalC1m5SseDetach,
                              {static_cast<int32_t>(C1m5Sequence::Ss2), static_cast<int32_t>(i), unit});
        break;
    }
    if (bits_ & kC1m5BitHopperCaptured) return;
    // Hat noch ein anderer lebender der sechs Plätze ab +0x1f4 ein Fanggerät (Zugeintrag +0x88/+0x8c, Typ 0xba oder
    // 0xbb)? Die Engine trägt die Ausrüstung +0x88/+0x8c als Unit::weapons[0] und [1] ein (mission/units.cpp) und
    // zählt platoon_slot als Platz im Zug 36 bis 56 (mission/units.h kStrikeTeamFirstSlot); game/units/unit.h nennt
    // 0 bis 20. Beide Zählungen werden hier auf den Platz im Strike-Team abgebildet.
    bool capture = false;
    host.units().for_each([&](const Unit& u) {
        const int slot =
            u.platoon_slot >= kPlatoonStrikeTeamFirst ? u.platoon_slot - kPlatoonStrikeTeamFirst : u.platoon_slot;
        if (capture || !u.has(game::units::UnitStrikeTeam) || slot < 0 || slot >= v.capture_slots || u.id == unit ||
            !u.alive())
            return;
        for (int w = 0; w < 2; ++w) {
            const int t = static_cast<int>(u.weapons[static_cast<size_t>(w)].type);
            if (t >= v.capture_first && t <= v.capture_last) capture = true;
        }
    });
    if (capture) return;
    bits_ |= kC1m5BitNoCapture;
    failure_line_ = v.failure_line;  // set_string_copy_4f25b0(locale_get_string(0x2b0))
    host.set_result_text(v.failure_line);
    time_ = v.fail_start;  // +0x04 = 10: Fall 11 endet im selben Bild
    state_ = 11;
}

// 0x928 (Sonderbefehl "call retrieval" des Leutnants), ohne Prüfung des Ziels (die Freigabe des Knopfs liegt bei HUD
// und MISSCONT). ABWEICHUNG: nur einmal (+0x78 gesetzt). Das Original startet bei jedem 0x928 eine neue Instanz von
// Ret-in und überschreibt +0x58; in der Engine ist die Kennung einer Sequenz je Einsatz eindeutig (13.27 b).
void C1m5Script::on_retrieval_called(ScriptHost& host) {
    if (retrieval_called_) return;
    host.log("C1M5: called for retrieval boat");  // 0x56ee78
    busy_ = true;
    objective_ = 7;
    start_sequence(host, C1m5Sequence::RetIn);  // +0x58
    retrieval_called_ = true;
    state_ = 10;
}

// Mitglied des Strike-Teams, das lebt und nicht an Bord ist (UnitRetrieved gemeldet oder von der Rückholung verborgen).
bool C1m5Script::outside(const Unit& u) const {
    if (!zone_member(u) || u.has(game::units::UnitHidden)) return false;
    return std::find(retrieved_.begin(), retrieved_.end(), u.id) == retrieved_.end();
}

// 0xc13: +0x88 = 0, dann nach der Instanz.
void C1m5Script::on_sequence_end(ScriptHost& host, C1m5Sequence s) {
    busy_ = false;
    running_[static_cast<size_t>(s)] = false;  // Engine: Sequenz läuft nicht mehr (Debug)
    switch (s) {
        case C1m5Sequence::DropShip:
            show_objective(host, objective_);  // +0x44 = 0
            break;
        case C1m5Sequence::RetIn:
            zone_action(host, 0, RetrievalAction::Unlock);  // missioncont_unlock_rzone_4f3180(+0x120)
            objective_ = 7;
            break;
        case C1m5Sequence::Ss2:
            time_ss2_ = 0.0f;
            bits_ |= kC1m5BitSs2Ended;
            seq_active_ = false;
            break;
        case C1m5Sequence::Ss4:
            zone_action(host, 1, RetrievalAction::Deactivate);  // table_entry_deactivate_4f2da0(+0x124)
            zone_link_class(host, 1, 1);
            break;
        default:
            seq_active_ = false;
            break;  // Initialise, ss3, Ret-out: +0x80 = 0
    }
}

void C1m5Script::on_sequence_command(ScriptHost& host, int message) {
    if (message == kC1m5MsgEngineerTalk) {
        play(host, 1);  // EngineerTalk: 0x56ee08
    } else if (message == kC1m5MsgCivsShipLand) {
        zone_action(host, 1, RetrievalAction::Unlock);  // CivsShipLand
        zone_link_class(host, 1, 5);
    }
}

// Nachricht 8.
void C1m5Script::on_frame(ScriptHost& host, double seconds) {
    const C1m5Values& v = c1m5_values();
    time_ = static_cast<float>(seconds + static_cast<double>(time_));
    time3_ = static_cast<float>(seconds + static_cast<double>(time3_));
    time_ss2_ = static_cast<float>(seconds + static_cast<double>(time_ss2_));
    update_zone_counts(host);
    // Töne 0x95 nacheinander (frame_seconds_avg).
    if (sounds_started_ < kC1m5AmbientCount) {
        sound_timer_ = static_cast<float>(seconds + static_cast<double>(sound_timer_));
        if (sound_timer_ > v.sound_interval) {
            sound_timer_ = 0.0f;
            host.play_effect(v.ambient_effect, c1m5_ambient_points()[static_cast<size_t>(sounds_started_)].pos);
            ++sounds_started_;
        }
    }
    if ((bits_ & kC1m5BitSs2Ended) && !(bits_ & kC1m5BitSs2Settled) && time_ss2_ > v.ss2_reset_seconds) {
        bits_ |= kC1m5BitSs2Settled;
        ss4_reached_ = 0;
    }
    // Ziele 3 bis 7 (Sprungtabelle 0x4b7d54).
    switch (objective_) {
        case 3:
            if (!bugs_near(host, ss4_pos_, v.family_radius) && ss2_ && !family_ && !busy_) found_family(host);
            break;
        case 4:
            if (!(bits_ & kC1m5BitHopperCaptured)) break;
            signal(host, kSignalC1m5Icon, 3, 0);  // list_delete_by_key_4f9c20(+0x11c)
            objective_ = 5;
            time_ = 0.0f;
            break;
        case 5:
            if (time_ <= v.objective5_seconds) break;
            play(host, 3);  // 0x56ee48
            objective_ = 6;
            show_objective(host, objective_);
            zone_action(host, 0, RetrievalAction::Activate);  // table_entry_flag4_set_4f2d00(+0x120)
            break;
        case 7: {
            // missioncont_count_unit_4f3470 bzw. unit_count_flag_filter_497ba0: niemand mehr draußen.
            if (retout_ || busy_) break;
            int out = 0;
            host.units().for_each([&](const Unit& u) {
                if (outside(u)) ++out;
            });
            if (out > 0) break;
            host.log("Unit entering R-Zone: Ret boat out!");  // 0x56ef20
            busy_ = true;
            start_sequence(host, C1m5Sequence::RetOut);  // +0x5c
            retout_ = true;
            host.play_music(v.victory_music);  // sound_stream_close_then_play_8_4f2350
            state_ = 12;
            time_ = 0.0f;
            retout_flag_ = 1;
            break;
        }
        default:
            break;
    }
    // Ablauf +0x10 (Bytetabelle 0x4b7d80).
    switch (state_) {
        case 1:
            if (time_ > v.dropship_seconds) state_ = 2;
            break;
        case 6:
            if (time_ <= v.civil_ship_seconds) break;
            if (!(bits_ & kC1m5BitCDoorActive)) {
                bits_ |= kC1m5BitCDoorActive;
                zone_action(host, 1, RetrievalAction::Activate);
            }
            if (zones_[1].count > 0) break;  // table_value_not_positive_4f2cc0(+0x124)
            set_rate(host, C1m5Sequence::Ss4, v.civil_ship_rate);
            state_ = 7;
            break;
        case 11:
            if (time_ <= v.fail_seconds) break;
            host.finish(MissionOutcome::Lost, "Mission failed");  // 0x924 mit 2
            time_ = 0.0f;
            state_ = 2;
            break;
        case 12:
            if (time_ <= v.objective5_seconds) break;
            host.finish(MissionOutcome::Won, "Mission completed");  // 0x924 mit 1 (und 5)
            time_ = 0.0f;
            state_ = 2;
            break;
        default:
            break;
    }
}

// ---------------------------------------------------------------- Schritte

// dispatch_113_create_6_objects_4b7dc0: Spieler aus send_11b_49adc0, Lage (0, 0, -100) bzw. die Kapsel (0, 0, -300);
// die Sequenzen bringen sie an ihren Platz (die Kapsel Initialise an "PodDoor_B", Pioniere und Familie ss2 und ss4).
// Gelöschte Bits in +0x18 (0x10000000, 0x400000 ...), die Kinder +0xc4 der Pioniere und die Nachricht 0x23c an die
// Kapsel haben kein Gegenstück. Die Engine setzt neue Einheiten auf den Boden, darum stehen Pioniere und Familie bis zu
// ihrer Sequenz verborgen (UnitHidden: nicht gezeichnet, kein Ziel) statt unter der Karte; die Kapsel nimmt keinen
// Schaden (ohne 0x400000 vermutet kein Ziel).
void C1m5Script::create_objects(ScriptHost& host) {
    const C1m5Values& v = c1m5_values();
    const auto spawn = [&](int type, float z) {
        SpawnRequest req;
        req.type = static_cast<game::units::TypeId>(type);
        req.side = Side::Human;
        req.position = {0.0f, 0.0f, z};
        return host.spawn(req);
    };
    for (UnitId& e : engineers_) e = spawn(v.engineer_type, v.object_depth);
    civilian_ = spawn(v.civilian_type, v.object_depth);
    child_ = spawn(v.child_type, v.object_depth);
    capsule_ = spawn(v.capsule_type, v.capsule_depth);
    for (int i = 0; i < kC1m5ActorCount; ++i)
        if (Unit* u = host.units().find(actor_unit(i))) u->flags |= game::units::UnitHidden | game::units::UnitNoSelect;
    if (Unit* u = host.units().find(capsule_)) u->flags |= game::units::UnitNoSelect | game::units::UnitInvulnerable;
}

UnitId C1m5Script::actor_unit(int i) const {
    if (i < kC1m5EngineerCount) return engineers_[static_cast<size_t>(i)];
    return i == kC1m5EngineerCount ? civilian_ : child_;
}

void C1m5Script::show_actors(ScriptHost& host, C1m5Sequence s, int count) {
    for (int i = 0; i < count; ++i) {
        const UnitId id = actor_unit(i);
        Unit* u = host.units().find(id);
        if (!u || !u->alive()) continue;
        u->flags &= ~static_cast<uint32_t>(game::units::UnitHidden);
        send_sequence_binding(host.events(), BindingKind::Attach, kSignalC1m5SseAttach,
                              {static_cast<int32_t>(s), i, id});
    }
}

// dispatch_113_computer_4b80b0: Hopper für "Computer" bei (192, 484, rand() % 100 + 250).
void C1m5Script::spawn_hopper(ScriptHost& host) {
    const C1m5Values& v = c1m5_values();
    SpawnRequest req;
    req.type = static_cast<game::units::TypeId>(v.hopper_type);
    req.side = Side::Computer;
    req.position = v.hopper_position;
    req.position.z = static_cast<float>(host.rng().next() % 100) + v.hopper_height;
    host.spawn(req);
}

// Ziel 3: "[c1m5] Unit entering SS4 (found family)!" (Zweig L_4b72f3).
void C1m5Script::found_family(ScriptHost& host) {
    signal(host, kSignalC1m5Icon, 2, 0);  // list_remove_by_key_494b10(+0x108), list_delete_by_key_4f9c20(+0x118)
    busy_ = true;
    host.log("[c1m5] Unit entering SS4 (found family)!");               // 0x56ef48
    play(host, 2);                                                      // 0x56ee20
    start_sequence(host, C1m5Sequence::Ss4, engineers_[0], civilian_);  // +0x54 mit +0x98 und +0xbc
    show_actors(host, C1m5Sequence::Ss4, kC1m5ActorCount);
    family_ = true;
    time_ = 0.0f;
    state_ = 6;
    flag_fc_ = 1;
    send_bughole_control(host.events(), 2, {kC1HoleActivate});                     // computer_state2_send_342_4b8180
    signal(host, kSignalC1m5Icon, 3, 1, 0.0f, kNoUnit, c1m5_values().marker.pos);  // flag20/200 (+0x11c)
    objective_ = 4;
    spawn_hopper(host);
    spawn_hopper(host);
    spawn_hopper(host);
    show_objective(host, objective_);
}

// grid_visit_collect_4f1610(pos, 10, 0x400000, 0x10140cc, 0) mit grid_find_near_4f1680: irgendein Objekt der Maske im
// Abstand (3D) höchstens radius. Vermutet: 0x400000 = im Objektraster, die Ausschlussmaske 0x10140cc enthält 0x10000
// (menschliche Einheiten, Knotenauslöser); gezählt werden darum lebende Bugs des Computers.
bool C1m5Script::bugs_near(ScriptHost& host, vec3 p, float radius) const {
    bool near = false;
    const float r2 = radius * radius;
    host.units().for_each([&](const Unit& u) {
        if (near || !u.alive() || u.side != Side::Computer || u.kind != UnitKind::Bug) return;
        const vec3 d = u.position - p;
        if (!(dot(d, d) > r2)) near = true;
    });
    return near;
}

// table_instance_new_1f_51ba50(Sequenz, b, c): b und c sind die Darsteller (unit, other); Kamera nach der Datei
// (13.28).
void C1m5Script::start_sequence(ScriptHost& host, C1m5Sequence s, UnitId unit, UnitId other) {
    const C1m5SequenceFile& f = c1m5_sequences()[static_cast<size_t>(s)];
    running_[static_cast<size_t>(s)] = true;
    (void)mission::start_sequence(host.events(), static_cast<int32_t>(s), f.path, f.camera ? game::kSequenceCamera : 0,
                                  unit, other);
}

// field30_exchangef_51cbf0: Wiedergaberate; die Engine meldet nur Änderungen.
void C1m5Script::set_rate(ScriptHost& host, C1m5Sequence s, float rate) {
    float& sent = sent_rate_[static_cast<size_t>(s)];
    if (sent == rate) return;
    sent = rate;
    GameEvent e;
    e.kind = EventKind::SequenceRate;
    e.a = static_cast<int32_t>(s);
    e.value = rate;
    host.events().push(std::move(e));
}

// Tabelle 0x5b8620 von MISSCONT: Spiegelung der Flags und RetrievalZone an die Rückholung (Name = Notiz der Tür, Lage =
// Knoten RZone, Schalter des Eintrags nur bei Create).
void C1m5Script::zone_action(ScriptHost& host, int index, RetrievalAction a) {
    Zone& z = zones_[static_cast<size_t>(index)];
    switch (a) {
        case RetrievalAction::Activate:
            z.flags |= 0x4;
            break;
        case RetrievalAction::Deactivate:
            z.flags &= ~0x4u;
            break;
        case RetrievalAction::Lock:
            z.flags |= 0x10;
            break;
        case RetrievalAction::Unlock:
            z.flags |= 0x20;
            break;
        case RetrievalAction::Create:
            break;
        default:
            break;
    }
    (void)mission::retrieval_zone(host.events(), a, z.door, z.pos,
                                  a == RetrievalAction::Create ? static_cast<int32_t>(z.flags) : 0);
}

void C1m5Script::zone_link_class(ScriptHost& host, int index, int cost_class) {
    nav::NavMesh* mesh = host.nav();
    const Zone& z = zones_[static_cast<size_t>(index)];
    if (!mesh || z.node == nav::kNoIndex) return;
    const std::vector<nav::LinkIndex> links = mesh->node(z.node).links;
    for (const nav::LinkIndex l : links) {
        const nav::NodeIndex o = mesh->link(l).other(z.node);
        if (o != nav::kNoIndex && files::iequals(mesh->node(o).note, kRWall)) continue;
        mesh->set_link_class(l, cost_class);
    }
}

void C1m5Script::update_zone_counts(ScriptHost& host) {
    const nav::NavMesh* mesh = host.nav();
    for (Zone& z : zones_) z.count = 0;
    if (!mesh) return;
    host.units().for_each([&](const Unit& u) {
        if (!zone_member(u)) return;
        const nav::NodeIndex n = zone_at(*mesh, u.position);
        if (n == nav::kNoIndex) return;
        for (Zone& z : zones_)
            if (z.node == n) ++z.count;
    });
}

void C1m5Script::play(ScriptHost& host, int index) {
    const C1m5Dialogue& d = c1m5_dialogues()[static_cast<size_t>(index)];
    host.play_dialogue(d.number, dialogue_name(d.number), d.def);
}

void C1m5Script::show_objective(ScriptHost& host, int n) {
    host.status().objective = objective_;
    host.show_objective(c1m5_values().objective_base + 1 + n);
}

void C1m5Script::signal(ScriptHost& host, std::string_view text, int32_t a, int32_t b, float value, UnitId unit,
                        vec3 pos, UnitId other) {
    GameEvent e;
    e.kind = EventKind::ScriptSignal;
    e.text = std::string(text);
    e.a = a;
    e.b = b;
    e.value = value;
    e.unit = unit;
    e.other = other;
    e.pos = pos;
    host.events().push(std::move(e));
}

std::string C1m5Script::debug_state() const {
    char buf[896];
    std::snprintf(buf, sizeof buf,
                  "c1m5_ablauf: %d\nc1m5_bits: 0x%02x\nc1m5_zeit: %.2f\nc1m5_belegt: %d\nc1m5_sequenz_aktiv: %d\n"
                  "c1m5_knoten: ss1 %d ss2 %d ss3 %d ss4 %d\nc1m5_familie: %d\nc1m5_landung: %d\n"
                  "c1m5_rückholung: %d ret_out %d an_bord %d\n"
                  "c1m5_pioniere: %u %u %u\nc1m5_familie_einheiten: %u %u\nc1m5_kapsel: %u\nc1m5_töne: %d\n"
                  "c1m5_grund: %d\nc1m5_zonen: rdoor 0x%02x/%d/%d cdoor 0x%02x/%d/%d\n"
                  "c1m5_sequenzen: init %d dropship %d ss2 %d ss3 %d ss4 %d retin %d retout %d",
                  state_, bits_, static_cast<double>(time_), busy_ ? 1 : 0, seq_active_ ? 1 : 0, ss1_ ? 1 : 0,
                  ss2_ ? 1 : 0, ss3_ ? 1 : 0, ss4_reached_, family_ ? 1 : 0, landed_ ? 1 : 0, retrieval_called_ ? 1 : 0,
                  retout_ ? 1 : 0, static_cast<int>(retrieved_.size()), engineers_[0], engineers_[1], engineers_[2],
                  civilian_, child_, capsule_, sounds_started_, failure_line_, zones_[0].flags, zones_[0].count,
                  zones_[0].state, zones_[1].flags, zones_[1].count, zones_[1].state, running_[0] ? 1 : 0,
                  running_[1] ? 1 : 0, running_[2] ? 1 : 0, running_[3] ? 1 : 0, running_[4] ? 1 : 0,
                  running_[5] ? 1 : 0, running_[6] ? 1 : 0);
    return buf;
}

std::unique_ptr<MissionScript> make_c1m5() {
    return std::make_unique<C1m5Script>();
}

}  // namespace restta::mission::scripts

// Missionsskript C1M4 (Paket w7-skripte-c1m4, umgestellt in w8-c1m4). Ablauf, Zielkette und Belege im Kopf von c1m4.h.
//
// Abbildung der Nachrichten des Originals (fn_4b5460) auf die Engine (Entscheidung 13.27):
//   1 Create                      -> create()
//   2 Destroy                     -> destroy()
//   8 je Bild                     -> tick(): erst alle neuen Ereignisse, dann on_frame()
//   0x10 Zeichnen                 -> nicht nachgebildet (Billboards der Transporter, billboard_quad_draw_4b67e0, nur
//                                    solange +0xe0 gesetzt ist; Debug "c1m4_billboards")
//   0x913 Knoten betreten         -> ScriptSignal "node:<Notiz>" (MissionController, mission/script.h)
//   0x915 Landungsschiff gelandet -> DropshipLanded (Musik des Levels); nur die erste Landung zählt (13.27 c: das
//                                    Original wertet 0x915 hier nur für die Musik aus, ein Zählen der Schiffe ist
//                                    nicht belegt; die Tabellenlandung und das Objekt SSDropShip melden beide)
//   0x916 Landungsschiff fertig   -> DropshipDone (nur Logzeile)
//   0x919 Leutnant tot            -> UnitKilled einer Einheit mit UnitLeader (MISSCONT schickt 0x919 einmal, wenn der
//                                    Führer vom Typ 0x60, 0x61, 0x66, 0x67 nicht mehr lebt, fn_4edb00 L_4ef08a)
//   0x91a Terraner tot (a4 = Kennung) -> UnitKilled einer Einheit der Partei Human oder eines Transporters
//   0x928 Rückholung gerufen      -> RetrievalCalled
//   0x92b Transporter fahren/halten -> SpecialCommand mit a = kC1m4SpecialTruck, b = neuer Stand des Umschalters
//                                    (den hält das HUD, c1m4_toggle_truck_flag_4ae500)
//   0x93a bis 0x93d               -> SequenceMessage (Befehle der Sequenz Transports, ssc1m4ss1_message_5013d0)
//   0xc13 Sequenz zu Ende         -> SequenceEnded mit a = C1m4Sequence
// Ohne Gegenstück und darum nicht nachgebildet: 0x92c (Objekt der Klasse 0xf4 an der Landungsschiff-Instanz,
// event_cb_dl_dr_msg92c, Wirkung offen), 0x935 (Ziel 3 und Rückholzone aktiv; kein Absender gefunden), 0x936 (schickt
// das Skript sich selbst bei 0x93a, ohne Fall im Handler), 0x939 (MISSCONT bei 0x1016 Zustand 5 nach dem Tod des
// Leutnants, mission_transports_launch_4b6a60 legt die Transporter neu an; in der Engine endet der Einsatz mit dem Tod
// des Leutnants, die Nachricht kommt nie). 0x917 (Rückholboot gelandet) wertet C1M4 nicht aus (kein Fall in fn_4b5460):
// die Zone öffnet am Ende der Sequenz RetIN.
//
// Rückholzonen: Das Original führt sie in MISSCONT (Tabelle 0x5b8620, Zähler +0x08 über rzone_table_update_4f2b10 beim
// Wechsel der Region einer Einheit mit Flag 0x10000). In der Engine führt sie mission::Retrieval; das Skript schickt
// RetrievalZone (Name der Zone = Notiz der Tür, Lage = Knoten RZone daneben, wie die Tabelle des Originals den Knoten
// aus node_find_rzone_4b8230 speichert). Den Zähler der Zonen T1DOOR/T2DOOR (table_value_not_positive_4f2cc0) liefert
// die Rückholung nicht als Ereignis; das Skript zählt ihn je Tick selbst aus der Region unter jeder Einheit (gleiches
// Ergebnis wie das Mitzählen beim Wechsel) und hält dafür eine kleine Spiegelung der drei Zonen mit den Flags des
// Originals.
#include "mission/scripts/c1m4.h"

#include "core/files.h"
#include "core/log.h"
#include "mission/scripts/c1m26_events.h"
#include "mission/scripts/script_support.h"
#include "mission/scripts/scripts.h"
#include "mission/sequence_player.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace restta::mission::scripts {

namespace {

// Bit 0x400000 der Transporter: abgestellt sichtbar, aber weder Ziel noch verwundbar (Art Object: die Zielwahl von
// Bugs, Waffen und Wanzenlöchern und die Bewegung übergehen sie). Wählbar sind sie nie.
enum class Parking : uint8_t { Driving, Parked };
void set_truck_parked(ScriptHost& host, UnitId id, Parking parking) {
    Unit* u = host.units().find(id);
    if (!u) return;
    const bool parked = parking == Parking::Parked;
    u->kind = parked ? game::units::UnitKind::Object : game::units::UnitKind::Vehicle;
    u->flags |= game::units::UnitNoSelect;
    if (parked)
        u->flags |= game::units::UnitInvulnerable;
    else
        u->flags &= ~static_cast<uint32_t>(game::units::UnitInvulnerable);
}

// link_dir0_if_cb_4b6670 (Create) bzw. link_dir1_if_cb_4b6690 (Abfahrt) für alle Kanten von truck1..3.
void truck_links(ScriptHost& host, Links links) {
    for (const C1m4Transport& t : c1m4_transports()) set_node_links(host, t.node, links);
}

std::string dialogue_name(int number) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "C1M4_Dialogue_%d", number);
    return buf;
}

// Befehl der Sequenz Transports aus SequenceMessage: Nummer des Originals, sonst (a = 0) der Befehl der .sse.
int transports_message(const GameEvent& e) {
    if (e.a >= kC1m4MsgStopTrucks && e.a <= kC1m4MsgPickupTrucksGone) return e.a;
    if (e.a != 0) return 0;
    if (files::iequals(e.text, kC1m4CmdStopTrucks)) return kC1m4MsgStopTrucks;
    if (files::iequals(e.text, kC1m4CmdCargoShipsLand)) return kC1m4MsgCargoShipsLand;
    if (files::iequals(e.text, kC1m4CmdPickupTrucks)) return kC1m4MsgPickupTrucks;
    if (files::iequals(e.text, kC1m4CmdPickupTrucksGone)) return kC1m4MsgPickupTrucksGone;
    return 0;
}

}  // namespace

// Lebenslauf

// Create (Nachricht 1): Logzeilen 0x56ec1c und 0x56ebd0, Datenblock nullen (rep stosd 0x3d Wörter), +0xcc = -1,
// Sequenzen laden, Modelle vorladen (retboat, Dropship, MedEvacBoat, captureboat, cargo: gehört der Engine), +0x50 = 0,
// +0x8c = 3, Sequenz init starten, drei Transporter anlegen, +0x6c = -1, Tongruppe 0x100, Sequenz DropShip starten,
// Symbol an SS1, Töne an FEN1/FEN2, Kanten um truck1..3 sperren, Zonen RDOOR/T1DOOR/T2DOOR, Zieltext 0.
// Nicht nachgebildet (Engine): HUD-Schalter owner_flag28_bit8/bit7 (0), load_truck_sprites_4b66b0 (Billboards),
// node_acquire_491fa0 (+0xd4), timer_add_537610 (Nachricht 8 kommt als tick()).
void C1m4Script::create(ScriptHost& host) {
    host.log(
        "C1M4: Mission Created - Objectives are Locate Munitions Facility,Escort Roscoe To The Airport,"
        "Goto Retrieval Zone,Finished Mission,Mission Failed,");                             // 0x56ec1c
    host.log("C1M4: Mission Created - SS are Dropship, Transport trucks, Ret-in, Ret-out");  // 0x56ebd0
    *this = C1m4Script{};
    cursor_ = host.events().next_seq();
    created_ = true;
    for (float& r : sent_rate_) r = -1.0f;
    const C1m4Values& v = c1m4_values();
    objective_ = 0;
    trucks_left_ = v.trucks;
    start_sequence(host, C1m4Sequence::Init);  // +0x40
    // Transporter (dispatch_113_49ade0 mit Typ 0xc9, Spieler aus send_11b_49adc0): Lage und Drehung kommen im Original
    // aus den Einträgen MITransport12/13/15 der Sequenz c1m4_init.SSE (+0x44, Quaternion +0x50 dreht (0, -1, 0)), hier
    // aus c1m4_transports() mit Blick zum Lenkpunkt. Sie stehen von Anfang an sichtbar am Depot.
    for (size_t i = 0; i < trucks_.size(); ++i) {
        const C1m4Transport& t = c1m4_transports()[i];
        SpawnRequest req;
        req.type = static_cast<game::units::TypeId>(v.transport_type);
        req.side = game::units::Side::Human;
        req.position = t.start;
        req.yaw = std::atan2(t.steer.y - t.start.y, t.steer.x - t.start.x);
        trucks_[i] = host.spawn(req);
        // Flags +0x18 &= ~0x400000. Vermutet: Bit 0x400000 = im Objektraster (grid_visit_collect_4f1610 fragt mit
        // dieser Maske ab, C1M5); ohne es findet keine Zielwahl und kein Geschoss den Transporter.
        set_truck_parked(host, trucks_[i], Parking::Parked);
    }
    pending_ = -1;
    start_sequence(host, C1m4Sequence::DropShip);  // +0x3c
    time_ = 0.0;
    never_set_20_ = 0;
    if (const auto ss1 = host.node_position(kC1m4NodeSs1)) signal(host, kSignalC1m4Icon, {.a = 0, .b = 1, .pos = *ss1});
    if (const auto p = host.node_position(kC1m4NodeFen1)) host.play_effect(v.fence_effect, *p);
    if (const auto p = host.node_position(kC1m4NodeFen2)) host.play_effect(v.fence_effect, *p);
    truck_links(host, Links::Blocked);
    zones_[0].door = kC1m4NodeRDoor;
    zones_[1].door = kC1m4NodeT1Door;
    zones_[2].door = kC1m4NodeT2Door;
    c1_find_zone_nodes(host, zones_);
    zones_[0].flags = kZoneRetrieval;  // table_add_entry_4f2a80(Zone, 1, 0)
    zones_[1].flags = kZoneFlag80;     // table_add_entry_4f2a80(Zone, 0, 0), table_set_flag80_4f33e0
    zones_[2].flags = kZoneFlag80;
    for (int z = 0; z < 3; ++z) zone_action(host, z, RetrievalAction::Create);
    // Marke an T2DOOR, angelegt verborgen (+0xb0)
    signal(host, kSignalC1m4Icon, {.a = 1, .b = 0, .pos = zones_[2].pos});
    show_objective(host, objective_);
    ramp_ = 4;
    rate_ = 0.0f;
    host.status().objective = objective_;
}

// Destroy (Nachricht 2): Logzeile 0x56ecb0, Tongruppe 0x100 frei, Transporter abmelden (0x114 an UNIMAN), Sequenzen
// freigeben, Zeitgeber löschen. Ton, Sequenzen und Modelle räumt die Engine.
void C1m4Script::destroy(ScriptHost& host) {
    host.log("C1M4: Mission destroyed");  // 0x56ecb0
    for (UnitId& t : trucks_) {
        if (t != kNoUnit && host.units().find(t)) host.remove(t);
        t = kNoUnit;
    }
}

void C1m4Script::tick(ScriptHost& host, double seconds) {
    if (!created_) return;
    host.events().read(cursor_, [&](const GameEvent& e) { on_event(host, e); });
    on_frame(host, seconds);
    host.status().objective = objective_;
}

// Nachrichten

void C1m4Script::on_event(ScriptHost& host, const GameEvent& e) {
    c1_track_retrieval(e, zones_, retrieved_);  // RetrievalState, UnitRetrieved
    switch (e.kind) {
        case EventKind::ScriptSignal:
            if (const std::string_view note = c1_node_note(e.text); !note.empty()) on_node(host, e.unit, note);
            break;
        case EventKind::SequenceEnded:
            // 0xc13 mit der Instanz (Vergleich mit den Zeigern +0x28 bis +0x38); Kennung = C1m4Sequence.
            if (e.a >= 0 && e.a < kC1m4SequenceCount) on_sequence_end(host, static_cast<C1m4Sequence>(e.a));
            break;
        case EventKind::SequenceMessage:
            if (const int m = transports_message(e)) on_sequence_command(host, m);
            break;
        case EventKind::DropshipLanded:
            if (landed_) break;
            landed_ = true;
            host.play_music(c1m4_values().battle_music);  // 0x915: sound_stream_close_then_play_field_74_4f2330
            break;
        case EventKind::DropshipDone:
            host.log("Dropship complete!");  // 0x56dd54 (0x916)
            break;
        case EventKind::RetrievalCalled:
            on_retrieval_called(host);
            break;
        case EventKind::SpecialCommand:
            // 0x92b vom Knopf "move/stop the truck" (c1m4_toggle_truck_flag_4ae500, im HUD nur im Sondermodus 0x1000).
            if (e.a != kC1m4SpecialTruck) break;
            truck_drive_ = e.b != 0;
            on_truck_button(truck_drive_ ? TruckButton::Go : TruckButton::Stop);
            break;
        case EventKind::UnitKilled:
            on_unit_killed(host, e);
            break;
        default:
            break;
    }
}

void C1m4Script::on_unit_killed(ScriptHost& host, const GameEvent& e) {
    const Unit* u = host.units().find(e.unit);
    bool truck = false;
    for (const UnitId t : trucks_) truck = truck || (t != kNoUnit && t == e.unit);
    if (truck || (u && u->side == game::units::Side::Human)) on_terran_killed(host, e.unit);
    // 0x919: Transporter halten sofort (+0xc4 = 0), außer in Ziel 2.
    if (u && u->has(game::units::UnitLeader) && objective_ != 2) {
        ramp_ = 2;
        rate_ = 0.0f;
    }
}

// 0x913: Nur Einheiten mit Flag 0x10000 (human_mobile); das Original liest das Flag auch ohne Einheit (Absturz).
// ABWEICHUNG: ohne Einheit keine Wirkung.
void C1m4Script::on_node(ScriptHost& host, UnitId unit, std::string_view note) {
    const Unit* u = host.units().find(unit);
    if (!u || !c1_human_mobile(*u)) return;
    if (!files::iequals(note, kC1m4NodeSs1)) return;  // 0x5690b8
    if (objective_ != 0 || u->type == static_cast<game::units::TypeId>(c1m4_values().transport_type)) return;
    if (pending_flags_[0] != 0) return;
    host.log("C1M4: SS1 Dialog activated");  // 0x56ea98
    play(host, 0);                           // 0x56e9e8
    pending_flags_[0] = 1;
    pending_timer_ = c1m4_values().trucks_delay_seconds;  // +0x70 = 15.0
    signal(host, kSignalC1m4Icon, {.a = 0, .b = 0});      // list_remove_by_key_494b10, list_delete_by_key_4f9c20
    signal(host, kSignalC1m4Icon, {.a = 1, .b = 1, .pos = zones_[2].pos});  // list_entry_set_flag20/200 (+0xb0)
}

// 0x91a mit der Kennung der toten Einheit (global_5b7e84 = Spieler vorhanden, hier immer).
void C1m4Script::on_terran_killed(ScriptHost& host, UnitId unit) {
    const C1m4Values& v = c1m4_values();
    const auto at_unit = [&](UnitId id) -> std::optional<vec3> {
        if (const Unit* u = host.units().find(id)) return u->position;
        return std::nullopt;
    };
    if (unit != kNoUnit && unit == trucks_[2]) {
        // Roscoe (MITransport15, +0x7c): Ton 0x30e, vom Eintrag lösen, Grund der Niederlage Locale 0x2a5
        // (set_string_copy_4f25b0; in der Engine der Ergebnistext für die Nachbesprechung).
        host.play_effect(v.truck_lost_effect, at_unit(unit));
        detach_truck(host, 2);
        failure_line_ = v.failure_line;
        host.set_result_text(v.failure_line);
        // ORIGINAL: +0x20 wird nur in Create genullt, der Weg in die Niederlage ist also nie gesperrt (Test).
        if (never_set_20_ == 0) {
            time_ = 0.0;
            end_state_ = 3;
        }
        ramp_ = 2;
        rate_ = 0.0f;
        return;
    }
    for (size_t i = 0; i < trucks_.size(); ++i) {
        if (unit == kNoUnit || trucks_[i] != unit) continue;
        --trucks_left_;
        host.play_effect(v.truck_lost_effect, at_unit(unit));
        detach_truck(host, static_cast<int>(i));
        // Flags +0x18: Bit 0x400000 aus, 0x40 an und Nachricht 0x1c15 (Bedeutung offen). Vermutet: das Wrack
        // verschwindet (UnitHidden).
        if (Unit* t = host.units().find(unit)) t->flags |= game::units::UnitHidden;
        if (pending_ >= 0) continue;
        if (trucks_left_ == 2)
            play(host, 1);  // 0x56ea00
        else if (trucks_left_ == 1)
            play(host, 2);  // 0x56ea18
        pending_ = static_cast<int>(i);
        pending_timer_ = v.lost_truck_seconds;  // +0x70 = 5.0
    }
}

// 0x92b: nur mit laufender Sequenz Transports (+0x44); a4 != 0 anfahren, sonst bremsen.
void C1m4Script::on_truck_button(TruckButton button) {
    if (!running_[static_cast<size_t>(C1m4Sequence::Transports)]) return;
    ramp_ = button == TruckButton::Go ? 1 : 2;
}

// 0xc13 mit der Sequenz (Vergleich mit den Zeigern +0x28 bis +0x38).
void C1m4Script::on_sequence_end(ScriptHost& host, C1m4Sequence s) {
    running_[static_cast<size_t>(s)] = false;  // Engine: Sequenz läuft nicht mehr (Debug)
    switch (s) {
        case C1m4Sequence::DropShip:
            show_objective(host, objective_);
            end_state_ = 0;  // +0x3c = 0
            break;
        case C1m4Sequence::RetIn:
            zone_action(host, 0, RetrievalAction::Unlock);  // missioncont_unlock_rzone_4f3180(+0xe8)
            objective_ = 4;
            break;
        case C1m4Sequence::Transports:
            break;  // +0x44 = 0: der Truck-Knopf wirkt nicht mehr
        default:
            break;  // init und RetOUT ohne Wirkung
    }
}

// Befehle der Sequenz Transports (ssc1m4ss1_message_5013d0 0xc14: Befehl 2 bis 5 -> 0x93a bis 0x93d an 0x5b7ec8).
void C1m4Script::on_sequence_command(ScriptHost& host, int message) {
    switch (message) {
        case kC1m4MsgStopTrucks:
            draw_trucks_ = false;
            set_truck_mode(host, TruckMode::Off);
            objective_ = 2;
            if (running_[static_cast<size_t>(C1m4Sequence::Transports)]) set_rate(host, C1m4Sequence::Transports, 0.0f);
            play(host, 3);  // 0x56ea30
            zone_action(host, 1, RetrievalAction::Activate);
            zone_action(host, 2, RetrievalAction::Activate);
            return;
        case kC1m4MsgCargoShipsLand:
            zone_action(host, 1, RetrievalAction::Unlock);
            zone_action(host, 2, RetrievalAction::Unlock);
            zone_link_class(host, 1, 5);
            zone_link_class(host, 2, 5);
            return;
        case kC1m4MsgPickupTrucks: {
            signal(host, kSignalC1m4Icon, {.a = 1, .b = 0});  // list_delete_by_key_4f9c20(+0xb0)
            // Einträge der Sequenz Transports lösen (+0x90 = 0, Bits 0..2 aus), dann jeden Transporter: 0x216, 0x1c15,
            // Bit 0x400000 aus, 0x114 an UNIMAN (abmelden).
            for (size_t i = 0; i < trucks_.size(); ++i) detach_truck(host, static_cast<int>(i));
            for (UnitId& t : trucks_) {
                if (t != kNoUnit && host.units().find(t)) host.remove(t);
                t = kNoUnit;
            }
            truck_sound_ = false;  // sample_stop_4f4c70(+0xcc)
            bits_ |= kC1m4BitTrucksPicked;
            return;
        }
        case kC1m4MsgPickupTrucksGone:
            if (objective_ != 2) return;
            objective_ = 3;
            show_objective(host, 3);
            zone_action(host, 0, RetrievalAction::Activate);
            zone_action(host, 1, RetrievalAction::Deactivate);
            zone_action(host, 2, RetrievalAction::Deactivate);
            zone_link_class(host, 1, 1);
            zone_link_class(host, 2, 1);
            return;
        default:
            return;
    }
}

// 0x928 (Sonderbefehl "call retrieval" des Leutnants): Sequenz RetIN, Instanz nach +0x48, ohne Prüfung des Ziels.
// ABWEICHUNG: nur einmal. Das Original startet bei jedem 0x928 eine neue Instanz und überschreibt +0x48; die Freigabe
// des Knopfs endet erst mit dem Öffnen der Zone. In der Engine muss die Kennung einer Sequenz je Einsatz eindeutig sein
// (13.27 b), ein zweites Boot ohne Ende-Meldung des ersten hätte keinen Nutzen.
void C1m4Script::on_retrieval_called(ScriptHost& host) {
    if (retrieval_called_) return;
    retrieval_called_ = true;
    start_sequence(host, C1m4Sequence::RetIn);
}

// Nachricht 8: Zeit, Zonen T1/T2, Rampe der Sequenz Transports, Rückholung, anstehende Ereignisse, Ende.
void C1m4Script::on_frame(ScriptHost& host, double seconds) {
    time_ = float32(time_ + seconds);
    time2_ = float32(time2_ + seconds);
    c1_update_zone_counts(host, zones_);
    lock_cargo_zones(host);
    // Ton 0x30d folgt dem dritten Transporter (sound_set_entry_vec3_4f55d0): Ton der Engine, nicht nachgebildet.
    if (running_[static_cast<size_t>(C1m4Sequence::Transports)]) ramp_rate(host);
    if (objective_ == 4) check_player_units(host);
    update_pending(host, seconds);
    update_end(host);
}

// table_value_not_positive_4f2cc0 für T1/T2: kein Soldat mehr in den Landezonen der Frachter.
void C1m4Script::lock_cargo_zones(ScriptHost& host) {
    if (objective_ != 2 || (bits_ & kC1m4BitZonesLocked) || zones_[1].count > 0 || zones_[2].count > 0) return;
    bits_ |= kC1m4BitZonesLocked;
    zone_action(host, 1, RetrievalAction::Lock);
    zone_action(host, 2, RetrievalAction::Lock);
    if (running_[static_cast<size_t>(C1m4Sequence::Transports)])
        set_rate(host, C1m4Sequence::Transports, c1m4_values().cruise_rate);
    ramp_ = 1;
}

// ORIGINAL: Die Rampe wächst mit der Zeit +0x04 seit dem letzten Nullen, nicht mit der Bildzeit (Test).
void C1m4Script::ramp_rate(ScriptHost& host) {
    const C1m4Values& v = c1m4_values();
    const double step = time_ * static_cast<double>(v.ramp_factor);
    if (ramp_ == 1) {
        if (rate_ < v.cruise_rate) {
            if (rate_ < 0.0f) rate_ = 0.0f;
            set_rate(host, C1m4Sequence::Transports, rate_);
            rate_ = static_cast<float>(step + static_cast<double>(rate_));
        } else {
            rate_ = v.cruise_rate;
            ramp_ = 8;
            set_rate(host, C1m4Sequence::Transports, v.cruise_rate);
        }
    } else if (ramp_ == 2) {
        if (rate_ > 0.0f) {
            set_rate(host, C1m4Sequence::Transports, rate_);
            rate_ = static_cast<float>(static_cast<double>(rate_) - step);
        } else {
            rate_ = 0.0f;
            ramp_ = 4;
            set_rate(host, C1m4Sequence::Transports, 0.0f);
        }
    }
}

// Anstehende Ereignisse (+0x54 bis +0x68, Zeiger +0x6c, Zeit +0x70 mit frame_seconds_avg).
void C1m4Script::update_pending(ScriptHost& host, double seconds) {
    if (pending_ < 0) {
        select_first_one();
        return;
    }
    pending_timer_ = float32(pending_timer_ - seconds);
    if (pending_timer_ >= 0.0f) return;
    // ORIGINAL: Auch der Verlust des ersten Transporters (Index 0) vor der Abfahrt startet nach 5 s die Abfahrt.
    if (pending_ == 0 && objective_ != 1 && !(bits_ & kC1m4BitTrucksActivated)) activate_trucks(host);
    pending_flags_[static_cast<size_t>(pending_)] = 0;
    select_first_one();
}

// Ende (+0xd0, Sprungtabelle 0x4b6500). Fall 2 (Nachricht 2 an sich selbst) setzt niemand.
void C1m4Script::update_end(ScriptHost& host) {
    const C1m4Values& v = c1m4_values();
    switch (end_state_) {
        case 0:
            end_state_ = 1;
            break;
        case 3:
            if (time_ > v.fail_seconds) {
                host.finish(MissionOutcome::Lost, "Mission failed");  // 0x924 mit 2
                end_state_ = 1;
                time_ = 0.0;
            }
            break;
        case 4:
            if (time_ > v.win_seconds) {
                host.finish(MissionOutcome::Won, "Mission completed");  // 0x924 mit 1
                end_state_ = 1;
                time_ = 0.0;
            }
            break;
        default:
            break;
    }
}

// Schritte

// "SS1 trucks activated" (Zweig in Nachricht 8 bei abgelaufenem +0x70 und +0x6c == 0).
void C1m4Script::activate_trucks(ScriptHost& host) {
    const C1m4Values& v = c1m4_values();
    host.log("C1M4: SS1 trucks activated");  // 0x56eab4
    // Wanzenlöcher des Computers (Typ 0x22), deren Antwort auf 0x34e 2 ist, bekommen 0x358.
    send_bughole_control(host.events(), kC1m4WakeBugholeId, {kC1HoleDormant});  // 0x358 (0): Schlaf aus
    std::optional<vec3> truck3;
    if (const Unit* u = host.units().find(trucks_[2])) truck3 = u->position;
    host.play_effect(v.truck_effect, truck3);  // +0xcc
    truck_sound_ = true;
    bits_ |= kC1m4BitTrucksActivated;
    start_sequence(host, C1m4Sequence::Transports);  // +0x44
    truck_links(host, Links::Open);
    set_rate(host, C1m4Sequence::Transports, 0.0f);
    ramp_ = 4;
    set_truck_mode(host, TruckMode::On);  // 0x4ade10(1) schickt 0x92b(0): Rampe 2
    draw_trucks_ = true;
    objective_ = 1;
    // Transporter an die Einträge der Sequenz hängen (Bit 0x400000 an, Eintrag +0x90, Bits +0x40 = 4, 0x1c14(0, 1)).
    for (size_t i = 0; i < trucks_.size(); ++i) {
        set_truck_parked(host, trucks_[i], Parking::Driving);  // Bit 0x400000 an
        send_sequence_binding(host.events(), BindingKind::Attach, kSignalC1m4SseAttach,
                              {static_cast<int32_t>(C1m4Sequence::Transports), static_cast<int32_t>(i), trucks_[i]});
    }
    show_objective(host, objective_);
}

// select_first_one_4b6550
void C1m4Script::select_first_one() {
    for (size_t i = 0; i < pending_flags_.size(); ++i) {
        if (pending_flags_[i] == 1) {
            pending_ = static_cast<int>(i);
            return;
        }
    }
    pending_ = -1;
}

// Mitglied des Strike-Teams, das lebt und nicht an Bord ist (unit_count_flag_filter_497ba0 mit 0x1004000: an Bord sind
// im Original die Flags 0x1000000/0x4000). An Bord heißt hier: UnitRetrieved gemeldet oder von der Rückholung
// verborgen.
bool C1m4Script::outside(const Unit& u) const {
    if (!u.alive() || !u.has(game::units::UnitStrikeTeam) || u.has(game::units::UnitHidden)) return false;
    return std::find(retrieved_.begin(), retrieved_.end(), u.id) == retrieved_.end();
}

// check_player_unit_set_state_4b6580: unit_count_flag_filter_497ba0(Zug, 0x10000000, 0x1004000) zählt lebende
// Einheiten der 21 Plätze des Strike-Teams, die noch nicht zurückgeholt sind.
void C1m4Script::check_player_units(ScriptHost& host) {
    int count = 0;
    host.units().for_each([&](const Unit& u) {
        if (outside(u)) ++count;
    });
    if (count != 0) return;
    start_sequence(host, C1m4Sequence::RetOut);  // +0x4c
    end_state_ = 4;
    time_ = 0.0;
    objective_ = 5;
    host.play_music(c1m4_values().victory_music);  // sound_stream_close_then_play_8_4f2350
}

// mitransport_reset_4b6620
void C1m4Script::detach_truck(ScriptHost& host, int index) {
    send_sequence_binding(host.events(), BindingKind::Detach, kSignalC1m4SseDetach,
                          {static_cast<int32_t>(C1m4Sequence::Transports), index, trucks_[static_cast<size_t>(index)]});
}

// owner_set_mode_f70_4ade10: Sondermodus 0x1000 im HUD (Truck-Knopf), an: Bit 0 von +0x3054 aus und 0x92b(0).
void C1m4Script::set_truck_mode(ScriptHost& host, TruckMode mode) {
    const bool on = mode == TruckMode::On;
    truck_mode_ = on;
    host.events().push(EventKind::HudSpecialMode, kNoUnit, kNoUnit, kC1m4SpecialTruck, on ? 1 : 0);
    if (!on) return;
    truck_drive_ = false;
    on_truck_button(TruckButton::Stop);
}

// table_instance_new_1f_51ba50(Sequenz, 0, 0): ohne Darsteller; Kamera nach der Datei (13.28).
void C1m4Script::start_sequence(ScriptHost& host, C1m4Sequence s) {
    const C1m4SequenceFile& f = c1m4_sequences()[static_cast<size_t>(s)];
    running_[static_cast<size_t>(s)] = true;
    (void)mission::start_sequence(host.events(), static_cast<int32_t>(s), f.path, f.camera ? game::kSequenceCamera : 0);
}

void C1m4Script::set_rate(ScriptHost& host, C1m4Sequence s, float rate) {
    c1_set_rate(host, sent_rate_[static_cast<size_t>(s)], static_cast<int32_t>(s), rate);
}

void C1m4Script::zone_action(ScriptHost& host, int index, RetrievalAction a) {
    c1_zone_action(host, zones_[static_cast<size_t>(index)], a);
}

void C1m4Script::zone_link_class(ScriptHost& host, int index, int cost_class) {
    c1_zone_link_class(host, zones_[static_cast<size_t>(index)], cost_class);
}

void C1m4Script::play(ScriptHost& host, int index) {
    const C1m4Dialogue& d = c1m4_dialogues()[static_cast<size_t>(index)];
    host.play_dialogue(d.number, dialogue_name(d.number), d.def);
}

void C1m4Script::show_objective(ScriptHost& host, int n) const {
    host.status().objective = objective_;
    host.show_objective(c1m4_values().objective_base + 1 + n);
}

std::string C1m4Script::debug_state() const {
    char buf[768];
    std::snprintf(buf, sizeof buf,
                  "c1m4_bits: 0x%02x\nc1m4_zeit: %.2f\nc1m4_anstehend: %d (%.2f s)\nc1m4_rampe: %d\nc1m4_rate: %.4f\n"
                  "c1m4_transporter: %u %u %u (übrig %d)\nc1m4_truck_knopf: %s%s\nc1m4_billboards: %d\n"
                  "c1m4_ende: %d\nc1m4_grund: %d\nc1m4_landung: %d\nc1m4_rückholung: %d an_bord %d\n"
                  "c1m4_zonen: rdoor 0x%02x/%d/%d t1 0x%02x/%d/%d t2 0x%02x/%d/%d\n"
                  "c1m4_sequenzen: dropship %d init %d transports %d retin %d retout %d",
                  bits_, time_, pending_, pending_timer_, ramp_, static_cast<double>(rate_), trucks_[0], trucks_[1],
                  trucks_[2], trucks_left_, truck_mode_ ? "an" : "aus", truck_drive_ ? " (fahren)" : "",
                  draw_trucks_ ? 1 : 0, end_state_, failure_line_, landed_ ? 1 : 0, retrieval_called_ ? 1 : 0,
                  static_cast<int>(retrieved_.size()), zones_[0].flags, zones_[0].count, zones_[0].state,
                  zones_[1].flags, zones_[1].count, zones_[1].state, zones_[2].flags, zones_[2].count, zones_[2].state,
                  running_[0] ? 1 : 0, running_[1] ? 1 : 0, running_[2] ? 1 : 0, running_[3] ? 1 : 0,
                  running_[4] ? 1 : 0);
    return buf;
}

std::unique_ptr<MissionScript> make_c1m4() {
    return std::make_unique<C1m4Script>();
}

}  // namespace restta::mission::scripts

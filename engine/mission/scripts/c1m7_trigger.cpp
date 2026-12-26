// Missionsskript C1M7: the events of fn_4d1470 (one bit per event in +0x00: dialogues, sequences, victory). The rest of
// the script is in c1m7.cpp and c1m7_units.cpp, the flow and evidence in the heads of c1m7.cpp and c1m7.h.
#include "mission/scripts/c1m7.h"

#include "mission/scripts/script_support.h"
#include "mission/sequence_player.h"
#include "nav/nav_mesh.h"

#include <algorithm>
#include <array>

namespace restta::mission::scripts {

// Event that plays a dialogue: log line, own dialogue number, whether it sets +0x48 = 0.
struct C1m7PlayEvent {
    uint32_t bit;
    std::string_view line;
    int number;
    bool resets_timer;
};

namespace {

constexpr std::array<C1m7PlayEvent, 7> kPlayEvents{{
    {kC1m7BitSs1, "C1M7: Play SS1 dialogue", kC1m7Ss1, true},                                            // 0x57574c
    {kC1m7BitSs2, "C1M7: Play SS2 dialogue", kC1m7Ss2, true},                                            // 0x575730
    {kC1m7BitSs4, "C1M7: Play SS4 dialogue", kC1m7Ss4, true},                                            // 0x5756f8
    {kC1m7BitSs7, "C1M7: Play SS7 dialogue (Zim distress call)", kC1m7Ss7, true},                        // 0x575618
    {kC1m7BitSs7b, "C1M7: Play SS7B dialogue (Barrie responds to Zim distress call)", kC1m7Ss7b, true},  // 0x575648
    {kC1m7BitSs8, "C1M7: Play SS8 dialogue (Cleared for retrieval)", kC1m7Ss8, true},                    // 0x5754a4
    // 0x575454 (Schreibfehler wie im Original)
    {kC1m7BitSs9, "C1M7: Play SS9 dialogue (Rouch necks dialogue)", kC1m7Ss9, false},
}};

// table_instance_new_1f_51ba50(Definition, Darsteller, self): SequenceStart mit dem Index der Tabelle als Kennung.
void sequence(ScriptHost& host, int32_t seq, UnitId actor) {
    if (const C1m7Sequence* q = c1m7_sequence(seq))
        (void)start_sequence(host.events(), q->index, q->path, q->flags, actor);
}

}  // namespace

// Ereignisse (0x4d1470)

void C1m7Script::trigger(ScriptHost& host, uint32_t ev) {
    bool reset = false;
    const auto play_event =
        std::find_if(kPlayEvents.begin(), kPlayEvents.end(), [&](const C1m7PlayEvent& p) { return p.bit == ev; });
    if (play_event != kPlayEvents.end())
        reset = dialogue_event(host, *play_event);
    else if (ev < kC1m7BitPrepareHaul)  // the bits follow the course of the mission
        reset = story_event(host, ev);
    else
        reset = haul_event(host, ev);
    if (reset) event_timer_ = 0.0f;
}

// Dialogue events: log line, bit, dialogue and what comes with SS4, SS7 and SS8.
bool C1m7Script::dialogue_event(ScriptHost& host, const C1m7PlayEvent& p) {
    host.log(p.line);
    bits_ |= p.bit;
    play(host, p.number);
    if (p.bit == kC1m7BitSs4) {
        // 0x228 mit 1 an DeSilva: sichtbar (Visible, unit_message_427ad0 L_427cfa).
        if (Unit* u = host.units().find(desilva_)) u->flags &= ~static_cast<uint32_t>(game::units::UnitHidden);
    } else if (p.bit == kC1m7BitSs7) {
        clear_sigma5_flags(host);
    } else if (p.bit == kC1m7BitSs8) {
        zone(host, RetrievalAction::Activate);  // table_entry_flag4_set_4f2d00(+0x13c)
    }
    return p.resets_timer;
}

// Events up to "Found Zima and Sigma5 troopers"; true where the original sets +0x48 = 0.
bool C1m7Script::story_event(ScriptHost& host, uint32_t ev) {
    switch (ev) {
        case kC1m7BitCrash:
            // Ton 0x30f an der Kamera (global_5b7f18_get + 0x18) und Effekt 0x637 (Kamerawackeln vermutet: Art 0xf2
            // fehlt, Felder 1,5, 2,0, 1, 250, 0x32) an 0x5b7ecc; hier Ton am Hörer und Marke.
            host.log("C1M7: Play SS3 crash sound");  // 0x575714
            bits_ |= ev;
            host.play_effect(c1m7_values().crash_sound);
            host.show({.kind = ScriptVisual::Kind::Shake, .strength = 1.5f, .seconds = 2.0f, .radius = 250.0f});
            return true;
        case kC1m7BitTanker:
            host.log("C1M7: Tanker triggered (SS5)");  // 0x5756d8
            bits_ |= ev;
            wall_links(host, Links::Open);
            sequence(host, kC1m7SeqSs5, rockwall_);  // 0x4d164a
            return true;
        case kC1m7BitRescue:
            host.log("C1M7: Rescue DeSilva triggered (SS6)");  // 0x5756b0
            bits_ |= ev;
            sequence(host, kC1m7SeqSs6, desilva_);  // 0x4d1687
            desilva_beacon_off(host);
            return true;
        case kC1m7BitSpitters:
            host.log("C1M7: Spitters attacking Sigma5 triggered");  // 0x5755ec
            bits_ |= ev;
            spitters_attack(host);
            return false;  // ohne +0x48 = 0
        case kC1m7BitFoundZim:
            host.log("C1M7: Found Zima and Sigma5 troopers");  // 0x5755c4
            bits_ |= ev;
            // Marke +0x78 ist seit Create angelegt (nie -1), der Zweig läuft immer.
            host.log("C1M7: Zim deactivates beacon");  // 0x5755a4
            signal(host, kSignalC1m7Marker, {.a = kC1m7MarkerZimMap});
            return false;
        default:
            return false;
    }
}

// Die Kartenmarke +0x74 legt Create immer an (nie -1), der Zweig läuft also immer.
void C1m7Script::desilva_beacon_off(ScriptHost& host) {
    host.log("C1M7: DeSilva deactivates beacon");  // 0x57568c
    signal(host, kSignalC1m7Marker, {.a = kC1m7MarkerDeSilvaIcon});
    signal(host, kSignalC1m7Marker, {.a = kC1m7MarkerDeSilvaMap});
    if (beacon_playing_) {
        signal(host, kSignalC1m7StopSound, {.a = c1m7_values().beacon_sound});  // sample_stop_4f4c70(+0x80), +0x80 = -1
        beacon_playing_ = false;
    }
}

// Events from "Prepare to haul brain" on; true where the original sets +0x48 = 0.
bool C1m7Script::haul_event(ScriptHost& host, uint32_t ev) {
    const C1m7Values& v = c1m7_values();
    switch (ev) {
        case kC1m7BitPrepareHaul:
            host.log("C1M7: Prepare to haul brain");  // 0x575584
            bits_ |= ev;
            // units_collect_21c_4f1740 (Bedeutung offen), Kamera Halt 1 (7 s), Sigma 5 nicht mehr passiv, aufbrechen.
            camera_shot(host, 1, v.haul_camera_seconds);
            make_sigma5_non_passive(host);
            enable_sigma5(host);
            return true;
        case kC1m7BitHaul:
            host.log("C1M7: Haul the brain away (SS8)");  // 0x575530
            bits_ |= ev;
            sigma5_begins_hauling(host);
            return true;
        case kC1m7BitSecondShot:
            host.log("C1M7: Set 2nd camera shot for hauling sequence");  // 0x575554
            bits_ |= ev;
            camera_shot(host, 2, v.haul_camera_seconds);
            make_sigma5_non_passive(host);
            return false;
        case kC1m7BitShotDone:
            host.log("C1M7: Camera shot for hauling sequence finished");  // 0x5754fc
            bits_ |= ev;
            // units_set_flag_800000_4f17d0 (Bedeutung offen), camera_control_end_4f1bc0 (0x4d18be).
            camera_end(host);
            return false;
        case kC1m7BitFlares:
            create_retrieval_flares(host);
            return false;
        case kC1m7BitBoatLanded:
            host.log("C1M7: Retrieval boat landed");  // 0x575484
            bits_ |= ev;
            return false;
        case kC1m7BitEscortLeave:
            escorts_leave(host);
            return true;
        case kC1m7BitCompleted:
            complete(host);
            return true;
        default:
            return false;
    }
}

void C1m7Script::create_retrieval_flares(ScriptHost& host) {
    host.log("C1M7: Create flares for retrieval");  // 0x5754d8
    bits_ |= kC1m7BitFlares;
    create_flares(host, 2, 3);
    // net_object_add_489930 an den Punkten 2 und 3 (Radius 2, leere Notiz), tree_rebuild_4897a0.
    if (nav::NavMesh* mesh = host.nav()) {
        for (int i = 2; i <= 3; ++i) mesh->add_dynamic_object(c1m7_flares()[i].p, c1m7_values().flare_net_radius, "");
    }
}

void C1m7Script::escorts_leave(ScriptHost& host) {
    const C1m7Values& v = c1m7_values();
    host.log("C1M7: Retrieval escort leave");  // 0x575434
    bits_ |= kC1m7BitEscortLeave;
    zone(host, RetrievalAction::Deactivate);      // table_entry_deactivate_4f2da0(+0x13c)
    camera_shot(host, 3, v.haul_camera_seconds);  // c1m7_set_5b859c_mode80_4d3460, ohne Freigabe (Kopf)
    make_escorts_non_passive(host);
    send_escorts_to_retrieval_zone(host);
    host.log("C1M7: Play victory music");  // 0x575418
    host.play_music(v.victory_music);
}

void C1m7Script::complete(ScriptHost& host) {
    host.log("C1M7: Mission completed");  // 0x5753fc
    bits_ |= kC1m7BitCompleted;
    // 0x924 mit 1 an den Einsatz (dritter Wert 3, Bedeutung offen; C1M6 schickt 0).
    host.finish(MissionOutcome::Won, "Mission completed");
    finished_ = true;
    state_ = 7;
    camera_end(host);  // ABWEICHUNG: Halt 3 frei (Kopf)
}

}  // namespace restta::mission::scripts

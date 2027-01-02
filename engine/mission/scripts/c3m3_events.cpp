// Missionsskript C3M3: the mission events (c3m3_mission_event_4d9560, bits +0x00). Ablauf und Belege im Kopf von
// c3m3.h.
#include "mission/scripts/c3m3.h"
#include "mission/scripts/c3m3_doors.h"

namespace restta::mission::scripts {

void C3m3Script::event(ScriptHost& host, uint32_t bit) {
    events_ |= bit;
    if (cheng_event(host, bit) || academy_event(host, bit) || side_boat_event(host, bit)) return;
    (void)final_event(host, bit);
}

// Cheng found, unmasking, rhinos, egg cluster, danger (SS1 to SS6).
bool C3m3Script::cheng_event(ScriptHost& host, uint32_t bit) {
    switch (bit) {
        case kC3m3Clear:
            host.log("C3M3: Dropship clear");
            host.log("C3M3: Play battle music");
            host.play_music(c3m3_values().level_music);
            since_ = 0.0;
            return true;
        case kC3m3FoundCheng:
            if (Unit* u = host.units().find(cheng_)) u->flags &= ~game::units::UnitPassable;  // 0x4db755
            host.log("C3M3: Found Col Cheng (SS1)");
            host.log("C3M3: Play SS1 dialogue");
            talk(host, kC3m3Ss1);
            host.log("C3M3: Col Cheng deactivates his psychic shield");
            signal(host, kSignalC3m3Psi, {.a = 0x25b, .b = 0, .unit = cheng_});
            signal(host, kSignalC3m3Icon, {.a = 0, .b = 0});
            since_ = 0.0;
            return true;
        case kC3m3Unmask:
            host.log("C3M3: Col Cheng unmasks the Chamelons (SS2)");
            host.log("C3M3: Play SS2 dialogue");
            talk(host, kC3m3Ss2);
            since_ = 0.0;
            return true;
        case kC3m3Rhinos:
            host.log("C3M3: Col Cheng perceives rhinos (SS3)");
            host.log("C3M3: Play SS3 dialogue");
            talk(host, kC3m3Ss3);
            since_ = 0.0;
            return true;
        case kC3m3EggDown:
            host.log("C3M3: Egg-cluster destroyed (SS4)");
            host.log("C3M3: Play SS4 dialogue");
            talk(host, kC3m3Ss4);
            since_ = 0.0;
            return true;
        case kC3m3Danger:
            host.log("C3M3: Cheng perceives danger (SS5)");
            host.log("C3M3: Play SS5 dialogue");
            talk(host, kC3m3Ss5);
            since_ = 0.0;
            return true;
        case kC3m3Ss6Said:
            host.log("C3M3: Play SS6 dialogue");
            talk(host, kC3m3Ss6);
            since_ = 0.0;
            return true;
        default:
            return false;
    }
}

// Ice fall, second wave, academy, students' holes, technicians (SS6 to SS13).
bool C3m3Script::academy_event(ScriptHost& host, uint32_t bit) {
    const C3m3Values& v = c3m3_values();
    switch (bit) {
        case kC3m3Eggfall:
            host.log("C3M3: Egg Fall (SS6)");
            egg_time_ = 0.0;
            host.play_effect(v.eggfall_sound, v.eggfall_point);
            signal(host, kSignalC3m3Eggfall, {.a = 0, .b = 0, .pos = v.eggfall_point});
            since_ = 0.0;
            return true;
        case kC3m3Ss7Said:
            host.log("C3M3: Play SS7 dialogue");
            talk(host, kC3m3Ss7);
            host.log("C3M3: 2nd wave bugholes triggered");
            wave(host, 2);
            since_ = 0.0;
            return true;
        case kC3m3Academy:
            host.log("C3M3: Arrive at Psychic Academy (SS8)");
            host.log("C3M3: Play SS8 dialogue");
            talk(host, kC3m3Ss8);
            signal(host, kSignalC3m3Icon, {.a = 2, .b = 0});
            signal(host, kSignalC3m3Icon, {.a = 3, .b = 0});
            since_ = 0.0;
            return true;
        case kC3m3Ss9Said:
            host.log("C3M3: Play SS9 dialogue");
            talk(host, kC3m3Ss9);
            for (int i = 0; i < 3; ++i) {
                bits_ |= 0x8u << i;
                hole_open(host, student_holes_[static_cast<size_t>(i)]);
            }
            since_ = 0.0;
            return true;
        case kC3m3Techs:
            host.log("C3M3: Found Technicians (SS11)");
            host.log("C3M3: Play SS11 dialogue");
            talk(host, kC3m3Ss11);
            signal(host, kSignalC3m3Icon, {.a = 1, .b = 0});
            tech_time_ = 0.0;
            return true;
        case kC3m3Ss12Said:
            host.log("C3M3: Play SS12 dialogue");
            talk(host, kC3m3Ss12);
            return true;
        case kC3m3Ss13Said:
            host.log("C3M3: Play SS13 dialogue");
            talk(host, kC3m3Ss13);
            return true;
        default:
            return false;
    }
}

// Boats of the students and the technicians, fourth wave.
bool C3m3Script::side_boat_event(ScriptHost& host, uint32_t bit) {
    switch (bit) {
        case kC3m3StudentBoat:
            host.log("C3M3: Start student retrieval sequence");
            start(host, kC3m3SeqStudentsIn);
            return true;
        case kC3m3StudentBoatDown:
            host.log("C3M3: Student Retrieval boat landed.");
            host.log("C3M3: Student retrieval zone unlocked.");
            c3m3_door_zone(host, RetrievalAction::Unlock, kC3m3DoorStudents);
            c3m3_door_link_class(host, kC3m3DoorStudents, 5);
            return true;
        case kC3m3StudentBoatOff:
            host.log("C3M3: Student retrieval boat take-off");
            signal(host, kSignalC3m3Icon, {.a = 4, .b = 0});
            start(host, kC3m3SeqStudentsOut);
            return true;
        case kC3m3TechBoat:
            host.log("C3M3: Start Technician Retrieval sequence");
            start(host, kC3m3SeqTechIn);
            return true;
        case kC3m3TechBoatDown: {
            host.log("C3M3: Technician Retrieval boat landed.");
            host.log("C3M3: Technician retrieval zone unlocked.");
            c3m3_door_zone(host, RetrievalAction::Unlock, kC3m3DoorTech);
            c3m3_door_link_class(host, kC3m3DoorTech, 5);
            host.log("C3M3: Send technicians to retrieval zone");  // 0x4dac70
            const vec3 goal = c3m3_door_position(host, kC3m3DoorTech);
            for (const game::units::UnitId id : technicians_)
                if (host.units().find(id)) move(host, id, goal);
            tech_time_ = 0.0;
            return true;
        }
        case kC3m3TechBoatOff:
            host.log("C3M3: Technician retrieval boat take-off");
            start(host, kC3m3SeqTechOut);
            return true;
        case kC3m3Wave4:
            host.log("C3M3: 4th wave bugholes triggered (for technicians)");
            wave(host, 4);
            return true;
        default:
            return false;
    }
}

// Final retrieval and victory.
bool C3m3Script::final_event(ScriptHost& host, uint32_t bit) {
    switch (bit) {
        case kC3m3Cleared:
            host.log("C3M3: Cleared for retrieval");
            c3m3_door_zone(host, RetrievalAction::Activate, kC3m3DoorRetrieval);
            since_ = 0.0;
            return true;
        case kC3m3Boat:
            host.log("C3M3: Start retrieval sequence");
            start(host, kC3m3SeqRetIn);
            return true;
        case kC3m3BoatDown:
            host.log("C3M3: Retrieval boat landed");
            c3m3_door_zone(host, RetrievalAction::Unlock, kC3m3DoorRetrieval);
            return true;
        case kC3m3BoatOff:
            host.log("C3M3: Play retrieval out");
            start(host, kC3m3SeqRetOut);
            host.log("C3M3: Play victory music");
            host.play_music(c3m3_values().victory_music);
            since_ = 0.0;
            return true;
        case kC3m3Complete:
            host.log("C3M3: Mission completed");
            finish_once(host, MissionOutcome::Won, "Mission completed");  // 0x924 mit 1 und 5
            phase_ = 8;
            since_ = 0.0;
            return true;
        default:
            return false;
    }
}

}  // namespace restta::mission::scripts

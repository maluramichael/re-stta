// Missionsskript C3M3 (Klasse 24, table_entry_set_18_4d77f0 0x4d77f0: Handler entry_18_message_4d7850 0x4d7850, Daten
// 0x210 Byte). Paket w9-skripte-c3.
//
// Gelesen am Decompilat (Nvidia-Stand):
//   0x4d7850 entry_18_message_4d7850   Nachrichten 1, 2, 8, 0x10 Zeichnen, 0x913, 0x915, 0x918 bis 0x91c, 0x927 bis
//                                      0x92c, 0x935, 0x937 Zone zu, 0x938 durch die Tür, 0x939, 0xc13, 0xc1c, 0x1413,
//                                      0x1717 Sprechkopf zu Ende
//   0x4d8e00 c3m3_update_4d8e00        Phasen 0 bis 8 (Feld +0xc4)
//   0x4d9560 c3m3_mission_event_4d9560 Ereignisse (Bits +0x00)
//   0x4d9d30 c3m3_trigger_4d9d30       Rückholung und Nova-Bombe (Bits +0x0c)
//   0x4d9fd0 c3m3_truck_event_4d9fd0   Lastwagen der Schüler (Bits +0x10)
//   0x4da0b0 c3m3_create_in_game_units Cheng, 5 Techniker, 7 Schüler, Lastwagen
//   0x4da400 c3m3_find_special_units, 0x4dc8b0 c3m3_assign_bug_holes, 0x4db790 bis 0x4dbae0 Eisturz
//
// Phasen (+0xc4; Zieltext Locale-Zeile 0x344 + Phase, nach den Dialogen SS8 und dem Schülerabflug Zeile 0x34e):
//   1 Cheng finden (SS1)      2 mit Cheng zu den Eiern (Eiergelege zerstört)   3 Eisturz (SS5, SS6)
//   4 zur Akademie (SS8)      5 Schüler mit dem Lastwagen in die Abholzone     6, 7 Rückholung   8 Ende
//   Techniker: nach SS3 findet der Trupp sie an SS11; sie kommen einzeln, 80 s später öffnet ihre Zone, das Boot holt
//   sie ab (kein Muss für den Sieg).
//   Rückholung: SS10A -> Zone frei, Ruf, 9 s später Nova-Countdown 126 s; bei 40 s Restzeit landet das Boot.
// Sieg: Strike-Team an Bord, Abflug, 8 s, 0x924 mit 1. Niederlage: Cheng, Lastwagen oder alle 7 Schüler tot, Countdown
// abgelaufen, ohne dass das Boot abgeflogen ist; Leutnant tot beendet die Missionssteuerung selbst.
// ORIGINAL: Stirbt der letzte noch wartende Schüler, bleibt "alle eingestiegen" aus (Zählung nur beim Einsteigen).
//
// Schnittstelle (13.27): SequenceStart/SequenceEnded/SequenceRate, RetrievalZone an den Türen RDoor, SDoor, TDoor,
// RetrievalState (Locked = 0x937), UnitRetrieved (0x938), RetrievalCalled, SpecialCommand a = 1 (Lastwagen),
// DialogueFinished. Den Nova-Countdown zählt das Skript selbst (das Original über die Taktikkarte, 0x929).
// ABWEICHUNG: Das Einsteigen in den Lastwagen (0x92a) kennt die Engine nicht; ein Schüler gilt als eingestiegen, sobald
// er höchstens 3 m vom Heck entfernt ist.
// Nicht nachgebildet: Schaden und Umwerfen durch den Eisturz, Kamerafahrten (0x4dad70 bis 0x4db4c0), Kraftwerk, Kuppel,
// Hand und Lichtpulse, 0x92c, 0x935, 0x939.
#pragma once

#include "mission/scripts/c3m_common.h"

#include <array>
#include <vector>

namespace restta::mission::scripts {

// ---------------------------------------------------------------- Tabellen der Exe (c3m3_table.cpp)

// Dialoge SS1 bis SS13 (SS10A bis SS13 an den Plätzen 9 bis 12), 0x5761c8 bis 0x576310.
enum C3m3Dialogue : int {
    kC3m3Ss1 = 0,
    kC3m3Ss2,
    kC3m3Ss3,
    kC3m3Ss4,
    kC3m3Ss5,
    kC3m3Ss6,
    kC3m3Ss7,
    kC3m3Ss8,
    kC3m3Ss9,
    kC3m3Ss10a,
    kC3m3Ss11,
    kC3m3Ss12,
    kC3m3Ss13,
};
inline constexpr int kC3m3DialogueCount = 13;
std::span<const C3mDialogue> c3m3_dialogues();

// Sequenzen in der Reihenfolge des Datenblocks (+0x1c bis +0x44).
enum C3m3SequenceId : int {
    kC3m3SeqDropship = 0,
    kC3m3SeqInit,
    kC3m3SeqSs6,
    kC3m3SeqTechIn,
    kC3m3SeqTechOut,
    kC3m3SeqStudentsIn,
    kC3m3SeqStudentsOut,
    kC3m3SeqRetIn,
    kC3m3SeqRetOut,
    kC3m3SeqTruckA,
    kC3m3SeqTruckB,
};
inline constexpr int kC3m3SequenceCount = 11;
std::span<const C3mSequence> c3m3_sequences();

inline constexpr int kC3m3Technicians = 5;
inline constexpr int kC3m3Students = 7;

struct C3m3Values {
    std::array<int, 6> technician_types;                 // 0x576328 (Zivilisten), zufällig rand() % 6
    std::array<vec3, kC3m3Technicians> technician_at;    // 0x576450
    std::array<vec3, kC3m3Technicians> technician_goal;  // 0x576490
    std::array<vec3, kC3m3Students> student_at;          // 0x5764d0, y + 4 (0x55c3b0)
    std::array<vec3, 3> student_holes;                   // 0x576528 (Löcher höchstens 10 m daneben)
    std::array<vec3, 3> retrieval_holes;                 // 0x576550
    vec3 truck_at;                                       // 0x576410
    vec3 truck_facing;                                   // 0x576420
    vec3 cheng_at;                                       // 0x576340
    vec3 cheng_facing;                                   // 0x576350
    vec3 eggfall_point;                                  // 0x5763d0
    int cheng_type;                                      // 0x84
    int truck_type;                                      // 0xc9
    int student_type;                                    // 0x7e, abwechselnd mit 0x7f
    int egg_type;                                        // 0x21
    int rhino_type;                                      // 0x16
    int bughole_type;                                    // 0x22
    int objective_base;                                  // 0x343
    int final_line;                                      // 0x34e
    int cheng_dead_line;                                 // 0x34f
    int students_dead_line;                              // 0x350
    int time_up_line;                                    // 0x351
    int chase_music;                                     // 7
    int victory_music;                                   // 8
    int level_music;                                     // Leveltabelle Eintrag 19 +0x74
    int eggfall_sound;                                   // 0x167
    int nova_sound;                                      // 0x2b5
    int truck_lost_sound;                                // 0x30e
    float nova_seconds;                                  // 0x42fc0000 126 s
    float truck_a_rate;                                  // 0x3f200000 0.625
    float truck_top_rate;                                // 0x55c308 0.5
};
const C3m3Values& c3m3_values();

inline constexpr std::string_view kC3m3DoorRetrieval = "RDoor";  // 0x56ef7c
inline constexpr std::string_view kC3m3DoorStudents = "SDoor";   // 0x577a08
inline constexpr std::string_view kC3m3DoorTech = "TDoor";       // 0x577a00

// ---------------------------------------------------------------- Marken (ScriptSignal, ausgehend)

// Wanzenlöcher: Welle a nach value Sekunden (handles_notify_5b8374_4f1880).
inline constexpr std::string_view kSignalC3m3Wave = "c3m3_wave";
// Ein Loch (unit): a = Nachricht 0x341 (b Bugs vom Typ value) bzw. 0x342 (mit 0x344).
inline constexpr std::string_view kSignalC3m3Hole = "c3m3_hole";
// Psi-Schild bzw. Enttarnen von Cheng (unit): a = 0x25b (b = 1 an, 0 aus) bzw. 0x25a.
inline constexpr std::string_view kSignalC3m3Psi = "c3m3_psi";
// Eisturz: a = 0 Beginn, 1 Aufschlag (pos), 2 Ende.
inline constexpr std::string_view kSignalC3m3Eggfall = "c3m3_eggfall";
// Nova-Bombe: a = 1 Countdown läuft (value = Sekunden), 2 Explosion.
inline constexpr std::string_view kSignalC3m3Nova = "c3m3_nova";
// Lastwagen an den Eintrag "Truck" der Sequenz a hängen (b = 1) bzw. lösen (b = 0); unit = Lastwagen.
inline constexpr std::string_view kSignalC3m3Truck = "c3m3_truck_attach";
// HUD-Sondermodus mit dem Knopf des Lastwagens: a = 1 an, 0 aus (owner_set_mode_f70_4ade10).
inline constexpr std::string_view kSignalC3m3TruckMode = "c3m3_truck_mode";
// Symbole: a = 0 SS1, 1 SS11, 2 SS8, 3 Karte SS8, 4 Karte Schülerzone; b = 1 zeigen, 0 aus.
inline constexpr std::string_view kSignalC3m3Icon = "c3m3_icon";

// Bits +0x00.
enum C3m3Event : uint32_t {
    kC3m3Talking = 0x1,
    kC3m3TalkDone = 0x2,
    kC3m3Clear = 0x4,
    kC3m3FoundCheng = 0x8,
    kC3m3Unmask = 0x10,
    kC3m3Rhinos = 0x20,
    kC3m3EggDown = 0x40,
    kC3m3Danger = 0x80,
    kC3m3Ss6Said = 0x100,
    kC3m3Eggfall = 0x200,
    kC3m3Ss7Said = 0x400,
    kC3m3Academy = 0x800,
    kC3m3Ss9Said = 0x1000,
    kC3m3Techs = 0x2000,
    kC3m3Ss12Said = 0x4000,
    kC3m3Ss13Said = 0x8000,
    kC3m3StudentBoat = 0x10000,
    kC3m3StudentBoatDown = 0x20000,
    kC3m3StudentBoatOff = 0x40000,
    kC3m3StudentsGone = 0x100000,
    kC3m3TechBoat = 0x200000,
    kC3m3TechBoatDown = 0x400000,
    kC3m3TechBoatOff = 0x800000,
    kC3m3TechGone = 0x1000000,
    kC3m3Wave4 = 0x2000000,
    kC3m3Cleared = 0x8000000,
    kC3m3Boat = 0x10000000,
    kC3m3BoatDown = 0x20000000,
    kC3m3BoatOff = 0x40000000,
    kC3m3Complete = 0x80000000,
};
// Bits +0x10 (Lastwagen) und +0x14 (Zonen).
enum C3m3TruckBit : uint32_t {
    kC3m3TruckUser = 0x1,
    kC3m3TruckSent = 0x2,
    kC3m3TruckReady = 0x4,
    kC3m3AllAboard = 0x8,
    kC3m3TruckToZone = 0x10,
    kC3m3TruckGone = 0x20,
    kC3m3TruckDead = 0x40,
};
enum C3m3ZoneBit : uint32_t {
    kC3m3StudentZone = 0x1,
    kC3m3StudentZoneLocked = 0x2,
    kC3m3TechZone = 0x4,
    kC3m3TechZoneLocked = 0x8,
    kC3m3Called = 0x10,
};

class C3m3Script final : public C3mScript {
public:
    std::string_view name() const override { return "C3M3"; }
    void create(ScriptHost& host) override;
    void destroy(ScriptHost& host) override;
    std::string debug_state() const override;

    // Für Tests und Debug (nur lesen).
    int phase() const { return phase_; }
    uint32_t events() const { return events_; }
    uint32_t truck_bits() const { return truck_bits_; }
    uint32_t zone_bits() const { return zone_bits_; }
    game::units::UnitId cheng() const { return cheng_; }
    game::units::UnitId truck() const { return truck_; }
    game::units::UnitId technician(int i) const { return technicians_[static_cast<size_t>(i)]; }
    game::units::UnitId student(int i) const { return students_[static_cast<size_t>(i)]; }
    int students_waiting() const { return students_waiting_; }
    int rhinos() const { return rhinos_; }
    float nova_left() const { return nova_left_; }
    vec3 pickup() const { return pickup_; }

private:
    void on_event(ScriptHost& host, const game::GameEvent& e) override;
    void on_frame(ScriptHost& host, double seconds) override;

    void create_units(ScriptHost& host);
    void on_node(ScriptHost& host, game::units::UnitId unit, std::string_view note);
    void on_killed(ScriptHost& host, const game::GameEvent& e);
    void on_sequence_end(ScriptHost& host, int id);
    void on_dialogue_end(ScriptHost& host, int dialogue);
    void update(ScriptHost& host, float seconds);  // 0x4d8e00
    void event(ScriptHost& host, uint32_t bit);    // 0x4d9560
    void talk(ScriptHost& host, int dialogue);     // set_flag1_send_1713_4e8340
    void objective(ScriptHost& host, int phase);
    void truck_event(ScriptHost& host, uint32_t bit);  // 0x4d9fd0
    void truck_mode(ScriptHost& host, bool on);
    void truck_ramp(ScriptHost& host, float seconds);  // 0x4dc700
    void nova(ScriptHost& host, float seconds);
    void eggfall(ScriptHost& host, float seconds);  // 0x4db860
    void hole_spawn(ScriptHost& host, game::units::UnitId hole, int count, int type) const;
    void hole_open(ScriptHost& host, game::units::UnitId hole) const;
    void wave(ScriptHost& host, int number, float seconds) const;
    void board_students(ScriptHost& host);

    int phase_ = 0;                                                    // +0xc4
    uint32_t events_ = 0;                                              // +0x00
    uint32_t bits_ = 0;                                                // +0x04
    uint32_t nova_bits_ = 0;                                           // +0x0c
    uint32_t truck_bits_ = 0;                                          // +0x10
    uint32_t zone_bits_ = 0;                                           // +0x14
    float since_ = 0.0f;                                               // +0x9c
    float call_time_ = 0.0f;                                           // +0xa0
    float tech_time_ = 0.0f;                                           // +0xa4
    float tech_step_ = 0.0f;                                           // +0xac
    float student_step_ = 0.0f;                                        // +0xb0
    float egg_time_ = 0.0f;                                            // +0xb4
    float wave_time_ = 0.0f;                                           // +0xc0
    float talk_time_ = 0.0f;                                           // +0xe0
    game::units::UnitId cheng_ = game::units::kNoUnit;                 // +0xf0
    game::units::UnitId truck_ = game::units::kNoUnit;                 // +0xf4
    std::array<game::units::UnitId, kC3m3Technicians> technicians_{};  // +0x100
    int technicians_left_ = 0;                                         // +0x114
    int technicians_dead_ = 0;                                         // +0x118
    int technicians_idle_ = 0;                                         // +0x11c
    std::array<game::units::UnitId, kC3m3Students> students_{};        // +0x120
    int students_waiting_ = 0;                                         // +0x13c
    int students_dead_ = 0;                                            // +0x140
    int students_idle_ = 0;                                            // +0x144
    int rhinos_ = 0;                                                   // +0x148
    std::array<game::units::UnitId, 3> student_holes_{};               // +0x14c
    std::array<game::units::UnitId, 3> retrieval_holes_{};             // +0x158
    vec3 pickup_;                                                      // +0x1e0
    float nova_left_ = -1.0f;                                          // Taktikkarte
    bool egg_done_ = false;                                            // Bit 0x8000 von +0x08
    bool egg_hit_ = false;                                             // Bit 0x4 von +0x08
    bool truck_go_ = false;                                            // +0x204
    float truck_rate_ = 0.0f;                                          // +0x208
};

}  // namespace restta::mission::scripts

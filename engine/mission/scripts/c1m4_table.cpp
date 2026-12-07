// Tabellen der Exe für das Skript C1M4 (Entscheidung 13.1, docs/engine/architektur.md 15).
//
// Stand: StarshipTroopers.exe Nvidia-Stand (PE-Zeitstempel 0x3bdd24e3), Basis 0x400000. Für v1.0 und v1.1 nicht
// geprüft (Adressen dort verschieden, Werte vermutet gleich). Datentest: tests/mission/test_c1m4.cpp gegen die Exe.
//
// 1. Sprechkopf-Dialoge (STTH_DEF): 0x56e9e8, 0x56ea00, 0x56ea18, 0x56ea30, je eine Zeile {Kopf, Sprache, Text} und das
//    Ende {-1, -1, 0} (24 Byte). Gelesen über send_1713_530c70 (Nachricht 0x1713 an den Sprechkopf 0x5b82c8) aus
//    fn_4b5460: SS1 bei 0x913, zwei bzw. ein Transporter übrig bei 0x91a, StopTrucks bei 0x93a.
// 2. Sequenzen: Pfade 0x56ebac, 0x56eb8c, 0x56eb68, 0x56eb48, 0x56eb28 (push vor scripted_sequence_load_51ad50 in
//    Create, Ablage +0x28 bis +0x38). Der Schalter camera stammt aus den Dateien unter export/sse/c1m4 (Datentest).
// 3. Transporter: Zeigertabelle 0x56e9d4 (3 Zeiger auf Eintragsnamen; Schleifenende 0x56e9e0 in Create, 0x4b6a60,
//    0x93c), Knotennotizen truck1..3 0x56eaf8, 0x56eaf0, 0x56eae8 (Create und "SS1 trucks activated"). Lagen und
//    Lenkpunkte nicht aus der Exe, sondern aus export/sse/c1m4/c1m4_init.sse (Datentest); die Zuordnung zu truck1..3
//    ist der jeweils nächste Knoten (unter 1,5 m), nicht die Reihenfolge der Notizen im Code.
// 4. Einzelwerte: Gleitkommakonstanten 0x55c330, 0x55c84c, 0x55c344, 0x55c758; Sofortwerte im Code von fn_4b5460
//    (0x41700000, 0x40a00000, 0x29e, 0x2a5, 0x8e, 0x30d, 0x30e, 0xc9, 0x22, 0x100, 3); Leveltabelle 0x596478
//    Eintrag 6 +0x74 (Musik des Levels, 0x4f2330); Musik 8 aus sound_stream_close_then_play_8_4f2350.
// Nur Zahlen, Pfade und Bezeichner, keine Texte für den Spieler.
#include "mission/scripts/c1m4.h"

namespace restta::mission::scripts {

namespace {

constexpr std::array<C1m4Dialogue, kC1m4DialogueCount> kDialogues = {{
    {0, 0x56e9e8, {0x11, 0x88, 0x38f, -1, -1, 0}, 1},
    {1, 0x56ea00, {0x11, 0x89, 0x38f, -1, -1, 0}, 1},
    {2, 0x56ea18, {0x11, 0x8a, 0x38f, -1, -1, 0}, 1},
    {3, 0x56ea30, {0x11, 0x8d, 0x38f, -1, -1, 0}, 1},
}};

// camera: aus der Datei der Installation (Komponente "Camera" mit Befehl "1 1"), nicht aus der Exe; Datentest.
constexpr std::array<C1m4SequenceFile, kC1m4SequenceCount> kSequences = {{
    {C1m4Sequence::DropShip, 0x56ebac, "Export/SSE/c1m4/c1m4_DropShip.SSE", true},
    {C1m4Sequence::Init, 0x56eb8c, "Export/SSE/c1m4/c1m4_init.SSE", false},
    {C1m4Sequence::Transports, 0x56eb68, "Export/SSE/c1m4/c1m4_Transports.SSE", false},
    {C1m4Sequence::RetIn, 0x56eb48, "Export/SSE/c1m4/c1m4_RetIN.SSE", false},
    {C1m4Sequence::RetOut, 0x56eb28, "Export/SSE/c1m4/c1m4_RetOUT.SSE", true},
}};

constexpr std::array<C1m4Transport, kC1m4TransportCount> kTransports = {{
    {0x56e9d4,
     0x56ea88,
     "MITransport12",
     "truck3",
     0x56eae8,
     "TruckSteeringPoint06",
     {795.500f, 908.435f, 18.745f},
     {766.444f, 907.927f, 19.209f}},
    {0x56e9d8,
     0x56ea78,
     "MITransport13",
     "truck2",
     0x56eaf0,
     "TruckSteeringPoint07",
     {783.726f, 913.863f, 18.745f},
     {754.670f, 913.355f, 19.209f}},
    {0x56e9dc,
     0x56ea68,
     "MITransport15",
     "truck1",
     0x56eaf8,
     "TruckSteeringPoint08",
     {769.704f, 908.104f, 18.745f},
     {740.645f, 907.596f, 19.209f}},
}};

constexpr C1m4Values kValues = {
    0.8f,     // cruise_rate 0x55c330
    0.0002f,  // ramp_factor 0x55c84c
    5.0f,     // fail_seconds 0x55c344
    18.0f,    // win_seconds 0x55c758
    15.0f,    // trucks_delay_seconds 0x41700000
    5.0f,     // lost_truck_seconds 0x40a00000
    0x29e,    // objective_base
    0x2a5,    // failure_line
    13,       // battle_music 0x596478 + 6 * 200 + 0x74
    8,        // victory_music
    0x8e,     // fence_effect
    0x30d,    // truck_effect
    0x30e,    // truck_lost_effect
    0xc9,     // transport_type
    0x22,     // bughole_type
    0x100,    // sound_group
    3,        // trucks
};

}  // namespace

std::span<const C1m4Dialogue> c1m4_dialogues() {
    return kDialogues;
}
std::span<const C1m4SequenceFile> c1m4_sequences() {
    return kSequences;
}
std::span<const C1m4Transport> c1m4_transports() {
    return kTransports;
}
const C1m4Values& c1m4_values() {
    return kValues;
}

}  // namespace restta::mission::scripts

// Startplätze des Strike-Teams je Level (mission/start_positions.h; Exe-Tabelle nach architektur.md 15, Entscheidung
// 13.1; Paket w7-einsatzstart).
//
// Stand: StarshipTroopers.exe, Nvidia-Stand (Basis 0x400000). Eine Tabelle dieser Form gibt es in der Exe nicht: Jeder
// Eintrag ist aus dem Missionsskript seines Levels gelesen (Klassen 5 bis 0x1c, Handler aus tables_register_all_4ed8e0,
// mission/script_registry.h). 25 Einträge in Reihenfolge der Leveltabelle 0x596478 (mission/level_table.h). Felder je
// Eintrag: Levelname (+0x04 der Leveltabelle), Art, Notiz des Knotens, Punkt in m, Blickrichtung, Formation (Abschnitt
// in formations.txt), Adresse des Belegs. Nur Namen, Zahlen und Adressen.
//
// Was das Original beim Start eines Einsatzes mit dem Strike-Team macht (misscont_create_units_4f00e0 legt es ohne
// Lage an, Kopf von mission/units.h), drei belegte Wege:
//   a) Landung über "launch_v": Das Skript bekommt Nachricht 0x915 (Lage, Richtung) und ruft
//      dispatch_133_497b60("launch_v", Lage, Blick) -> UNIMAN 0x133 -> formation_apply_492390. Push von "launch_v"
//      (0x57513c) gibt es an sieben Stellen: 0x4e725a (C1M1A), 0x4e9775 (C1M1B, c1m1b_launch_v_start_4e9760),
//      0x4d07fd (C1M7), 0x4e0a6f (Klasse 0x1a C3M5), 0x4e4828 (Klasse 0x1b C3M6, an einem Knotenauslöser mitten im
//      Einsatz, vermutet nicht der Start), 0x50c243 (C3M7SS1, Skriptsequenz) und 0x50fc31 (SSDropShipLeave, unten).
//      Quelle ist der Push.
//   b) Aussteigen aus dem Landungsschiff: Das Skript lädt eine Skriptsequenz (export/sse/<m>/...dropship.sse, Push
//      des Pfads in Create), deren Schiff (SSDS10Ship, Klasse 0x74, Handler 0x514780) bei "DoorOpen" den Rückruf
//      event_cb_dl_dr_msg92c_516e40 einträgt; der schickt die Türpunkte DL/DR als Nachricht 0x92c an die Mission, und
//      das Skript legt darauf SSDropShipLeave an (Klasse 0xf4, Handler entry_f4_message_50f730; Push 0xf4 vor
//      table_instance_new_5379f0). SSDropShipLeave sammelt das Strike-Team (table70_collect_50fc80, Plätze ab Zug
//      +0x1f4), holt die Formation "launch_v" (Nachricht 0x12f an UNIMAN; mit Bit 0x40 eine der TPL_-Formationen
//      0x589ef0) und schickt je Einheit nacheinander Nachricht 0x24b an einen der Türpunkte. Push 0xf4 steht in den
//      Skripten von C1M1C 0x4ea383, C1M2 0x4b2ad9, C1M4 0x4b61f8, C1M5 0x4b7b79, C1M6 0x4e2db5, C2M1 0x4cd552,
//      C2M2 0x4c3e50, C2M3 0x4bc72b, C2M4 0x4c5e45 und 0x4c5f1d, C2M5 0x4bf11b, C2M6 0x4b8d3c, C2M7 0x4c1d4a,
//      C3M2 0x4d69dc, C3M3 0x4d85fd, C3M4 0x4dd80d und 0x4dd87b, C3M6 0x4e4afd. Der Punkt der Tabelle ist die Lage des
//      Landungsschiffs beim Befehl DoorOpen in der Sequenz, die das Skript in Create lädt (Quelle ist der Push des
//      Pfads): linear zwischen den Schlüsseln P<n> um die Zeit des Befehls, cm durch 100. Die Türpunkte DL/DR selbst
//      stehen im Modell des Schiffs (Export/Pows/DS10.pow), sie liegen wenige m neben diesem Punkt (vermutet).
//      Die Engine setzt das Team beim Laden an den Punkt der Tabelle (StartKind::Dropship), dort steht es verborgen im
//      Schiff, bis die Tür aufgeht; dann steigt es wie im Original einzeln aus (sequence_disembark.cpp).
//   c) Einzelne Punkte: C1M3 (c1m3_begin_camp_fire_scene_4b4490: "Trooper%02d" aus c1m3init.sse, Nachricht 0x24b je
//      Einheit) und C3M1 (Skriptsequenz C3M1SS1, Handler c3m1_ss1_on_message_50aa70, bindet Point01 bis Point21 aus
//      Ss_Intro.sse an die Einheiten und lässt sie laufen). ABWEICHUNG: Die Tabelle hat einen Punkt je Level; die
//      Engine setzt das Team in Formation um den Punkt der ersten Einheit (Trooper01 bzw. Point01 am Ende der Sequenz).
//
// Blickrichtung: belegt nur für C1M1A (0, 1, 0) (L_4e724c: Wörter 0, 0x3f800000, 0 hinter den drei Pushes),
// C1M1B (1, 0, 0) (c1m1b_launch_v_start_4e9760), C1M7 (0, 1, 0) (L_4d07ab) und C3M5 (0x579300). Sonst (0, 1, 0) nach
// Entscheidung 16 a (vermutet; SSDropShipLeave dreht nach der Richtung der Türpunkte, C3M7SS1 nach der Drehung von
// "CAM TARG").
//
// Prüfung: tests/mission/test_start_positions.cpp (Reihenfolge und Namen gegen level_table(), jeder Beleg gegen die
// Exe über test::ExeImage, die Punkte aus .sse-Dateien gegen die Installation, alle 25 Level mit Karte und Wegnetz).
#include "mission/start_positions.h"

#include <array>

namespace restta::mission {

namespace {

constexpr vec3 kUp{0.0f, 1.0f, 0.0f};  // Entscheidung 16 a

// Felder: level, kind, node, point, facing, formation, source.
constexpr std::array<StartPlacement, 25> kStarts = {{
    // 0 C1M1A: c1m1a_begin_mission_4e7ab0 schickt 0x915 mit dem Knoten "SS1" (Push 0x5690b8 bei 0x4e7ac0), der
    // Handler ruft bei 0x4e725a dispatch_133_497b60("launch_v", Lage, (0, 1, 0)). Das Skript (mission/scripts/c1m1a)
    // landet selbst.
    {"C1M1A", StartKind::ScriptLanding, "SS1", {}, kUp, "launch_v", 0x4e725a},
    // 1 C1M1D: vermutet. Das Skript (Klasse 8, Handler 0x4eb210) schreibt bei 0x915 nur "C1M1D: Dropship landed"
    // (0x57c6c0) und ruft kein launch_v; das Wegnetz hat keine Notiz, kein Push 0xf4. Punkt: Lage der einzigen Einheit
    // der Platzierung (Major Reid, P-Zeile von c1m1d/placement.txt), damit das Team bei ihm steht.
    {"C1M1D", StartKind::Point, "", {290.0f, 160.0f, 10.0f}, kUp, "launch_v", 0},
    // 2 C1M1B: Create (Handler 0x4e8df0, L_4e8e43) legt die Lage des Knotens "LZ" (Push 0x5753e0 bei 0x4e8e56) nach
    // +0x94; c1m1b_launch_v_start_4e9760 ruft dispatch_133_497b60("launch_v", +0x94, (1, 0, 0)), Push bei 0x4e9775.
    {"C1M1B", StartKind::ScriptLanding, "LZ", {}, {1.0f, 0.0f, 0.0f}, "launch_v", 0x4e9775},
    // 3 C1M1C: Create (Handler 0x4e9b10) liest die Knoten "Start" nach +0x38 (Push 0x57be30 bei 0x4e9c40), "LZ" nach
    // +0x14 (Push 0x5753e0 bei 0x4e9c6a) und "RZone" nach +0x2c; das Team steigt über SSDropShipLeave aus (Push 0xf4
    // bei 0x4ea383). Vermutet: Das Team beginnt am Knoten Start (die einzige Sequenz von c1m1c ist die Rückholung
    // c1m1c_ret.sse, eine Landung am Knoten LZ ist nicht belegt). Am Knoten LZ (in der Halle der Karte training) trifft
    // world::World::ground_height in 88 m ein Dach, dort stünde das Team nicht im Wegnetz.
    {"C1M1C", StartKind::NavNode, "Start", {}, kUp, "launch_v", 0x4e9c40},
    // 4 C1M2: Weg b, Export/SSE/c1m2/DropShip.SSE (Push bei 0x4b2481), Dropship01 DoorOpen bei t 68800.
    {"C1M2", StartKind::Dropship, "", {466.50f, 718.79f, 9.77f}, kUp, "launch_v", 0x4b2481},
    // 5 C1M3: Weg c, Export/SSE/C1M3/c1m3init.SSE (Push bei 0x4b32aa), Trooper01 (P0).
    {"C1M3", StartKind::Point, "", {593.42f, 1105.94f, 5.72f}, kUp, "launch_v", 0x4b32aa},
    // 6 C1M4: Weg b, Export/SSE/c1m4/c1m4_DropShip.SSE (Push bei 0x4b5588), Dropship01 DoorOpen bei t 53920.
    {"C1M4", StartKind::Dropship, "", {441.69f, 623.31f, 18.49f}, kUp, "launch_v", 0x4b5588},
    // 7 C1M5: Weg b, Export/SSE/c1m5/DropShip.SSE (Push bei 0x4b6ed9), Dropship01 DoorOpen bei t 53440.
    {"C1M5", StartKind::Dropship, "", {790.80f, 314.21f, 23.95f}, kUp, "launch_v", 0x4b6ed9},
    // 8 C1M6: Weg b, Export/SSE/c1m6/c1m6sDROP.SSE (Push bei 0x4e2918), Dropship01 DoorOpen bei t 53440.
    {"C1M6", StartKind::Dropship, "", {241.65f, 1143.95f, 9.91f}, kUp, "launch_v", 0x4e2918},
    // 9 C1M7: c1m7_begin_mission_4d1380 schickt 0x915 mit dem Knoten "LZ" (Push 0x5753e0 bei 0x4d1393), der Handler
    // (0x4cffb0, L_4d07ab, "C1M7: Dropship landed" 0x575168) ruft dispatch_133_497b60("launch_v", Lage, (0, 1, 0)),
    // Push bei 0x4d07fd.
    {"C1M7", StartKind::ScriptLanding, "LZ", {}, kUp, "launch_v", 0x4d07fd},
    // 10 C2M1: Weg b, Export/SSE/c2m1/c2m1_DropShip.SSE (Push bei 0x4caf3d), Dropship01 DoorOpen bei t 80000.
    {"C2M1", StartKind::Dropship, "", {983.78f, 103.96f, 8.04f}, kUp, "launch_v", 0x4caf3d},
    // 11 C2M2: Weg b, Export/SSE/c2m2/c2m2_DropShip.SSE (Push bei 0x4c31a7), Dropship01 DoorOpen bei t 78400.
    {"C2M2", StartKind::Dropship, "", {135.84f, 847.37f, 15.00f}, kUp, "launch_v", 0x4c31a7},
    // 12 C2M3: Weg b, Export/SSE/c2m3/c2m3_DropShip.SSE (Push bei 0x4baf37), Dropship01 DoorOpen bei t 48000.
    {"C2M3", StartKind::Dropship, "", {1117.17f, 834.13f, 3.83f}, kUp, "launch_v", 0x4baf37},
    // 13 C2M4: Weg b, Export/SSE/c2m4/c2m4_DropShip.SSE (Push bei 0x4c56c5), Dropship01 DoorOpen bei t 80000.
    {"C2M4", StartKind::Dropship, "", {566.03f, 709.95f, 24.00f}, kUp, "launch_v", 0x4c56c5},
    // 14 C2M5: Weg b, Export/SSE/c2m5/c2m5_DropShip.SSE (Push bei 0x4bddce), Dropship01 DoorOpen bei t 48000.
    {"C2M5", StartKind::Dropship, "", {153.52f, 208.41f, 26.57f}, kUp, "launch_v", 0x4bddce},
    // 15 C2M6: Weg b, Export/SSE/C2M6/dropplusone.SSE (Push bei 0x4b8635), Dropship01 DoorOpen bei t 104000.
    {"C2M6", StartKind::Dropship, "", {138.03f, 1068.47f, 73.63f}, kUp, "launch_v", 0x4b8635},
    // 16 C2M7: Weg b, Export/SSE/c2m7/c2m7_dropship.SSE (Push bei 0x4c0020), "DS10 Point" DoorOpen bei t 67040.
    {"C2M7", StartKind::Dropship, "", {535.73f, 1111.25f, 19.60f}, kUp, "launch_v", 0x4c0020},
    // 17 C3M1: Weg c, Export/SSE/C3M1/Ss_Intro.sse (Push bei 0x4d37e5), Point01 am Ende der Sequenz (P4, t 48000).
    {"C3M1", StartKind::Point, "", {933.22f, 37.41f, 16.19f}, kUp, "launch_v", 0x4d37e5},
    // 18 C3M2: Weg b, Export/SSE/c3m2/c3m2_dropship.SSE (Push bei 0x4d577a), Dropship01 DoorOpen bei t 78720.
    {"C3M2", StartKind::Dropship, "", {323.54f, 890.28f, 32.27f}, kUp, "launch_v", 0x4d577a},
    // 19 C3M3: Weg b, Export/SSE/c3m3/c3m3_DropShip.SSE (Push bei 0x4d7e90), Dropship01 DoorOpen bei t 49920.
    {"C3M3", StartKind::Dropship, "", {965.98f, 116.30f, 32.10f}, kUp, "launch_v", 0x4d7e90},
    // 20 C3M4: Weg b, Export/SSE/c3m4/c3m4_DropShip.SSE (Push bei 0x4dd082), Dropship01 DoorOpen bei t 94880.
    {"C3M4", StartKind::Dropship, "", {246.71f, 1117.08f, 44.43f}, kUp, "launch_v", 0x4dd082},
    // 21 C3M5: c3m5_begin_mission_4e1220 schickt 0x915 mit den festen Vektoren 0x5792f0 (Lage) und 0x579300
    // (Richtung), Pushes bei 0x4e1234 und 0x4e122f; der Handler (Klasse 0x1a, 0x4e0640) ruft
    // dispatch_133_497b60("launch_v", ...), Push bei 0x4e0a6f.
    {"C3M5",
     StartKind::ScriptLanding,
     "",
     {151.5f, 1200.3f, 76.8f},
     {0.99503702f, 0.09950300f, 0.0f},
     "launch_v",
     0x4e0a6f},
    // 22 C3M6: Weg b, Export/SSE/c3m6/c3m6_Drop.SSE (Push bei 0x4e3f54), Dropship-Cargo01 DoorOpen bei t 95840. Das
    // launch_v bei 0x4e4828 gehört zu einem Knotenauslöser mitten im Einsatz.
    {"C3M6", StartKind::Dropship, "", {332.07f, 1133.05f, 56.58f}, kUp, "launch_v", 0x4e3f54},
    // 23 C3M7: Create lädt Export/SSE/C3M7/C3m7_Intro.SSE (Push bei 0x4e5741); deren Skriptsequenz C3M7SS1
    // (c3m7_ss1_on_message_50c110) ruft bei Nachricht 1 dispatch_133_497b60("launch_v", Lage von "CAM TARG", ...),
    // Push bei 0x50c243. Punkt: "CAM TARG" P0. Blick vermutet (16 a), das Original dreht (0, 1, 0) mit der Drehung von
    // "CAM TARG" (quat_rotate_vec3_53d050).
    {"C3M7", StartKind::ScriptLanding, "", {1109.67f, 1252.96f, 94.23f}, kUp, "launch_v", 0x50c243},
    // 24 ENDGAME: vermutet. Klasse 0x1d (Handler 0x4ecc50, Abspann) steht in tables_register_all_51aa30, nicht in
    // tables_register_all_4ed8e0; ihre Sequenz endseq.SSE hat keine Landung des Teams, es gibt keine Platzierung und
    // keinen Beleg für einen Startplatz (das Skript hält das Team an, mission/scripts/endgame.h). Das Wegnetz hat
    // sieben
    // Knoten (einer Typ 9 mit Notiz "H_1" in 321 m Höhe, sechs Typ 0xe) und keine Region; das Team steht darum
    // nirgends "im Wegnetz". Knoten H_1 (z vom Boden, 18,5 m), damit das Team auf der Karte steht.
    {"ENDGAME", StartKind::NavNode, "H_1", {}, kUp, "launch_v", 0},
}};

}  // namespace

std::span<const StartPlacement> start_placements() {
    return kStarts;
}

}  // namespace restta::mission

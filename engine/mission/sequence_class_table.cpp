// Klassen der Objekte aus Befehl 7 der Skriptsequenzen (mission/sequence_class_table.h), Tabelle aus der Exe nach
// docs/engine/architektur.md 15.
//
// Stand: StarshipTroopers.exe Nvidia-Stand (PE-Zeitstempel 0x3bdd24e3), Basis 0x400000. Gelesen aus dem Nachbau
// (src/re/game/text_51.cpp, text_w24_10.cpp, text_w24_11.cpp, text_51_w201.cpp, text_w23_2.cpp, text_w23_4.cpp,
// text_w23_6.cpp, text_w24_9.cpp, text_50.cpp, text_50b.cpp) und Bytes der Exe.
//
// Aufbau je Klasse: Name und Anmeldung (register_entry bzw. table_entry_init: Kennung, Nachrichtenfunktion, Name),
// Paartabelle der Befehle (je 8 Byte: +0 Zeiger auf den Namen, +4 Wert; gelesen von entries_resolve_type8_pairs_51ca70
// in Nachricht 1 der Klasse), Modell und das Objekt, das Nachricht 1 anlegt. Die Wirkung je Fall steht am Eintrag mit
// der Adresse der Verzweigung. Datentest: tests/mission/test_sequence_player.cpp (Namen, Paartabellen, Modelle und
// jede Nachrichten- und Tonnummer als push im Code der Klasse).
//
// Nur die Klassen der Kampagne Kapitel 1 und die Objekte, die dort vorkommen (Umfang Welle 8, 13.30). Andere Klassen
// (Kapitel 2, 3, ENDGAME: EndTacF, C2M3Terran, TASKID_SSC2M6SS1 ...) meldet der Abspieler je Name einmal als unbekannt.
#include "mission/sequence_class_table.h"

#include "core/files.h"

#include <array>

namespace restta::mission {

namespace {

using A = SequenceAction;

// Landungsschiff, Paartabelle 0x58a190 (16 Einträge). Fälle in dropship_on_message_512180 (Sprungtabelle 0x512e54):
// 6 GearUp Ton 0x2f9, 7 GearDown Ton 0x2fa, 8 DoorOpen Ton 0x2fd, 9 DoorClose: Log "STSS_MESS_DROPSHIP_DOOR_CLOSE"
// (0x58a34c), 0x915 mit der Lage des Modells an die Mission (global_5b7e88), Ton 0x2fe; 11 DropShipDie: Bindung lösen
// (entries_clear_bit1_by_key_51cba0), Nachricht 2; 12 in 0x512180 ohne Wirkung; 13 setzt +0x18 = 0 (Modell bleibt);
// 4 CameraLock: Versatz aus "%f %f %f %f %f %f" (0x588460, ohne Argumente (30, 34, 40), Winkel mal 0x55c368 Grad),
// Kamerabit der Komponente "Camera" (0x58a344) aus, 0x636/0x62c an die Kamerasteuerung, +0x90 = 1 (je Bild Kamera =
// Lage des Modells + Versatz); 5 CameraTrack wie 4 mit einer Komponente aus dem Argument.
constexpr std::array<SequenceCommandEntry, 16> kDropShip = {{
    {"StartBackThrusters", 0, A::None},    // 0
    {"StopBackThrusters", 1, A::None},     // 1
    {"StartBottomThrusters", 2, A::None},  // 2
    {"StopBottomThrusters", 3, A::None},   // 3
    {"CameraLock", 4, A::CameraLock},      // 4
    {"CameraTrack", 5, A::Unsupported},    // 5
    {"DropShipGearUp", 6, A::Sound, 0x2f9},      // 6
    {"DropShipGearDown", 7, A::Sound, 0x2fa},    // 7
    {"DropShipDoorOpen", 8, A::Sound, 0x2fd},    // 8
    {"DropShipDoorClose", 9, A::DropshipLanded, 0x2fe, 0x915},  // 9
    {"DropShipFly", 10, A::None},          // 10
    {"DropShipDie", 11, A::Die},           // 11
    {"DropShipSetName", 12, A::None},      // 12: in 0x512180 ohne Wirkung
    {"DropShipSetNotDestroy", 13, A::NotDestroy},  // 13
    {"DropShipSoundOff", 14, A::None},     // 14
    {"DropShipEndGameCreate", 15, A::None},  // 15: außerhalb der Sprungtabelle (0..14)
}};
// SSDropShipM (entry_3d_message_511db0): Wert 12 liest den Namen ("%s" 0x56477c) und schickt 0xc19 an sich (Objekt
// suchen oder Dropship.pow anlegen, in 0x512180), Wert 15 legt Export/Pows/DropshipEndSeq.pow an (ENDGAME), alles
// andere wie 0x512180.
constexpr std::array<SequenceCommandEntry, 16> kDropShipM = {{
    {"StartBackThrusters", 0, A::None},
    {"StopBackThrusters", 1, A::None},
    {"StartBottomThrusters", 2, A::None},
    {"StopBottomThrusters", 3, A::None},
    {"CameraLock", 4, A::CameraLock},
    {"CameraTrack", 5, A::Unsupported},
    {"DropShipGearUp", 6, A::Sound, 0x2f9},
    {"DropShipGearDown", 7, A::Sound, 0x2fa},
    {"DropShipDoorOpen", 8, A::Sound, 0x2fd},
    {"DropShipDoorClose", 9, A::DropshipLanded, 0x2fe, 0x915},
    {"DropShipFly", 10, A::None},
    {"DropShipDie", 11, A::Die},
    {"DropShipSetName", 12, A::CreateObject},
    {"DropShipSetNotDestroy", 13, A::NotDestroy},
    {"DropShipSoundOff", 14, A::None},
    {"DropShipEndGameCreate", 15, A::Unsupported},
}};

// Rückholboot, Paartabelle 0x58a810 (14 Einträge). Fälle in entry_72_message_518d70 (Sprungtabelle 0x5195a4):
// 4 GearDown Ton 0x300, 5 GearUp Ton 0x2ff, 6 DoorOpen Ton 0x303, 7 DoorClose Ton 0x304, 9 Land: Log
// "STSS_MESS_RETRIEVALBOAT_LANDED" (0x588810), 0x917 mit der Lage des Modells an die Mission; 10 RetrievalBoatDie:
// Nachricht 2, Modell vergessen (+0x14 = 0, nicht frei); 11 CreateDObject: Objekt mit dem Namen suchen
// (list_28_find_by_name_542750) oder Export/Pows/retboat.pow (0x56de48) anlegen; 12 DestroyDObject: Objekt frei.
// Nachricht 2 gibt das Modell nicht frei (das Boot bleibt bis DestroyDObject, ret_out findet es wieder).
constexpr std::array<SequenceCommandEntry, 14> kRetrievalBoat = {{
    {"StartBackThrusters", 0, A::None},
    {"StopBackThrusters", 1, A::None},
    {"StartBottomThrusters", 2, A::None},
    {"StopBottomThrusters", 3, A::None},
    {"GearDown", 4, A::Sound, 0x300},
    {"GearUp", 5, A::Sound, 0x2ff},
    {"DoorOpen", 6, A::Sound, 0x303},
    {"DoorClose", 7, A::Sound, 0x304},
    {"Fly", 8, A::None},
    {"Land", 9, A::BoatLanded, -1, 0x917},
    {"RetrievalBoatDie", 10, A::Die},
    {"CreateDObject", 11, A::CreateObject},
    {"DestroyDObject", 12, A::DestroyObject},
    {"CreateSmoke", 13, A::None},
}};

// DS10-Schiff, Paartabelle 0x58a468 (16 Einträge). Fälle in ds10ship_message_514780 (Sprungtabelle 0x51558c):
// 9 DoorClose: "STSS_MESS_DS10SHIP_DOOR_CLOSE" (0x58a59c) und 0x915; 11 Land: "STSS_MESS_DS10SHIP_LANDED" (0x58a574)
// und 0x917; 12 Die; 14 CreateDObject (Export/Pows/DS10.pow 0x5657dc); 15 DestroyDObject (einzige Freigabe des Modells
// in 0x514780); 13 in 0x514780 ohne Wirkung, in SSDS10ShipM (ssds10shipm_message_514590) 0xc19 mit dem Namen.
constexpr std::array<SequenceCommandEntry, 16> kDs10Ship = {{
    {"StartBackThrusters", 0, A::None},
    {"StopBackThrusters", 1, A::None},
    {"StartBottomThrusters", 2, A::None},
    {"StopBottomThrusters", 3, A::None},
    {"CameraLock", 4, A::CameraLock},
    {"CameraTrack", 5, A::Unsupported},
    {"GearUp", 6, A::None},
    {"GearDown", 7, A::None},
    {"DoorOpen", 8, A::None},
    {"DoorClose", 9, A::DropshipLanded, -1, 0x915},
    {"Fly", 10, A::None},
    {"Land", 11, A::BoatLanded, -1, 0x917},
    {"Die", 12, A::Die},
    {"SetName", 13, A::None},
    {"CreateDObject", 14, A::CreateObject},
    {"DestroyDObject", 15, A::DestroyObject},
}};
constexpr std::array<SequenceCommandEntry, 16> kDs10ShipM = {{
    {"StartBackThrusters", 0, A::None},
    {"StopBackThrusters", 1, A::None},
    {"StartBottomThrusters", 2, A::None},
    {"StopBottomThrusters", 3, A::None},
    {"CameraLock", 4, A::CameraLock},
    {"CameraTrack", 5, A::Unsupported},
    {"GearUp", 6, A::None},
    {"GearDown", 7, A::None},
    {"DoorOpen", 8, A::None},
    {"DoorClose", 9, A::DropshipLanded, -1, 0x915},
    {"Fly", 10, A::None},
    {"Land", 11, A::BoatLanded, -1, 0x917},
    {"Die", 12, A::Die},
    {"SetName", 13, A::CreateObject},
    {"CreateDObject", 14, A::CreateObject},
    {"DestroyDObject", 15, A::DestroyObject},
}};

// Frachtschiff (Transporter C1M4), Paartabelle 0x589f60 (14 Einträge). Fälle in cargoship_on_message_510080:
// 4 GearUp Ton 0x305, 5 GearDown Ton 0x306, 6 DoorOpen Ton 0x308, 7 DoorClose Ton 0x309 (Log 0x58a0d8, keine
// Nachricht an die Mission), 9 "Die2": Nachricht 2, 10 ohne Wirkung (SSCargoShipM sscargoshipm_message_50fec0: 0xc19
// mit dem Namen), 11 CreateDObject (Export/Pows/Cargo.pow 0x58a120), 12 DestroyDObject, 13 +0x9c = 0 (Modell bleibt).
// Nachricht 2 gibt das Modell frei, wenn +0x9c == 1 (Vorgabe aus Nachricht 1).
// ORIGINAL: Die Tabelle kennt "Die" nicht ("Die2"); "Die" in c1m4_transports.sse bleibt ohne Wirkung (Wert -1).
constexpr std::array<SequenceCommandEntry, 14> kCargoShip = {{
    {"StartBackThrusters", 0, A::None},
    {"StopBackThrusters", 1, A::None},
    {"StartBottomThrusters", 2, A::None},
    {"StopBottomThrusters", 3, A::None},
    {"GearUp", 4, A::Sound, 0x305},
    {"GearDown", 5, A::Sound, 0x306},
    {"DoorOpen", 6, A::Sound, 0x308},
    {"DoorClose", 7, A::Sound, 0x309},
    {"Fly", 8, A::None},
    {"Die2", 9, A::Die},
    {"DropShipSetName", 10, A::None},
    {"CreateDObject", 11, A::CreateObject},
    {"DestroyDObject", 12, A::DestroyObject},
    {"DropShipSetNotDestroy", 13, A::NotDestroy},
}};
constexpr std::array<SequenceCommandEntry, 14> kCargoShipM = {{
    {"StartBackThrusters", 0, A::None},
    {"StopBackThrusters", 1, A::None},
    {"StartBottomThrusters", 2, A::None},
    {"StopBottomThrusters", 3, A::None},
    {"GearUp", 4, A::Sound, 0x305},
    {"GearDown", 5, A::Sound, 0x306},
    {"DoorOpen", 6, A::Sound, 0x308},
    {"DoorClose", 7, A::Sound, 0x309},
    {"Fly", 8, A::None},
    {"Die2", 9, A::Die},
    {"DropShipSetName", 10, A::CreateObject},
    {"CreateDObject", 11, A::CreateObject},
    {"DestroyDObject", 12, A::DestroyObject},
    {"DropShipSetNotDestroy", 13, A::NotDestroy},
}};

// Explosionen, Paartabelle 0x587248 (4). entry_7a_message_4fac30 (Sprungtabelle 0x4fb2ac): Sprites an der Komponente
// (Argumente "%f %f" 0x5872b8 bzw. "%f %f %f %f %f" 0x5872a8) und Ton 0x315 bis 0x318.
constexpr std::array<SequenceCommandEntry, 4> kExplosion = {{
    {"Explosion1", 0, A::Sound, 0x315},
    {"Explosion2", 1, A::Sound, 0x316},
    {"Explosion3_0", 2, A::Sound, 0x317},
    {"Explosion3_1", 3, A::Sound, 0x318},
}};
// Plasmastoß, Paartabelle 0x5873a8 (4). entry_78_message_4fd430: Größe, Rate, Ton per rand() aus 0x310 bis 0x314
// (ohne Zufallsquelle im Abspieler nicht umgesetzt), Ende.
constexpr std::array<SequenceCommandEntry, 4> kPlasmaBurst = {{
    {"SetSize", 0, A::None},
    {"SetRate", 1, A::None},
    {"PlaySound", 2, A::Unsupported},
    {"StopPlasma", 3, A::None},
}};
// Explodierende Modelle (ssretrievalboatexplode_message_51a7e0 mit Export/Pows/RetboatExpC1m2s5.pow 0x58a940,
// ssdropshipexplode_message_514260 mit Export/Pows/dropship_exp_c1m2s2.pow 0x58a3e0), je eine Paartabelle mit "Explode".
constexpr std::array<SequenceCommandEntry, 1> kRetrievalBoatExplode = {{{"Explode", 0, A::Unsupported}}};
constexpr std::array<SequenceCommandEntry, 1> kDropShipExplode = {{{"Explode", 0, A::Unsupported}}};

// Sequenzklassen der Kampagne Kapitel 1. Nachrichten an die Mission (global_5b7ec8 bzw. das zweite Argument der
// Sequenz) als SequenceMessage.
// SSC1M2SS1 (fn_500c90, Tabelle 0x5877b0): Modus der Bugs war01, war02, war05.
constexpr std::array<SequenceCommandEntry, 1> kC1m2Ss1 = {{{"SetBugMode", 0, A::Unsupported}}};
// SSC1M2SS2 (ssc1m2ss2_on_message_501120, Tabelle 0x587818): Fall 0 schickt 0x93a und zwei Rauchwolken.
constexpr std::array<SequenceCommandEntry, 1> kC1m2Ss2 = {{{"ShipExplode", 0, A::Message, -1, 0x93a}}};
// SSC1M4SS1 (ssc1m4ss1_message_5013d0, Tabelle 0x587878, 7 Einträge; Verzweigung über Wert - 1, Sprungtabelle
// 0x501588): 1 Einheitenmodus 0x1c13, 2 bis 5 Nachrichten 0x93a bis 0x93d, 6 Einheit zerstören.
// ORIGINAL: "SetUnitMode" steht mit 0 und 1 in der Tabelle; die Suche liefert den ersten (0), Wert 0 hat keinen Fall.
constexpr std::array<SequenceCommandEntry, 7> kC1m4Ss1 = {{
    {"SetUnitMode", 0, A::None},
    {"SetUnitMode", 1, A::Unsupported},
    {"StopTrucks", 2, A::Message, -1, 0x93a},
    {"CargoShipsLand", 3, A::Message, -1, 0x93b},
    {"PickupTrucks", 4, A::Message, -1, 0x93c},
    {"PickupTrucksGone", 5, A::Message, -1, 0x93d},
    {"DestroyUnit", 6, A::Unsupported},
}};
// SSC1M5INIT (ssc1m5init_on_message_502300, Tabelle 0x587ee8): Kapseltür PodDoor_B.
constexpr std::array<SequenceCommandEntry, 1> kC1m5Init = {{{"SetTerranMode", 0, A::Unsupported}}};
// SSC1M5SS2 (c1m5_ss2_on_message_502480, Tabelle 0x587f30): 0 Einheitenmodus, 1 Kapseltür öffnen (0x23b), 2 0x93a.
constexpr std::array<SequenceCommandEntry, 3> kC1m5Ss2 = {{
    {"SetUnitMode", 0, A::Unsupported},
    {"OpenDropPod", 1, A::Unsupported},
    {"EngineerTalk", 2, A::Message, -1, 0x93a},
}};
// SSC1M5SS4 (fn_5028d0, Tabelle 0x588060): 3 CivsShipLand schickt 0x93b (Sprungtabelle als Kette, Marke L_502d51).
constexpr std::array<SequenceCommandEntry, 4> kC1m5Ss4 = {{
    {"SetUnitMode", 0, A::Unsupported},
    {"DestroyUnit", 1, A::Unsupported},
    {"Pause", 2, A::Unsupported},
    {"CivsShipLand", 3, A::Message, -1, 0x93b},
}};
// SSC1M6INIT (fn_502e40, Tabelle 0x588218): Nachricht 1 legt die Türen PodDoor_A und FortDoor_A als Einheiten an
// (dispatch_113_49ade0) und meldet je 0x93d (Tür, 0 bzw. 1).
constexpr std::array<SequenceCommandEntry, 2> kC1m6Init = {{
    {"SetTerranMode", 0, A::Unsupported},
    {"GoHere", 1, A::Unsupported},
}};
constexpr std::array<SequenceInitMessage, 2> kC1m6InitMessages = {{{0x93d, 0}, {0x93d, 1}}};
// SSC1M6SS3 (ssc1m6ss3_on_message_503290, Tabelle 0x588268): bindet den ersten Darsteller an "Troop01" (0x58827c).
constexpr std::array<SequenceCommandEntry, 1> kC1m6Ss3 = {{{"SetTerranMode", 0, A::Unsupported}}};
// SSC1M6SS4 (c1m6_ss4_message_503430, Tabelle 0x588298): Nachricht 1 bindet den ersten Darsteller an "Troop01", legt
// James Owen (Typ 0xd5, Name 0x5882d0) an "Col Owen" an und meldet 0x93d (Owen, 2) und 0x93f; 0xc14 Fall 2 0x93e.
constexpr std::array<SequenceCommandEntry, 4> kC1m6Ss4 = {{
    {"SetTerranMode", 0, A::Unsupported},
    {"GoHere", 1, A::Unsupported},
    {"OwenSpeak", 2, A::Message, -1, 0x93e},
    {"OpenDropPod", 3, A::Unsupported},
}};
constexpr std::array<SequenceInitMessage, 2> kC1m6Ss4Messages = {{{0x93d, 2}, {0x93f, 0}}};
// SSC1M7SS5 (c1m7_ss5_message_509c80, Tabelle 0x589250): Einsturz der Wand im Tunnel (Ton, Tanker).
constexpr std::array<SequenceCommandEntry, 1> kC1m7Ss5 = {{{"CollapseWall", 0, A::Unsupported}}};
// SSC1M7SS6 (c1m7_ss6_on_message_509f50, Tabelle 0x589308).
constexpr std::array<SequenceCommandEntry, 1> kC1m7Ss6 = {{{"SetUnitMode", 0, A::Unsupported}}};
// SSC1M7SS8 (c1m7_ss8_message_50a1c0, Tabelle 0x589330): Darsteller "Troop%02d" (0x5893ac).
constexpr std::array<SequenceCommandEntry, 2> kC1m7Ss8 = {{
    {"SetUnitMode", 0, A::Unsupported},
    {"DestroyUnit", 1, A::Unsupported},
}};

// Klassen. Größen der Funktionen aus progress/nvidia-StarshipTroopers-functions.csv.
constexpr std::array<SequenceClassEntry, 23> kClasses = {{
    // Landungsschiffe: Modell Export/Pows/Dropship.pow (0x56de2c, 0xc19 in 0x512180); Nachricht 2 gibt es frei,
    // wenn +0x18 == 1 (spw_object_free_53f970).
    {"SSDropShip", 0x58a2c4, 0x3c, 0x512180, 0x512180, 3216, 0x58a190, kDropShip, "Export/Pows/Dropship.pow", 0x56de2c,
     "DropShip", 0x58a38c, true, true, {}},  // 0
    {"SSDropShipM", 0x58a2b8, 0x3d, 0x511db0, 0x512180, 3216, 0x58a190, kDropShipM, "Export/Pows/Dropship.pow",
     0x56de2c, {}, 0, true, true, {}},  // 1
    {"SSDropShipExplode", 0x58a3a0, 0x3e, 0x514260, 0x514260, 460, 0x58a398, kDropShipExplode, {}, 0, {}, 0, false,
     false, {}},  // 2
    {"SSRetrievalBoat", 0x58a8bc, 0x72, 0x518d70, 0x518d70, 2100, 0x58a810, kRetrievalBoat, "Export/Pows/retboat.pow",
     0x56de48, {}, 0, false, false, {}},  // 3
    {"SSRetrievalBoatExplode", 0x58a8f0, 0x73, 0x51a7e0, 0x51a7e0, 460, 0x58a8e8, kRetrievalBoatExplode, {}, 0, {}, 0,
     false, false, {}},  // 4
    {"SSDS10Ship", 0x58a4fc, 0x74, 0x514780, 0x514780, 3527, 0x58a468, kDs10Ship, "Export/Pows/DS10.pow", 0x5657dc, {},
     0, false, false, {}},  // 5
    {"SSDS10ShipM", 0x58a4f0, 0x75, 0x514590, 0x514780, 3527, 0x58a468, kDs10ShipM, "Export/Pows/DS10.pow", 0x5657dc,
     {}, 0, false, false, {}},  // 6
    {"SSCargoShip", 0x58a078, 0x76, 0x510080, 0x510080, 2404, 0x589f60, kCargoShip, "Export/Pows/Cargo.pow", 0x58a120,
     "CargoShip", 0x58a084, true, false, {}},  // 7
    {"SSCargoShipM", 0x58a068, 0x77, 0x50fec0, 0x510080, 2404, 0x589f60, kCargoShipM, "Export/Pows/Cargo.pow",
     0x58a120, {}, 0, true, false, {}},  // 8
    {"ExplosionEffect", 0x587780, 0x7a, 0x4fac30, 0x4fac30, 1659, 0x587248, kExplosion, {}, 0, {}, 0, false, false,
     {}},  // 9
    {"PlasmaBurstEffect", 0x58776c, 0x78, 0x4fd430, 0x4fd430, 1028, 0x5873a8, kPlasmaBurst, {}, 0, {}, 0, false, false,
     {}},  // 10
    {"SSC1M2SS1", 0x5877c4, 0x40, 0x500c90, 0x500c90, 1054, 0x5877b0, kC1m2Ss1, {}, 0, {}, 0, false, false, {}},  // 11
    {"SSC1M2SS2", 0x58782c, 0x41, 0x501120, 0x501120, 289, 0x587818, kC1m2Ss2, {}, 0, {}, 0, false, false, {}},  // 12
    {"SSC1M4SS1", 0x587908, 0x42, 0x5013d0, 0x5013d0, 439, 0x587878, kC1m4Ss1, {}, 0, {}, 0, false, false, {}},  // 13
    {"SSC1M5INIT", 0x587f00, 0x43, 0x502300, 0x502300, 260, 0x587ee8, kC1m5Init, {}, 0, {}, 0, false, false, {}},  // 14
    {"SSC1M5SS2", 0x587f64, 0x44, 0x502480, 0x502480, 977, 0x587f30, kC1m5Ss2, {}, 0, {}, 0, false, false, {}},  // 15
    {"SSC1M5SS4", 0x588090, 0x45, 0x5028d0, 0x5028d0, 1239, 0x588060, kC1m5Ss4, {}, 0, {}, 0, false, false, {}},  // 16
    {"SSC1M6INIT", 0x588230, 0x47, 0x502e40, 0x502e40, 865, 0x588218, kC1m6Init, {}, 0, {}, 0, false, false,
     kC1m6InitMessages},  // 17
    {"SSC1M6SS3", 0x588270, 0x48, 0x503290, 0x503290, 298, 0x588268, kC1m6Ss3, {}, 0, {}, 0, false, false, {}},  // 18
    {"SSC1M6SS4", 0x5882c4, 0x49, 0x503430, 0x503430, 662, 0x588298, kC1m6Ss4, {}, 0, {}, 0, false, false,
     kC1m6Ss4Messages},  // 19
    {"SSC1M7SS5", 0x589268, 0x4a, 0x509c80, 0x509c80, 599, 0x589250, kC1m7Ss5, {}, 0, {}, 0, false, false, {}},  // 20
    {"SSC1M7SS6", 0x589310, 0x4b, 0x509f50, 0x509f50, 498, 0x589308, kC1m7Ss6, {}, 0, {}, 0, false, false, {}},  // 21
    {"SSC1M7SS8", 0x589340, 0x4c, 0x50a1c0, 0x50a1c0, 742, 0x589330, kC1m7Ss8, {}, 0, {}, 0, false, false, {}},  // 22
}};

}  // namespace

std::span<const SequenceClassEntry> sequence_classes() { return kClasses; }

const SequenceClassEntry* find_sequence_class(std::string_view name) {
    for (const SequenceClassEntry& c : kClasses)
        if (files::iequals(c.name, name)) return &c;
    return nullptr;
}

const SequenceCommandEntry* find_sequence_command(const SequenceClassEntry& c, std::string_view name) {
    for (const SequenceCommandEntry& e : c.commands)
        if (files::iequals(e.name, name)) return &e;
    return nullptr;
}

}  // namespace restta::mission

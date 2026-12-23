// Klassen der Objekte aus Befehl 7 der Skriptsequenzen (mission/sequence_class_table.h), Tabelle aus der Exe nach
// docs/engine/architektur.md 15.
//
// Stand: StarshipTroopers.exe Nvidia-Stand (PE-Zeitstempel 0x3bdd24e3), Basis 0x400000. Gelesen aus dem Nachbau
// (src/re/game/text_51.cpp, text_w24_10.cpp, text_w24_11.cpp, text_51_w201.cpp, text_w23_2.cpp, text_w23_4.cpp,
// text_w23_6.cpp, text_w24_9.cpp, text_50.cpp, text_50b.cpp), dem Dekompilat der Nachrichtenfunktionen und den Bytes
// der Exe.
//
// Aufbau je Klasse: Name und Anmeldung (register_entry bzw. table_entry_init: Kennung, Nachrichtenfunktion, Name),
// Paartabelle der Befehle (je 8 Byte: +0 Zeiger auf den Namen, +4 Wert; gelesen von entries_resolve_type8_pairs_51ca70
// in Nachricht 1 der Klasse), Modell und das Objekt, das Nachricht 1 anlegt, sowie die Schritte beim Anlegen und am
// Ende. Die Wirkung je Fall steht am Eintrag mit der Adresse der Verzweigung. Datentest:
// tests/mission/test_sequence_classes.cpp (Namen, Paartabellen, Modelle, Einträge, jede Nachrichten- und Tonnummer im
// Code der Klasse; jede Klasse und jeder Befehl der 135 .sse der Installation).
//
// Alle Klassen, die eine .sse der Installation anlegt (25 Einsätze, med_evac, specimen_capture).
#include "mission/sequence_class_table.h"

#include "core/files.h"

#include <array>

namespace restta::mission {

namespace {

using A = SequenceAction;
using K = SequenceStepKind;

constexpr std::string_view kModelDropship = "Export/Pows/Dropship.pow";        // 0x56de2c
constexpr std::string_view kModelRetboat = "Export/Pows/retboat.pow";          // 0x56de48
constexpr std::string_view kModelDs10 = "Export/Pows/DS10.pow";                // 0x5657dc
constexpr std::string_view kModelCargo = "Export/Pows/Cargo.pow";              // 0x58a120
constexpr std::string_view kModelCaptureBoat = "Export/Pows/captureboat.pow";  // 0x56ddf4
constexpr std::string_view kModelMedevac = "Export/Pows/MedEvacBoat.pow";      // 0x56de10
constexpr std::string_view kModelTacfighter = "Export/Pows/Tacfighter.pow";    // 0x56fd38
constexpr std::string_view kModelRock = "Export/Pows/rock.pow";                // 0x56fcc0

// Türmodelle der Klasse 193 (0xc1) nach der Nummer der Variante (Sprungtabelle 0x470020 in 0x46f6c0, Logzeile
// "Creating Door Type [%d]" 0x565768).
constexpr std::string_view kDoorPodA = "Export/Pows/PodDoor_A.pow";             // 0, 0x56574c
constexpr std::string_view kDoorFortA = "Export/Pows/FortDoor_A.pow";           // 2, 0x565714
constexpr std::string_view kDoorBase = "Export/Pows/BaseDoor.POW";              // 3, 0x5656f8
constexpr std::string_view kDoorGate = "Export/Pows/GateUndamaged.POW";         // 4, 0x5656d8
constexpr std::string_view kDoorStation = "Export/Pows/c2m3powrstatndoor.pow";  // 5, 0x5656b4
constexpr std::string_view kDoorC2m3 = "Export/Pows/c2m3_baseDoor.pow";         // 6, 0x565694

// ---------------------------------------------------------------- Schiffe

// Landungsschiff, Paartabelle 0x58a190 (16 Einträge). Fälle in dropship_on_message_512180 (Sprungtabelle 0x512e54):
// 6 GearUp Ton 0x2f9, 7 GearDown Ton 0x2fa, 8 DoorOpen Ton 0x2fd, 9 DoorClose: Log "STSS_MESS_DROPSHIP_DOOR_CLOSE"
// (0x58a34c), 0x915 mit der Lage des Modells an die Mission (global_5b7e88), Ton 0x2fe; 11 DropShipDie: Bindung lösen
// (entries_clear_bit1_by_key_51cba0), Nachricht 2; 12 in 0x512180 ohne Wirkung; 13 setzt +0x18 = 0 (Modell bleibt);
// 4 CameraLock: Versatz und drei Winkel aus "%f %f %f %f %f %f" (0x588460, ohne Argumente (30, 34, 40) ohne
// Winkel, Winkel mal 0x55c368 = Grad), Kamerabit der Komponente "Camera" (0x58a344) aus, 0x636/0x62c an die
// Kamerasteuerung, +0x90 = 1 (je Bild Kamera = Lage des Modells + Versatz, Blick aus den Winkeln, 0x53d170).
// 5 CameraTrack "Komponente" (DS10: 0x514780 Fall 5, sscanf "%s"): Kamerabit dieser Komponente aus, +0x90 = 1; der
// Versatz bleibt der des letzten CameraLock (vorher 0).
constexpr std::array<SequenceCommandEntry, 16> kDropShip = {{
    {"StartBackThrusters", 0, A::None},
    {"StopBackThrusters", 1, A::None},
    {"StartBottomThrusters", 2, A::None},
    {"StopBottomThrusters", 3, A::None},
    {"CameraLock", 4, A::CameraLock},
    {"CameraTrack", 5, A::CameraTrack},
    {"DropShipGearUp", 6, A::Sound, 0x2f9},
    {"DropShipGearDown", 7, A::Sound, 0x2fa},
    {"DropShipDoorOpen", 8, A::Sound, 0x2fd},
    {"DropShipDoorClose", 9, A::DropshipLanded, 0x2fe, 0x915},
    {"DropShipFly", 10, A::None},
    {"DropShipDie", 11, A::Die},
    {"DropShipSetName", 12, A::None},  // in 0x512180 ohne Wirkung
    {"DropShipSetNotDestroy", 13, A::NotDestroy},
    {"DropShipSoundOff", 14, A::None},
    {"DropShipEndGameCreate", 15, A::None},  // außerhalb der Sprungtabelle (0..14)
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
    {"CameraTrack", 5, A::CameraTrack},
    {"DropShipGearUp", 6, A::Sound, 0x2f9},
    {"DropShipGearDown", 7, A::Sound, 0x2fa},
    {"DropShipDoorOpen", 8, A::Sound, 0x2fd},
    {"DropShipDoorClose", 9, A::DropshipLanded, 0x2fe, 0x915},
    {"DropShipFly", 10, A::None},
    {"DropShipDie", 11, A::Die},
    {"DropShipSetName", 12, A::CreateObject},
    {"DropShipSetNotDestroy", 13, A::NotDestroy},
    {"DropShipSoundOff", 14, A::None},
    {"DropShipEndGameCreate", 15, A::CreateObject, -1, 0, "Export/Pows/DropshipEndSeq.pow"},  // 0x584b74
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

// Farmfahrzeug von C2M4 (farm_in_on_message_5060c0, farm_out_on_message_504780), Fälle in der Grundklasse
// retrievalboat_on_message_5048a0, Paartabelle 0x588628 (14 Einträge): wie das Rückholboot, 13 UnbindDObject löst die
// Komponente. ABWEICHUNG: Das Absenken auf den Boden je Bild (ground_height_max_5061e0) entfällt.
constexpr std::array<SequenceCommandEntry, 14> kFarm = {{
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
    {"UnbindDObject", 13, A::Unbind},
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
    {"CameraTrack", 5, A::CameraTrack},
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
    {"CameraTrack", 5, A::CameraTrack},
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

// Fangschiff (entry_ba_message_50de30, Paartabelle 0x589dc8, specimen_capture.sse): Nachricht 1 legt das Objekt
// "CaptureShip" an; 3 CapShipPickUpBug meldet 0x91e. Vermutet: Nachricht 2 gibt das Modell frei.
constexpr std::array<SequenceCommandEntry, 8> kCaptureShip = {{
    {"CapShipFly", 0, A::None},
    {"CapShipDeploy", 1, A::None},
    {"CapShipDie", 2, A::Die},
    {"CapShipPickUpBug", 3, A::Message, -1, 0x91e},
    {"CaptureStartBackThrust", 4, A::None},
    {"CaptureStopBackThrust", 5, A::None},
    {"CaptureStartBottomThrust", 6, A::None},
    {"CaptureStartBackThrust", 7, A::None},
}};
// Sanitätsboot (medevacboat_message_517430, Paartabelle 0x58a6a0, med_evac.sse): 6 PickUp hängt den Gefallenen an
// "WoundedMIPoint", 3 DoorClose verbirgt ihn und meldet 0x920; beides macht game/medevac.h bei 0x920.
constexpr std::array<SequenceCommandEntry, 11> kMedevac = {{
    {"Fly", 0, A::None},
    {"Land", 1, A::None},
    {"DoorOpen", 2, A::None},
    {"DoorClose", 3, A::Message, -1, 0x920},
    {"LiftOff", 4, A::None},
    {"Die", 5, A::Die},
    {"PickUp", 6, A::None},
    {"MedevacStartBackThrust", 7, A::None},
    {"MedevacStopBackThrust", 8, A::None},
    {"MedevacStartBottomThrust", 9, A::None},
    {"MedevacStartBackThrust", 10, A::None},
}};

// Jäger der Schlusssequenz (entry_79_message_50d3b0, Paartabelle 0x589d30): 1 bis 3 legen ein Modell an der Komponente
// an und binden sie, 4 blendet das Bild ab (0x1616).
constexpr std::array<SequenceCommandEntry, 5> kEndTacF = {{
    {"ETacFDie", 0, A::Die},
    {"ETacFCreate", 1, A::CreateModel, -1, 0, "Export/Pows/TacfighterEndSeq.pow"},  // 0x584bb0
    {"ETacFCreateBig", 2, A::CreateModel, -1, 0, kModelTacfighter},
    {"ETacFCreateRV", 3, A::CreateModel, -1, 0, "Export/Pows/CaptureBoat.pow"},  // 0x584b94
    {"ETacFFade", 4, A::Message, -1, 0x1616},  // 0x1616 an das HUD (0x5b7ef0); das Skript ENDGAME blendet aus
}};

// ---------------------------------------------------------------- Effekte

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
// Leuchtkörper (flare_message_4fb3b0, Paartabelle 0x5872c0): Sprite sprites/effects/flare01 an der Komponente.
constexpr std::array<SequenceCommandEntry, 1> kFlare = {{{"SetSize", 0, A::None}}};
// Atomschlag (entry_7e_message_4fc0d0, Paartabelle 0x587388): Sprites und Ton 0x2c0.
constexpr std::array<SequenceCommandEntry, 1> kNuke = {{{"Explode", 0, A::Sound, 0x2c0}}};
// Explodierende Modelle (ssretrievalboatexplode_message_51a7e0 mit Export/Pows/RetboatExpC1m2s5.pow 0x58a940,
// ssdropshipexplode_message_514260 mit Export/Pows/dropship_exp_c1m2s2.pow 0x58a3e0), je eine Paartabelle mit
// "Explode".
constexpr std::array<SequenceCommandEntry, 1> kRetrievalBoatExplode = {{{"Explode", 0, A::Unsupported}}};
constexpr std::array<SequenceCommandEntry, 1> kDropShipExplode = {{{"Explode", 0, A::Unsupported}}};

// ---------------------------------------------------------------- Sequenzklassen, Kapitel 1

// Nachrichten an die Mission (global_5b7ec8 bzw. das zweite Argument der Sequenz) als SequenceMessage.

// SSC1M2SS1 (fn_500c90, Tabelle 0x5877b0): legt drei Krieger (Typ 0x1a, Computer) an und bindet sie an war01, war02,
// war05; SetBugMode setzt ihren Zustand.
constexpr std::array<SequenceCommandEntry, 1> kC1m2Ss1 = {{{"SetBugMode", 0, A::Anim}}};
constexpr std::array<SequenceStep, 3> kC1m2Ss1Init = {{
    {K::Spawn, "war01", 0x5877f8, 0, 0, 0x1a},
    {K::Spawn, "war02", 0x5877f0, 0, 0, 0x1a},
    {K::Spawn, "war05", 0x5877e8, 0, 0, 0x1a},
}};
// SSC1M2SS2 (ssc1m2ss2_on_message_501120, Tabelle 0x587818): Fall 0 schickt 0x93a und zwei Rauchwolken.
constexpr std::array<SequenceCommandEntry, 1> kC1m2Ss2 = {{{"ShipExplode", 0, A::Message, -1, 0x93a}}};

// SSC1M4SS1 (ssc1m4ss1_message_5013d0, Tabelle 0x587878, 7 Einträge; Verzweigung über Wert - 1, Sprungtabelle
// 0x501588): 1 Kopfmodus 0x1c13, 2 bis 5 Nachrichten 0x93a bis 0x93d, 6 Einheit entfernen (0x114).
// ORIGINAL: "SetUnitMode" steht mit 0 und 1 in der Tabelle; die Suche liefert den ersten (0), Wert 0 hat keinen Fall.
constexpr std::array<SequenceCommandEntry, 7> kC1m4Ss1 = {{
    {"SetUnitMode", 0, A::None},
    {"SetUnitMode", 1, A::None},
    {"StopTrucks", 2, A::Message, -1, 0x93a},
    {"CargoShipsLand", 3, A::Message, -1, 0x93b},
    {"PickupTrucks", 4, A::Message, -1, 0x93c},
    {"PickupTrucksGone", 5, A::Message, -1, 0x93d},
    {"DestroyUnit", 6, A::RemoveUnit},
}};

// SSC1M5INIT (ssc1m5init_on_message_502300, Tabelle 0x587ee8): setzt die Kapseltür (erster Darsteller) an
// "PodDoor_B".
constexpr std::array<SequenceCommandEntry, 1> kC1m5Init = {{{"SetTerranMode", 0, A::Anim}}};
constexpr std::array<SequenceStep, 1> kC1m5InitSteps = {{{K::PlaceActor, "PodDoor_B", 0x587f0c, 0, 0}}};
// SSC1M5SS2 (c1m5_ss2_on_message_502480, Tabelle 0x587f30): 0 Animation, 1 Kapseltür (zweites Argument) öffnen (0x23b),
// 2 0x93a. Die drei Pioniere (erstes Argument: Feld) bindet in der Engine das Skript (sse_attach).
constexpr std::array<SequenceCommandEntry, 3> kC1m5Ss2 = {{
    {"SetUnitMode", 0, A::Anim},
    {"OpenDropPod", 1, A::DoorOpen},
    {"EngineerTalk", 2, A::Message, -1, 0x93a},
}};
// SSC1M5SS4 (fn_5028d0, Tabelle 0x588060): 0 Animation, 1 Einheit entfernen, 2 Rate 0 (die Mission setzt sie später
// wieder auf 1), 3 0x93b. Am Ende entfernt Nachricht 2 Pioniere und Familie (Logzeilen "kill engineer", "kill
// civilian").
constexpr std::array<SequenceCommandEntry, 4> kC1m5Ss4 = {{
    {"SetUnitMode", 0, A::Anim},
    {"DestroyUnit", 1, A::RemoveUnit},
    {"Pause", 2, A::Pause},
    {"CivsShipLand", 3, A::Message, -1, 0x93b},
}};
constexpr std::array<SequenceStep, 5> kC1m5Ss4End = {{
    {K::RemoveBound, "Eng01", 0x56ee70},
    {K::RemoveBound, "Eng02", 0x56ee68},
    {K::RemoveBound, "Eng03", 0x56ee60},
    {K::RemoveBound, "Civilian01", 0x588108},
    {K::RemoveBound, "Civilian02", 0x5880cc},
}};

// SSC1M6INIT (fn_502e40, Tabelle 0x588218): Nachricht 1 legt die Türen PodDoor_A (Variante 0, geschlossen 0x23c) und
// FortDoor_A (Variante 2, 0x23b) als Einheiten des Spielers an und meldet je 0x93d (Tür, 0 bzw. 1).
constexpr std::array<SequenceCommandEntry, 2> kC1m6Init = {{
    {"SetTerranMode", 0, A::Anim},
    {"GoHere", 1, A::Unsupported},
}};
constexpr std::array<SequenceStep, 2> kC1m6InitSteps = {{
    {K::Spawn, "PodDoor_A", 0x588248, 0x93d, 0, -1, kDoorPodA, 0x56574c, kStepHuman},
    {K::Spawn, "FortDoor_A", 0x58823c, 0x93d, 1, -1, kDoorFortA, 0x565714, kStepHuman | kStepOpen},
}};
// SSC1M6SS3 (ssc1m6ss3_on_message_503290, Tabelle 0x588268): bindet den ersten Darsteller an "Troop01" (0x58827c).
constexpr std::array<SequenceCommandEntry, 1> kC1m6Ss3 = {{{"SetTerranMode", 0, A::Anim}}};
// SSC1M6SS4 (c1m6_ss4_message_503430, Tabelle 0x588298): Nachricht 1 bindet den ersten Darsteller an "Troop01", legt
// Colonel Owen (Typ 0xd5) als Soldaten des Zugs (fn_4f2740) an "Col Owen" (0x5882dc) an, meldet 0x93d (Owen, 2) und
// fragt mit 0x93f die Kapseltür ab; 0xc14 Fall 2 0x93e, Fall 3 Kapseltür öffnen (0x23b).
constexpr std::array<SequenceCommandEntry, 4> kC1m6Ss4 = {{
    {"SetTerranMode", 0, A::Anim},
    {"GoHere", 1, A::Unsupported},
    {"OwenSpeak", 2, A::Message, -1, 0x93e},
    {"OpenDropPod", 3, A::DoorOpen, -1, 0, "PodDoor_A"},
}};
constexpr std::array<SequenceStep, 2> kC1m6Ss4Init = {{
    {K::Spawn, "Col Owen", 0x5882dc, 0x93d, 2, 0xd5, {}, 0, kStepHuman | kStepTeam},
    {K::Message, {}, 0, 0x93f, 0},
}};

// SSC1M7SS5 (c1m7_ss5_message_509c80, Tabelle 0x589250): Tanker bricht durch die Felswand im Tunnel.
// Nachricht 1: Tanker (Typ 0x19, Partei "Computer" 0x56107c) an 0x5891f0 mit Blick 0x589210 (dispatch_113_49ade0),
// Ton 0xa9 an 0x589230. Fall 0 CollapseWall: 0x1c17 an die Wand (erster Darsteller) und 15 Felsen (0x33) an 0x589230.
// 0xc13: 0x266 (Marschbefehl, text_47_w181) an den Tanker mit dem Punkt 0x589220.
constexpr SequenceCollapseData kC1m7Wall = {"Export/Pows/collapsing_wall.pow",
                                            69,
                                            8800.0f / 4800.0f,
                                            {593.0f, 473.0f, 8.5f},
                                            0x589230,
                                            1.8f,
                                            15,
                                            0x33,
                                            7000.0f,
                                            400.0f};
constexpr std::array<SequenceCommandEntry, 1> kC1m7Ss5 = {{{"CollapseWall", 0, A::Collapse, -1, 0, {}, &kC1m7Wall}}};
constexpr std::array<SequenceStep, 2> kC1m7Ss5Init = {{
    {K::SpawnAt, {}, 0, 0, 0, 0x19, {}, 0, 0, {610.5f, 465.5f, 4.5f}, 0x5891f0, {-0.8385f, 0.5426f, 0.0493f}, 0x589210},
    {K::Sound, {}, 0, 0, 0, -1, {}, 0, 0, {593.0f, 473.0f, 8.5f}, 0x589230, {}, 0, 0xa9},
}};
constexpr std::array<SequenceStep, 1> kC1m7Ss5End = {{
    {K::Order, {}, 0, 0, 0, -1, {}, 0, 0, {539.9f, 538.1f, 9.5f}, 0x589220},
}};
// SSC1M7SS6 (c1m7_ss6_on_message_509f50, Tabelle 0x589308): erster Darsteller an "DeSilva" (0x575b54), sichtbar
// (0x228).
constexpr std::array<SequenceCommandEntry, 1> kC1m7Ss6 = {{{"SetUnitMode", 0, A::Anim}}};
constexpr std::array<SequenceStep, 1> kC1m7Ss6Init = {{{K::BindActor, "DeSilva", 0x575b54, 0, 0}}};
// SSC1M7SS8 (c1m7_ss8_message_50a1c0, Tabelle 0x589330): Feld von Einheiten an "Zim" (0x575350), "Troop%02d"
// (0x5893ac) und "Body2"; hier nur das erste Argument an "Zim".
constexpr std::array<SequenceCommandEntry, 2> kC1m7Ss8 = {{
    {"SetUnitMode", 0, A::Anim},
    {"DestroyUnit", 1, A::RemoveUnit},
}};
constexpr std::array<SequenceStep, 1> kC1m7Ss8Init = {{{K::BindActor, "Zim", 0x575350, 0, 0}}};

// ---------------------------------------------------------------- Statisten (alle Kapitel)

// C2M3Terran (fn_503800, Paartabelle 0x588300, 13 Einträge; Sprungtabelle 0x503fec): 0 Animation, 1 Ruhe (0x27f),
// 2 ersten Darsteller an die Komponente, 3 Lage "x y z", 4 Lenkobjekt, 5 verbergen, 6 alte Lage, 7/8 Auswahl,
// 9 Statisten des Typs anlegen und binden (höchstens 20), 10 entfernen, 11 Höhe auf den Boden, 12 auf ein Objekt.
// Am Ende (0xc13): Darsteller in Ruhe, alle Statisten entfernt.
constexpr std::array<SequenceCommandEntry, 13> kC2m3Terran = {{
    {"SetTerranState", 0, A::Anim},
    {"RestoreTerranState", 1, A::ReleaseState},
    {"BindTerran", 2, A::BindArg},
    {"SetTerranPos", 3, A::SetActorPos},
    {"SetSteeringObject", 4, A::Unsupported},
    {"HideTerran", 5, A::Hide},
    {"RestoreTerranPos", 6, A::RestoreActorPos},
    {"SetSelectTerran", 7, A::Unsupported},
    {"UnselectAllTerrans", 8, A::Unsupported},
    {"CreateAndBindNewTerran", 9, A::CreateUnit},
    {"DestroyNewTerran", 10, A::DestroyExtra},
    {"LockZToTerrain", 11, A::LockGround},
    {"LockZTOFeature", 12, A::Unsupported},
}};

// ---------------------------------------------------------------- Sequenzklassen, Kapitel 2

// SSC2M1Drop (c2m1_ssdrop_message_508ea0, Tabelle 0x588fd8): 0 fragt Bishop mit 0x93b ab und bindet ihn an
// "Col Bishop" (0x589070), 1 löst, 2 Animation, 3 Licht.
constexpr std::array<SequenceCommandEntry, 4> kC2m1Drop = {{
    {"BindBishop", 0, A::BindFixed, -1, 0x93b, "Col Bishop"},
    {"UnBindBishop", 1, A::ReleaseFixed, -1, 0, "Col Bishop"},
    {"SetTerranMode", 2, A::Anim},
    {"SetTerranLights", 3, A::None},
}};
// SSC2M1INIT (entry_4e_message_509190, Tabelle 0x589080): meldet die Lagen von Bridge1 (0x940) und Bridge2 (0x941),
// legt die Tür an "Point01" (Variante 3, Spieler) und die Tore an DoorPoint1..3 (Variante 4, Computer) an und meldet
// je 0x93c (Tür, 0 bis 3). ABWEICHUNG: Die Zuschläge auf die Höhe von DoorPoint2 (0.5, 0x55c308) und DoorPoint3 (0.1,
// 0x55c33c) und die Sperre der Wege an den Knoten "SS3" entfallen.
constexpr std::array<SequenceCommandEntry, 2> kC2m1Init = {{
    {"SetTerranMode", 0, A::Anim},
    {"GoHere", 1, A::Unsupported},
}};
constexpr std::array<SequenceStep, 6> kC2m1InitSteps = {{
    {K::Message, "Bridge1", 0x5890d0, 0x940},
    {K::Message, "Bridge2", 0x5890c8, 0x941},
    {K::Spawn, "Point01", 0x5890c0, 0x93c, 0, -1, kDoorBase, 0x5656f8, kStepHuman},
    {K::Spawn, "DoorPoint1", 0x5890b4, 0x93c, 1, -1, kDoorGate, 0x5656d8},
    {K::Spawn, "DoorPoint2", 0x5890a8, 0x93c, 2, -1, kDoorGate, 0x5656d8},
    {K::Spawn, "DoorPoint3", 0x58909c, 0x93c, 3, -1, kDoorGate, 0x5656d8},
}};
// SSC2M1SS2 (c2m1_ss2_on_message_509760, Tabelle 0x5890f8): erster Darsteller (Bishop) an "MAJ BISHOP" (0x589170),
// fragt mit 0x93d eine Tür ab (zweiter Darsteller), 1/2 öffnen bzw. schließen sie. Am Ende 0x27f mit Bishop an die
// Mission.
constexpr std::array<SequenceCommandEntry, 3> kC2m1Ss2 = {{
    {"SetTerranMode", 0, A::Anim},
    {"OpenDoor", 1, A::DoorOpen},
    {"CloseDoor", 2, A::DoorClose},
}};
constexpr std::array<SequenceStep, 2> kC2m1Ss2Init = {{
    {K::BindActor, "MAJ BISHOP", 0x589170, 0, 0},
    {K::Message, {}, 0, 0x93d},
}};
constexpr std::array<SequenceStep, 1> kC2m1Ss2End = {{{K::Message, {}, 0, 0x27f}}};
// SSC2M1SS2B (c2m1_ss2b_on_message_509a10, Tabelle 0x589188): wie SS2 ohne Bindung (Bishop läuft zu "SS3").
constexpr std::array<SequenceCommandEntry, 3> kC2m1Ss2b = {{
    {"SetTerranMode", 0, A::Anim},
    {"OpenDoor", 1, A::DoorOpen},
    {"CloseDoor", 2, A::DoorClose},
}};
constexpr std::array<SequenceStep, 1> kC2m1Ss2bInit = {{{K::Message, {}, 0, 0x93d}}};

// SSC2M3INIT (c2m3_init_on_message_5040a0, Tabelle 0x5884b8): Türen GenericDoor_1..3 (Variante 6, je 0x93c mit 0) und
// PowerStationDoor_1 (Variante 5, 0x93c mit 1), Computer.
constexpr std::array<SequenceCommandEntry, 2> kC2m3Init = {{
    {"SetTerranMode", 0, A::Anim},
    {"GoHere", 1, A::Unsupported},
}};
constexpr std::array<SequenceStep, 4> kC2m3InitSteps = {{
    {K::Spawn, "GenericDoor_1", 0x5885dc, 0x93c, 0, -1, kDoorC2m3, 0x565694},
    {K::Spawn, "GenericDoor_2", 0x588598, 0x93c, 0, -1, kDoorC2m3, 0x565694},
    {K::Spawn, "GenericDoor_3", 0x588554, 0x93c, 0, -1, kDoorC2m3, 0x565694},
    {K::Spawn, "PowerStationDoor_1", 0x58850c, 0x93c, 1, -1, kDoorStation, 0x5656b4},
}};

// SSC2M5INIT (fn_506fb0, Tabelle 0x588b78): meldet 0x93a (Objekt der Klasse 0x54, die Brücke; hier ohne Einheit),
// setzt den ersten Darsteller an "ColShimdt" (0x588b98), legt den Plasma-Bug (Typ 0x15) an "PlasmaBug01" an und
// meldet ihn mit 0x93b.
constexpr std::array<SequenceCommandEntry, 1> kC2m5Init = {{{"SetBugMode", 0, A::Anim}}};
constexpr std::array<SequenceStep, 3> kC2m5InitSteps = {{
    {K::Message, {}, 0, 0x93a},
    {K::PlaceActor, "ColShimdt", 0x588b98, 0, 0},
    {K::Spawn, "PlasmaBug01", 0x588b8c, 0x93b, 0, 0x15},
}};
// SSC2M5SS2 (c2m5_ss2_message_507350, Tabelle 0x588bc8): fragt Brücke (0x93c) und Plasma-Bug (0x93d) ab und bindet
// den Bug an "PlasmaBug01" (in der Engine die Einheit mit diesem Label, die SSC2M5INIT angelegt hat); 1 Brücke
// einstürzen und 2 Ton melden 0x93e.
constexpr std::array<SequenceCommandEntry, 3> kC2m5Ss2 = {{
    {"SetBugMode", 0, A::Anim},
    {"CollapseBridge", 1, A::Message, -1, 0x93e},
    {"CollapseSound", 2, A::Message, -1, 0x93e},
}};
constexpr std::array<SequenceStep, 3> kC2m5Ss2Init = {{
    {K::Message, {}, 0, 0x93c},
    {K::Message, {}, 0, 0x93d},
    {K::BindNamed, "PlasmaBug01", 0x588b8c},
}};
// SSC2M5SS4 (c2m5_ss4_on_message_507640, Tabelle 0x588c20): Darsteller an "Bishop" (0x571948) und "ColShimdt";
// 2 Talk meldet 0x941.
constexpr std::array<SequenceCommandEntry, 3> kC2m5Ss4 = {{
    {"SetUnitMode", 0, A::Anim},
    {"SetSchmidtMode", 1, A::None},
    {"Talk", 2, A::Message, -1, 0x941},
}};
constexpr std::array<SequenceStep, 2> kC2m5Ss4Init = {{
    {K::BindActor, "Bishop", 0x571948, 0, 0},
    {K::BindActor, "ColShimdt", 0x588b98, 0, 1},
}};
// SSC2M5SS5 und SS6 (c2m5_ss5_on_message_5079d0, c2m5_ss6_on_message_507c60): Darsteller an "Bishop".
constexpr std::array<SequenceCommandEntry, 1> kC2m5Ss5 = {{{"SetUnitMode", 0, A::Anim}}};
constexpr std::array<SequenceStep, 1> kBishopInit = {{{K::BindActor, "Bishop", 0x571948, 0, 0}}};
// SSC2M5SS6B (c2m5_ss6b_on_message_507f00): "Bishop" und "CondemendTrooper" (0x588dc8).
constexpr std::array<SequenceCommandEntry, 2> kC2m5Ss6b = {{
    {"SetUnitMode", 0, A::Anim},
    {"SetVolunteerMode", 1, A::None},
}};
constexpr std::array<SequenceStep, 2> kC2m5Ss6bInit = {{
    {K::BindActor, "Bishop", 0x571948, 0, 0},
    {K::BindActor, "CondemendTrooper", 0x588dc8, 0, 1},
}};
// SSC2M5SS_RETOUT (ssc2m5ss_retout_message_506320): Darsteller an "CondmenedTrooper" (0x588984).
constexpr std::array<SequenceCommandEntry, 1> kC2m5Retout = {{{"SetVolunteerMode", 0, A::None}}};
constexpr std::array<SequenceStep, 1> kC2m5RetoutInit = {{{K::BindActor, "CondmenedTrooper", 0x588984, 0, 0}}};

// SSC2M6SS0 (ssc2m6ss0_message_501610, Tabelle 0x587958): 0 LaunchTac legt einen Jäger an der Komponente an; am Ende
// 0x93b.
constexpr std::array<SequenceCommandEntry, 1> kC2m6Ss0 = {{
    {"LaunchTac", 0, A::CreateModel, -1, 0, kModelTacfighter},
}};
constexpr std::array<SequenceStep, 1> kC2m6Ss0End = {{{K::Message, {}, 0, 0x93b}}};
// TASKID_SSC2M6SS1 (c2m6_bridge_message_501850, Tabelle 0x5879a0): Felsbrocken an der Komponente, der eine Brücke
// zerschlägt (Nummer der Brücke als erstes Argument). Das Zerbrechen (Kartenobjekte, Wegnetz) ist nicht umgesetzt.
constexpr std::array<SequenceCommandEntry, 3> kC2m6Ss1 = {{
    {"RockHits", 1, A::Unsupported},
    {"SetBridge", 0, A::Unsupported},
    {"Terminated", 2, A::Unsupported},
}};
constexpr std::array<SequenceStep, 1> kRockInit = {{
    {K::Spawn, "@", 0, 0, 0, -1, kModelRock, 0x56fcc0, kStepExtra},
}};
// SSC2M6SS3 (c2m6_ss3_on_message_501bc0): hält die Sequenz beim Anlegen an (0xc16), bis die Mission 0xc19 schickt;
// in der Engine die Marke kSequenceResumeSignal (oder SequenceRate).
constexpr std::array<SequenceCommandEntry, 1> kC2m6Ss3 = {{{"XXXXX", 0, A::None}}};
constexpr std::array<SequenceStep, 1> kC2m6Ss3Init = {{{K::Pause}}};
// SSC2M6SS4 und SS5: zweiter Darsteller an "Sgt Kursov" (0x587e30) bzw. "Col Chaplin" (0x587ea0), sichtbar (0x228);
// SS5 1 StartDialogue meldet 0x93d.
constexpr std::array<SequenceCommandEntry, 2> kC2m6Ss4 = {{
    {"CreateMist", 0, A::Unsupported},
    {"MistUncloaked", 1, A::Unsupported},
}};
constexpr std::array<SequenceStep, 1> kC2m6Ss4Init = {{{K::BindActor, "Sgt Kursov", 0x587e30, 0, 1}}};
constexpr std::array<SequenceCommandEntry, 3> kC2m6Ss5 = {{
    {"CreateChaplin", 0, A::None},
    {"StartDialogue", 1, A::Message, -1, 0x93d},
    {"EndSequence", 2, A::None},
}};
constexpr std::array<SequenceStep, 1> kC2m6Ss5Init = {{{K::BindActor, "Col Chaplin", 0x587ea0, 0, 1}}};
// SSC2M6SS6 (ssc2m6ss6_message_5020a0): Felsbrocken (Typ 0x5b) an der Komponente, 0 RockHits zerlegt ihn (0x23b).
constexpr std::array<SequenceCommandEntry, 1> kC2m6Ss6 = {{{"RockHits", 0, A::Unsupported}}};

// SSC2M7SS6 (ssc2m7ss6_message_5086d0): fünf Hopper (erstes Argument: Feld) an "Hopper1" bis "Hopper5" (Zeiger ab
// 0x588eb0). In der Engine über die Labels der Einheiten.
constexpr std::array<SequenceCommandEntry, 1> kC2m7Ss6 = {{{"SetBugMode", 0, A::Anim}}};
constexpr std::array<SequenceStep, 5> kC2m7Ss6Init = {{
    {K::BindNamed, "Hopper1", 0x588ee4},
    {K::BindNamed, "Hopper2", 0x588edc},
    {K::BindNamed, "Hopper3", 0x588ed4},
    {K::BindNamed, "Hopper4", 0x588ecc},
    {K::BindNamed, "Hopper5", 0x588ec4},
}};
// SSC2M7SS7 (c2m7_ss7_message_5088f0): erster Darsteller an "Holland" (0x57198c); 3 Explosion3 meldet 0x93e.
constexpr std::array<SequenceCommandEntry, 4> kC2m7Ss7 = {{
    {"SetUnitMode", 0, A::Anim},
    {"Explosion1", 1, A::Unsupported},
    {"Explosion2", 2, A::Unsupported},
    {"Explosion3", 3, A::Message, -1, 0x93e},
}};
constexpr std::array<SequenceStep, 1> kC2m7Ss7Init = {{{K::BindActor, "Holland", 0x57198c, 0, 0}}};
// SSC2M7SS8 (c2m7_ss8_on_message_508be0). ORIGINAL: Die Paartabelle hat vier Plätze, drei ohne Namen (Nullzeiger).
constexpr std::array<SequenceCommandEntry, 4> kC2m7Ss8 = {{
    {"SetTerranMode", 0, A::Anim},
    {"", 0, A::None},
    {"", 0, A::None},
    {"", 0, A::None},
}};

// ---------------------------------------------------------------- Sequenzklassen, Kapitel 3

// SSC3M1SS1 (c3m1_ss1_on_message_50aa70, Tabelle 0x5894f8): die Soldaten des Zugs nach Platz an "Point01" bis
// "Point21" (Zeiger ab 0x5894a0), am Ende in Ruhe; 0x93b am Ende.
constexpr std::array<SequenceCommandEntry, 2> kC3m1Ss1 = {{
    {"SetTerranMode", 0, A::Anim},
    {"SetTerranLights", 1, A::None},
}};
constexpr std::array<SequenceStep, 1> kC3m1Ss1Init = {{{K::TeamPoints, "Point01", 0x5890c0}}};
constexpr std::array<SequenceStep, 1> kC3m1Ss1End = {{{K::Message, {}, 0, 0x93b}}};
// SSC3M1SS2 (c3m1_ss2_on_message_50ad10, Tabelle 0x5895c8): erster Darsteller an "Point01", ein Peatree zum Ansehen
// (Typ 0x81) an "Sgt_Peatree" (0x5896a0); 3 Talk meldet 0x940. Am Ende verschwindet er, und Peatree kommt als Soldat
// des Zugs (Typ 0x7a, fn_4f2740) dazu, gemeldet mit 0x93d.
constexpr std::array<SequenceCommandEntry, 4> kC3m1Ss2 = {{
    {"SetTerranMode", 0, A::Anim},
    {"SetTerranLights", 1, A::None},
    {"SetPeatreeMode", 2, A::None},
    {"Talk", 3, A::Message, -1, 0x940},
}};
constexpr std::array<SequenceStep, 2> kC3m1Ss2Init = {{
    {K::BindActor, "Point01", 0x5890c0, 0, 0},
    {K::Spawn, "Sgt_Peatree", 0x5896a0, 0, 0, 0x81, {}, 0, kStepHuman | kStepExtra},
}};
constexpr std::array<SequenceStep, 1> kC3m1Ss2End = {{
    {K::Spawn, "Sgt_Peatree", 0x5896a0, 0x93d, 0, 0x7a, {}, 0, kStepHuman | kStepTeam},
}};
// SSC3M3SS6 (ssc3m3ss6_message_50b1a0): 0 Ton 0x167 des fallenden Eis, 1 die Hand.
constexpr std::array<SequenceCommandEntry, 2> kC3m3Ss6 = {{
    {"EggFallSound", 0, A::Sound, 0x167},
    {"CollapseHand", 1, A::Unsupported},
}};
// SSC3M6SS2 und SS3: Explosionen der Basis (Sprites und Töne), nicht umgesetzt.
constexpr std::array<SequenceCommandEntry, 1> kC3m6Ss2 = {{{"BaseExplode", 0, A::Unsupported}}};
constexpr std::array<SequenceCommandEntry, 1> kC3m6Ss3 = {{{"BaseExplode", 0, A::Unsupported}}};
// SSC3M6SS5 (c3m6_ss5_on_message_50d110, Tabelle 0x589d00): 0 erster Darsteller grüßt, 1 Talk meldet 0x93b.
constexpr std::array<SequenceCommandEntry, 2> kC3m6Ss5 = {{
    {"Salute", 0, A::Anim},
    {"Talk", 1, A::Message, -1, 0x93b},
}};
// SSC3M7INIT (ssc3m7init_on_message_50bf90): meldet die Lage von "QueenPoint" (0x589a30) mit 0x93c.
constexpr std::array<SequenceStep, 1> kC3m7InitSteps = {{{K::Message, "QueenPoint", 0x589a30, 0x93c}}};
// SSC3M7SS1 (c3m7_ss1_on_message_50c110, Tabelle 0x589a50): setzt den Zug in Launch_V an "CAM TARG" (0x589a6c) ab,
// am Ende 0x93a.
constexpr std::array<SequenceCommandEntry, 2> kC3m7Ss1 = {{
    {"SetTerranMode", 0, A::Anim},
    {"SetTerranLights", 1, A::None},
}};
constexpr std::array<SequenceStep, 1> kC3m7Ss1Init = {{{K::Launch, "CAM TARG", 0x589a6c}}};
constexpr std::array<SequenceStep, 1> kC3m7Ss1End = {{{K::Message, {}, 0, 0x93a}}};

// ---------------------------------------------------------------- Klassen

// Größen der Funktionen aus progress/nvidia-StarshipTroopers-functions.csv.
// Reihenfolge: name, name_address, class_id, handler, code, code_size, table_address, commands, model, model_address,
// init_object, init_object_address, remove_at_end, dropship, init, end.
constexpr SequenceClassEntry plain(std::string_view name, uint32_t name_address, int32_t id, uint32_t handler,
                                   uint32_t size, uint32_t table, std::span<const SequenceCommandEntry> commands,
                                   std::span<const SequenceStep> init = {}, std::span<const SequenceStep> end = {}) {
    return {name, name_address, id, handler, handler, size, table, commands, {}, 0, {}, 0, false, false, init, end};
}

constexpr std::array<SequenceClassEntry, 61> kClasses = {{
    // Landungsschiffe: Nachricht 2 gibt das Modell frei, wenn +0x18 == 1 (spw_object_free_53f970).
    {"SSDropShip", 0x58a2c4, 0x3c, 0x512180, 0x512180, 3216, 0x58a190, kDropShip, kModelDropship, 0x56de2c, "DropShip",
     0x58a38c, true, true},
    {"SSDropShipM",
     0x58a2b8,
     0x3d,
     0x511db0,
     0x512180,
     3216,
     0x58a190,
     kDropShipM,
     kModelDropship,
     0x56de2c,
     {},
     0,
     true,
     true},
    plain("SSDropShipExplode", 0x58a3a0, 0x3e, 0x514260, 460, 0x58a398, kDropShipExplode),
    {"SSRetrievalBoat", 0x58a8bc, 0x72, 0x518d70, 0x518d70, 2100, 0x58a810, kRetrievalBoat, kModelRetboat, 0x56de48},
    plain("SSRetrievalBoatExplode", 0x58a8f0, 0x73, 0x51a7e0, 460, 0x58a8e8, kRetrievalBoatExplode),
    {"SSDS10Ship", 0x58a4fc, 0x74, 0x514780, 0x514780, 3527, 0x58a468, kDs10Ship, kModelDs10, 0x5657dc},
    {"SSDS10ShipM", 0x58a4f0, 0x75, 0x514590, 0x514780, 3527, 0x58a468, kDs10ShipM, kModelDs10, 0x5657dc},
    {"SSCargoShip", 0x58a078, 0x76, 0x510080, 0x510080, 2404, 0x589f60, kCargoShip, kModelCargo, 0x58a120, "CargoShip",
     0x58a084, true},
    {"SSCargoShipM",
     0x58a068,
     0x77,
     0x50fec0,
     0x510080,
     2404,
     0x589f60,
     kCargoShipM,
     kModelCargo,
     0x58a120,
     {},
     0,
     true},
    plain("ExplosionEffect", 0x587780, 0x7a, 0x4fac30, 1659, 0x587248, kExplosion),
    plain("PlasmaBurstEffect", 0x58776c, 0x78, 0x4fd430, 1028, 0x5873a8, kPlasmaBurst),
    plain("SSC1M2SS1", 0x5877c4, 0x40, 0x500c90, 1054, 0x5877b0, kC1m2Ss1, kC1m2Ss1Init),
    plain("SSC1M2SS2", 0x58782c, 0x41, 0x501120, 289, 0x587818, kC1m2Ss2),
    plain("SSC1M4SS1", 0x587908, 0x42, 0x5013d0, 439, 0x587878, kC1m4Ss1),
    plain("SSC1M5INIT", 0x587f00, 0x43, 0x502300, 260, 0x587ee8, kC1m5Init, kC1m5InitSteps),
    plain("SSC1M5SS2", 0x587f64, 0x44, 0x502480, 977, 0x587f30, kC1m5Ss2),
    plain("SSC1M5SS4", 0x588090, 0x45, 0x5028d0, 1239, 0x588060, kC1m5Ss4, {}, kC1m5Ss4End),
    plain("SSC1M6INIT", 0x588230, 0x47, 0x502e40, 865, 0x588218, kC1m6Init, kC1m6InitSteps),
    plain("SSC1M6SS3", 0x588270, 0x48, 0x503290, 298, 0x588268, kC1m6Ss3),
    plain("SSC1M6SS4", 0x5882c4, 0x49, 0x503430, 662, 0x588298, kC1m6Ss4, kC1m6Ss4Init),
    plain("SSC1M7SS5", 0x589268, 0x4a, 0x509c80, 599, 0x589250, kC1m7Ss5, kC1m7Ss5Init, kC1m7Ss5End),
    plain("SSC1M7SS6", 0x589310, 0x4b, 0x509f50, 498, 0x589308, kC1m7Ss6, kC1m7Ss6Init),
    plain("SSC1M7SS8", 0x589340, 0x4c, 0x50a1c0, 742, 0x589330, kC1m7Ss8, kC1m7Ss8Init),
    // ORIGINAL: c1m4_ds10in.sse legt diese Klasse an, die Exe meldet sie nicht an (kein Name): Befehl 7 legt nichts an,
    // die Befehle "SetUnitMode" an die Aufgabe bleiben ohne Wirkung.
    {"ssc1m4TRUCKDROPIN"},
    plain("C2M3Terran", 0x58844c, 0x66, 0x503800, 2026, 0x588300, kC2m3Terran),
    plain("FlareEffect2", 0x5872dc, 0x7d, 0x4fb3b0, 787, 0x5872c0, kFlare),
    plain("NukeWeaponEffect", 0x587744, 0x7e, 0x4fc0d0, 1444, 0x587388, kNuke),
    {"CaptureShip", 0x589ea0, 0xba, 0x50de30, 0x50de30, 2102, 0x589dc8, kCaptureShip, kModelCaptureBoat, 0x56ddf4,
     "CaptureShip", 0x589ee4, true},
    {"MedevacBoat", 0x58a764, 0xbb, 0x517430, 0x517430, 2161, 0x58a6a0, kMedevac, kModelMedevac, 0x56de10,
     "MedevacBoat", 0x58a7cc, true},
    {"EndTacF", 0x589d9c, 0x79, 0x50d3b0, 0x50d3b0, 1390, 0x589d30, kEndTacF, {}, 0, {}, 0, true},
    plain("SSC2M1Drop", 0x589024, 0x4d, 0x508ea0, 617, 0x588fd8, kC2m1Drop),
    plain("SSC2M1INIT", 0x589090, 0x4e, 0x509190, 1370, 0x589080, kC2m1Init, kC2m1InitSteps),
    plain("SSC2M1SS2", 0x589128, 0x4f, 0x509760, 552, 0x5890f8, kC2m1Ss2, kC2m1Ss2Init, kC2m1Ss2End),
    plain("SSC2M1SS2B", 0x5891a0, 0x52, 0x509a10, 499, 0x589188, kC2m1Ss2b, kC2m1Ss2bInit),
    plain("SSC2M3INIT", 0x5884c8, 0x67, 0x5040a0, 1382, 0x5884b8, kC2m3Init, kC2m3InitSteps),
    {"SSC2M4_FarmIN", 0x5888f8, 0x50, 0x5060c0, 0x5048a0, 1904, 0x588628, kFarm, kModelRetboat, 0x56de48},
    {"SSC2M4_FarmOUT", 0x5887e0, 0x51, 0x504780, 0x5048a0, 1904, 0x588628, kFarm, kModelRetboat, 0x56de48},
    plain("SSC2M5INIT", 0x588b80, 0x53, 0x506fb0, 806, 0x588b78, kC2m5Init, kC2m5InitSteps),
    plain("SSC2M5SS2", 0x588c00, 0x55, 0x507350, 633, 0x588bc8, kC2m5Ss2, kC2m5Ss2Init),
    plain("SSC2M5SS4", 0x588c50, 0x56, 0x507640, 792, 0x588c20, kC2m5Ss4, kC2m5Ss4Init),
    plain("SSC2M5SS5", 0x588ce8, 0x57, 0x5079d0, 541, 0x588ce0, kC2m5Ss5, kBishopInit),
    plain("SSC2M5SS6", 0x588d38, 0x58, 0x507c60, 541, 0x588d30, kC2m5Ss5, kBishopInit),
    plain("SSC2M5SS6B", 0x588d90, 0x59, 0x507f00, 761, 0x588d80, kC2m5Ss6b, kC2m5Ss6bInit),
    plain("SSC2M5SS_RETOUT", 0x588924, 0x5b, 0x506320, 472, 0x588908, kC2m5Retout, kC2m5RetoutInit),
    plain("SSC2M6SS0", 0x58796c, 0x5c, 0x501610, 430, 0x587958, kC2m6Ss0, {}, kC2m6Ss0End),
    plain("TASKID_SSC2M6SS1", 0x587d9c, 0x5d, 0x501850, 760, 0x5879a0, kC2m6Ss1, kRockInit),
    plain("SSC2M6SS3", 0x587dd8, 0x5e, 0x501bc0, 219, 0x587dc8, kC2m6Ss3, kC2m6Ss3Init),
    plain("SSC2M6SS4", 0x587e24, 0x5f, 0x501d10, 313, 0x587df8, kC2m6Ss4, kC2m6Ss4Init),
    plain("SSC2M6SS5", 0x587e94, 0x60, 0x501ec0, 359, 0x587e50, kC2m6Ss5, kC2m6Ss5Init),
    plain("SSC2M6SS6", 0x587ec8, 0x61, 0x5020a0, 475, 0x587ec0, kC2m6Ss6, kRockInit),
    plain("SSC2M7SS6", 0x588eec, 0x63, 0x5086d0, 432, 0x588ea8, kC2m7Ss6, kC2m7Ss6Init),
    plain("SSC2M7SS7", 0x588f5c, 0x64, 0x5088f0, 621, 0x588f30, kC2m7Ss7, kC2m7Ss7Init),
    plain("SSC2M7SS8", 0x588fb8, 0x65, 0x508be0, 564, 0x588f98, kC2m7Ss8),
    plain("SSC3M1SS1", 0x5895a8, 0x69, 0x50aa70, 558, 0x5894f8, kC3m1Ss1, kC3m1Ss1Init, kC3m1Ss1End),
    plain("SSC3M1SS2", 0x5895f8, 0x6a, 0x50ad10, 1036, 0x5895c8, kC3m1Ss2, kC3m1Ss2Init, kC3m1Ss2End),
    plain("SSC3M3SS6", 0x5896e8, 0x6c, 0x50b1a0, 452, 0x5896b8, kC3m3Ss6),
    plain("SSC3M6SS2", 0x589b64, 0x6d, 0x50c370, 1168, 0x589b50, kC3m6Ss2),
    plain("SSC3M6SS3", 0x589c50, 0x6e, 0x50cc00, 259, 0x589c48, kC3m6Ss3),
    plain("SSC3M6SS5", 0x589d10, 0x6f, 0x50d110, 550, 0x589d00, kC3m6Ss5),
    plain("SSC3M7INIT", 0x589a24, 0x70, 0x50bf90, 258, 0, {}, kC3m7InitSteps),
    plain("SSC3M7SS1", 0x589a60, 0x71, 0x50c110, 489, 0x589a50, kC3m7Ss1, kC3m7Ss1Init, kC3m7Ss1End),
}};

// Binden durch das Skript (C1M4: Zeigertabelle 0x56e9d4; C1M5: Namen aus fn_5028d0 und c1m5_ss2_on_message_502480;
// C3M3: Eintrag "Truck" der beiden Lastwagen-Sequenzen, c3m3_truck_attach_4dc0e0).
constexpr std::array<std::string_view, 3> kC1m4Trucks = {{"MITransport12", "MITransport13", "MITransport15"}};
constexpr std::array<uint32_t, 3> kC1m4TruckAddresses = {{0x56ea88, 0x56ea78, 0x56ea68}};
constexpr std::array<std::string_view, 5> kC1m5Actors = {{"Eng01", "Eng02", "Eng03", "Civilian01", "Civilian02"}};
constexpr std::array<uint32_t, 5> kC1m5ActorAddresses = {{0x56ee70, 0x56ee68, 0x56ee60, 0x588108, 0x5880cc}};
constexpr std::array<std::string_view, 1> kC3m3Truck = {{"Truck"}};
constexpr std::array<uint32_t, 1> kC3m3TruckAddresses = {{0x578000}};
constexpr std::array<SequenceAttachEntry, 3> kAttach = {{
    {"c1m4", kC1m4Trucks, kC1m4TruckAddresses},
    {"c1m5", kC1m5Actors, kC1m5ActorAddresses},
    {"c3m3", kC3m3Truck, kC3m3TruckAddresses},
}};

}  // namespace

std::span<const SequenceClassEntry> sequence_classes() {
    return kClasses;
}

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

std::span<const SequenceAttachEntry> sequence_attach_entries() {
    return kAttach;
}

}  // namespace restta::mission

// Befehle, Sonderbefehle und Freigaben der Knopfgruppen des HUD (ui/ingame/hud.h; docs/engine/oberflaeche.md 3.8,
// 3.9; docs/engine/eingabe.md 3.8; Paket w6-hud).
//
// Original (Nvidia-Stand, Nachbau src/re/game/text_4a.cpp, text_4a_w161.cpp gelesen):
//   Knöpfe handeln beim Drücken (Nachricht 0x81f, Zweig L_4a8552), nicht beim Loslassen; Verteiler über die Bytetabelle
//     0x4a9084 (Kennung - 0x15): Gruppen, f, Befehle, Waffe, Technik, agg_1..4, form_1..8, is.
//   Befehlsknöpfe: command_(b + 1) gehört zu Befehlsbit b (0x727 mit a = 1 drückt +0x1d20 + 4b, L_4a7d30). Bits 0..12
//   sind
//     die Standardbefehle (Bildkennung in commands_std, Logzeilen COM1 bis COM10, Ext COM1 bis 3 in
//     command_buttons_update_4a98f0); command_14..17 tragen die Sonderbefehle der Einheit (+0x1d54, gezählt über die
//     Maske +0xdc4 der gewählten Einheit).
//   Verhaltensmodus (0x21e an die Welt, send_125_49ab80): agg_1..4 senden 0, 1, 2, 3 (L_4a8a97 bis L_4a8b2b), ebenso
//     Nachricht 0x728 (Tasten V, C, X, Z, L_4a7f7b). 0 ist Stealth (C3M5 "switches to stealth mode" 0x4e1b70 sendet
//     0x21e(0)), 1 ist der Grundzustand (entity_reset_42cbc0 sendet 0x21e(1)), 2 Aggressive und 3 Berserk (C1M1A
//     c1m1a_update_4e7680: Ziele 4, 6, 8 prüfen 0x255 gegen 0, 2, 3, Logzeilen "C1M1A: Stealth mode" 0x57b04c,
//     "Aggressive mode" 0x57b004, "Berserk mode" 0x57afc8).
//   Formationen: form_1..8 und 0x731 (F1 bis F8) wählen die Vorlagen 0x56bd38 ("TPL_...").
#pragma once

#include "game/units/unit.h"

#include <cstdint>
#include <functional>
#include <string_view>

namespace restta::ui::ingame {

// Bits von hud_enabled
// MissionStatus::hud_enabled: Bit b (0..16) gibt command_(b + 1) frei, wie das Befehlsbit von 0x727 (mission/script.h).
// Für die übrigen Knopfgruppen hat das Original keine Bits in diesem Sinn (es sperrt über die Schalter +0x28 des HUD,
// 0x737 bis 0x73b); hier vom Paket gesetzt, Bestätigung durch die Missionssteuerung offen:
// Sind alle Bits ab 17 null (ein Skript, das nur die Befehlsbits kennt), gelten die vier Gruppen als frei; sperren
// lassen sie sich nur, wenn mindestens eines der oberen Bits gesetzt ist.
inline constexpr int kCommandBits = 17;
inline constexpr uint32_t kCommandMask = (1u << kCommandBits) - 1;
constexpr uint32_t command_bit(int b) {
    return 1u << b;
}
inline constexpr uint32_t kHudAggression = 1u << 24;  // agg_1..4 und Tasten V, C, X, Z
inline constexpr uint32_t kHudFormations = 1u << 25;  // f, form_1..8 und F1 bis F8
inline constexpr uint32_t kHudSelection = 1u << 26;   // slot_*, group_* und Tasten 1 bis 9
inline constexpr uint32_t kHudEquipment = 1u << 27;   // weapon_*, tech_*, is

// Standardbefehle, Bit wie 0x727 b und Bildkennung in commands_std (hud.b2d [F25]); Logzeilen in
// command_buttons_update_4a98f0: COM1 Move 0x56cbec, COM2 Freeze 0x56cbd4, COM3 Attack 0x56cbbc, COM4 Hold Ground
// 0x56cba0, COM5 Guard unit 0x56cb84, COM6 search light 0x56cb60, COM7 waypoints 0x56cb40, COM8 goto waypoints
// 0x56cb00, COM9 patrol 0x56cae0, COM10 retrieval zone 0x56cabc, Ext COM1 bounce 0x56caa0, Ext COM2 pick up bug
// 0x56ca80, C1M4 truck 0x56ca30.
enum class StdCommand : uint8_t {
    Move = 0,               // COM1: +0x68 = 1, +0x50 = 4, Ziel per Klick
    Stop = 1,               // COM2 "Freeze": sofort 0x27b und 0x26b an die Welt
    Attack = 2,             // COM3: +0x68 = 5, +0x50 = 2, Ziel per Klick
    Hold = 3,               // COM4 "Hold Ground": sofort 0x26d
    Guard = 4,              // COM5 "Guard unit": +0x68 = 8, +0x50 = 1, Einheit per Klick
    Light = 5,              // COM6 Suchscheinwerfer
    AssignWaypoints = 6,    // COM7
    GotoWaypoints = 7,      // COM8
    PatrolWaypoints = 8,    // COM9
    GotoRetrievalZone = 9,  // COM10
    Bounce = 10,            // Ext COM1
    BugRetrieval = 11,      // Ext COM2
    TruckControl = 12,      // Ext COM3 / C1M4
};
inline constexpr int kStdCommandCount = 13;

// Sonderbefehle (Ergänzung der Vorbereitung von Welle 8, additiv; Umsetzung Paket w8-hud). Im Original zeigen
// command_14..17 die Sonderbefehle der gewählten Einheit (Maske +0xdc4, command_buttons_update_4a98f0); "call
// retrieval" (0x56c96c, Sonderbefehl 0xc des Leutnants) ist frei, wenn MISSCONT owner_flag28_bit8_4aded0(1) gesetzt hat
// (mission/retrieval.h). Drücken: CallRetrieval schickt GameEvent RetrievalCalled (0x928, unit = Einheit), die übrigen
// GameEvent SpecialCommand (a = Wert unten, b = 1 an bzw. 0 aus). Die Bits liefert je Einheit die Quelle, die die
// Integration setzt (set_special_commands); ohne Quelle gibt es keine Sonderbefehle.
enum class SpecialCommand : uint8_t {
    CallRetrieval = 0,  // "call retrieval" 0x56c96c -> 0x928
    Truck = 1,          // C1M4 "move/stop the truck" 0x56ca30 (Ext COM3, StdCommand::TruckControl)
    Bounce = 2,         // Ext COM1 bounce 0x56caa0
    BugPickup = 3,      // Ext COM2 pick up bug 0x56ca80
    // Seit Aufgabe 6 (docs/autopilot.md 14): die übrigen Boxen von commands_unique (hud/hud.b2d), Bild und Index im
    // Original siehe original_special_index. Das Original bietet sie je Einheit über die Maske +0xdc4 an
    // (slot_flags_collect_4acf70); die Engine bietet Heal und Repair je Typ an (game/specialists.h), LayMines und
    // DetonateMines dem Combat Engineer (game/mines.h), Airstrike dem Leutnant (game/airstrike.h), Snipe dem MISt
    // (game/sniper.h), Medevac dem Sanitäter (game/medevac.h), die übrigen nur ein Skript (HudSpecialMode).
    Heal = 4,
    Repair,
    SenseBug,
    ControlMind,
    ForceShield,
    PsychicShadow,
    LayMines,
    Medevac,
    Snipe,
    DetonateMines,
    Cloak,
    PowerShield,
    Airstrike,
    SpyCam,
    MicroRocket,
    Artillery,
};
inline constexpr int kSpecialCommandCount = 20;
// Was der Klick nach dem Sonderbefehl treffen muss. ABGELEITET aus den Zeigerbildern (sprites/cursor: heal, repair,
// airstrike, artillery, microrockets, medivac, mind_control, lay_mine, docs/engine/eingabe.md 2.2); der Zeigermodus
// des Originals (mode_select_47e220) ist nicht je Befehl gelesen. Snipe und SpyCam
// haben kein Ziel: command_buttons_update_4a98f0 öffnet das Zielfernrohr (game/sniper.h, L_4aa507) bzw. schickt die
// Kamera los (game/spycam.h, Fall 14).
enum class SpecialAim : uint8_t {
    None,    // wirkt sofort (Snipe, SpyCam, Cloak, DetonateMines, die Schilde, SenseBug, PsychicShadow)
    Unit,    // eine Einheit (Heal, Repair, Medevac, ControlMind)
    Ground,  // ein Punkt der Karte (LayMines)
    Either,  // Einheit oder Punkt (Airstrike, Artillery, MicroRocket)
};
SpecialAim special_aim(SpecialCommand c);
constexpr uint32_t special_bit(SpecialCommand c) {
    return 1u << static_cast<int>(c);
}
using SpecialCommandSource = std::function<uint32_t(const game::units::Unit& unit)>;
// Umsetzung w8-hud (neue Funktionen, additiv). Lage im Original (command_buttons_update_4a98f0, Sprungtabelle 0x4aafb4
// über Kennung - 0x19; panel_slot_buttons_update_4ab6f0): nur "call retrieval" ist ein Sonderbefehl im engeren Sinn
// ("SP Com", Index 12 der Tabelle 0x4ab070, Bild commands_unique Box 12) und liegt in command_14..17 (der k-te gesetzte
// Sonderbefehl in command_(14 + k), aufsteigend nach Index). Truck, Bounce und BugPickup sind die Standardbefehle 12,
// 10, 11 (Ext COM3, COM1, COM2) auf command_13, command_11, command_12 mit dem Bild aus commands_std; die Quelle
// schaltet sie für die Einheit frei (im Original +0xf70 = 0x1000 in C1M4 bzw. Bits 0x400, 0x800 aus
// slot_flags_collect_4acf70). Kurzname für Log und Debug ("call_retrieval", "truck", "bounce", "bug_pickup").
std::string_view special_command_name(SpecialCommand c);
// Index des Sonderbefehls im Original (Fall der Tabelle 0x4ab070, Bit der Maske +0xdc4, b von 0x727 mit a = 0), -1 für
// die drei Standardbefehle.
int original_special_index(SpecialCommand c);
// Befehlsbit des Knopfs für Truck, Bounce, BugPickup (StdCommand), -1 für CallRetrieval.
int special_std_bit(SpecialCommand c);

// Kurzname eines Befehlsbits für Log und Debug ("move", "stop", ...; Bits 13..16 "unique_1".."unique_4").
std::string_view command_name(int bit);

// Befehlsmaske einer Einheit (Bit b wie oben). ABWEICHUNG: Im Original kommt die Maske je Einheit aus der Platztabelle
// (+0xdc0 der 21 Einträge, 0x4a9820); deren Herkunft ist nicht belegt. Hier je Art: Soldaten Move, Stop, Attack, Hold,
// Guard und die Wegpunkte (abgelesen am Referenzbild 3175-d3d-off-95s.png, rote Knöpfe), sonst Move, Stop, Attack,
// Hold.
uint32_t unit_command_mask(const game::units::Unit& u);

// Verhaltensstufe des Originals (0x21e, 0x255) zu units::Behaviour und zurück (Belege im Kopf).
game::units::Behaviour behaviour_from_level(int level);
int level_from_behaviour(game::units::Behaviour b);
// Kurzname einer Verhaltensstufe für Log und Debug ("stealth", "normal", "aggressive", "berserk", sonst "?").
std::string_view behaviour_name(int level);

// Was ein Klick auf die Karte als nächstes tun soll (Zeigermodus des Originals, st_UserInput +0x50/+0x68).
enum class PendingCommand : uint8_t { None, Move, Attack, Guard, Special, Tech, Waypoints };
std::string_view pending_name(PendingCommand p);

}  // namespace restta::ui::ingame

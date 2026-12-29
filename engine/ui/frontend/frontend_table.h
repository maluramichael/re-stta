// Exe-Tabellen des Front Ends (architektur.md 15, Entscheidung 13.1; docs/engine/oberflaeche.md 2.6).
//
// Beide Tabellen gibt entry_22_message_52abf0 0x52abf0 an names_lists_create_403610 (Create, Code ab 0x52acf6, und
// noch einmal bei GraphicsReload 0xe13 ab 0x52b3c8) zusammen mit "Interface/Interface.b2d" (0x58caf4) und der Anzahl
// 0x28 (40 Rahmen):
// - Knopfnamen 0x58bb28: Steuername der PB-Zeilen zu Knopfkennung, 203 Einträge, Ende bei Name 0 (0x58c180).
// - Rahmenliste 0x58b948: 40 Einträge (Name, a, b). Index i ist der Platz, an dem names_lists_create_403610 den Rahmen
//   ablegt; die Bildschirme greifen über diesen Index zu (z.B. +0x4 = Rahmen 1 SelectOption im Hauptmenü 0x529c00).
//
// Nur Bezeichner und Zahlen, keine Spieltexte. Daten in frontend_table.cpp, Datentest in
// tests/ui/test_frontend_table.cpp.
#pragma once

#include "game/platoon_rules.h"

#include "ui/screen.h"

#include <array>
#include <cstdint>
#include <span>
#include <string_view>

namespace restta::ui::frontend {

inline constexpr std::string_view kInterfaceB2d = "Interface/Interface.b2d";  // 0x58caf4
inline constexpr std::string_view kPlanetsB2d = "Interface/planets.b2d";      // 0x58b86c (Übersicht 0x529420)

// Seit Welle 6 (w6-oberflaeche), interne Zeichenketten der Exe, je mit Adresse; Datentest gegen die Exe in
// tests/ui/test_frontend_table.cpp.
inline constexpr std::string_view kTacMapsB2d = "Interface/FrontEndTacMaps.b2d";  // 0x586fb4 (tacmap_load_51d660)
inline constexpr std::string_view kTacMapFormat = "tacmap_%s";                    // 0x586fa8, %s = Level des Zugs
inline constexpr std::string_view kTacMapIcons = "tacmap_icons";                  // 0x58ae6c, Symbole 1 bis 4
inline constexpr std::string_view kCommonB2d = "common/common.b2d";               // 0x56665c (icon_tables_load_4ae7e0)
inline constexpr std::string_view kUnitTypeIcons = "UnitTypeIcons";               // 0x56d448, Bild je Typname
inline constexpr std::string_view kRankIcons = "RankIcons";                       // 0x56d43c, 9 Bilder, Kennung = Rang
inline constexpr std::string_view kMiscIcons = "MiscIcons";                       // 0x56d430, 8 Bilder, Kennung 0 bis 7
// Seit Welle 8: Medaillen der Nachbesprechung (icon_tables_load_4ae7e0, fünfte Gruppe mit 8 Bildern ab Kennung 0,
// gelesen über table_entry_4aeb90 in unit_stats_screen_draw_51f080).
inline constexpr std::string_view kMedalIcons = "MedalIcons";  // 0x56d400
// Seit Welle 9: Zugabzeichen (icon_tables_load_4ae7e0, 10 Bilder mit den Kennungen 1 bis 10; table_entry_4aec80).
inline constexpr std::string_view kInsigniaIcons = "InsigniaIcons";  // 0x56d420
inline constexpr std::string_view kTeamCountFormat = "%d/%d";        // 0x58b2e0 (ui_draw_slot_panel_5213a0)
// Versionszeile des Hauptmenüs: level_select_screen_draw_52a000 zeichnet va_format(0x58b900, build_version()) mit
// build_version 0x4042c0 = Zeichenkette 0x560bb0 (auch im Nvidia-Stand "1.1", docs/start-und-schleife.md).
inline constexpr std::string_view kVersionFormat = "Ver: %s";  // 0x58b900
inline constexpr std::string_view kBuildVersion = "1.1";       // 0x560bb0

// Vorlagen der Trainingsknöpfe: entry_22_message_52abf0 liest bei 0x52b066 [Kennung * 4 + 0x58bf4c], für TR_1 bis
// TR_4 (0x93 bis 0x96) also 0x58c198 bis 0x58c1a4, und gibt den Wert als which an platoon_new_preset_4af160
// (game::units::new_platoon_from_preset). Befund Welle 4 (architektur.md 16): 0, 3, 1, 2.
inline constexpr uint32_t kTrainingPresetVa = 0x58c198;
inline constexpr std::array<int, 4> kTrainingPresets = {0, 3, 1, 2};

// Leveltabelle 0x596478 (25 Einträge zu 0xc8 Byte), die beiden Felder, die nur die Kampagnenseiten lesen
// (mission/level_table.h führt sie nicht). Nur Bezeichner und Zahlen.
//   +0x90 int32  Höchstzahl der Einheiten im Strike Team (ui_draw_slot_panel_5213a0: Zähler "%d/%d", rot darüber;
//                entry_2b_message_520b60 legt den Eintrag des Levels nach +0xd90)
//   +0x94 int32  Zahl der Truppführerplätze s19 bis s21, die frei bleiben dürfen (entries_apply_5215c0 schaltet
//                3 - Wert leere Führerplätze aus; Bedeutung vermutet)
struct LevelTeamLimit {
    std::string_view level;  // +0x04 Levelname (Schlüssel)
    int32_t max_units = 0;   // +0x90
    int32_t leader_94 = 0;   // +0x94
};
inline constexpr uint32_t kLevelTableVa = 0x596478;
inline constexpr uint32_t kLevelEntrySize = 0xc8;
inline constexpr int kLevelTeamLimitCount = 25;
std::span<const LevelTeamLimit> level_team_limits();
// Eintrag zum Levelnamen (ohne Groß-/Kleinschreibung wie index_by_name_59647c_4f0380), nullptr ohne Treffer.
const LevelTeamLimit* level_team_limit(std::string_view level);
// Troopers and specialists the level lets deploy: the table's values, raised by the mods (rules may be nullptr).
// unknown: for a level the table does not have.
game::SquadSize squad_size(std::string_view level, const game::PlatoonRules* rules, game::SquadSize unknown = {});

// Eintrag der Rahmenliste 0x58b948 (12 Byte: +0 Name, +4 a, +8 b). a und b schreibt names_lists_create_403610 in
// jeden Knoten des Rahmens (list_set_obj_14_4057a0, list_set_obj_18_4057d0); Bedeutung offen (oberflaeche.md 7
// Frage 3), vermutet Gruppe und Seite.
struct FrameListEntry {
    std::string_view name;
    int32_t a = 0;
    int32_t b = 0;
};

inline constexpr int kButtonNameCount = 203;  // 0x58bb28 bis 0x58c178
inline constexpr int kFrameListCount = 40;    // 0x28, Argument an names_lists_create_403610

// Knopfnamen 0x58bb28 in Tabellenreihenfolge (als ScreenHost-Namenstabelle für FrameSpec::names).
std::span<const NameId> button_names();
// Rahmenliste 0x58b948 in Tabellenreihenfolge.
std::span<const FrameListEntry> frame_list();
// Kennung zu einem Steuernamen wie name_table_lookup_4051e0 (_strcmpi 0x54e130, erster Treffer), -1 ohne Treffer.
int button_id(std::string_view name);

// Plätze der Rahmenliste, die die Bildschirme nutzen (Index in frame_list(); Beleg je Bildschirm in dessen Datei).
enum FrameIndex : int {
    kFrameFederalNetwork = 0,
    kFrameSelectOption = 1,
    kFrameOptions = 2,
    kFrameLoadSave = 3,
    kFrameCampaignGame = 4,
    kFrameTerranSpacePanel = 5,
    kFrameBackground = 6,  // StarshipTroopersBackground
    kFrameNewPlatoon = 7,
    kFrameMissionMap = 8,
    kFrameXenograph = 9,
    kFrameUnitDescription = 11,
    kFrameControlPanel = 12,         // PlatoonManagerControlPanel
    kFrameControlPanelDebrief = 13,  // PlatoonManagerControlPanelDebrief
    kFrameStrikeTeam = 17,
    kFramePlatoonSetup = 18,
    kFrameMissionBrief = 19,
    kFrameMissionDebrief = 20,
    kFrameUnitEquip = 22,
    // Seit Welle 8: Teilrahmen der Ausrüstung 0x2e (entry_2e_message_522140), alle am Ursprung von UnitEquip.
    kFrameUnitEquipFront = 23,      // UEWeaponUp/Down, UETechUp/Down, SetDefaultWeapons, SetDefaultTech
    kFrameUnitEquipSuit = 24,       // eqs1 bis eqs7
    kFrameUnitEquipWeapon = 25,     // eqw1 bis eqw3
    kFrameUnitEquipTech = 26,       // eqt1 bis eqt3
    kFrameUnitEquipWeaponInv = 27,  // eqi1, eqi2
    kFrameUnitEquipTechInv = 28,    // eqi3, eqi4
    kFrameMissionResults = 29,      // Nachbesprechung: Werte je Soldat (0x51f080), bei (640 - w, 0)
    kFrameDbOverlays = 30,          // Nachbesprechung: Bild der Gefallenen, Bilder 1 bis 3 (0x58b054 bis 0x58b06c)
    kFrameUpgrades = 31,            // Nachbesprechung: Aufrüstungen (0x51e550 legt sie bei 640 - w an)
    kFrameTrainingSelect = 32,
    kFrameTrainingSelectIcons = 33,
};

// Knopfkennungen aus 0x58bb28, die das Front End auswertet.
enum ButtonId : int {
    kContinueGame = 0x00,
    kNewGame = 0x01,
    kLoadGame = 0x02,
    kGameOptions = 0x03,
    kExitGame = 0x04,
    kTraining = 0x05,
    kMissionBriefing = 0x06,
    kUnitDescription = 0x07,
    kUnitEquip = 0x08,
    kLaunchTeam = 0x09,
    kExitCampaign = 0x0a,
    kExitDebrief = 0x11,
    kMissionMap = 0x0b,  // Kartenseite der Besprechung (set_mode_b30_51e0c0 Modus 0)
    kXenograph = 0x0c,   // Xenograph (Modus 1)
    kXenographBugUp = 0x0d,
    kXenographBugDown = 0x0e,
    kNpPlatoonLeft = 0x12,
    kNpPlatoonRight = 0x13,
    kNpNameLeft = 0x14,
    kNpNameRight = 0x15,
    kNpOk = 0x16,
    kNpCancel = 0x17,
    kOverviewSave = 0x1a,    // c4
    kOverviewLaunch = 0x1b,  // c5
    kOverviewBack = 0x1c,    // c6
    kBriefUp = 0x1d,
    kBriefDown = 0x1e,
    kDebriefUp = 0x1f,  // Rollen der Nachbesprechung (MissionDebrief)
    kDebriefDown = 0x20,
    kUpgrade0 = 0x21,  // UG0 bis UG13: 0x21 bis 0x2e, Zeile = Kennung - 0x21 (0x51eb9a)
    kUpgrade13 = 0x2e,
    kStToggleIconDisplay = 0x2f,  // Symbolart des Strike Teams im Kreis 0 bis 4 (entry_2b_message_520b60, +0x1814)
    kAutoSelect = 0x33,           // AutoSelect im Strike Team (0x520b60 ruft autoselect_squad_521ae0)
    kStrikeUp19 = 0x34,           // s19up bis s21up: 0x34 bis 0x36 (entries_apply_5215c0: Platz - 2)
    kStrikeDown19 = 0x37,         // s19down bis s21down: 0x37 bis 0x39 (Platz + 1)
    kStrikeSlot1 = 0x3a,   // s1 bis s21: 0x3a bis 0x4e, Zugplätze 36 bis 56 (entry_2b_message_520b60: Platz + 0x16)
    kStrikeSlot19 = 0x4c,  // s19 bis s21: Truppführer, Zugplätze 54 bis 56
    kStrikeSlot21 = 0x4e,
    kRosterSlot1 = 0x55,  // p1 bis p36: 0x55 bis 0x78, Zugplätze 0 bis 35 (entry_2c_message_5201d0)
    kRosterSlot36 = 0x78,
    kMedalLeft = 0x79,  // Medaillen des Soldatenblatts (0x524800)
    kMedalRight = 0x7a,
    kWeaponUp = 0x7b,           // UEWeaponUp (0x522db0: +0x34 - 1)
    kWeaponDown = 0x7c,         // UEWeaponDown (+0x34 + 1)
    kTechUp = 0x7d,             // UETechUp (+0x38 - 1)
    kTechDown = 0x7e,           // UETechDown (+0x38 + 1)
    kDefaultWeapons = 0x7f,     // SetDefaultWeapons (0x522e12)
    kDefaultTech = 0x80,        // SetDefaultTech (0x522e55)
    kEquipSuit1 = 0x81,         // eqs1 bis eqs7: 0x81 bis 0x87, Anzug des gewählten Soldaten (0x522ee6)
    kEquipWeapon1 = 0x88,       // eqw1 bis eqw3: 0x88 bis 0x8a
    kEquipTech1 = 0x8b,         // eqt1 bis eqt3: 0x8b bis 0x8d
    kEquipSlot1 = 0x8e,         // eqi1 bis eqi4: 0x8e bis 0x91 = Ausrüstungsplätze +0x88 bis +0x94 (0x523175)
    kEquipExtraPlace1 = 0x300,  // eqi5 bis eqi8 of the engine: places 4..7 of the mods
    kSquadsUp = 0x308,          // engine: scroll a mod platoon (campaign_places.cpp)
    kSquadsDown = 0x309,
    kReserveUp = 0x30a,
    kReserveDown = 0x30b,
    kTrainingCancel = 0x92,  // TR_CANCEL
    kTraining1 = 0x93,       // TR_1 bis TR_4: 0x93 bis 0x96
    kTraining4 = 0x96,
    kLoadSlot0 = 0x99,  // LS_0 bis LS_10: 0x99 bis 0xa3
    kLoadSlot10 = 0xa3,
    kLoadOk = 0xa4,
    kLoadCancel = 0xa5,
    kSaveOk = 0xa6,
    kSaveCancel = 0xa7,
    kOptionsOk = 0xcb,
    kOptionsCancel = 0xcc,
};

}  // namespace restta::ui::frontend

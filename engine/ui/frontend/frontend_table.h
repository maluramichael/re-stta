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

#include "ui/screen.h"

#include <cstdint>
#include <span>
#include <string_view>

namespace restta::ui::frontend {

inline constexpr std::string_view kInterfaceB2d = "Interface/Interface.b2d";  // 0x58caf4
inline constexpr std::string_view kPlanetsB2d = "Interface/planets.b2d";      // 0x58b86c (Übersicht 0x529420)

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
    kFrameUnitDescription = 11,
    kFrameControlPanel = 12,        // PlatoonManagerControlPanel
    kFrameControlPanelDebrief = 13, // PlatoonManagerControlPanelDebrief
    kFrameStrikeTeam = 17,
    kFramePlatoonSetup = 18,
    kFrameMissionBrief = 19,
    kFrameMissionDebrief = 20,
    kFrameUnitEquip = 22,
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
    kTrainingCancel = 0x92,  // TR_CANCEL
    kTraining1 = 0x93,       // TR_1 bis TR_4: 0x93 bis 0x96
    kTraining4 = 0x96,
    kLoadSlot0 = 0x99,       // LS_0 bis LS_10: 0x99 bis 0xa3
    kLoadSlot10 = 0xa3,
    kLoadOk = 0xa4,
    kLoadCancel = 0xa5,
    kSaveOk = 0xa6,
    kSaveCancel = 0xa7,
    kOptionsOk = 0xcb,
    kOptionsCancel = 0xcc,
};

}  // namespace restta::ui::frontend

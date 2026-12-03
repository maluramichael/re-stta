// Exe-Tabellen des HUD im Einsatz (Klasse 0xc5, Nachrichtenfunktion fn_4a73d0 0x4a73d0; docs/engine/oberflaeche.md
// 2.6 und 3.9, architektur.md 15). Nur Namen, Pfade und Zahlen; Datentest gegen die Exe in tests/ui/test_ingame_hud.cpp.
//
// Belege (Nvidia-Stand, Basis 0x400000):
//   fn_4a73d0 Nachricht 1 (L_4a756c) ruft names_lists_create_403610("hud/hud.b2d" 0x56c92c, ..., Rahmenliste 0x56bd58,
//   Knopfnamen 0x56be60, 0x16 Rahmen) und lädt das Bild "sprites/effects/greyout.ppm" (0x56c8fc).
//   Formationsvorlagen 0x56bd38 (8 Zeiger auf "TPL_..."): Nachricht 0x731 (L_4a8030, "Set formation[%d]: %s"
//   0x56c81c) und die Knöpfe form_1..8 (L_4a882b, "Form%d pressed: %s Formation" 0x56c6e8) wählen daraus.
#pragma once

#include "ui/screen.h"

#include <span>
#include <string_view>

namespace restta::ui::ingame {

inline constexpr std::string_view kHudB2dPath = "hud/hud.b2d";                       // 0x56c92c
inline constexpr std::string_view kGreyoutSpritePath = "sprites/effects/greyout.ppm";  // 0x56c8fc
// Sprechkopf (fn_530700 0x530700 lädt die Datei und sucht den Rahmen; Zeichner widget_draw_530ae0 0x530ae0).
inline constexpr std::string_view kTalkingHeadB2dPath = "Common/TalkingHead.b2d";  // 0x58d15c
inline constexpr std::string_view kTalkingHeadFrame = "TalkingHeadPanel";          // 0x58d148

// Eintrag der Rahmenliste 0x56bd58 (12 Byte: Zeiger auf den Namen, a, b). a und b schreibt names_lists_create_403610
// in jeden Knopf des Rahmens (+0x14, +0x18 der Knopfinstanz); Bedeutung offen (oberflaeche.md 2.6).
struct HudFrameEntry {
    std::string_view name;
    int a = 0;
    int b = 0;
};

// Index in hud_frames(); fn_4a73d0 und der Zeichner fn_4a90f0 0x4a90f0 greifen über ihn auf die Rahmen zu
// (Rahmenfeld des Namenslisten-Objekts, +0x10 -> +0xc, Index * 4).
enum HudFrame : int {
    kFrameStrikeTeam = 0,
    kFrameStrikeTeamEnd = 1,
    kFrameStrikeTeamEnd2 = 2,
    kFrameCommand = 3,
    kFrameInfoBar = 4,
    kFrameUnitInfo = 5,
    kFrameWhite32 = 6,
    kFrameHealthSmall = 7,
    kFrameAmmoBar = 8,
    kFrameHealthDial = 9,
    kFrameCommandsStd = 10,
    kFrameCommandsUnique = 11,
    kFrameFormation = 12,
    kFrameFormationPanel = 13,
    kFrameAgressionIcon = 14,
    kFrameCompass = 15,
    kFrameIconSwapFrame = 16,
    kFramePsiBar = 17,
    kFrameGreyOut = 18,
    kFrameIncoming = 19,
    kFrameArtillery = 20,
    kFrameRetreival = 21,
    kHudFrameCount = 22,
};

// Kennungen der Knöpfe aus 0x56be60 (Kennung = Index der Tabelle).
inline constexpr int kSlotButtonFirst = 0;        // slot_1 .. slot_21
inline constexpr int kSlotCount = 21;
inline constexpr int kGroupButtonFirst = 21;      // group_1 .. group_3
inline constexpr int kGroupCount = 3;
inline constexpr int kFormationIconButton = 24;   // f (Formationsleiste ein/aus, L_4a816d)
inline constexpr int kCommandButtonFirst = 25;    // command_1 .. command_17
inline constexpr int kCommandButtonCount = 17;
inline constexpr int kWeaponButtonFirst = 42;     // weapon_1, weapon_2
inline constexpr int kTechButtonFirst = 44;       // tech_1, tech_2
inline constexpr int kAggButtonFirst = 46;        // agg_1 .. agg_4
inline constexpr int kAggCount = 4;
inline constexpr int kFormButtonFirst = 50;       // form_1 .. form_8
inline constexpr int kFormCount = 8;
inline constexpr int kIconSwapButton = 58;        // is (0x734)
inline constexpr int kHudButtonCount = 59;

// Rahmenliste 0x56bd58, 22 Einträge.
std::span<const HudFrameEntry> hud_frames();
// Knopfnamen 0x56be60 bis 0x56c030, 59 Einträge zu 8 Byte (Zeiger auf den Namen, Kennung), Ende bei Name 0 (0x56c038).
std::span<const NameId> hud_button_names();
// Formationsvorlagen 0x56bd38 bis 0x56bd54, 8 Zeiger; Namen wie die Abschnitte von formations.txt.
std::span<const std::string_view> formation_templates();

}  // namespace restta::ui::ingame

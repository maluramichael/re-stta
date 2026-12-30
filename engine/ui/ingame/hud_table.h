// Exe-Tabellen des HUD im Einsatz (Klasse 0xc5, Nachrichtenfunktion fn_4a73d0 0x4a73d0; docs/engine/oberflaeche.md
// 2.6 und 3.9, architektur.md 15). Nur Namen, Pfade und Zahlen; Datentest gegen die Exe in
// tests/ui/test_ingame_hud.cpp.
//
// Belege (Nvidia-Stand, Basis 0x400000):
//   fn_4a73d0 Nachricht 1 (L_4a756c) ruft names_lists_create_403610("hud/hud.b2d" 0x56c92c, ..., Rahmenliste 0x56bd58,
//   Knopfnamen 0x56be60, 0x16 Rahmen) und lädt das Bild "sprites/effects/greyout.ppm" (0x56c8fc).
//   Formationsvorlagen 0x56bd38 (8 Zeiger auf "TPL_..."): Nachricht 0x731 (L_4a8030, "Set formation[%d]: %s"
//   0x56c81c) und die Knöpfe form_1..8 (L_4a882b, "Form%d pressed: %s Formation" 0x56c6e8) wählen daraus.
#pragma once

#include "game_data/platoon_layout.h"
#include "ui/screen.h"

#include <cstdint>
#include <span>
#include <string_view>

namespace restta::ui::ingame {

inline constexpr std::string_view kHudB2dPath = "hud/hud.b2d";                         // 0x56c92c
inline constexpr std::string_view kGreyoutSpritePath = "sprites/effects/greyout.ppm";  // 0x56c8fc
// Sprechkopf (fn_530700 0x530700 lädt die Datei und sucht den Rahmen; Zeichner widget_draw_530ae0 0x530ae0).
inline constexpr std::string_view kTalkingHeadB2dPath = "Common/TalkingHead.b2d";  // 0x58d15c
inline constexpr std::string_view kTalkingHeadFrame = "TalkingHeadPanel";          // 0x58d148
// Boxen des Rahmens TalkingHeadPanel (fn_530700 Nachricht 1: list_58_find_next_by_key_539f20(Rahmen, 0, 1) nach +0x2c;
// widget_draw_530ae0 sucht die Box 2 für die Beschriftung).
inline constexpr int kTalkingHeadFaceBox = 1;
inline constexpr int kTalkingHeadCaptionBox = 2;

// Symboltabelle des Einsatzes (icon_tables_load_4ae7e0 0x4ae7e0, Heap-Tabelle 0x3810 Byte, je Eintrag 0x34 Byte):
// aus common/common.b2d die Rahmen UnitTypeIcons (214), RankIcons (9, Schlüssel 0..8), MiscIcons (8), InsigniaIcons
// (10, Schlüssel 1..10), TalkingHeadIcons (27, Schlüssel 0..26), MedalIcons (8), je Eintrag die Box mit dem Schlüssel.
// Zugriff über table_entry_4aeb(p, i, a, b) = p + 0x34 · i + 16 · a + 4 · b: table_entry_4aeb50 (a 0x282, b 0xd6,
// Start 0x2b78 = Eintrag 214, RankIcons) und table_entry_4aec60 (a 0x2d3, b 0xf1, Start 0x30f4 = Eintrag 241,
// TalkingHeadIcons). Gelesen von slot_icons_submit_4abdb0 (Rang des Soldaten +0x54 je Platz der Leiste) und
// fn_530700 Nachricht 0x1716 (Kopf des Sprechkopfs).
inline constexpr std::string_view kCommonB2dPath = "common/common.b2d";         // 0x56665c
inline constexpr std::string_view kRankIconsFrame = "RankIcons";                // 0x56d43c
inline constexpr std::string_view kTalkingHeadIconsFrame = "TalkingHeadIcons";  // 0x56d40c
inline constexpr std::string_view kUnitTypeIconsFrame = "UnitTypeIcons";        // 0x56d448
inline constexpr std::string_view kMiscIconsFrame = "MiscIcons";                // 0x56d430
inline constexpr int kRankIconCount = 9;
// UnitInfo (slot_entry_draw_4ac7a0 0x4ac7a0, w8-hud): Leer-Symbol = MiscIcons Schlüssel 4 (table_entry_4aeb70(Tabelle,
// 4): Eintrag 223 + 4 der Symboltabelle, 223 = 214 UnitTypeIcons + 9 RankIcons; in common.b2d "MISC_NO_AMMO"), oben
// links auf weapon_1/2 (+0x1648, +0x164c), wenn die Waffe da ist und ihre Munition <= 0. Munitionsbalken = erste Box
// des Rahmens ammo_bar (+0x1b68, panel_init_1644_4ad520), mittig auf Box 1000 von UnitInfo (0x5b7910/0x5b7914 =
// Mitte mit ganzzahliger Halbierung), waagerecht auf den Anteil der aktiven Waffe gekürzt (draw_quad_scaled_4ac4b0 mit
// Maßstab (Anteil, 1.0), z 1.0). Aktive Waffe: White32 (HUD +0x20, erste Box von white32) eine Einheit links oben vor
// dem Knopf in 0xffffa800, z 1.8 (draw_quad_offset_4accf0).
inline constexpr int kNoAmmoIcon = 4;
inline constexpr int kTurretIcon = 6;  // MISC_TURRET: the weapon is put away for a gun (0x4abe30, weapon flag 8)
inline constexpr int kAmmoBarBox = 1000;
inline constexpr uint32_t kActiveWeaponColour = 0xffffa800u;
// Bar of the shield or cloak store right of the ammunition bar, under weapon_2; 36 wide ends before agg_4. An
// addition: the original has no such bar (docs/engine/oberflaeche/verhalten.md, RST-7937).
inline constexpr float kStoreBarGap = 1.0f;
inline constexpr float kStoreBarWidth = 36.0f;
inline constexpr uint32_t kStoreGroundColour = 0xff000000u;
inline constexpr uint32_t kCloakStoreColour = 0xffd0d8e0u;
// Index des Sonderbefehls "call retrieval" (Fall 12 der Tabelle 0x4ab070 in command_buttons_update_4a98f0, L_4aa6c7:
// Logzeile 0x56c96c, 0x928 an die Mission; Taste Strg+R sendet 0x727 mit a = 0, b = 12, L_47d257) und Bild der Box 12
// in commands_unique (panel_init_obj_slots_4ad880 kopiert die 17 Boxen nach +0x2aa8, Schlüssel = Index).
inline constexpr int kSpecialCallRetrieval = 12;
inline constexpr int kTalkingHeadIconCount = 27;
// Lage der Bilder (Belege in hud.cpp): Rangsymbol rechts oben im Platz mit 2 px Rand (0x55c358 = 2.0,
// slot_icons_submit_4abdb0); großes Gesicht der aktuellen Einheit in UnitInfo bei (41, 56) mit 64 x 64
// (fn_4a90f0: quad_submit_53a900 mit 0x42240000 und 0x42600000, Bildgröße 0x40 aus renderer_view_reset_4aebb0).
inline constexpr float kRankIconMargin = 2.0f;
inline constexpr float kUnitInfoFaceX = 41.0f;
inline constexpr float kUnitInfoFaceY = 56.0f;
inline constexpr float kFaceSize = 64.0f;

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

// Plätze der Strike-Team-Leiste (ui/ingame/strike_slots.h): drei Reihen zu sechs, ab Platz 18 die drei rechten.
// Mods with a bigger platoon add the fourth specialist (place 21) and more rows of troopers (22..), numbered like
// game_data's strike places.
inline constexpr int kSlotRowSize = 6;
inline constexpr int kSpecialistPlaceFirst = game_data::kTrooperSlotCount;
// Typen, die unit_slot_assign_4f1fa0 auf die rechten Plätze setzt: Byte 0 der Tabelle 0x4f2054 zum Typ - 0x74 (Bits
// 0x10f33). In units/st_db_attr.txt sind es die Terraner mit dem Spezialistenflag 0x10 (dazu Typ 132), nach dem auch
// fn_4f2740 entscheidet.
inline constexpr uint32_t kSpecialistTypeBits = 0x10f33;
inline constexpr int kSpecialistTypeBase = 0x74;
constexpr bool is_specialist_slot_type(int type) {
    const int k = type - kSpecialistTypeBase;
    return k >= 0 && k <= 16 && ((kSpecialistTypeBits >> k) & 1u) != 0;
}

// Kennungen der Knöpfe aus 0x56be60 (Kennung = Index der Tabelle).
inline constexpr int kSlotButtonFirst = 0;  // slot_1 .. slot_21
inline constexpr int kSlotCount = 21;
inline constexpr int kGroupButtonFirst = 21;  // group_1 .. group_3
inline constexpr int kGroupCount = 3;
inline constexpr int kSlotPlaces = game_data::kMaxStrikePlaces;
inline constexpr int kHealthBoxFirst = 1000;     // Boxen 1000 + i im Rahmen StrikeTeam (panel_build_4ad2a0)
inline constexpr int kFormationIconButton = 24;  // f (Formationsleiste ein/aus, L_4a816d)
inline constexpr int kCommandButtonFirst = 25;   // command_1 .. command_17
inline constexpr int kCommandButtonCount = 17;
// command_14 .. command_17: Sonderbefehle der Einheit (+0x1d54, höchstens 4, sonst bt_fatal 0x56cc00).
inline constexpr int kSpecialButtonFirst = kCommandButtonFirst + 13;
inline constexpr int kSpecialButtonCount = 4;
inline constexpr int kWeaponButtonFirst = 42;  // weapon_1, weapon_2
inline constexpr int kTechButtonFirst = 44;    // tech_1, tech_2
inline constexpr int kAggButtonFirst = 46;     // agg_1 .. agg_4
inline constexpr int kAggCount = 4;
inline constexpr int kFormButtonFirst = 50;  // form_1 .. form_8
inline constexpr int kFormCount = 8;
inline constexpr int kIconSwapButton = 58;  // is (0x734)
inline constexpr int kHudButtonCount = 59;
// Engine only: weapon_3, weapon_4, tech_3 and tech_4 of the extra places of mods, after the original's buttons.
inline constexpr int kHudAllButtons = kHudButtonCount + 4;
// Button of weapon or tech slot k (0..3) of a unit.
constexpr int weapon_button(int k) {
    return k < 2 ? kWeaponButtonFirst + k : kHudButtonCount + k - 2;
}
constexpr int tech_button(int k) {
    return k < 2 ? kTechButtonFirst + k : kHudButtonCount + k;
}

// Engine only, for the places and the fourth squad of mods: group_4 and the slot buttons from slot_22 on.
inline constexpr int kExtraGroupButton = kHudAllButtons;
inline constexpr int kExtraSlotFirst = kExtraGroupButton + 1;
inline constexpr int kHudButtonIds = kExtraSlotFirst + kSlotPlaces - kSlotCount;
constexpr int slot_button(int place) {
    return place < kSlotCount ? kSlotButtonFirst + place : kExtraSlotFirst + place - kSlotCount;
}
constexpr int slot_of_button(int id) {  // -1: no slot button
    if (id >= kSlotButtonFirst && id < kSlotButtonFirst + kSlotCount) return id - kSlotButtonFirst;
    return id >= kExtraSlotFirst && id < kHudButtonIds ? id - kExtraSlotFirst + kSlotCount : -1;
}
constexpr int group_button(int group) {
    return group < kGroupCount ? kGroupButtonFirst + group : kExtraGroupButton;
}
constexpr int group_of_button(int id) {  // -1: no group button
    if (id >= kGroupButtonFirst && id < kGroupButtonFirst + kGroupCount) return id - kGroupButtonFirst;
    return id == kExtraGroupButton ? kGroupCount : -1;
}

// Rahmenliste 0x56bd58, 22 Einträge.
std::span<const HudFrameEntry> hud_frames();
// Knopfnamen 0x56be60 bis 0x56c030, 59 Einträge zu 8 Byte (Zeiger auf den Namen, Kennung), Ende bei Name 0 (0x56c038).
std::span<const NameId> hud_button_names();
// Formationsvorlagen 0x56bd38 bis 0x56bd54, 8 Zeiger; Namen wie die Abschnitte von formations.txt.
std::span<const std::string_view> formation_templates();

}  // namespace restta::ui::ingame

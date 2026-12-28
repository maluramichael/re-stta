// Kampagne zwischen den Einsätzen: Zug für den nächsten Einsatz prüfen, ausrüsten und das Strike Team zusammenstellen
// (Seiten LaunchTeam, Ausrüstung 0x2e, Platoon Setup 0x2b/0x2c und AutoSelect des Originals). Reine Logik auf
// game::units::Soldier; die Bausteine der Nachbesprechung (best_slot, swap_best, Platzkonstanten) aus debriefing.h.
#pragma once

#include "core/result.h"
#include "game/debriefing.h"
#include "game/units/attr_table.h"
#include "game/units/loadout.h"
#include "game/units/soldier.h"
#include "game_data/mission_interface.h"

#include <string_view>
#include <vector>

namespace restta::game {

// Pflichtausrüstung und Start (seit Welle 8)
// entry_limits_ok_529300 (0x14 der Kampagne schaltet LaunchTeam nur damit an; Debugschalter 0x58cd38 Eintrag 2 nicht
// nachgebaut). Prüft den Zug gegen missions/<level>/interface.txt (game_data::InterfaceTable):
//   1. jeder Typ mit [mandatory] (Eintrag +0xc): Zahl des Grundtyps e (entry_first_or_self_521a40) >= Eintrag(e)+0x10
//      (entry_count_reached_5292c0). Gezählt wird (count_slots_or_matching_529280) bei Gegenständen (Attributflags
//      & 0x28) in den vier Ausrüstungsplätzen der Plätze 36..53 (count_matching_88_all_5220a0, beide Fassungen der
//      Aufrüstung), sonst Soldaten auf 36..56, deren wirksamer Typ e oder sein Gegenstück des anderen Geschlechts
//      ist (count_slots_of_type_4b05d0: Flag 2 -> e - 1, sonst e + 1).
//      ORIGINAL: verlangt wird die Zahl am Eintrag des Grundtyps, auch wenn [mandatory] die aufgerüstete Fassung nennt.
//   2. jeder Typ mit [tech] (Eintrag +4): höchstens Eintrag+8 Stück in den Plätzen 36..53.
//   3. belegte Plätze 36..53 (0x4b0590) <= Level +0x90, Führerplätze 54..56 (0x4b05b0) <= Level +0x94.
struct LaunchCheck {
    bool ok = true;
    std::vector<units::TypeId> missing;   // Pflicht nicht erreicht (Typ aus [mandatory])
    std::vector<units::TypeId> too_many;  // [tech] über der Zahl
    int strike = 0;                       // Plätze 36..53
    int leaders = 0;                      // Plätze 54..56
    int max_units = 0;
    int max_leaders = 0;
};
// Grenzen des Levels: Level +0x90 (Plätze 36..53) und +0x94 (Plätze 54..56), Leveltabelle 0x596478. equipment: the
// limits of the mods (units/equipment_rules.h).
struct SquadLimits {
    int max_units = 0;
    int max_leaders = 0;
    const units::EquipmentRules* equipment = nullptr;
};
// Zahl wie count_slots_or_matching_529280 (Typ e, ohne Grundtyp-Auflösung).
int count_for_launch(const units::PlatoonSoldiers& soldiers, units::TypeId e, const units::AttrTable& attr);
// Stück von t in den Ausrüstungsplätzen der Plätze 36..53 (count_matching_88_all_5220a0).
int count_equipped(const units::PlatoonSoldiers& soldiers, units::TypeId t);
// Pieces of t the strike team may take: the smaller of [tech] in interface.txt and the limit of the mods, -1: any
// number.
int strike_limit(const game_data::InterfaceTable& it, const units::EquipmentRules* equipment, units::TypeId t);
LaunchCheck check_launch(const units::PlatoonSoldiers& soldiers, const game_data::InterfaceTable& it,
                         const units::AttrTable& attr, SquadLimits limits);

// Ausrüstungsbildschirm (seit Welle 8)
// Listen der Seite 0x2e (unit_hires_view_setup_523f00):
//   Waffen (collect_matching_records_9_523ba0): Typen mit (Flags & 9) == 9 in Typreihenfolge, row_check_4b1050 == 0,
//     nicht [excluded] (Eintrag +0x14), Aufrüstungen nur in der gültigen Fassung (entry_56d318_matches_4b17e0); für
//     Spezialisten (Flag 0x10 des wirksamen Typs) leer.
//   Technik (collect_entries_523cc0): Typen mit (Flags & 0x21) == 0x21 und [tech], Aufrüstungen nur in der gültigen
//     Fassung, für Spezialisten leer. Gesperrt (blocked): Zahl im Zug >= [tech]-Zahl bei einem Soldaten des
//     Strike-Teams; Kampfgeschirr 0xcb bei Anzug oder schon getragenem Geschirr; 0xcc bis 0xcf schon getragen.
struct EquipChoice {
    units::TypeId type = units::kNoType;
    bool blocked = false;
};
// Was die Technikliste und das Ablegen von Technik lesen: der ganze Zug, seine Aufrüstungen, interface.txt des Levels.
struct TechContext {
    const units::PlatoonSoldiers& soldiers;
    const units::PlatoonUpgrades& upgrades;
    const game_data::InterfaceTable& it;
    const units::AttrTable& attr;
    const units::EquipmentRules* equipment = nullptr;  // of the mods

    // Would a soldier on platoon slot `slot` take one piece of t more than the strike team may?
    bool full(int slot, units::TypeId t) const;
};
std::vector<EquipChoice> weapon_choices(const units::Soldier& s, const units::PlatoonUpgrades& up,
                                        const game_data::InterfaceTable& it, const units::LoadoutContext& ctx);
// slot: Platz des Soldaten im Zug (0..56).
std::vector<EquipChoice> tech_choices(const units::Soldier& s, int slot, const TechContext& ctx);
// Anzüge der Liste eqs1 bis eqs7 (collect_matching_records_523ab0): Typen mit (Flags & 5) == 5 in Typreihenfolge, die
// slot_rule_check_4b0f30 für den Soldaten durchlässt: kein Spezialist, der Typ steht in der Zeile seines Rangs
// (units::suit_row), sein Geschlecht (Flag 2) ist das des Gesichts, und die Klasse der Attributzeile passt zum Kapitel
// der Kampagne (Leveltabelle +0xc: Kapitel 0 nur Klasse 2, Kapitel 1 Klasse 1 und 2, Kapitel 2 alle). Dazu nicht, wenn
// der Typ des Soldaten ein Spezialist ist (Flag 0x10 bei last_not_minus1_of3_at48_4aea90). Die ersten sieben stehen auf
// den Knöpfen (Versatz +0x30 des Bildschirms, im Original nie verändert).
std::vector<units::TypeId> suit_choices(const units::Soldier& s, int chapter, const units::AttrTable& attr);
// Zahl der Waffenplätze des Soldaten (Zeile der Tragfähigkeit [0], table_row_for_object_4b0ff0): eqi1 ab 1, eqi2 ab 2.
int weapon_slot_count(const units::Soldier& s, const units::LoadoutContext& ctx);
// Waffe auf Platz 0 oder 1 (or an extra weapon place of a mod, 6 or 7) ablegen (Ablegen auf eqi1/eqi2:
// row_slot_set_4b1180 = units::equip_item).
bool equip_weapon(units::Soldier& s, units::ItemSlot drop, const units::LoadoutContext& ctx,
                  Diagnostics* diag = nullptr);
// Technik auf Platz 2 oder 3 (or an extra device place of a mod, 4 or 5) ablegen (0x5231bd): im Strike-Team nur,
// solange die [tech]-Zahl (strike_limit) im Zug nicht erreicht ist. A device of a mod also needs the rank it asks for.
// platoon_slot: Platz des Soldaten im Zug.
bool equip_tech(units::Soldier& s, int platoon_slot, units::ItemSlot drop, const TechContext& ctx);
// SetDefaultWeapons 0x7f (unit_apply_type_rows_4b0420, dann slots88_revalidate_4b1560) und SetDefaultTech 0x80
// (unit_type_set_fields90_94_4b0490, dann 0x4b1560). Der Sonderfall des Kampfgeschirrs bei 0x80 (find_slot_table88
// mit Zeile 203 und Waffe 1) ist nicht nachgebaut.
void default_weapons(units::Soldier& s, const units::PlatoonUpgrades& up, const units::LoadoutContext& ctx);
void default_tech(units::Soldier& s, const units::PlatoonUpgrades& up, const units::LoadoutContext& ctx);

// Zusammenstellen des Strike Teams (seit Welle 9)
// Platoon Setup: Ziehen zwischen Reserve (Plätze 0..35, 0x2c) und Strike Team (36..56, 0x2b), die Pfeile der
// Truppführerplätze und AutoSelect (Knopf 0x33). Alle drei ändern nur die 57 Plätze; danach sortiert die Kampagne die
// Gruppen (Nachricht 0x14 mit 0 ruft slots_swap_best_count6_all_4b0850, also swap_best).

// Was die Regeln lesen. limits sind Level +0x90 und +0x94 (Leveltabelle 0x596478).
struct TeamContext {
    const units::LoadoutContext& loadout;
    const game_data::InterfaceTable& it;               // missions/<level>/interface.txt
    const units::PlatoonUpgrades& upgrades;            // [UPGRADES] des Zugs
    int max_units = 0;                                 // Plätze 36..53
    int max_leaders = 0;                               // Plätze 54..56
    const units::EquipmentRules* equipment = nullptr;  // of the mods
};

inline constexpr int kStrikeLeaderFirstSlot = kStrikeTeamFirstSlot + kStrikeRankSlots;  // 54 (0x36)
inline constexpr int kStrikeLeaderSlots = kStrikeTeamSlots - kStrikeRankSlots;          // 3

// best_slot_range_4b06f0: Platz des schlechtesten Soldaten in first..first+count-1, -1 ohne.
int worst_slot(const units::PlatoonSoldiers& soldiers, int first, int count);

// Nächster Spezialistentyp für den Soldaten wie find_entry_side_up_accepted_4b0df0 (step 1, ab specialist + 1) bzw.
// find_entry_side_down_accepted_4b0ec0 (step -1, ab specialist - 1, nie unter 0): Typen mit (Flags & 0x11) == 0x11 und
// (Flags & 0x28) == 0 (find_active_entry_up_4b0cf0), Geschlecht wie das Gesicht (Flag 2), nicht [excluded]. kNoType
// ohne Treffer oder wenn der Soldat kein Spezialist ist.
units::TypeId next_specialist(const units::Soldier& s, int step, const TeamContext& ctx);
// entry_apply_side_up_521920 / _down_521970: den nächsten Typ zuweisen (unit_slot_assign_4aeec0). false ohne Treffer
// oder ohne Spezialist.
bool step_specialist(units::Soldier& s, int step, const TeamContext& ctx);

// Ablegen eines gezogenen Soldaten (Nachricht 0x826 an 0x2b bei Ziel 36..56, an 0x2c bei Ziel 0..35; welcher
// Bildschirm sie bekommt, ist aus den Bedingungen beider Handler erschlossen):
//   Ziel im Strike Team: vom Führerplatz auf einen anderen verliert der Gezogene den Spezialisten (ein Soldat am Ziel
//     übernimmt ihn; ein leeres Ziel nur unter max_units). Auf einen Führerplatz bekommt er den Spezialisten des
//     dortigen Soldaten (der ihn verliert) bzw. bei leerem Platz den ersten möglichen (nur unter max_leaders). Aus der
//     Reserve auf einen leeren Platz nur unter max_units.
//   Ziel in der Reserve: vom Führerplatz verliert der Gezogene den Spezialisten.
// Dann tauschen die beiden Plätze. false, wenn nichts geschah (leerer Ausgangsplatz, gleiche Plätze, Grenze).
bool move_soldier(units::PlatoonSoldiers& soldiers, int from, int to, const TeamContext& ctx);

// Automatische Auswahl (autoselect_squad_521ae0):
//   1. Plätze 36..53 auf max_units bringen: den schlechtesten in die Reserve, bzw. den besten der Reserve herein.
//   2. [tech]: überzählige Gegenstände ablegen (Kampfgeschirr 203: dazu die Vorgabewaffen).
//   3. [mandatory] Spezialisten (Flag 0x10): auf freie Führerplätze den besten der Reserve, sonst einen Führer
//   umschulen.
//   4. [mandatory] Technik (Flag 0x20): in freie Technikplätze, sonst beim besten Soldaten.
//   5. [mandatory] Waffen (Flag 8): beim ersten Soldaten, der sie tragen kann; sonst einem Anzugträger den Anzug
//   nehmen.
//   6. swap_best.
// Flag 2 dient dabei als Merker "schon versorgt" und wird danach bei allen gelöscht (array164_clear_flag2_521ab0).
// ORIGINAL: Im ersten Durchgang von Schritt 5 bekommt nur ein Soldat mit dem Kampfgeschirr im zweiten Waffenplatz die
// Waffe (slot_try_assign_row_4b00e0 prüft Platz 1), praktisch also keiner; erst der zweite Durchgang vergibt sie.
// ABWEICHUNG: Wo das Original abbricht (bt_fatal "[AUTOSELECT]") oder endlos läuft (Pflicht nicht erfüllbar), endet der
// Schritt mit der Diagnose kCampaignDiagAutoSelect; ohne Reservisten wird kein leerer Platz -1 getauscht.
inline constexpr std::string_view kCampaignDiagAutoSelect = "campaign.autoselect";
void auto_select(units::PlatoonSoldiers& soldiers, const TeamContext& ctx, Diagnostics* diag = nullptr);

// Für Einsätze, die ohne Platoon Setup beginnen. Das Original ergänzt beim Einsatzstart nichts: entry_limits_ok_529300
// sperrt nur LaunchTeam (einziger Aufrufer entry_28_message_528870), autoselect_squad_521ae0 hängt nur am Knopf
// AutoSelect (entry_2b_message_520b60). Fehlt dem Zug nichts aus [mandatory], bleibt er unverändert (false). Sonst
// (ABWEICHUNG 13.23) die Schritte 3 bis 5 von auto_select ohne [tech]-Kürzung und Umsortieren; aufgefüllt (Schritt 1)
// wird nur, wenn die Pflicht sonst nicht auf die Soldaten im Team passt.
bool complete_mandatory(units::PlatoonSoldiers& soldiers, const TeamContext& ctx, Diagnostics* diag = nullptr);

}  // namespace restta::game

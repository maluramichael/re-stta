// Kampagne: Zug nach einem gewonnenen Einsatz fortschreiben wie die Nachbesprechung des Originals
// (docs/engine/ki-missionen.md 3.6 "Debriefing", dateien-formate.md 3.5 "Missionsende", objekte-einheiten.md 3.5).
//
// Reine Logik auf game_data::PlatoonFile und game::units::Soldier, ohne Front End und ohne mission/ (Modulkarte: game
// liegt unter mission). Den Stand des Einsatzes bekommt sie als CampaignResult; die Umwandlung aus
// mission::MissionResult und den nächsten Level aus der Leveltabelle macht der Aufrufer (ui/frontend/campaign.cpp).
//
// Ablauf im Original (Nvidia-Stand, Basis 0x400000; Befehle gelesen am Maschinencode):
//   Einsatz, Ende mit Ergebnis 1 (fn_4edb00, Destroy L_4eec0e): Werteblöcke der Strike-Team-Einheiten
//     (unit_copy_all_blocks_4f26b0 -> unit_copy_block_158_4f2640: Einheit +0x158, 0x20 Byte, nach 0x5b7bdc +
//     (Platz - 36) * 0x20), dann Zug nach 0x5bb1a8 schreiben (fn_4afa00). Gefallene Soldaten tragen seit ihrem Tod
//     Flag 2 (0x4ef46b, 0x4ef482: Nachricht über den Tod einer Einheit, Soldat zur Kennung über 0x4b03a0).
//   Die Wurzel legt das Front End mit Modus 1 an, b zeigt auf 0x5b7bd8 (Ergebnis, dann die 21 Werteblöcke, zusammen
//     0x2a4 Byte); die Nachbesprechung 0x2a kopiert sie nach +0x30 (rep movsd mit 0xa9 Wörtern, 0x51e598).
//   Nachbesprechung Create (0x51e7b9): debriefing_score_platoon_51f9b0:
//     1. platoon_clone_4b14f0: neuer Zug +0x304 als Kopie (je belegtem Platz unit_new_4aef70, also ein rand(), dann
//        0xbc Byte kopiert).
//     2. slots164_free_unrevalidated_4b1600 auf die Kopie: slots88_revalidate_4b1560 je Platz (Flags löschen,
//        Aufrüstungen eintragen); tot ohne Flag 8 -> Platz frei.
//     3. slots_add_score_promote_51fad0 (je Strike-Team-Platz der Kopie, Einzelheiten bei apply_mission unten).
//     4. score_rating_4b18f0(alter Zug, Kopie, Block): Punkte, Kopie +0x15c += Tötungen.
//     5. ohne Wiederholung (0x5cee08 == 0): UP (+0x158) += Punkte, Logzeile 0x58b260; sonst Logzeile 0x58b21c.
//     6. Nachschub: slots164_add_random_entries_4b0350(Kopie, 6), außer bei c1m2 (0x56d458) und c3m7 (0x58b214).
//   Nachbesprechung Destroy (0x51e7fd): replace_field18_by_field304_51fce0: slots_swap_best_count6_all_4b0850,
//     copy_next_name_d8_4b1700, slots164_free_unrevalidated_4b1600, fn_4afa00 nach 0x5bb1a8 ("platoons/inplay.plt"),
//     die Kopie wird der Zug des Front Ends.
//
// Befund gegen ki-missionen.md 3.6: Nachschub gibt es nicht "bei c1m2, c1m7, c2m7, c3m7", sondern nach jedem Level
// außer c1m2 und c3m7 (Vergleiche bei 0x51fa36 bis 0x51fa94). Die Zahl 3 statt 6 ist unerreichbar, weil der Name
// zugleich c1m7 und c2m7 sein müsste (ORIGINAL, Test in tests/game/test_campaign.cpp).
// Befund zu "Verwundete": weder 0x51f9b0 noch 0x51fad0 noch 0x51fce0 lesen Gesundheit oder Wunden; der Spielstand
// hat dafür kein Feld. Wunden aus dem Einsatz wirken nach dem Einsatz nicht weiter.
#pragma once

#include "core/random.h"
#include "core/result.h"
#include "game/units/attr_table.h"
#include "game/units/career.h"
#include "game/units/loadout.h"
#include "game/units/promote_table.h"
#include "game/units/soldier.h"
#include "game_data/platoon_file.h"
#include "game_data/unit_type_lookup.h"

#include <array>
#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <string_view>

namespace restta::game {

inline constexpr int kStrikeTeamFirstSlot = 36;  // 0x24: Plätze 36..56 (+0x1f4 = +0x164 + 36 * 4)
inline constexpr int kStrikeTeamSlots = 21;      // 0x15
inline constexpr int kStrikeRankSlots = 18;      // 0x12: Plätze 36..53 ohne Truppführer (count_slots_4b0590)
inline constexpr int kReserveSlotCount = 36;     // Plätze 0..35 (0x4b0190, 0x4b0210)
inline constexpr int kRecruitReserveLimit = 24;  // 0x18: Nachschub endet, wenn mehr Plätze belegt sind (0x4b036b)
inline constexpr int kRecruitsPerMission = 6;    // push 6 bei 0x51faa7
inline constexpr int kMissionExperience = 100;   // 0x64: Erfahrung je Einsatz (0x51fb20)
inline constexpr float kBonusFactor = 1.2f;      // 0x55c398

// Werteblock eines Strike-Team-Platzes, 0x20 Byte (Einheit +0x158..+0x177, kopiert von 0x4f2640). Bedeutung aus den
// Beschriftungen der Nachbesprechung (0x51f080: Locale-Zeile neben dem Feld).
struct SlotStats {
    int32_t unknown_00 = 0;
    int32_t unknown_04 = 0;
    int32_t bugholes = 0;    // +0x08, Locale 0x1e2 (Wanzenlöcher zerstört); zählt doppelt in den Punkten
    int32_t captured = 0;    // +0x0c, Locale 0x1e3 (Bugs gefangen)
    int32_t kills = 0;       // +0x10, Locale 0x1e1 (Bugs getötet); zu Soldat +0x78
    int32_t experience = 0;  // +0x14, Locale 0x1e5 (Erfahrung); 0x51fad0 zählt 100 dazu, dann zu Soldat +0x7c
    int32_t unknown_18 = 0;
    int32_t unknown_1c = 0;
};
using StrikeStats = std::array<SlotStats, kStrikeTeamSlots>;

// Stand des Einsatzes für die Kampagne (Original: Block 0x5b7bd8 und Flag 2 an den gefallenen Soldaten).
struct CampaignResult {
    std::string level;                          // gespielter Level (Zug +0xd8 vor dem Fortschreiben)
    bool won = false;                           // Ergebnis 1; nur dann legt die Wurzel Modus 1 an
    int retries = 0;                            // 0x5cee08: Neustarts; ungleich 0 gibt keine Punkte
    std::array<bool, kStrikeTeamSlots> dead{};  // Soldat auf Platz 36 + i gefallen (Flag 2, 0x4ef46b)
    // Fallen, but fetched by the medevac boat (flag 8 and +0xb4 = 2, 0x4a98f0): stays in the platoon.
    std::array<bool, kStrikeTeamSlots> evacuated{};
    uint32_t platoon_medals = 0;  // awards 5 and 6 set by the mission script (mission::MissionStatus)
    StrikeStats stats{};          // Werteblöcke je Platz 36 + i
};

// Punkte nach Tötungen (Tabelle 0x56d3c0, 8 Paare int32: Höchstzahl, Punkte; score_rating_4b18f0 nimmt das erste
// Paar mit Tötungen <= Höchstzahl, über der letzten Höchstzahl 0 Punkte). Datentest gegen die Exe in
// tests/game/test_campaign.cpp. ABWEICHUNG vom Ort (architektur.md 15 sähe eine eigene <thema>_table.cpp vor): die acht
// Paare stehen in debriefing.cpp, weil das Paket nur diese Dateien hat.
struct KillBonus {
    int32_t max_kills = 0;
    int32_t points = 0;
};
inline constexpr uint32_t kKillBonusTableVa = 0x56d3c0;
inline constexpr int kKillBonusCount = 8;
std::span<const KillBonus> kill_bonus_table();
int kill_bonus(int32_t kills);

// Namen der Rekruten (random_name_4b0280): Vor- und Nachname aus zwei Tabellen der Exe, männlich 0x592098 und
// 0x5921d4 (je 79 Zeiger, rand() % 0x4f), weiblich 0x592310 und 0x5923cc (je 47, rand() % 0x2f), verbunden mit " "
// (0x56dcb4). Die Namen sind Spieltext und stehen nicht im Repo (Entscheidung 13.10): der Aufrufer liefert sie (Front
// End: game::units::NameFile::recruit aus restta-names.txt); ohne Text bleibt der Name des neuen Soldaten "Name"
// (0x56afd4, unit_new_4aef70) mit der Diagnose kCampaignDiagNoName.
inline constexpr uint32_t kRecruitFirstMaleVa = 0x592098;
inline constexpr uint32_t kRecruitLastMaleVa = 0x5921d4;
inline constexpr uint32_t kRecruitFirstFemaleVa = 0x592310;
inline constexpr uint32_t kRecruitLastFemaleVa = 0x5923cc;
inline constexpr int kRecruitMaleNames = 0x4f;
inline constexpr int kRecruitFemaleNames = 0x2f;
using RecruitNameSource = std::function<std::optional<std::string>(bool female, int first, int last)>;

inline constexpr std::string_view kCampaignDiagNoName = "campaign.no_name";       // Rekrut ohne Namen aus der Quelle
inline constexpr std::string_view kCampaignDiagNoStart = "campaign.no_starters";  // 0x4b18f0 teilt durch 0

// Tabellen, die das Fortschreiben braucht (wie das Front End sie für neue Züge lädt, ui/frontend/frontend_screen.cpp).
struct Research;  // game/research.h

struct CampaignTables {
    const units::AttrTable& attr;
    const units::PromoteTable& promote;
    const units::LoadoutCatalog& catalog;
    const game_data::UnitTypeLookup& types;
    RecruitNameSource names;
    const Research* research = nullptr;          // of the mods (game/research.h); nullptr: the upgrades of the original
    const units::CareerRules* career = nullptr;  // tables of mods (mods/mod_career.h)
    const units::EquipmentRules* equipment = nullptr;  // of the mods (tables/equipment.ini)
};

// Was ein Fortschreiben außer dem Zug liest und verändert: Tabellen, Zufall (ein rand() je Zug wie das Original) und
// Diagnosen (optional).
struct CampaignRun {
    CampaignTables tables;
    MsvcRand& rng;
    Diagnostics* diag = nullptr;
};

// Bausteine (je eine Funktion des Originals)

// Merker [UPGRADES] und UP des Zugs als PlatoonUpgrades (Zug +0x248, +0x158).
units::PlatoonUpgrades platoon_upgrades(const game_data::PlatoonFile& p, const game_data::UnitTypeLookup& types,
                                        const Research* research = nullptr);  // of the mods: fills locked

// Flag 2 an den gefallenen Soldaten (0x4ef46b), Plätze 36 + i mit r.dead[i]; mit r.evacuated[i] dazu Flag 8 und
// Auszeichnung 7 von 0 auf 2 (fieldb4_default2_4b16b0).
void mark_dead(units::PlatoonSoldiers& soldiers, const CampaignResult& r);

// Awards in mask (bits 5 and 6) from 0 to 2 for the soldier 0x4affd0 picks from all 57 slots, as the mission
// scripts do (0x4b1650, 0x4b1680).
void grant_platoon_medals(units::PlatoonSoldiers& soldiers, uint32_t mask);

// Belegte Plätze 36..53 (count_slots_4b0590; ohne die Truppführer 54..56).
int count_strike_rank_slots(const units::PlatoonSoldiers& soldiers);

// 0x4b0190: erster freier Platz 0..35, sonst -1.
int first_free_reserve(const units::PlatoonSoldiers& soldiers);

// slots164_free_unrevalidated_4b1600: je Platz slots88_revalidate_4b1560 (units::revalidate_equipment); liefert sie
// false (tot ohne Flag 8), wird der Platz frei. Rückgabe: Zahl der freigegebenen Plätze.
int free_unrevalidated(units::PlatoonSoldiers& soldiers, const units::PlatoonUpgrades& upgrades,
                       const units::LoadoutContext& ctx);

// score_rating_4b18f0: trunc(belegt nachher / belegt vorher * 10) über die Plätze 36..53 (float, abgeschnitten wie
// ftol 0x54dd50) + kill_bonus(Summe der Tötungen) + 2 * Summe der zerstörten Wanzenlöcher; beide Summen nur über die
// in after belegten Plätze 36..56. kills: diese Summe (Original: Kopie +0x15c += Summe, nicht im Spielstand).
// ABWEICHUNG: Ohne Soldaten vorher teilt das Original durch 0 (ftol liefert 0x80000000); hier zählt der Anteil 0.
struct ScoreRating {
    int points = 0;
    int kills = 0;
};
ScoreRating score_rating(const units::PlatoonSoldiers& before, const units::PlatoonSoldiers& after,
                         const StrikeStats& stats, Diagnostics* diag = nullptr);

// Was apply_mission außer dem Zug liest: gespielter Level, Aufrüstungen des Zugs, Tabellen.
struct MissionAward {
    std::string_view level;
    const units::PlatoonUpgrades& upgrades;
    CampaignTables tables;
};

// slots_add_score_promote_51fad0 je belegtem Platz 36 + i ohne Flag 2 (stats[i] ändert sich wie im Original):
//   1. stats.experience += 100; Erfahrung += stats.experience.
//   2. HP (+0x68) += 2 * (Stufe neu - Stufe alt), Stufen aus level_for_experience.
//   3. Ist der Rang der neuen Stufe höher als der Rang (table_field_c_gt_field54_4ae600): vom Zielrang abwärts bis über
//      den jetzigen Rang den ersten Rang, dessen Höchstzahl (rank_limit, 0x56cfd8) im ganzen Zug (57 Plätze,
//      0x4ae620) noch nicht erreicht ist; dann apply_ranks (0x4ae720) und Anzug ablegen
//      (unit_reset_field4c_notify_4b1390: +0x4c = -1, assign_type mit dem wirksamen Typ und den Aufrüstungen des Zugs).
//   4. Tötungen (+0x78) += stats.kills, Einsätze (+0x80) += 1.
//   5. Level c1m3 (0x58b2d8), c2m2 (0x58b2d0), c3m3 (0x58b2c8): Auszeichnung 0, 1, 2 (+0x98, +0x9c, +0xa0) = 1.
//   6. Tötungen > 20 und Auszeichnung 3 frei: STR * 1.2, Auszeichnung 3 = 1. Einsätze > 10 und Auszeichnung 4 frei:
//      ACC, HP, RANGE * 1.2, Auszeichnung 4 = 1. Auszeichnungen 5 bis 7 mit Wert 2 werden 1, bei 6 zusätzlich HP * 1.2.
// Rechnung in float wie das Original unter D3D7 (x87 mit 24 Bit).
void apply_mission(units::PlatoonSoldiers& soldiers, StrikeStats& stats, const MissionAward& award);

// Nachschub nach dem Level (0x51fa36): 0 bei c1m2 und c3m7, sonst 6.
// ORIGINAL: Der Zweig mit 3 (c1m7 und c2m7) ist unerreichbar.
int recruits_after(std::string_view level);

// 0x51fd40: Aufrüstungen nach dem Level erlaubt (+0x300 der Nachbesprechung)? Nicht nach c3m7 (0x58b214) und c1m2
// (0x56d458) und nicht nach Neustarts (0x5cee08 != 0).
bool upgrades_allowed(std::string_view level, int retries);

// slots164_add_random_entries_4b0350(Zug, n): n Mal, solange höchstens 24 der Plätze 0..35 belegt sind: erster freier
// Platz 0..35 (0x4b0190), Rekrut wie random_name_entry_add_4b0320 (units::roll_recruit, zwei rand() für den Namen,
// units::make_soldier mit Typ 122 + weiblich, Rang 0), dann slots88_revalidate_4b1560 mit den Aufrüstungen. Ohne
// freien Platz zählt der Durchgang trotzdem. Rückgabe: Zahl der neuen Soldaten.
int add_recruits(units::PlatoonSoldiers& soldiers, int n, const units::PlatoonUpgrades& upgrades,
                 const CampaignRun& run);

// slots_less_4b0660: der schlechtere von a und b. Tot (Flag 2) ist schlechter (a zuerst geprüft), dann Flag 4, dann
// kleinerer Rang, kleinere Erfahrung, weniger Tötungen, weniger HP; bei Gleichstand a.
const units::Soldier& lesser_soldier(const units::Soldier& a, const units::Soldier& b);
// slots_find_best_4b0760: Platz des besten Soldaten in first..first+count-1 (bei Gleichstand der erste), -1 ohne.
int best_slot(const units::PlatoonSoldiers& soldiers, int first, int count);
// slots_swap_best_count6_all_4b0850: in den Gruppen 0, 6, ..., 30 und 42, 48 den besten Soldaten an den Anfang.
// ORIGINAL: Die Gruppe 36 (erste Reihe des Strike Teams) ruft 0x4b0830 mit Schalter 0 auf und bleibt unverändert.
void swap_best(units::PlatoonSoldiers& soldiers);

// Ablauf

// Ergebnis von debriefing_score_platoon_51f9b0.
struct Debriefing {
    game_data::PlatoonFile before;  // Zug am Ende des Einsatzes (Flag 2 an den Gefallenen), Block +0x18
    game_data::PlatoonFile after;   // neuer Zug (+0x304) vor dem Abschluss
    StrikeStats stats{};            // Werteblöcke nach 0x51fad0 (Erfahrung mit den 100 je Einsatz)
    int score = 0;                  // 0x4b18f0
    int kills_total = 0;            // Summe der Tötungen (Kopie +0x15c)
    bool points_awarded = false;    // ohne Wiederholung
    int recruits = 0;               // neue Soldaten aus 0x4b0350
    int fallen = 0;                 // freigegebene Plätze (Gefallene ohne Flag 8)
};

// Nachbesprechung beginnen wie debriefing_score_platoon_51f9b0. platoon: Zug vor dem Einsatz (inplay.plt), result:
// Stand des Einsatzes. run.rng zieht wie das Original ein rand() je belegtem Platz (Kopie über unit_new_4aef70) und die
// Zahlen der Rekruten. Logzeilen 0x58b260 bzw. 0x58b21c.
Debriefing begin_debriefing(const game_data::PlatoonFile& platoon, const CampaignResult& result,
                            const CampaignRun& run);

// A soldier the debriefing promoted: platoon slot and rank before and after (0..8, higher with a mod).
struct Promotion {
    int slot = 0;
    int old_rank = 0;
    int new_rank = 0;
};
std::vector<Promotion> promotions(const Debriefing& d, const units::CareerRules* career = nullptr);
// The rank a saved soldier has, the ranks of mods included.
int career_rank(const game_data::SavedUnit& u, const units::CareerRules* career);

// Nachbesprechung abschließen wie replace_field18_by_field304_51fce0 ohne das Schreiben: swap_best,
// copy_next_name_d8_4b1700 (next_level; leer: Level bleibt, ABWEICHUNG hinter ENDGAME wie mission::next_level),
// free_unrevalidated. Den Zug schreibt der Aufrufer (fn_4afa00 nach "platoons/inplay.plt").
game_data::PlatoonFile finish_debriefing(const game_data::PlatoonFile& after, std::string_view next_level,
                                         const CampaignTables& t, Diagnostics* diag = nullptr);

// Beides hintereinander wie das Front End zwischen Modus 1 und dem Ende der Nachbesprechung. Ohne Sieg bleibt der Zug
// unverändert (Original: Ergebnis 0, 2, 3 führen ins Hauptmenü, der Einsatz schreibt den Zug nicht, inplay.plt bleibt
// der Stand von LaunchTeam; Tabelle 3.7, Destroy von fn_4edb00 nur bei Ergebnis 1).
game_data::PlatoonFile advance_campaign(const game_data::PlatoonFile& platoon, const CampaignResult& result,
                                        std::string_view next_level, const CampaignRun& run);

}  // namespace restta::game

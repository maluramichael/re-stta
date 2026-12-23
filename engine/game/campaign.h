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
#include "game/units/loadout.h"
#include "game/units/promote_table.h"
#include "game/units/soldier.h"
#include "game_data/mission_interface.h"
#include "game_data/platoon_file.h"
#include "game_data/unit_type_lookup.h"

#include <array>
#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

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
    StrikeStats stats{};  // Werteblöcke je Platz 36 + i
};

// Punkte nach Tötungen (Tabelle 0x56d3c0, 8 Paare int32: Höchstzahl, Punkte; score_rating_4b18f0 nimmt das erste
// Paar mit Tötungen <= Höchstzahl, über der letzten Höchstzahl 0 Punkte). Datentest gegen die Exe in
// tests/game/test_campaign.cpp. ABWEICHUNG vom Ort (architektur.md 15 sähe eine eigene <thema>_table.cpp vor): die acht
// Paare stehen in campaign.cpp, weil das Paket nur diese Dateien hat.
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
struct CampaignTables {
    const units::AttrTable& attr;
    const units::PromoteTable& promote;
    const units::LoadoutCatalog& catalog;
    const game_data::UnitTypeLookup& types;
    RecruitNameSource names;
};

// ---------------------------------------------------------------- Bausteine (je eine Funktion des Originals)

// Merker [UPGRADES] und UP des Zugs als PlatoonUpgrades (Zug +0x248, +0x158).
units::PlatoonUpgrades platoon_upgrades(const game_data::PlatoonFile& p, const game_data::UnitTypeLookup& types);

// Flag 2 an den gefallenen Soldaten (0x4ef46b), Plätze 36 + i mit r.dead[i]; mit r.evacuated[i] dazu Flag 8 und
// Auszeichnung 7 von 0 auf 2 (fieldb4_default2_4b16b0).
void mark_dead(units::PlatoonSoldiers& soldiers, const CampaignResult& r);

// Belegte Plätze 36..53 (count_slots_4b0590; ohne die Truppführer 54..56).
int count_strike_rank_slots(const units::PlatoonSoldiers& soldiers);

// slots164_free_unrevalidated_4b1600: je Platz slots88_revalidate_4b1560 (units::revalidate_equipment); liefert sie
// false (tot ohne Flag 8), wird der Platz frei. Rückgabe: Zahl der freigegebenen Plätze.
int free_unrevalidated(units::PlatoonSoldiers& soldiers, const units::PlatoonUpgrades& upgrades,
                       const units::LoadoutContext& ctx);

// score_rating_4b18f0: trunc(belegt nachher / belegt vorher * 10) über die Plätze 36..53 (float, abgeschnitten wie
// ftol 0x54dd50) + kill_bonus(Summe der Tötungen) + 2 * Summe der zerstörten Wanzenlöcher; beide Summen nur über die
// in after belegten Plätze 36..56. kills_total: diese Summe (Original: Kopie +0x15c += Summe, nicht im Spielstand).
// ABWEICHUNG: Ohne Soldaten vorher teilt das Original durch 0 (ftol liefert 0x80000000); hier zählt der Anteil 0.
int score_rating(const units::PlatoonSoldiers& before, const units::PlatoonSoldiers& after, const StrikeStats& stats,
                 int* kills_total = nullptr, Diagnostics* diag = nullptr);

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
void apply_mission(units::PlatoonSoldiers& soldiers, StrikeStats& stats, std::string_view level,
                   const units::PlatoonUpgrades& upgrades, const CampaignTables& t);

// Nachschub nach dem Level (0x51fa36): 0 bei c1m2 und c3m7, sonst 6.
// ORIGINAL: Der Zweig mit 3 (c1m7 und c2m7) ist unerreichbar.
int recruits_after(std::string_view level);

// slots164_add_random_entries_4b0350(Zug, n): n Mal, solange höchstens 24 der Plätze 0..35 belegt sind: erster freier
// Platz 0..35 (0x4b0190), Rekrut wie random_name_entry_add_4b0320 (units::roll_recruit, zwei rand() für den Namen,
// units::make_soldier mit Typ 122 + weiblich, Rang 0), dann slots88_revalidate_4b1560 mit den Aufrüstungen. Ohne
// freien Platz zählt der Durchgang trotzdem. Rückgabe: Zahl der neuen Soldaten.
int add_recruits(units::PlatoonSoldiers& soldiers, int n, const units::PlatoonUpgrades& upgrades,
                 const CampaignTables& t, MsvcRand& rng, Diagnostics* diag = nullptr);

// slots_less_4b0660: der schlechtere von a und b. Tot (Flag 2) ist schlechter (a zuerst geprüft), dann Flag 4, dann
// kleinerer Rang, kleinere Erfahrung, weniger Tötungen, weniger HP; bei Gleichstand a.
const units::Soldier& lesser_soldier(const units::Soldier& a, const units::Soldier& b);
// slots_find_best_4b0760: Platz des besten Soldaten in first..first+count-1 (bei Gleichstand der erste), -1 ohne.
int best_slot(const units::PlatoonSoldiers& soldiers, int first, int count);
// slots_swap_best_count6_all_4b0850: in den Gruppen 0, 6, ..., 30 und 42, 48 den besten Soldaten an den Anfang.
// ORIGINAL: Die Gruppe 36 (erste Reihe des Strike Teams) ruft 0x4b0830 mit Schalter 0 auf und bleibt unverändert.
void swap_best(units::PlatoonSoldiers& soldiers);

// ---------------------------------------------------------------- Ablauf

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
// Stand des Einsatzes. rng zieht wie das Original ein rand() je belegtem Platz (Kopie über unit_new_4aef70) und die
// Zahlen der Rekruten. Logzeilen 0x58b260 bzw. 0x58b21c.
Debriefing begin_debriefing(const game_data::PlatoonFile& platoon, const CampaignResult& result,
                            const CampaignTables& t, MsvcRand& rng, Diagnostics* diag = nullptr);

// Nachbesprechung abschließen wie replace_field18_by_field304_51fce0 ohne das Schreiben: swap_best,
// copy_next_name_d8_4b1700 (next_level; leer: Level bleibt, ABWEICHUNG hinter ENDGAME wie mission::next_level),
// free_unrevalidated. Den Zug schreibt der Aufrufer (fn_4afa00 nach "platoons/inplay.plt").
game_data::PlatoonFile finish_debriefing(const game_data::PlatoonFile& after, std::string_view next_level,
                                         const CampaignTables& t, Diagnostics* diag = nullptr);

// Beides hintereinander wie das Front End zwischen Modus 1 und dem Ende der Nachbesprechung. Ohne Sieg bleibt der Zug
// unverändert (Original: Ergebnis 0, 2, 3 führen ins Hauptmenü, der Einsatz schreibt den Zug nicht, inplay.plt bleibt
// der Stand von LaunchTeam; Tabelle 3.7, Destroy von fn_4edb00 nur bei Ergebnis 1).
game_data::PlatoonFile advance_campaign(const game_data::PlatoonFile& platoon, const CampaignResult& result,
                                        std::string_view next_level, const CampaignTables& t, MsvcRand& rng,
                                        Diagnostics* diag = nullptr);

// ---------------------------------------------------------------- Zählung der Nachbesprechung (seit Welle 8)
// Ablauf der Seite 2 (entry_2a_message_51e550 Art 8 ab 0x51e8b4, obj_mode_update_51f6e0,
// find_next_differing_slot_51f840, advance_item_slot_51f8c0, obj_mode_init_51fd40; gezeichnet von
// unit_stats_screen_draw_51f080). Felder der Seite:
//   +0x2d8 Zustand: 0 Warten, 1 Soldaten, 2 Aufrüstungen (ExitDebrief sichtbar)
//   +0x2dc Schritt je Soldat: 0 Zählen, 1 neue Medaille, 2 Pause
//   +0x2e0 Helligkeit der neuen Medaille (0..1), +0x2e4 Deckkraft des Bilds der Gefallenen (0..1)
//   +0x2e8 Zeit im Zustand 0, +0x2ec Zeit im Schritt, +0x2f0 Länge der Pause
//   +0x2f4 gezeigter Platz 0..20 (-1 keiner), +0x2f8 gezeigte Medaille 0..7 (-1 keine)
//   +0x2fc angezeigte UP (float), +0x300 Aufrüstungen erlaubt
// Art 8 zählt +0x2e8 und +0x2ec in jedem Takt um die Taktzeit hoch und wertet dann den Zustand aus:
//   0: +0x2e8 > 2.0 -> Zustand 1 und der erste Soldat (0x51f8c0); ohne Soldaten Zustand 2 (0x51fd40).
//   1: Schritt 0: bei Gefallenen +0x2e4 += Takt (höchstens 1); +0x2ec > 1.5 -> Pause 0.5, Schritt 2.
//      Schritt 1: +0x2e0 += Takt (höchstens 1); +0x2ec > 0.5 -> +0x2e0 = 1, Pause 3.0, Schritt 2.
//      Schritt 2: +0x2ec > Pause -> nächste Medaille, die im neuen Zug anders ist als im alten (Ton 0x3d, Schritt 1),
//      sonst der nächste Soldat (Schritt 0, Ton 0x3e/0x3f/0x40 bei Gefallenen), sonst Zustand 2.
//   2: +0x2fc läuft mit 50 je Sekunde auf die UP des neuen Zugs zu (Kauf und Rückgabe von Aufrüstungen).
// Escape und Leertaste (Tasten 1 und 0x39 über table_284_not_280_5334a0) springen außer im Zustand 2 über alle
// übrigen Soldaten in den Zustand 2 (ORIGINAL: der einzige Tastenweg des Front Ends, Test in test_campaign.cpp).
// Gefallene: advance_item_slot_51f8c0 gibt den gezeigten Soldaten zusätzlich im alten Zug frei (Nachricht 0x14 an die
// Kampagne); hier bleibt der alte Zug für die Anzeige unverändert, er wird danach ohnehin verworfen (0x51fce0).
inline constexpr float kTallyStartWait = 2.0f;         // 0x55c358
inline constexpr float kTallyCountSeconds = 1.5f;      // 0x55c354
inline constexpr float kTallyCountScale = 0.6666667f;  // 0x55c738 (0x3f2aaaab)
inline constexpr float kTallyMedalFade = 0.5f;         // 0x55c308
inline constexpr float kTallyPauseAfterCount = 0.5f;   // 0x3f000000 nach +0x2f0 (0x51f6e0)
inline constexpr float kTallyPauseAfterMedal = 3.0f;   // 0x40400000 nach +0x2f0 (0x51f6e0)
inline constexpr float kTallyPointsPerSecond = 50.0f;  // 0x55c52c
inline constexpr int kTallyMedals = 8;                 // Felder +0x98..+0xb4 (find_next_differing_slot_51f840: i < 8)
inline constexpr int kEffectMedal = 0x3d;              // neue Medaille (0x51f840)
inline constexpr int kEffectFallen = 0x3e;             // Gefallener (0x51f8c0)
inline constexpr int kEffectFallenFlag10 = 0x3f;       // Gefallener mit Flag 0x10
inline constexpr int kEffectFallenFlag8 = 0x40;        // Gefallener mit Flag 8
inline constexpr uint32_t kMedalGrey = 0xff323232;     // Medaille nicht verliehen (0x51f080)
inline constexpr uint32_t kMedalWhite = 0xffffffff;    // Medaille verliehen

// 0x51fd40: Aufrüstungen nach dem Level erlaubt (+0x300)? Nicht nach c3m7 (0x58b214) und c1m2 (0x56d458) und nicht
// nach Neustarts (0x5cee08 != 0).
bool upgrades_allowed(std::string_view level, int retries);

class DebriefTally {
public:
    enum State : int { kWaiting = 0, kSoldiers = 1, kUpgrades = 2 };
    enum Step : int { kCounting = 0, kMedal = 1, kPause = 2 };

    // Zustand nach Create (0x51e7b9): Zustand 0, Platz -1, angezeigte UP = UP des neuen Zugs (Ende von 0x51f9b0).
    void start(const Debriefing& d, std::string_view level, int retries);
    // Ein Takt der Seite (Art 8). effects bekommt die Töne des Takts (Index der Effekttabelle), wenn gesetzt.
    void tick(float seconds, std::vector<int>* effects = nullptr);
    // Escape oder Leertaste (0x51ea72): außer im Zustand 2 alle übrigen Soldaten, dann Zustand 2.
    void skip(std::vector<int>* effects = nullptr);
    // UP des neuen Zugs, auf die +0x2fc im Zustand 2 zuläuft (nach Kauf oder Rückgabe einer Aufrüstung).
    void set_points_target(int up) { points_target_ = up; }

    bool started() const { return started_; }
    int state() const { return state_; }
    int step() const { return step_; }
    int slot() const { return slot_; }    // +0x2f4, 0..20 bzw. -1
    int medal() const { return medal_; }  // +0x2f8
    float points_shown() const { return points_; }
    bool upgrades() const { return upgrades_; }  // +0x300
    float step_time() const { return step_time_; }

    // Werte des gezeigten Soldaten (0x51f080): Gefallene 0, im Schritt 0 +0x2ec * 2/3, sonst 1.
    float factor() const;
    // Wert mal Faktor, abgeschnitten wie ftol (ftol_mul_int).
    int counted(int value) const;
    // Gefallen (Flag 2 im alten Zug) auf Platz 0..20.
    bool fallen(int slot) const;
    // Bild der Gefallenen im Rahmen DBOverlays (Kennung 1 bis 3 nach Flag 8, 0x10, sonst; 0x51f080 über 0x58b054 bis
    // 0x58b06c), 0 ohne. Helligkeit fallen_alpha() * 255.
    int fallen_overlay() const;
    float fallen_alpha() const { return fallen_alpha_; }
    // Farbe der Medaille i des gezeigten Soldaten (0x51f080): grau ohne, weiß mit alter oder schon gezeigter neuer,
    // die gerade gezeigte neue in Grau min(+0x2e0 * 255 + 50, 255).
    uint32_t medal_colour(int i) const;
    // Name der Medaille i wird gezeigt (Locale 0x1c6 + i in Rot über Bild 18 von MissionResults).
    bool medal_announced(int i) const;

private:
    struct Entry {
        bool present = false;                        // Soldat im alten Zug (Block +0x18)
        bool survived = false;                       // Soldat im neuen Zug (+0x304)
        uint32_t flags = 0;                          // Flags im alten Zug (+0x44)
        std::array<int32_t, kTallyMedals> before{};  // +0x98.. im alten Zug
        std::array<int32_t, kTallyMedals> after{};   // im neuen Zug
    };
    int advance(std::vector<int>* effects);                 // advance_item_slot_51f8c0
    int next_medal(std::vector<int>* effects);              // find_next_differing_slot_51f840
    void finish();                                          // obj_mode_init_51fd40
    void update(float seconds, std::vector<int>* effects);  // obj_mode_update_51f6e0

    std::array<Entry, kStrikeTeamSlots> entries_{};
    bool started_ = false;
    bool upgrades_ = false;
    int state_ = kWaiting;
    int step_ = kCounting;
    int slot_ = -1;
    int medal_ = -1;
    float medal_alpha_ = 0;   // +0x2e0
    float fallen_alpha_ = 0;  // +0x2e4
    float wait_time_ = 0;     // +0x2e8
    float step_time_ = 0;     // +0x2ec
    float pause_ = 0;         // +0x2f0
    float points_ = 0;        // +0x2fc
    int points_target_ = 0;
};

// ---------------------------------------------------------------- Aufrüstungen der Nachbesprechung (seit Welle 8)
// Seite Upgrades (rows_14_draw_51fdd0, Klick auf UG0 bis UG13 in 0x51e550 bei 0x51eb9a): Zeile i ist Eintrag i der
// Tabelle 0x56d318 (units::upgrade_table). Farben und Sichtbarkeit des Knopfs:
//   gesperrt (0xff646464, Knopf aus): schon im alten Zug freigeschaltet oder +0x300 == 0;
//   gekauft (0xff008000, an): im neuen Zug freigeschaltet;   bezahlbar (0xff00e600, an): table_entry_match_4b1830;
//   zu teuer (0xffc80000, aus).
// Klick: im neuen Zug freigeschaltet -> Kosten zurück, Merker 0; sonst entry_56d318_take_4b1880 (kaufen, wenn
// bezahlbar).
enum class UpgradeRow : int { Locked = 0, Bought = 1, Affordable = 2, TooExpensive = 3 };
inline constexpr uint32_t kUpgradeRowColours[4] = {0xff646464, 0xff008000, 0xff00e600, 0xffc80000};

UpgradeRow upgrade_row(const game_data::PlatoonFile& before, const game_data::PlatoonFile& after, int row, bool allowed,
                       const game_data::UnitTypeLookup& types, const units::LoadoutRules& rules = {});
// Kauf oder Rückgabe; true, wenn sich der Zug geändert hat. [UPGRADES] bleibt bei einer Änderung nach Typnummer
// geordnet (fn_4afa00 schreibt die Merker in Typreihenfolge).
bool toggle_upgrade(game_data::PlatoonFile& after, int row, const game_data::UnitTypeLookup& types,
                    const units::LoadoutRules& rules = {});

// ---------------------------------------------------------------- Pflichtausrüstung und Start (seit Welle 8)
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
// Zahl wie count_slots_or_matching_529280 (Typ e, ohne Grundtyp-Auflösung).
int count_for_launch(const units::PlatoonSoldiers& soldiers, units::TypeId e, const units::AttrTable& attr);
// Stück von t in den Ausrüstungsplätzen der Plätze 36..53 (count_matching_88_all_5220a0).
int count_equipped(const units::PlatoonSoldiers& soldiers, units::TypeId t);
LaunchCheck check_launch(const units::PlatoonSoldiers& soldiers, const game_data::InterfaceTable& it,
                         const units::AttrTable& attr, int max_units, int max_leaders);

// ---------------------------------------------------------------- Ausrüstungsbildschirm (seit Welle 8)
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
std::vector<EquipChoice> weapon_choices(const units::Soldier& s, const units::PlatoonUpgrades& up,
                                        const game_data::InterfaceTable& it, const units::LoadoutContext& ctx);
std::vector<EquipChoice> tech_choices(const units::Soldier& s, int slot, const units::PlatoonSoldiers& soldiers,
                                      const units::PlatoonUpgrades& up, const game_data::InterfaceTable& it,
                                      const units::AttrTable& attr);
// Anzüge der Liste eqs1 bis eqs7 (collect_matching_records_523ab0): Typen mit (Flags & 5) == 5 in Typreihenfolge, die
// slot_rule_check_4b0f30 für den Soldaten durchlässt: kein Spezialist, der Typ steht in der Zeile seines Rangs
// (units::suit_row), sein Geschlecht (Flag 2) ist das des Gesichts, und die Klasse der Attributzeile passt zum Kapitel
// der Kampagne (Leveltabelle +0xc: Kapitel 0 nur Klasse 2, Kapitel 1 Klasse 1 und 2, Kapitel 2 alle). Dazu nicht, wenn
// der Typ des Soldaten ein Spezialist ist (Flag 0x10 bei last_not_minus1_of3_at48_4aea90). Die ersten sieben stehen auf
// den Knöpfen (Versatz +0x30 des Bildschirms, im Original nie verändert).
std::vector<units::TypeId> suit_choices(const units::Soldier& s, int chapter, const units::AttrTable& attr);
// Zahl der Waffenplätze des Soldaten (Zeile der Tragfähigkeit [0], table_row_for_object_4b0ff0): eqi1 ab 1, eqi2 ab 2.
int weapon_slot_count(const units::Soldier& s, const units::LoadoutContext& ctx);
// Waffe auf Platz 0 oder 1 ablegen (Ablegen auf eqi1/eqi2: row_slot_set_4b1180 = units::equip_item).
bool equip_weapon(units::Soldier& s, units::TypeId item, int slot, const units::LoadoutContext& ctx,
                  Diagnostics* diag = nullptr);
// Technik auf Platz 2 oder 3 ablegen (0x5231bd): im Strike-Team nur, solange die [tech]-Zahl im Zug nicht erreicht ist.
bool equip_tech(units::Soldier& s, int platoon_slot, const units::PlatoonSoldiers& soldiers, units::TypeId item,
                int slot, const game_data::InterfaceTable& it);
// SetDefaultWeapons 0x7f (unit_apply_type_rows_4b0420, dann slots88_revalidate_4b1560) und SetDefaultTech 0x80
// (unit_type_set_fields90_94_4b0490, dann 0x4b1560). Der Sonderfall des Kampfgeschirrs bei 0x80 (find_slot_table88
// mit Zeile 203 und Waffe 1) ist nicht nachgebaut.
void default_weapons(units::Soldier& s, const units::PlatoonUpgrades& up, const units::LoadoutContext& ctx);
void default_tech(units::Soldier& s, const units::PlatoonUpgrades& up, const units::LoadoutContext& ctx);

// ---------------------------------------------------------------- Zusammenstellen des Strike Teams (seit Welle 9)
// Platoon Setup: Ziehen zwischen Reserve (Plätze 0..35, 0x2c) und Strike Team (36..56, 0x2b), die Pfeile der
// Truppführerplätze und AutoSelect (Knopf 0x33). Alle drei ändern nur die 57 Plätze; danach sortiert die Kampagne die
// Gruppen (Nachricht 0x14 mit 0 ruft slots_swap_best_count6_all_4b0850, also swap_best).

// Was die Regeln lesen. limits sind Level +0x90 und +0x94 (Leveltabelle 0x596478).
struct TeamContext {
    const units::LoadoutContext& loadout;
    const game_data::InterfaceTable& it;     // missions/<level>/interface.txt
    const units::PlatoonUpgrades& upgrades;  // [UPGRADES] des Zugs
    int max_units = 0;                       // Plätze 36..53
    int max_leaders = 0;                     // Plätze 54..56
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

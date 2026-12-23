// Kampagne zwischen den Einsätzen. Bindet die Teile ein, die das Front End zusammen braucht: Fortschreiben nach dem
// Einsatz (debriefing.h) und Zusammenstellen und Ausrüsten des Zugs (platoon_setup.h). Selbst enthält es die Seiten
// der Nachbesprechung: Zählung (DebriefTally) und Aufrüstungen.
#pragma once

#include "game/debriefing.h"
#include "game/platoon_setup.h"
#include "game_data/platoon_file.h"
#include "game_data/unit_type_lookup.h"
#include "render/types.h"

#include <array>
#include <cstdint>
#include <string_view>
#include <vector>

namespace restta::game {

// Zählung der Nachbesprechung (seit Welle 8)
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
inline constexpr float kTallyStartWait = 2.0f;           // 0x55c358
inline constexpr float kTallyCountSeconds = 1.5f;        // 0x55c354
inline constexpr float kTallyCountScale = 0.6666667f;    // 0x55c738 (0x3f2aaaab)
inline constexpr float kTallyMedalFade = 0.5f;           // 0x55c308
inline constexpr float kTallyPauseAfterCount = 0.5f;     // 0x3f000000 nach +0x2f0 (0x51f6e0)
inline constexpr float kTallyPauseAfterMedal = 3.0f;     // 0x40400000 nach +0x2f0 (0x51f6e0)
inline constexpr float kTallyPointsPerSecond = 50.0f;    // 0x55c52c
inline constexpr int kTallyMedals = 8;                   // Felder +0x98..+0xb4 (find_next_differing_slot_51f840: i < 8)
inline constexpr int kEffectMedal = 0x3d;                // neue Medaille (0x51f840)
inline constexpr int kEffectFallen = 0x3e;               // Gefallener (0x51f8c0)
inline constexpr int kEffectFallenFlag10 = 0x3f;         // Gefallener mit Flag 0x10
inline constexpr int kEffectFallenFlag8 = 0x40;          // Gefallener mit Flag 8
inline constexpr uint32_t kMedalGrey = 0xff323232;       // Medaille nicht verliehen (0x51f080)
inline constexpr uint32_t kMedalWhite = render::kWhite;  // Medaille verliehen

// +0x300 setzt start() mit upgrades_allowed (debriefing.h, 0x51fd40).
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

// Aufrüstungen der Nachbesprechung (seit Welle 8)
// Seite Upgrades (rows_14_draw_51fdd0, Klick auf UG0 bis UG13 in 0x51e550 bei 0x51eb9a): Zeile i ist Eintrag i der
// Tabelle 0x56d318 (units::upgrade_table). Farben und Sichtbarkeit des Knopfs:
//   gesperrt (0xff646464, Knopf aus): schon im alten Zug freigeschaltet oder +0x300 == 0;
//   gekauft (0xff008000, an): im neuen Zug freigeschaltet;   bezahlbar (0xff00e600, an): table_entry_match_4b1830;
//   zu teuer (0xffc80000, aus).
// Klick: im neuen Zug freigeschaltet -> Kosten zurück, Merker 0; sonst entry_56d318_take_4b1880 (kaufen, wenn
// bezahlbar).
enum class UpgradeRow : int { Locked = 0, Bought = 1, Affordable = 2, TooExpensive = 3 };
inline constexpr uint32_t kUpgradeRowColours[4] = {0xff646464, 0xff008000, 0xff00e600, 0xffc80000};

// Stand der Seite: alter Zug (Block +0x18), neuer Zug (+0x304), Aufrüstungen erlaubt (+0x300).
struct UpgradePage {
    const game_data::PlatoonFile& before;
    const game_data::PlatoonFile& after;
    bool allowed = false;
};
UpgradeRow upgrade_row(const UpgradePage& page, int row, const game_data::UnitTypeLookup& types,
                       const units::LoadoutRules& rules = {});
// Kauf oder Rückgabe; true, wenn sich der Zug geändert hat. [UPGRADES] bleibt bei einer Änderung nach Typnummer
// geordnet (fn_4afa00 schreibt die Merker in Typreihenfolge).
bool toggle_upgrade(game_data::PlatoonFile& after, int row, const game_data::UnitTypeLookup& types,
                    const units::LoadoutRules& rules = {});

}  // namespace restta::game

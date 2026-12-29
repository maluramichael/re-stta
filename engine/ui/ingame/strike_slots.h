// Plätze der Strike-Team-Leiste (Paket w10-hud). 21 Plätze: drei Reihen zu sechs (Plätze 0..17) und rechts drei für
// Spezialisten (18..20); im Original die Einträge 36..56 der Zugtabelle (+0x1f4 bis +0x244), die das HUD übernimmt
// (slots_scan_best_4a9820).
//
// Regeln des Originals (Nvidia-Stand, Basis 0x400000):
// - Zug: Wer aus dem Zug kommt (auch aus einem geladenen Spielstand), sitzt auf seinem Platz der Zugtabelle, Lücken
//   bleiben (misscont_create_units_4f00e0).
// - Anschluss: Wer schon auf dem Feld steht und dazukommt (geweckter Verwundeter 0x41fc80, vom Skript befreite Figur),
//   nimmt unit_slot_assign_4f1fa0: Spezialistentypen die rechten Plätze, alle anderen den ersten freien der Plätze
//   0..17; danach rückt in Reihe 2 und 3 der beste Eintrag an den Anfang der Reihe (slots_swap_best_count6_all_4b0850,
//   Reihe 1 bleibt): Lebende vor Gefallenen, Soldaten des Zugs vor Angeschlossenen, dann Rang, Erfahrung, Abschüsse
//   und Gesundheitswert (pick_entry_4b0660 liefert den schlechteren, best_slot_range_to39_4b0760 nimmt den anderen).
// - Neu mit Platz: Wer als Mitglied angelegt wird (Colonel Owen 0x503430, Sergeant Peatree 0x50ad10, beide über
//   fn_4f2740), nimmt den ersten freien Platz ohne die Reihenanfänge 0, 6, 12; kein Nachrücken.
// - Gefallene behalten ihren Platz und werden grau gezeichnet (slots_draw_all_4acc00).
// Die Engine kennt nur das Flag UnitStrikeTeam: Wer vorher ohne das Flag gesehen wurde, schließt sich an, wer gleich
// mit ihm erscheint, wurde als Mitglied angelegt.
#pragma once

#include "game/units/unit.h"
#include "ui/ingame/hud_table.h"

#include <array>
#include <functional>
#include <vector>

namespace restta::ui::ingame {

class StrikeSlots {
public:
    // Werte eines Soldaten des Zugs, nach denen die Reihen nachrücken; je größer, desto weiter vorn, in dieser
    // Reihenfolge (Soldat +0x54, +0x7c, +0x78, +0x68).
    struct Standing {
        int rank = -1;  // 0..8, -1 unbekannt
        int experience = 0;
        int kills = 0;
        float hp = 0.0f;
    };
    using StandingSource = std::function<Standing(const game::units::Unit& unit)>;

    // layout: the places of the platoon, the original's 21 unless a mod has more.
    explicit StrikeSlots(const game_data::PlatoonLayout& layout = {}) : layout_(layout) {}

    // Ein Tick: neue Mitglieder bekommen einen Platz, wer einen hat, behält ihn.
    void update(const game::units::UnitList& list, const StandingSource& standing = {});

    // Mitglied auf dem Platz, das gezeigt und gewählt werden kann (lebt, nicht versteckt, im Strike-Team).
    game::units::UnitId present(int place) const { return at(present_, place); }
    // Gefallenes Mitglied auf dem Platz (grau in der Leiste).
    game::units::UnitId fallen(int place) const { return at(fallen_, place); }
    // Inhaber des Platzes, auch wenn er gerade nicht gezeigt wird (an Bord, abgegeben).
    game::units::UnitId holder(int place) const { return at(holder_, place); }
    // Platz einer Einheit (kSlotPlaces), -1 ohne.
    int place_of(game::units::UnitId unit) const;
    // true: der Inhaber kam nicht aus dem Zug.
    bool joined(int place) const;
    // Mitglieder ohne Platz, weil alle passenden belegt waren (bt_fatal bzw. Rückgabe 0 im Original).
    int homeless() const { return static_cast<int>(homeless_.size()); }

private:
    using Places = std::array<game::units::UnitId, kSlotPlaces>;
    static game::units::UnitId at(const Places& p, int place) {
        return place >= 0 && place < kSlotPlaces ? p[static_cast<size_t>(place)] : game::units::kNoUnit;
    }
    int free_place(const game::units::Unit& u, bool with_row_heads) const;
    void sort_rows(const game::units::UnitList& list, const StandingSource& standing);
    // Die Schritte von update.
    void release_missing(const game::units::UnitList& list);
    void place_squad(const game::units::UnitList& list);
    void place_homeless(const game::units::UnitList& list, const StandingSource& standing);
    void refresh_presence(const game::units::UnitList& list);

    game_data::PlatoonLayout layout_;
    Places holder_{}, present_{}, fallen_{};
    std::array<bool, kSlotPlaces> joined_{};
    std::vector<game::units::UnitId> homeless_;
    std::vector<bool> seen_outside_;  // Index = Kennung: schon einmal ohne UnitStrikeTeam gesehen
};

}  // namespace restta::ui::ingame

// Plätze der Strike-Team-Leiste (ui/ingame/strike_slots.h). Belege im Kopf des Headers.
#include "ui/ingame/strike_slots.h"

#include "core/log.h"
#include "mission/script.h"

#include <algorithm>
#include <tuple>

namespace restta::ui::ingame {

namespace units = game::units;

namespace {

bool member(const units::Unit& u) {
    return u.side == units::Side::Human && u.has(units::UnitStrikeTeam);
}

}  // namespace

int StrikeSlots::place_of(units::UnitId unit) const {
    if (unit == units::kNoUnit) return -1;
    for (int i = 0; i < kSlotPlaces; ++i)
        if (holder_[static_cast<size_t>(i)] == unit) return i;
    return -1;
}

bool StrikeSlots::joined(int place) const {
    return holder(place) != units::kNoUnit && joined_[static_cast<size_t>(place)];
}

int StrikeSlots::free_place(const units::Unit& u, bool with_row_heads) const {
    const bool specialist = is_specialist_slot_type(u.type);
    const int count = specialist ? layout_.specialists : layout_.troopers;
    for (int k = 0; k < count; ++k) {
        // fn_4f2740 ruft find_free_slot_36_4b0050 mit 0: die Reihenanfänge bleiben frei.
        if (!specialist && !with_row_heads && k % kSlotRowSize == 0) continue;
        const int i = specialist ? kSpecialistPlaceFirst + k : game_data::trooper_place(k);
        if (holder_[static_cast<size_t>(i)] == units::kNoUnit) return i;
    }
    return -1;
}

// slots_swap_best_count6_all_4b0850 für die Reihen 2 und 3: der beste Eintrag der Reihe tauscht mit ihrem ersten Platz;
// bei Gleichstand bleibt der erste (Reihenfolge der Kriterien im Kopf des Headers).
void StrikeSlots::sort_rows(const units::UnitList& list, const StandingSource& standing) {
    // lebt, aus dem Zug, Rang, Erfahrung, Abschüsse, Gesundheitswert
    using Key = std::tuple<bool, bool, int, int, int, float>;
    for (int row = kSlotRowSize; row < layout_.troopers; row += kSlotRowSize) {
        int best = -1;
        Key best_key{};
        for (int k = row; k < std::min(row + kSlotRowSize, layout_.troopers); ++k) {
            const int i = game_data::trooper_place(k);
            const units::Unit* u = list.find(holder_[static_cast<size_t>(i)]);
            if (!u) continue;
            const bool platoon = u->alive() && !joined_[static_cast<size_t>(i)];
            const Standing s = platoon && standing ? standing(*u) : Standing{};
            const Key key{u->alive(), platoon, s.rank, s.experience, s.kills, s.hp};
            if (best < 0 || key > best_key) {
                best = i;
                best_key = key;
            }
        }
        const int head = game_data::trooper_place(row);
        if (best < 0 || best == head) continue;
        std::swap(holder_[static_cast<size_t>(head)], holder_[static_cast<size_t>(best)]);
        std::swap(joined_[static_cast<size_t>(head)], joined_[static_cast<size_t>(best)]);
    }
}

void StrikeSlots::update(const units::UnitList& list, const StandingSource& standing) {
    release_missing(list);
    place_squad(list);
    place_homeless(list, standing);
    refresh_presence(list);
}

void StrikeSlots::release_missing(const units::UnitList& list) {
    // Entfernte Einheiten geben ihren Platz frei.
    for (units::UnitId& id : holder_)
        if (id != units::kNoUnit && !list.find(id)) id = units::kNoUnit;
    std::erase_if(homeless_, [&](units::UnitId id) { return !list.find(id); });
}

void StrikeSlots::place_squad(const units::UnitList& list) {
    // Zuerst der Zug auf seine Plätze; wer dort zu früh saß, sucht sich unten einen neuen.
    list.for_each([&](const units::Unit& u) {
        const int place = mission::strike_team_place(u);
        if (!member(u) || !u.alive() || place < 0 || place >= kSlotPlaces || place_of(u.id) >= 0) return;
        const auto i = static_cast<size_t>(place);
        if (holder_[i] != units::kNoUnit && !joined_[i]) return;  // doppelter Platz: wie ein Angeschlossener
        holder_[i] = u.id;
        joined_[i] = false;
    });
}

void StrikeSlots::place_homeless(const units::UnitList& list, const StandingSource& standing) {
    // Dann alle ohne Platz in der Reihenfolge der Kennungen.
    list.for_each([&](const units::Unit& u) {
        if (!member(u) || !u.alive() || place_of(u.id) >= 0) return;
        if (std::find(homeless_.begin(), homeless_.end(), u.id) != homeless_.end()) return;
        const bool existing = u.id < seen_outside_.size() && seen_outside_[u.id];
        const int place = free_place(u, existing);
        if (place < 0) {
            log::warn("HUD: kein freier Platz für Einheit %u", static_cast<unsigned>(u.id));
            homeless_.push_back(u.id);
            return;
        }
        holder_[static_cast<size_t>(place)] = u.id;
        joined_[static_cast<size_t>(place)] = true;
        log::info("HUD: Platz %d für Einheit %u (%s)", place + 1, static_cast<unsigned>(u.id),
                  existing ? "angeschlossen" : "neu im Team");
        if (existing) sort_rows(list, standing);
    });
}

void StrikeSlots::refresh_presence(const units::UnitList& list) {
    present_.fill(units::kNoUnit);
    fallen_.fill(units::kNoUnit);
    for (size_t i = 0; i < holder_.size(); ++i) {
        const units::Unit* u = list.find(holder_[i]);
        // The one inside a Twin80 keeps his place in the list, so an order can fetch him out.
        if (!u || !member(*u) || (u->has(units::UnitHidden) && u->order.kind != units::OrderKind::Man)) continue;
        (u->alive() ? present_ : fallen_)[i] = u->id;
    }

    if (seen_outside_.size() < list.id_limit()) seen_outside_.resize(list.id_limit(), false);
    list.for_each([&](const units::Unit& u) {
        if (!u.has(units::UnitStrikeTeam)) seen_outside_[u.id] = true;
    });
}

}  // namespace restta::ui::ingame

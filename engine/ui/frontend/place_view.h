// Which soldiers the 21 places of the strike team and the 36 of the reserve show on the original frames when a mod
// gives the platoon more (tables/limits.ini): they scroll by rows of six, the three specialist places along with the
// squads. Without such a mod nothing scrolls. Not in the original.
#pragma once

#include "game_data/platoon_layout.h"

#include <algorithm>

namespace restta::ui::frontend {

class PlaceView {
public:
    static constexpr int kRowPlaces = 6;
    static constexpr int kSquadRows = 3;    // s1..s18
    static constexpr int kReserveRows = 6;  // p1..p36

    const game_data::PlatoonLayout& layout() const { return layout_; }
    void set_layout(const game_data::PlatoonLayout& layout) { layout_ = layout; }

    int strike_steps() const { return std::max(squad_steps(), specialist_steps()); }
    int reserve_steps() const { return rows(layout_.reserve) - kReserveRows; }
    int strike_step() const { return strike_; }
    int reserve_step() const { return reserve_; }
    void scroll_strike(int by) { strike_ = std::clamp(strike_ + by, 0, strike_steps()); }
    void scroll_reserve(int by) { reserve_ = std::clamp(reserve_ + by, 0, reserve_steps()); }

    // Squad in the first row and specialist in the first place shown, both from 0.
    int first_squad() const { return std::min(strike_, squad_steps()); }
    int first_specialist() const { return std::min(strike_, specialist_steps()); }

    // Platoon slot behind the button s1..s21 (0..20) or p1..p36 (0..35), -1 where the platoon has no place.
    int strike_slot(int button) const {
        constexpr int kTroopers = kSquadRows * kRowPlaces;
        if (button >= kTroopers)
            return layout_.specialist_slots()[static_cast<size_t>(first_specialist() + button - kTroopers)];
        const int i = first_squad() * kRowPlaces + button;
        return i < layout_.troopers ? layout_.trooper_slots()[static_cast<size_t>(i)] : -1;
    }
    int roster_slot(int button) const {
        const int i = reserve_ * kRowPlaces + button;
        return i < layout_.reserve ? layout_.reserve_slots()[static_cast<size_t>(i)] : -1;
    }

private:
    static int rows(int places) { return (places + kRowPlaces - 1) / kRowPlaces; }
    int squad_steps() const { return rows(layout_.troopers) - kSquadRows; }
    int specialist_steps() const { return layout_.specialists - game_data::kSpecialistSlotCount; }

    game_data::PlatoonLayout layout_{};
    int strike_ = 0;
    int reserve_ = 0;
};

}  // namespace restta::ui::frontend

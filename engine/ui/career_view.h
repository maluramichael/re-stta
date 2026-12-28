// What menus and HUD show of the career tables (game/units/career.h): names and pictures of the ranks and medals of
// mods, everything else as the game has it.
#pragma once

#include "game/units/career.h"
#include "game_data/locale.h"
#include "ui/frame_widget.h"

#include <functional>
#include <optional>
#include <string>
#include <string_view>

namespace restta::ui {

// Texture of a game path (mods lay their pictures into the game's file layer), kNoTexture without the file.
using CareerImages = std::function<TextureId(std::string_view path)>;
// The game's own box of a rank or medal, nullptr without one.
using CareerBoxes = std::function<const FrameBox*(int)>;

// A text of a table: "@line<n>" is that line of the locale, anything else is UTF-8 and comes out as cp1252.
std::string table_text(const game_data::LocaleTable& locale, std::string_view text);

// base: locale line before the names of the ranks 0 to 8 (long or short ones).
struct RankNames {
    int base = 0;
    bool short_name = false;
};
std::string rank_title(const game_data::LocaleTable& locale, RankNames names, int rank,
                       const game::units::CareerRules* rules);
// Index as in game::units::has_medal; base: locale line before the names of the awards of the game.
std::string medal_title(const game_data::LocaleTable& locale, int base, int index,
                        const game::units::CareerRules* rules);

struct CareerArt {
    const game::units::CareerRules* rules = nullptr;
    CareerImages images;
};
// The mod's picture in the size of the game's box, else the game's box (ranks above 8: that of rank 8). Empty: nothing
// to draw.
std::optional<FrameBox> rank_box(int rank, const CareerArt& art, const CareerBoxes& game);
std::optional<FrameBox> medal_box(int index, const CareerArt& art, const CareerBoxes& game);

}  // namespace restta::ui

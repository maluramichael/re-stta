#include "ui/career_view.h"

#include "core/text.h"

#include <algorithm>

namespace restta::ui {
namespace {

namespace u = game::units;

constexpr int kTopGameRank = 8;

std::string cp1252_from_utf8(std::string_view s) {
    std::string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size(); ++i) {
        const auto c = static_cast<unsigned char>(s[i]);
        if (c < 0x80) {
            out += s[i];
            continue;
        }
        // Latin-1 (the letters of the game's languages) as two bytes, everything else has no glyph.
        if ((c == 0xC2 || c == 0xC3) && i + 1 < s.size()) {
            const auto next = static_cast<unsigned char>(s[++i]);
            out += static_cast<char>(((c & 3) << 6) | (next & 0x3F));
            continue;
        }
        if (c >= 0xC0) out += '?';
    }
    return out;
}

// The picture of a mod, sized like the first box of the game in [from, to].
std::optional<FrameBox> picture(const std::string& icon, const CareerImages& images, const CareerBoxes& game,
                                std::pair<int, int> like) {
    if (icon.empty() || !images) return std::nullopt;
    const TextureId texture = images(icon);
    if (texture == kNoTexture) return std::nullopt;
    for (int i = like.first; i <= like.second; ++i) {
        const FrameBox* box = game(i);
        if (!box || !box->drawn()) continue;
        FrameBox out = *box;
        out.texture = texture;
        out.uv = {0, 0, 1, 1};
        return out;
    }
    return std::nullopt;
}

std::optional<FrameBox> copy_of(const FrameBox* box) {
    return box ? std::optional<FrameBox>(*box) : std::nullopt;
}

}  // namespace

std::string table_text(const game_data::LocaleTable& locale, std::string_view text) {
    int32_t line = 0;
    if (text.starts_with("@line") && text::parse_int(text.substr(5), line)) return std::string(locale.line(line));
    return cp1252_from_utf8(text);
}

std::string rank_title(const game_data::LocaleTable& locale, RankNames names, int rank, const u::CareerRules* rules) {
    if (const u::RankRule* r = u::rank_rule(rank, rules)) {
        const std::string& own = names.short_name && !r->short_name.empty() ? r->short_name : r->name;
        if (!own.empty()) return table_text(locale, own);
    }
    return std::string(locale.line(names.base, std::min(rank, kTopGameRank)));
}

std::string medal_title(const game_data::LocaleTable& locale, int base, int index, const u::CareerRules* rules) {
    if (index < u::kBaseMedals) return std::string(locale.line(base, index));
    if (index >= u::medal_count(rules)) return {};
    const u::MedalRule& m = rules->medals[static_cast<size_t>(index - u::kBaseMedals)];
    return table_text(locale, m.name.empty() ? m.id : m.name);
}

std::optional<FrameBox> rank_box(int rank, const CareerArt& art, const CareerBoxes& game) {
    if (const u::RankRule* r = u::rank_rule(rank, art.rules))
        if (auto box = picture(r->icon, art.images, game, {0, kTopGameRank})) return box;
    return copy_of(game(std::min(rank, kTopGameRank)));
}

std::optional<FrameBox> medal_box(int index, const CareerArt& art, const CareerBoxes& game) {
    if (index < u::kBaseMedals) return copy_of(game(index));
    if (index >= u::medal_count(art.rules)) return std::nullopt;
    return picture(art.rules->medals[static_cast<size_t>(index - u::kBaseMedals)].icon, art.images, game,
                   {0, u::kBaseMedals - 1});
}

}  // namespace restta::ui

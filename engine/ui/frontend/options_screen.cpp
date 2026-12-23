// Options page 0x36 (header comment in options_screen.h).
#include "ui/frontend/options_screen.h"

#include <algorithm>
#include <array>
#include <string>

namespace restta::ui::frontend {

namespace {

// Ids of the buttons (frontend_table: OP_*). The B2D names say UP for the left arrow of a pair.
constexpr int kRow0 = 0xa8;
constexpr int kListUp = 0xb3;
constexpr int kListDown = 0xb4;
constexpr int kHardwareOff = 0xc1;
constexpr int kHardwareOn = 0xc2;

struct LevelRow {
    int less;
    int more;
    int OptionsValues::* field;
    int box;  // box of the frame that shows the value
};
constexpr std::array<LevelRow, 5> kLevels{{
    {0xb5, 0xb6, &OptionsValues::texture, 0x16},
    {0xbb, 0xbc, &OptionsValues::terrain, 0x1c},
    {0xbd, 0xbe, &OptionsValues::particles, 0x1e},
    {0xbf, 0xc0, &OptionsValues::surface, 0x20},
    {0xc3, 0xc4, &OptionsValues::sound_quality, 0x2c},
}};
constexpr int kHighest = 2;

struct VolumeRow {
    int less;
    int more;
    float ingame::MenuVolumes::* field;
    int box;
};
constexpr std::array<VolumeRow, 3> kVolumes{{
    {0xc5, 0xc6, &ingame::MenuVolumes::effects, 0x2e},
    {0xc7, 0xc8, &ingame::MenuVolumes::music, 0x30},
    {0xc9, 0xca, &ingame::MenuVolumes::speech, 0x32},
}};

// Arrows for the colour and texture depth (0xb7 to 0xba). The engine draws 32 bit only, so they stay grey like in the
// original on a card without a second depth.
constexpr std::array<int, 4> kDepthArrows{0xb7, 0xb8, 0xb9, 0xba};

struct Caption {
    int box;
    int line;
};
constexpr std::array<Caption, 11> kCaptions{{
    {0x15, 0x3f1},
    {0x17, 0x3f2},
    {0x19, 0x3f4},
    {0x1b, 0x3f5},
    {0x1d, 0x3f6},
    {0x1f, 0x3f7},
    {0x29, 0x3f9},
    {0x2b, 0x3fc},
    {0x2d, 0x3fd},
    {0x2f, 0x3fe},
    {0x31, 0x3ff},
}};
constexpr std::array<Caption, 2> kHeadings{{{0x14, 0x3f0}, {0x28, 0x3f8}}};
constexpr std::array<int, 2> kDepthBoxes{0x18, 0x1a};
constexpr int kHardwareBox = 0x2a;
constexpr int kLineBit = 0x3f3;  // "%d Bit"
constexpr int kLineYes = 0x3fa;
constexpr int kLineNo = 0x3fb;
constexpr int kLineLow = 0x400;  // Low, Med, Hi follow each other (quality_text_528630)

OptionsValues within_range(OptionsValues v) {
    for (const LevelRow& r : kLevels) v.*r.field = std::clamp(v.*r.field, 0, kHighest);
    for (const VolumeRow& r : kVolumes) v.volumes.*r.field = std::clamp(v.volumes.*r.field, 0.0f, 1.0f);
    return v;
}

}  // namespace

OptionsScreen::OptionsScreen(FrontEndContext& ctx) : FrontEndScreen(kKind, ctx) {}

void OptionsScreen::on_open() {
    add_frame(kFrameFederalNetwork, Anchor::TopLeft, nullptr, Buttons::Without);  // the header, seen in the original
    frame_ = add_frame(kFrameOptions, Anchor::TopLeft);
    before_ = within_range(ctx().host().options_values());
    values_ = before_;
    sizes_ = ctx().host().screen_sizes();
    first_ = 0;
    refresh();
    ctx().set_page_info([this](debug::Output& out) { debug_lines(out); });
}

void OptionsScreen::on_close() {
    ctx().set_page_info(nullptr);
}

void OptionsScreen::debug_lines(debug::Output& out) const {
    out.print("optionen: %dx%d textur %d terrain %d partikel %d oberflaeche %d", values_.size.width,
              values_.size.height, values_.texture, values_.terrain, values_.particles, values_.surface);
    out.print("optionen_ton: qualitaet %d hardware %d effekte %d musik %d sprache %d", values_.sound_quality,
              values_.hardware_sound ? 1 : 0, ingame::volume_mark(values_.volumes.effects),
              ingame::volume_mark(values_.volumes.music), ingame::volume_mark(values_.volumes.speech));
}

void OptionsScreen::on_click(int id) {
    if (id == kOptionsOk) {
        if (values_ != before_) ctx().host().store_options(values_);
        leave(id);
        return;
    }
    if (id == kOptionsCancel) {
        ctx().host().preview_volumes(before_.volumes);
        leave(id);
        return;
    }
    if (id == kHardwareOff || id == kHardwareOn)
        values_.hardware_sound = id == kHardwareOn;
    else if (!click_level(id) && !click_volume(id) && !click_resolution(id))
        return;
    refresh();
}

bool OptionsScreen::click_level(int id) {
    for (const LevelRow& r : kLevels) {
        if (id != r.less && id != r.more) continue;
        values_.*r.field = std::clamp(values_.*r.field + (id == r.more ? 1 : -1), 0, kHighest);
        return true;
    }
    return false;
}

bool OptionsScreen::click_volume(int id) {
    for (const VolumeRow& r : kVolumes) {
        if (id != r.less && id != r.more) continue;
        values_.volumes.*r.field = ingame::volume_step(values_.volumes.*r.field, id == r.more ? 1 : -1);
        ctx().host().preview_volumes(values_.volumes);
        if (r.field == &ingame::MenuVolumes::speech) ctx().host().play_dialogue(kSpeechSample);
        return true;
    }
    return false;
}

bool OptionsScreen::click_resolution(int id) {
    const int count = static_cast<int>(sizes_.size());
    if (id == kListUp || id == kListDown) {
        first_ = std::clamp(first_ + (id == kListDown ? 1 : -1), 0, std::max(count - kRows, 0));
        return true;
    }
    const int row = id - kRow0;
    if (row < 0 || row >= kRows || first_ + row >= count) return false;
    values_.size = sizes_[static_cast<size_t>(first_ + row)];
    return true;
}

// options_video_menu_init_527f60: an arrow is grey while it cannot change anything, a list row without a mode is gone.
void OptionsScreen::refresh() {
    const int count = static_cast<int>(sizes_.size());
    for (int row = 0; row < kRows; ++row)
        if (Button* b = frame_.button(kRow0 + row)) b->set_visible(first_ + row < count);
    set_enabled(frame_, kListUp, first_ > 0);
    set_enabled(frame_, kListDown, first_ + kRows < count);
    for (const int id : kDepthArrows) disable(frame_, id);
    for (const LevelRow& r : kLevels) {
        set_enabled(frame_, r.less, values_.*r.field > 0);
        set_enabled(frame_, r.more, values_.*r.field < kHighest);
    }
    set_enabled(frame_, kHardwareOff, values_.hardware_sound);
    set_enabled(frame_, kHardwareOn, !values_.hardware_sound);
    for (const VolumeRow& r : kVolumes) {
        const int mark = ingame::volume_mark(values_.volumes.*r.field);
        set_enabled(frame_, r.less, mark > 0);
        set_enabled(frame_, r.more, mark < 10);
    }
}

void OptionsScreen::draw(Canvas& canvas) const {
    FrontEndScreen::draw(canvas);
    for (const Caption& c : kHeadings)
        draw_centered(canvas, ctx().line(c.line), {ctx().bitmap(kFrameOptions, c.box), {}},
                      {.font = FontId::BigItalic, .shadow = Shadow::On});
    for (const Caption& c : kCaptions)
        draw_centered(canvas, ctx().line(c.line), {ctx().bitmap(kFrameOptions, c.box), {}}, {.shadow = Shadow::On});
    draw_values(canvas);
    draw_resolutions(canvas);
}

void OptionsScreen::draw_values(Canvas& canvas) const {
    const auto value = [this, &canvas](int box, std::string_view text) {
        draw_centered(canvas, text, {ctx().bitmap(kFrameOptions, box), {}}, {.shadow = Shadow::On});
    };
    for (const LevelRow& r : kLevels) value(r.box, ctx().line(kLineLow + values_.*r.field));
    std::string bits(ctx().line(kLineBit));
    if (const size_t at = bits.find("%d"); at != std::string::npos) bits.replace(at, 2, "32");
    for (const int box : kDepthBoxes) value(box, bits);
    value(kHardwareBox, ctx().line(values_.hardware_sound ? kLineYes : kLineNo));
    for (const VolumeRow& r : kVolumes) value(r.box, std::to_string(ingame::volume_mark(values_.volumes.*r.field)));
}

void OptionsScreen::draw_resolutions(Canvas& canvas) const {
    for (int row = 0; row < kRows; ++row) {
        const Button* b = frame_.button(kRow0 + row);
        if (!b || !b->visible()) continue;
        const ScreenSize s = sizes_[static_cast<size_t>(first_ + row)];
        const RectF r = b->screen_rect();
        // Centred, the glyphs start at half the row height (measured on the original).
        draw_text(canvas, std::to_string(s.width) + " x " + std::to_string(s.height),
                  {(r.x0 + r.x1) / 2, (r.y0 + r.y1) / 2},
                  {.align = TextAlign::Center, .colour = s == values_.size ? kSelectedColour : kUiTextColour});
    }
}

}  // namespace restta::ui::frontend

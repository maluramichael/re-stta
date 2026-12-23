// Pause menu and result screen of a mission (header: mission_menu.h).
#include "ui/ingame/mission_menu.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <string_view>

namespace restta::ui::ingame {

namespace {

constexpr std::array<NameId, 12> kNames{{
    {"PauseResume", 0},
    {"PauseExit", 1},
    {"PauseRestart", 2},
    {"OP_SOUNDSFXUP", 3},
    {"OP_SOUNDSFXDOWN", 4},
    {"OP_SOUNDMUSICUP", 5},
    {"OP_SOUNDMUSICDOWN", 6},
    {"OP_SOUNDSPEECHUP", 7},
    {"OP_SOUNDSPEECHDOWN", 8},
    {"GameOverRestart", 9},
    {"GameOverRetry", 10},
    {"GameOverExit", 11},
}};

// Draw order above the HUD (ui/ingame/hud.h: 300 to 320).
constexpr int kLayerDim = 600;
constexpr int kLayerFrame = 601;
constexpr int kLayerText = 602;

constexpr Argb kTitleColour = 0xffff0000;
constexpr Argb kShadow = 0xff000000;

// Locale lines of the labels (0x52bf70) and of the result screen (0x530d80).
constexpr int kLineContinue = 493;
constexpr int kLineExit = 494;
constexpr int kLineRestart = 495;
constexpr int kLineDeadTitle = 464;
constexpr int kLineFailedTitle = 465;
constexpr int kLineRetriesLeft = 466;
constexpr int kLineDeadText = 467;
constexpr int kLineFailedText = 468;

// Box ids of the frame "Pause": three labels, then per volume a caption and a number box.
struct VolumeRow {
    std::string_view caption;  // not from the locale: literals of the exe (0x58ceb0 and neighbours)
    int caption_box, number_box;
};
constexpr std::array<VolumeRow, 3> kVolumeRows{
    {{"SFX Volume", 10, 11}, {"Music Volume", 12, 13}, {"Dialogue Volume", 14, 15}}};

struct Label {
    std::string_view text;
    float x = 0, y = 0;
    Argb colour = kUiTextColour;
    TextAlign align = TextAlign::Left;
};

// string_draw_with_shadow_538780 and 0x5387f0: the text, behind it a black copy one pixel left and one down.
void shadowed(Canvas& canvas, const TextRenderer& text, const Label& label) {
    if (label.text.empty()) return;
    TextStyle style;
    style.font = FontId::TextBlocks;  // global_5b1910_get
    style.align = label.align;
    style.colour = kShadow;
    text.draw(canvas, label.text, label.x - 1.0f, label.y + 1.0f, style);
    style.colour = label.colour;
    text.draw(canvas, label.text, label.x, label.y, style);
}

}  // namespace

std::span<const NameId> menu_button_names() {
    return kNames;
}

int volume_mark(float v) {
    return static_cast<int>(std::lround(v * 10.0f));  // v >= 0: the same as ftol(v * 10 + 0.5)
}

float volume_step(float v, int direction) {
    return static_cast<float>(std::clamp(volume_mark(v) + direction, 0, 10)) * 0.1f;
}

GameOverText game_over_text(const GameOverView& view, const LocaleLines& locale) {
    const auto line = [&locale](int n) { return locale ? locale(n) : std::string(); };
    GameOverText out;
    out.title = line(view.lieutenant_dead ? kLineDeadTitle : kLineFailedTitle);
    if (view.lieutenant_dead)
        out.text = line(kLineDeadText);
    else
        out.text = view.result_line.empty() ? line(kLineFailedText) : view.result_line;
    if (view.retries_left > 0) {
        std::string left = line(kLineRetriesLeft);
        if (const size_t at = left.find("%d"); at != std::string::npos)
            left.replace(at, 2, std::to_string(view.retries_left));
        out.text += "\n\n" + left;  // 0x58d174
    }
    return out;
}

MissionMenu::MissionMenu() {
    ui_.set_on_event([this](const WidgetEvent& e) {
        const int id = e.widget ? e.widget->id : -1;
        if (id < 0) return;
        if (e.type == UiEvent::Click)
            clicked_ = static_cast<MenuButton>(id);
        else if (e.type == UiEvent::HoverBegin)
            tooltip_ = locale_ ? locale_(menu_tooltip_line(id)) : std::string();
        else if (e.type == UiEvent::HoverEnd)
            tooltip_.clear();
    });
}

Status MissionMenu::load(const files::FileSystem& fs, const TextureLookup& textures, Diagnostics* diag) {
    auto doc = assets::load_b2d(fs, kGameB2dPath, diag);
    if (!doc) return Error{doc.error()};
    for (const std::string_view frame : {"Pause", "GameOver"})
        if (!doc->find_frame(frame))
            return Error{std::string(kGameB2dPath) + ": Rahmen [" + std::string(frame) + "] fehlt"};
    doc_ = std::move(*doc);
    textures_ = textures;
    return Ok{};
}

void MissionMenu::layout(const HudScale& scale) {
    scale_ = scale;
    ui_.widgets().rect = RectF::xywh(0, 0, scale.width, scale.height);
    if (refs_.root) {
        // (int)(screen * 0.5 - frame * 0.5) like 0x52b9f0 and 0x530d80.
        refs_.root->rect =
            RectF::xywh(std::trunc(scale.width * 0.5f - refs_.width * 0.5f),
                        std::trunc(scale.height * 0.5f - refs_.height * 0.5f), refs_.width, refs_.height);
    }
}

void MissionMenu::build(std::string_view frame) {
    close();
    if (!doc_) return;
    FrameSpec spec;
    spec.b2d_path = kGameB2dPath;
    spec.frame = frame;
    spec.names = menu_button_names();
    refs_ = build_frame_widget(ui_.widgets(), *doc_, spec, textures_);
    frame_ = dynamic_cast<const FrameWidget*>(refs_.root);
    layout(scale_);
}

void MissionMenu::open_pause(const MenuVolumes& volumes) {
    build("Pause");
    if (!frame_) return;
    kind_ = MenuKind::Pause;
    set_volumes(volumes);
}

void MissionMenu::open_game_over(GameOverView view) {
    build("GameOver");
    if (!frame_) return;
    kind_ = MenuKind::GameOver;
    over_ = std::move(view);
    over_text_ = game_over_text(over_, locale_);
    if (Button* b = refs_.button(static_cast<int>(MenuButton::OverRetry))) b->enabled = over_.retries_left > 0;
}

void MissionMenu::close() {
    if (refs_.root) ui_.destroy(*refs_.root);
    refs_ = {};
    frame_ = nullptr;
    kind_ = MenuKind::None;
    tooltip_.clear();
    clicked_.reset();
    seconds_ = 0.0;
}

void MissionMenu::set_volumes(const MenuVolumes& volumes) {
    volumes_ = volumes;
    if (kind_ != MenuKind::Pause) return;
    const std::array<float, 3> v{volumes.effects, volumes.music, volumes.speech};
    for (int i = 0; i < 3; ++i) {
        const int less = static_cast<int>(MenuButton::SfxLess) + 2 * i;
        if (Button* b = refs_.button(less)) b->enabled = volume_mark(v[static_cast<size_t>(i)]) > 0;
        if (Button* b = refs_.button(less + 1)) b->enabled = volume_mark(v[static_cast<size_t>(i)]) < 10;
    }
}

std::optional<MenuButton> MissionMenu::tick(const input::InputFrame& in) {
    if (!is_open()) return std::nullopt;
    seconds_ += in.dt();
    input::InputFrameData d = in.data();
    d.mouse.x = static_cast<int>(static_cast<float>(d.mouse.x) / scale_.factor);
    d.mouse.y = static_cast<int>(static_cast<float>(d.mouse.y) / scale_.factor);
    clicked_.reset();
    ui_.update(input::InputFrame::from_data(d));
    if (!clicked_ && kind_ == MenuKind::Pause && in.released(platform::Key::Escape)) clicked_ = MenuButton::Resume;
    return clicked_;
}

const FrameBox* MissionMenu::box(int id) const {
    return frame_ ? frame_->find_box(id) : nullptr;
}

void MissionMenu::draw_pause_texts(Canvas& canvas, const TextRenderer& text) const {
    const float fx = frame_->rect.x0, fy = frame_->rect.y0;
    const std::array<std::pair<int, int>, 3> labels{{{1, kLineContinue}, {2, kLineRestart}, {3, kLineExit}}};
    for (const auto& [id, line] : labels)
        if (const FrameBox* b = box(id)) {
            const std::string s = locale_ ? locale_(line) : std::string();
            shadowed(canvas, text, {s, fx + b->rect.x0, fy + b->rect.y0});
        }
    const std::array<float, 3> v{volumes_.effects, volumes_.music, volumes_.speech};
    // Centred: x + w / 2 in whole pixels.
    const auto centred = [&](int id, std::string_view s) {
        if (const FrameBox* b = box(id))
            shadowed(canvas, text,
                     {s, fx + b->rect.x0 + std::trunc(b->rect.width() * 0.5f), fy + b->rect.y0, kUiTextColour,
                      TextAlign::Center});
    };
    for (size_t i = 0; i < kVolumeRows.size(); ++i) {
        centred(kVolumeRows[i].caption_box, kVolumeRows[i].caption);
        centred(kVolumeRows[i].number_box, std::to_string(volume_mark(v[i])));
    }
}

void MissionMenu::draw_game_over_texts(Canvas& canvas, const TextRenderer& text) const {
    const float fx = frame_->rect.x0, fy = frame_->rect.y0;
    if (const FrameBox* b = box(1); b && over_.portrait != kNoTexture)
        canvas.quad(over_.portrait, RectF::xywh(fx + b->rect.x0, fy + b->rect.y0, b->rect.width(), b->rect.height()),
                    RectF{0, 0, 1, 1}, 0xffffffff);
    if (const FrameBox* b = box(3))
        shadowed(canvas, text,
                 {over_text_.title, fx + b->rect.x0 + std::trunc(b->rect.width() * 0.5f), fy + b->rect.y0, kTitleColour,
                  TextAlign::Center});
    if (const FrameBox* b = box(2)) {
        TextStyle style;
        style.font = FontId::TextBlocks;
        style.colour = kUiTextColour;
        text.draw_block(canvas, over_text_.text,
                        RectF::xywh(fx + b->rect.x0, fy + b->rect.y0, b->rect.width(), b->rect.height()), style);
    }
}

void MissionMenu::draw(Canvas& screen, const TextRenderer& text) const {
    if (!is_open() || !frame_) return;
    const float fade = kind_ == MenuKind::Pause ? kPauseFadeSeconds : kGameOverFadeSeconds;
    const auto alpha = static_cast<uint32_t>(255.0 * kMenuDim * std::min(1.0, seconds_ / fade));
    ScaledCanvas canvas(screen, scale_);
    canvas.set_layer(kLayerDim);
    canvas.quad(kNoTexture, RectF::xywh(0, 0, scale_.width, scale_.height), {}, alpha << 24);
    canvas.set_layer(kLayerFrame);
    ui_.draw(canvas);
    canvas.set_layer(kLayerText);
    if (kind_ == MenuKind::Pause)
        draw_pause_texts(canvas, text);
    else
        draw_game_over_texts(canvas, text);
    canvas.set_layer(0);
}

void MissionMenu::debug_layers(std::vector<DebugLayer>& out) const {
    if (!is_open()) return;
    out.push_back({kind_ == MenuKind::Pause ? "Mission 0x34 pause menu" : "Mission 0x35 result screen", &ui_, true});
}

}  // namespace restta::ui::ingame

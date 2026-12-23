// Hauptmenü 0x23 (Belege in main_menu.h).
#include "ui/frontend/main_menu.h"

namespace restta::ui::frontend {

MainMenuScreen::MainMenuScreen(FrontEndContext& ctx) : FrontEndScreen(kKind, ctx) {}

void MainMenuScreen::on_open() {
    // Zeichenreihenfolge wie 0x52a000 (Widgets: zuerst angelegt, zuerst gezeichnet).
    add_frame(kFrameBackground, Anchor::TopLeft, nullptr, Buttons::Without);
    add_frame(kFrameFederalNetwork, Anchor::TopLeft, nullptr, Buttons::Without);
    select_ = add_frame(kFrameSelectOption, Anchor::BottomRight);

    ctx().campaign() = CampaignState{};  // 0x5bb1a4 = 0, Zug freigegeben
    // ContinueGame nur mit gültigem platoons/inplay.plt (file_exists, ini_uuid_check_4af3b0, dann fn_4af440).
    auto p = game_data::load_platoon(ctx().host().files(), game_data::kSlotInPlay);
    if (p) inplay_ = p.take();
    set_enabled(select_, kContinueGame, inplay_.has_value());
    enable(select_, kNewGame);  // 0x5d2230 ist immer 1 (Wurzel 0x4025f0)

    ctx().play_music(kMusicMainMenu);
}

void MainMenuScreen::on_close() {
    if (result() != kNewGame && result() != kGameOptions) ctx().stop_music();
}

void MainMenuScreen::on_click(int id) {
    if (id >= kContinueGame && id <= kTraining) leave(id);
}

void MainMenuScreen::draw(Canvas& canvas) const {
    FrontEndScreen::draw(canvas);
    const assets::B2dBitmap* title = ctx().bitmap(kFrameFederalNetwork, 1);
    if (inplay_) {
        const std::string text = format_line(ctx().line(kLineWelcomeBack), inplay_->lieutenant);
        draw_centered(canvas, text, {title}, {.shadow = Shadow::On});
    } else {
        draw_centered(canvas, ctx().line(kLineWelcome), {title}, {.shadow = Shadow::On});
    }
    // Versionszeile (0x52a238): string_draw_minus_width_538730 mit Schrift 1, x = 320 (0x43a00000),
    // y = 480 (0x55c964) - Wort 0 der Schrifttabelle (größte Glyphenhöhe), Farbe -1, ohne Schatten.
    const float y = 480.0f - static_cast<float>(ctx().host().text().line_height(FontId::TextBlocks));
    draw_text(canvas, version_line(), {320.0f, y}, {.align = TextAlign::Right, .colour = 0xffffffff});
}

std::string MainMenuScreen::version_line() {
    return format_line(kVersionFormat, kBuildVersion);
}

}  // namespace restta::ui::frontend

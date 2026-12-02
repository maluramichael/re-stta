// Hauptmenü 0x23 (Belege in main_menu.h).
#include "ui/frontend/main_menu.h"

namespace restta::ui::frontend {

MainMenuScreen::MainMenuScreen(FrontEndContext& ctx) : FrontEndScreen(kKind, ctx) {}

void MainMenuScreen::on_open() {
    // Zeichenreihenfolge wie 0x52a000 (Widgets: zuerst angelegt, zuerst gezeichnet).
    add_frame(kFrameBackground, Anchor::TopLeft, nullptr, false);
    add_frame(kFrameFederalNetwork, Anchor::TopLeft, nullptr, false);
    select_ = add_frame(kFrameSelectOption, Anchor::BottomRight);

    ctx_.campaign = CampaignState{};  // 0x5bb1a4 = 0, Zug freigegeben
    // ContinueGame nur mit gültigem platoons/inplay.plt (file_exists, ini_uuid_check_4af3b0, dann fn_4af440).
    auto p = game_data::load_platoon(ctx_.host.files(), game_data::kSlotInPlay);
    if (p) inplay_ = p.take();
    set_enabled(select_, kContinueGame, inplay_.has_value());
    set_enabled(select_, kNewGame, true);  // 0x5d2230 ist immer 1 (Wurzel 0x4025f0)

    ctx_.play_music(kMusicMainMenu);
}

void MainMenuScreen::on_close() {
    if (result() != kNewGame && result() != kGameOptions) ctx_.stop_music();
}

void MainMenuScreen::on_click(int id) {
    if (id >= kContinueGame && id <= kTraining) leave(id);
}

void MainMenuScreen::draw(Canvas& canvas) const {
    FrontEndScreen::draw(canvas);
    const assets::B2dBitmap* title = ctx_.bitmap(kFrameFederalNetwork, 1);
    if (inplay_) {
        const std::string text = format_line(ctx_.line(kLineWelcomeBack), inplay_->lieutenant);
        draw_centered(canvas, text, title, 0, 0, true);
    } else {
        draw_centered(canvas, ctx_.line(kLineWelcome), title, 0, 0, true);
    }
}

}  // namespace restta::ui::frontend

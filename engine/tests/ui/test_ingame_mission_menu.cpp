// Pause menu and result screen (ui/ingame/mission_menu.h).
#include "test.h"

#include "core/files.h"
#include "input_feed.h"
#include "ui/ingame/mission_menu.h"

#include <optional>
#include <string>

namespace restta {
namespace {

namespace ingame = ui::ingame;
using Feed = test_ui::InputFeed;
using B = ingame::MenuButton;

std::string fake_locale(int line) {
    return line == 466 ? "You have %d retries left" : "line " + std::to_string(line);
}

// The button under the pointer, pressed and released over three ticks.
std::optional<B> click(ingame::MissionMenu& menu, Feed& feed, B id, float factor) {
    const ui::Button* b = menu.button(id);
    REQUIRE(b != nullptr);
    const ui::RectF r = b->screen_rect();
    feed.move(static_cast<int>((r.x0 + r.x1) * 0.5f * factor), static_cast<int>((r.y0 + r.y1) * 0.5f * factor));
    std::optional<B> got = menu.tick(feed.frame());
    CHECK(!got);
    feed.left(true);
    got = menu.tick(feed.frame());
    CHECK(!got);
    feed.left(false);
    return menu.tick(feed.frame());
}

}  // namespace

TEST("ui: ingame pause menu volume steps") {
    CHECK_EQ(ingame::volume_mark(1.0f), 10);
    CHECK_EQ(ingame::volume_mark(0.3f), 3);
    CHECK_NEAR(ingame::volume_step(0.3f, 1), 0.4, 1e-6);
    CHECK_NEAR(ingame::volume_step(1.0f, 1), 1.0, 1e-6);
    CHECK_NEAR(ingame::volume_step(0.0f, -1), 0.0, 1e-6);
    CHECK_NEAR(ingame::volume_step(0.77f, -1), 0.7, 1e-6);
}

TEST("ui: ingame pause menu result screen texts") {
    ingame::GameOverView v;
    ingame::GameOverText t = ingame::game_over_text(v, fake_locale);
    CHECK_EQ(t.title, std::string("line 465"));
    CHECK_EQ(t.text, std::string("line 468"));
    v.result_line = "The bug got away";
    v.retries_left = 2;
    t = ingame::game_over_text(v, fake_locale);
    CHECK_EQ(t.text, std::string("The bug got away\n\nYou have 2 retries left"));
    v.lieutenant_dead = true;
    v.retries_left = 0;
    t = ingame::game_over_text(v, fake_locale);
    CHECK_EQ(t.title, std::string("line 464"));
    CHECK_EQ(t.text, std::string("line 467"));
}

TEST("ui: ingame pause menu buttons of Game.b2d by mouse and Escape (RESTTA_DATA)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    ingame::MissionMenu menu;
    REQUIRE(menu.load(fs, [](std::string_view) { return ui::TextureId{7}; }).ok());
    menu.set_locale(fake_locale);
    const ingame::HudScale scale{.factor = 2.0f, .width = 640.0f, .height = 480.0f};
    menu.layout(scale);
    Feed feed;
    feed.sampler.set_view(1280, 960);  // logical pixels: HUD units times the factor
    feed.sampler.set_cursor_area({0, 0, 1280, 960});

    menu.open_pause({.effects = 0.0f, .music = 0.5f, .speech = 1.0f});
    REQUIRE(menu.kind() == ingame::MenuKind::Pause);
    // All nine buttons of the frame, the arrows at the end of a scale are off.
    for (int id = 0; id <= static_cast<int>(B::SpeechMore); ++id) CHECK(menu.button(static_cast<B>(id)) != nullptr);
    CHECK(!menu.button(B::SfxLess)->enabled);
    CHECK(menu.button(B::SfxMore)->enabled);
    CHECK(!menu.button(B::SpeechMore)->enabled);
    for (const B id : {B::Resume, B::Restart, B::Exit, B::MusicLess, B::MusicMore})
        CHECK(click(menu, feed, id, scale.factor) == std::optional<B>(id));
    CHECK_EQ(menu.tooltip(), std::string("line 499"));  // 493 + 6, the pointer is still on MusicMore

    // Escape resumes on release.
    feed.key_down(platform::Key::Escape);
    CHECK(!menu.tick(feed.frame()));
    feed.key_up(platform::Key::Escape);
    CHECK(menu.tick(feed.frame()) == std::optional<B>(B::Resume));

    menu.open_game_over({.retries_left = 0});
    REQUIRE(menu.kind() == ingame::MenuKind::GameOver);
    CHECK(!menu.button(B::OverRetry)->enabled);
    for (const B id : {B::OverRestart, B::OverExit}) CHECK(click(menu, feed, id, scale.factor) == std::optional<B>(id));
    feed.key_down(platform::Key::Escape);
    (void)menu.tick(feed.frame());
    feed.key_up(platform::Key::Escape);
    CHECK(!menu.tick(feed.frame()));  // the result screen wants an answer
    menu.open_game_over({.retries_left = 1});
    CHECK(click(menu, feed, B::OverRetry, scale.factor) == std::optional<B>(B::OverRetry));

    menu.close();
    CHECK(!menu.is_open());
    CHECK(menu.button(B::OverExit) == nullptr);
}

}  // namespace restta

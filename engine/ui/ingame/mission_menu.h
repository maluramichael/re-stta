// The two dialogs of a running mission: the pause menu (class 0x34, pause_menu_message_52b9f0, draw
// options_sound_draw_52bf70) and the result screen of a failed mission (class 0x35, mission_result_message_530d80,
// draw widget_draw_531220). Frames "Pause" and "GameOver" of Game/Game.b2d (names_lists_create_403610 in the mission
// controller, frame table 0x584bf8, button names 0x584c20). Only layout, input and drawing here; what a button does
// is decided by the mission (app/mission_systems.cpp).
//
// Units are HUD units (ui/ingame/ui_scale.h): the original draws both frames pixel for pixel in the middle of the
// screen, the engine stretches them with the HUD.
#pragma once

#include "core/files.h"
#include "core/result.h"
#include "input/input_frame.h"
#include "ui/debug_ui.h"
#include "ui/frame_widget.h"
#include "ui/ingame/ui_scale.h"
#include "ui/screen.h"

#include <functional>
#include <optional>
#include <string>

namespace restta::ui::ingame {

inline constexpr std::string_view kGameB2dPath = "Game/Game.b2d";

// Ids of the buttons (table 0x584c20). The B2D names of 3 to 8 say UP for the left arrow; the handler 0x52b9f0
// lowers the volume on 3, 5, 7 and raises it on 4, 6, 8.
enum class MenuButton : int {
    Resume = 0,
    Exit = 1,
    Restart = 2,
    SfxLess = 3,
    SfxMore = 4,
    MusicLess = 5,
    MusicMore = 6,
    SpeechLess = 7,
    SpeechMore = 8,
    OverRestart = 9,
    OverRetry = 10,
    OverExit = 11,
};

std::span<const NameId> menu_button_names();

// Locale line of the tooltip: 493 + id for the pause menu and the result screen alike (message 0x82e).
inline constexpr int menu_tooltip_line(int id) {
    return 493 + id;
}

// The three volumes of the options (+0x2c, +0x30, +0x34), each 0 to 1.
struct MenuVolumes {
    float effects = 1.0f;
    float music = 1.0f;
    float speech = 1.0f;
};

// The number shown for a volume (format_scaled_int_528680): ftol(v * 10 + 0.5).
int volume_mark(float v);
// One click on an arrow: v +/- 0.1 (0x55c33c), rounded to tenths like set_flags4_by_scaled_value_528570 and kept in
// 0 to 1.
float volume_step(float v, int direction);

// What the result screen shows (0x530d80).
struct GameOverView {
    bool lieutenant_dead = false;     // reason 3 (else 2, objective failed)
    std::string result_line;          // text of the script, empty: the general line 468
    int retries_left = 0;             // 0: the retry button is grey and no line about retries
    TextureId portrait = kNoTexture;  // the lieutenant (box 1 of the frame)
};

// Title and text of the result screen from the locale lines (pure, for tests).
struct GameOverText {
    std::string title;
    std::string text;
};
using LocaleLines = std::function<std::string(int line)>;
GameOverText game_over_text(const GameOverView& view, const LocaleLines& locale);

enum class MenuKind : uint8_t { None, Pause, GameOver };

// Seconds of the fade to 70 % behind the dialog (input_dispatch_1014_p4_404210 with 0.7 and 0.4 or 1.2).
inline constexpr float kPauseFadeSeconds = 0.4f;
inline constexpr float kGameOverFadeSeconds = 1.2f;
inline constexpr float kMenuDim = 0.3f;

class MissionMenu {
public:
    MissionMenu();
    MissionMenu(const MissionMenu&) = delete;
    MissionMenu& operator=(const MissionMenu&) = delete;

    // Loads Game/Game.b2d; textures as for the HUD. Error: file or one of the two frames missing.
    Status load(const files::FileSystem& fs, const TextureLookup& textures, Diagnostics* diag = nullptr);
    bool loaded() const { return doc_.has_value(); }
    void set_locale(LocaleLines locale) { locale_ = std::move(locale); }
    // Scale of the HUD; places an open dialog anew.
    void layout(const HudScale& scale);

    void open_pause(const MenuVolumes& volumes);
    void open_game_over(GameOverView view);
    void close();
    MenuKind kind() const { return kind_; }
    bool is_open() const { return kind_ != MenuKind::None; }
    void set_volumes(const MenuVolumes& volumes);

    // One tick: hover, clicks and, in the pause menu, Escape (message 7 of 0x52b9f0: release resumes). The frame is
    // in logical pixels like the HUD gets it.
    std::optional<MenuButton> tick(const input::InputFrame& in);

    // Text of the tooltip under the pointer, empty without.
    const std::string& tooltip() const { return tooltip_; }

    // Dim, frame, buttons and texts on the logical canvas.
    void draw(Canvas& canvas, const TextRenderer& text) const;
    void debug_layers(std::vector<DebugLayer>& out) const;
    // The button with the id in the open dialog, nullptr without (tests).
    const Button* button(MenuButton id) const { return refs_.button(static_cast<int>(id)); }

private:
    void build(std::string_view frame);
    const FrameBox* box(int id) const;
    void draw_pause_texts(Canvas& canvas, const TextRenderer& text) const;
    void draw_game_over_texts(Canvas& canvas, const TextRenderer& text) const;

    std::optional<assets::B2dDocument> doc_;
    TextureLookup textures_;
    LocaleLines locale_;
    UiRoot ui_;
    FrameRefs refs_;
    const FrameWidget* frame_ = nullptr;
    HudScale scale_;
    MenuKind kind_ = MenuKind::None;
    MenuVolumes volumes_;
    GameOverView over_;
    GameOverText over_text_;
    std::string tooltip_;
    std::optional<MenuButton> clicked_;
    float seconds_ = 0.0f;  // since the dialog opened (fade)
};

}  // namespace restta::ui::ingame

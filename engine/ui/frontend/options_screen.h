// Options page 0x36 (entry_36_message_5270d0, draw callback 0x5276e0, options_video_menu_init_527f60), the wrench of
// the main menu. Frame "Options" of Interface.b2d; docs/engine/oberflaeche/optionen.md.
//
// The page edits a copy of the values. Volume arrows are heard at once (0x527f60 applies the copy to the sound).
// OK stores the copy, Cancel puts the old volumes back and stores nothing. DEVIATION: the original writes its copy on
// Cancel too (the destroy message runs options_apply_reinit_5286b0 for both buttons).
#pragma once

#include "ui/frontend/frontend_screen.h"

#include <vector>

namespace restta::ui::frontend {

class OptionsScreen final : public FrontEndScreen {
public:
    static constexpr int kKind = 0x36;
    static constexpr int kRows = 11;             // resolutions shown at once (OP_M0 to OP_M10)
    static constexpr int kSpeechSample = 0x3c;   // sound_play_dialogue_4f4c30 behind the dialogue arrows
    static constexpr Argb kSelectedColour = 0xffff0000;

    explicit OptionsScreen(FrontEndContext& ctx);
    void on_open() override;
    void on_close() override;
    void draw(Canvas& canvas) const override;

    const FrameRefs& frame() const { return frame_; }
    const OptionsValues& values() const { return values_; }

private:
    void on_click(int id) override;
    bool click_level(int id);
    bool click_volume(int id);
    bool click_resolution(int id);
    void refresh();
    void debug_lines(debug::Output& out) const;  // command "frontend"
    void draw_values(Canvas& canvas) const;
    void draw_resolutions(Canvas& canvas) const;

    FrameRefs frame_;
    OptionsValues before_;  // as opened, for Cancel and to store only real changes
    OptionsValues values_;
    std::vector<ScreenSize> sizes_;
    int first_ = 0;  // +0x1c: first resolution in the list
};

}  // namespace restta::ui::frontend

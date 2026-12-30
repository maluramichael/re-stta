// Pause menu and result screen of the running mission (app/mission_menu_flow.h).
#include "app/mission_menu_flow.h"

#include "core/log.h"
#include "game/units/preset_table.h"
#include "ui/cursor.h"

#include <algorithm>
#include <string>
#include <utility>

namespace restta::app {

namespace units = game::units;

namespace {

constexpr int kMissionRetries = 2;    // global_5b7e90_set77c(2) when the mission is created
constexpr int kResultMusicTrack = 2;  // sound_stream_play_4f5260(2) in 0x530d80

}  // namespace

MissionMenuFlow::MissionMenuFlow(Links links)
    : rt_(links.rt),
      services_(links.services),
      soldiers_(links.soldiers),
      controller_(links.controller),
      audio_(links.audio),
      close_views_(std::move(links.close_views)),
      set_cursor_(std::move(links.set_cursor)) {}

void MissionMenuFlow::load(const ui::ingame::HudScale& scale) {
    gfx::TextureRegistry* reg = services_.textures;
    if (const Status st = menu_.load(*services_.files, [reg](std::string_view p) { return reg->get_id(p); }); !st)
        log::warn("Pause menu: %s", st.error().c_str());
    if (const game_data::LocaleTable* loc = services_.locale)
        menu_.set_locale([loc](int line) { return std::string(loc->line(line)); });
    menu_.layout(scale);
}

void MissionMenuFlow::debug_layers(std::vector<ui::DebugLayer>& out) const {
    if (!menu_.is_open()) return;
    for (ui::DebugLayer& l : out) l.input = false;
    menu_.debug_layers(out);
}

void MissionMenuFlow::open_pause_menu() {
    if (!menu_.loaded() || menu_.is_open() || rt_.outcome() != mission::MissionOutcome::Running) return;
    menu_.open_pause(services_.volumes ? services_.volumes() : ui::ingame::MenuVolumes{});
    set_world_paused(true);
    set_cursor_(ui::kCursorDefault);
    log::info("Pause menu: open");
}

bool MissionMenuFlow::menu_tick(const input::InputFrame& in) {
    if (!menu_.is_open()) return false;
    const std::optional<ui::ingame::MenuButton> choice = menu_.tick(in);
    if (services_.set_tooltip) services_.set_tooltip(menu_.tooltip());
    if (choice) menu_choice(*choice);
    return true;
}

void MissionMenuFlow::menu_choice(ui::ingame::MenuButton choice) {
    using B = ui::ingame::MenuButton;
    if (choice >= B::SfxLess && choice <= B::SpeechMore) return change_volume(choice);
    log::info("Mission menu: button %d", static_cast<int>(choice));
    close_menu();
    switch (choice) {
        case B::Exit:
            rt_.request_end(mission::MissionOutcome::Aborted);
            break;
        case B::Restart:
        case B::OverRestart:
            rt_.request_end(mission::MissionOutcome::Restart);
            break;
        case B::OverExit:
            rt_.request_end(failed_);
            break;
        case B::OverRetry:
            if (!controller_) break;
            controller_->resume_mission();
            rt_.status() = controller_->status_view();
            if (audio_) (void)audio_->play_music(music_before_result_);
            break;
        default:
            break;  // Resume
    }
}

void MissionMenuFlow::change_volume(ui::ingame::MenuButton arrow) {
    ui::ingame::MenuVolumes v = services_.volumes ? services_.volumes() : ui::ingame::MenuVolumes{};
    const int i = static_cast<int>(arrow) - static_cast<int>(ui::ingame::MenuButton::SfxLess);
    float& target = i / 2 == 0 ? v.effects : i / 2 == 1 ? v.music : v.speech;
    target = ui::ingame::volume_step(target, i % 2 == 0 ? -1 : 1);
    if (services_.set_volumes) services_.set_volumes(v);
    menu_.set_volumes(v);
}

void MissionMenuFlow::close_menu() {
    menu_.close();
    if (services_.set_tooltip) services_.set_tooltip({});
    set_world_paused(false);
}

bool MissionMenuFlow::holds_failure() const {
    return services_.result_screen && menu_.loaded() && !rt_.end_requested() &&
           (rt_.status().outcome == mission::MissionOutcome::Lost ||
            rt_.status().outcome == mission::MissionOutcome::LieutenantDead);
}

void MissionMenuFlow::show_result_screen() {
    failed_ = rt_.status().outcome;
    close_views_();
    ui::ingame::GameOverView v;
    v.lieutenant_dead = failed_ == mission::MissionOutcome::LieutenantDead;
    if (services_.locale && rt_.status().result_line >= 0)
        v.result_line = std::string(services_.locale->line(rt_.status().result_line));
    v.retries_left = std::max(0, kMissionRetries - rt_.status().retries);
    v.portrait = leader_portrait();
    menu_.open_game_over(std::move(v));
    set_world_paused(true);
    if (audio_) {
        music_before_result_ = audio_->music_track();
        (void)audio_->play_music(kResultMusicTrack);
    }
}

ui::TextureId MissionMenuFlow::leader_portrait() {
    ui::TextureId id = ui::kNoTexture;
    rt_.units().for_each([&](const units::Unit& u) {
        if (!u.has(units::UnitLeader) || u.platoon_slot < 0 || static_cast<size_t>(u.platoon_slot) >= soldiers_.size())
            return;
        const auto& s = soldiers_[static_cast<size_t>(u.platoon_slot)];
        const auto faces = units::face_table();
        if (s && s->face >= 0 && s->face < static_cast<int>(faces.size()) && services_.textures)
            id = services_.textures->get_id(faces[static_cast<size_t>(s->face)].icon);
    });
    return id;
}

}  // namespace restta::app

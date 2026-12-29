#include "app/performance.h"

namespace restta::app {

bool performance_allowed(const CommandLine& cl, bool background) {
    return !background && !cl.headless && !cl.showcase && !cl.debug_interface() && cl.sweep == 0 && cl.shots.empty() &&
           cl.shot_ticks.empty() && cl.record_path.empty() && cl.replay_path.empty() && cl.record_video_path.empty();
}

void PerformanceDisplay::apply(const config::DisplaySettings& settings, bool allowed) {
    display_.set_level(settings.performance);
    display_.set_corner(settings.performance_corner);
    display_.set_allowed(allowed);
}

bool PerformanceDisplay::on_event(const platform::Event& e) {
    using platform::EventType;
    using platform::Key;
    if (e.type == EventType::FocusLost) ctrl_left_ = ctrl_right_ = holding_f11_ = false;
    if (e.type != EventType::KeyDown && e.type != EventType::KeyUp) return false;
    const bool down = e.type == EventType::KeyDown;
    if (e.key == Key::LeftCtrl) ctrl_left_ = down;
    if (e.key == Key::RightCtrl) ctrl_right_ = down;
    if (e.key != Key::F11) return false;
    if (!down) {
        const bool used = holding_f11_;
        holding_f11_ = false;
        return used;
    }
    if (e.repeat) return holding_f11_;
    holding_f11_ = display_.key(re::perf::kKey, ctrl_left_ || ctrl_right_);
    return holding_f11_;
}

}  // namespace restta::app

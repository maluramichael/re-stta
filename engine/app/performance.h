// Performance display of all our games (re/perf.h from anvil, playbook chapter 52): off, frames per second, or the
// detailed view; Ctrl+F11 goes to the next level. Drawn over the finished window picture (render/gl_overlay.h).
// The engine has no network game, so it shows frame rate and frame time only.
#pragma once

#include "app/command_line.h"
#include "config/settings.h"
#include "platform/platform.h"

#include <re/perf.h>

namespace restta::app {

// false in every run that produces pictures or runs unattended (tests, autopilot, recordings, comparisons).
bool performance_allowed(const CommandLine& command_line, bool background);

class PerformanceDisplay {
public:
    void apply(const config::DisplaySettings& settings, bool allowed);
    // true: the event was Ctrl+F11 (press, repeat or release) and the game must not see it.
    bool on_event(const platform::Event& e);
    re::perf::Display& display() { return display_; }
    const re::perf::Display& display() const { return display_; }

private:
    re::perf::Display display_;
    bool ctrl_left_ = false, ctrl_right_ = false;
    bool holding_f11_ = false;  // the F11 whose press was used up
};

}  // namespace restta::app

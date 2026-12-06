// Anzeige der Engine (Kopf in display_control.h). Platzhalter der Vorbereitung von Welle 9: verhält sich wie vor der
// Welle (Vollbild nur über [Display] Fullscreen bzw. --fullscreen, kein Alt+Enter, kein Fang). Umsetzung w9-anzeige.
#include "app/display_control.h"

#include <utility>

namespace restta::app {

platform::WindowMode start_window_mode(const config::DisplaySettings& d, const CommandLine& cl, bool background) {
    if (background) return platform::WindowMode::Windowed;
    return (d.fullscreen || cl.fullscreen) ? platform::WindowMode::Fullscreen : platform::WindowMode::Windowed;
}

bool mouse_capture_wanted(bool /*allowed*/, bool /*playing*/, bool /*armed*/, bool /*foreground*/,
                          bool /*minimized*/, bool /*background*/) {
    return false;
}

DisplayControl::DisplayControl(Links links) : links_(std::move(links)) {}

void DisplayControl::apply_start(const config::DisplaySettings& d, const CommandLine& /*cl*/) { settings_ = d; }

bool DisplayControl::on_event(const platform::Event& e) { return e.type == platform::EventType::DisplayToggle; }

void DisplayControl::frame(bool /*mission_playing*/, const render::DisplayRect& /*image*/) {}

void DisplayControl::register_debug(debug::Registry& /*reg*/) {}

}  // namespace restta::app

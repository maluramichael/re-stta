// Anzeige der Engine (Kopf in display_control.h): hier nur, was platform::Window braucht.
#include "app/display_control.h"

#include "core/log.h"

#include <utility>

namespace restta::app {

DisplayControl::DisplayControl(Links links) : links_(std::move(links)) {
    if (debug::Registry* r = debug::active()) register_debug(*r);
}

DisplayControl::~DisplayControl() {
    if (captured_ && links_.window) links_.window->set_mouse_clip(nullptr);
}

void DisplayControl::apply_start(const config::DisplaySettings& d, const CommandLine& cl) {
    settings_ = d;
    effective_ = effective_display(d, cl);
    if (display_) display_->set_options(render_options(effective_));
    if (!links_.window) return;
    const platform::WindowMode mode = start_window_mode(d, cl, links_.background);
    links_.window->set_window_mode(mode);  // ohne Änderung false, das ist kein Fehler
    log::info("Anzeige: Modus %s, Skalierung %s, Ränder %s, Mausfang %s",
              config::screen_mode_name(mode == platform::WindowMode::Windowed     ? config::ScreenMode::Window
                                       : mode == platform::WindowMode::Borderless ? config::ScreenMode::Borderless
                                                                                  : config::ScreenMode::Fullscreen),
              effective_.integer_scale ? "ganzzahlig" : "frei", config::border_style_name(effective_.borders),
              effective_.mouse_capture && !links_.background ? "im Einsatz" : "aus");
}

void DisplayControl::attach_display(render::Display& display) {
    display_ = &display;
    display.set_options(render_options(effective_));
}

void DisplayControl::set_window_shot(std::function<std::optional<std::string>(std::string_view)> shot) {
    window_shot_ = std::move(shot);
}

void DisplayControl::toggle() {
    if (!links_.window) return;
    const config::ScreenMode target = toggled_mode(links_.window->window_mode(), effective_.fullscreen_mode);
    if (!links_.window->set_window_mode(window_mode_of(target))) {
        log::warn("Alt+Enter: Moduswechsel nach %s gescheitert", config::screen_mode_name(target));
        return;
    }
    // Gewählt ist target, auch wenn exklusiv auf randlos zurückfiel: Beim nächsten Start wird es wieder versucht.
    effective_.mode = settings_.mode = target;
    effective_.fullscreen = settings_.fullscreen = target == config::ScreenMode::Fullscreen;
    log::info("Alt+Enter: Modus %s", config::screen_mode_name(target));
    if (links_.save) links_.save(settings_);
}

bool DisplayControl::on_event(const platform::Event& e) {
    if (e.type == platform::EventType::DisplayToggle) {
        if (!links_.background) toggle();
        return true;
    }
    arm_.on_event(e, image_);
    return false;
}

void DisplayControl::frame(bool mission_playing, const render::DisplayRect& image) {
    image_ = image;
    if (!links_.window) return;
    platform::Window& window = *links_.window;
    const bool fullscreen = window.window_mode() != platform::WindowMode::Windowed;
    // Minimiert prüft das Fenster selbst (set_mouse_clip fängt dann nicht und meldet vorher FocusLost).
    CaptureInputs in;
    in.allowed = effective_.mouse_capture;
    in.playing = mission_playing;
    in.armed = fullscreen;
    in.foreground = window.input().focused;
    in.background = links_.background;
    const bool wanted = arm_.update(in);
    int w = 0, h = 0;
    window.size(w, h);
    const auto rect = capture_rect(image, w, h);
    if (wanted && rect) {
        window.set_mouse_clip(rect->data());
        captured_ = true;
    } else if (captured_) {
        window.set_mouse_clip(nullptr);
        captured_ = false;
    }
}

DisplayReport DisplayControl::report() const {
    DisplayReport r;
    if (links_.window) {
        r.mode = links_.window->window_mode();
        links_.window->size(r.window_width, r.window_height);
    }
    r.image = image_;
    r.options = display_ ? display_->options() : render_options(effective_);
    if (display_) {
        r.logical_width = display_->logical_width();
        r.logical_height = display_->logical_height();
        r.image = display_->viewport();
    }
    r.capture_allowed = effective_.mouse_capture && !links_.background;
    r.capture_armed = arm_.armed();
    r.capture_active = captured_;
    return r;
}

void DisplayControl::register_debug(debug::Registry& reg) {
    reg_ = debug::Registration(
        reg, reg.add("display",
                     "display [shot PFAD]: Modus, Fenster, Faktor, Bildrechteck, Ränder, Mausfang; shot: Fenster mit "
                     "Rändern als PNG",
                     [this](const debug::Args& a, debug::Output& out) {
                         if (a.empty()) {
                             print_display_report(report(), out);
                             return debug::Outcome::done();
                         }
                         if (a.size() != 2 || a[0] != "shot") return debug::Outcome::failed("display [shot PFAD]");
                         if (!window_shot_) return debug::Outcome::failed("display shot: nicht verbunden");
                         const std::optional<std::string> path = window_shot_(a[1]);
                         if (!path) return debug::Outcome::failed("display shot: " + a[1] + " nicht geschrieben");
                         out.print("fenster -> %s", path->c_str());
                         return debug::Outcome::done();
                     }));
}

}  // namespace restta::app

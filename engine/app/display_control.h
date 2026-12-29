// Anzeige der Engine (seit der Vorbereitung von Welle 9, Handbuch 4 bis 8, 18 und 22, Entscheidungen 13.44 und 13.45;
// Umsetzung w9-anzeige).
//
// Aufgaben: Fenstermodus beim Start (restta.ini [Display] Mode, Startschalter --mode, --res; im Hintergrundmodus nie
// Vollbild), Alt+Enter (platform::EventType::DisplayToggle) zwischen Fenster und FullscreenMode mit Speichern in
// restta.ini, Mausfang im laufenden Einsatz (Handbuch 8: erst nach Klick in den Bildbereich scharf, frei bei
// Fokusverlust, Minimieren, Ziehen des Fensters, beim Wechsel ins Menü, in der Pause und bei Skripten), Debug-Befehl
// "display". Skalierung und Ränder rechnet render/display (re::fit aus common/; unscharfe Ränder im Renderer), diese
// Klasse reicht nur die Einstellungen dorthin.
//
// Reine Entscheidungen stehen inline in diesem Header und haben Tests ohne Fenster (Handbuch 22: getestet wird die
// Entscheidung, nie ClipCursor oder ein echter Moduswechsel). Die Klasse selbst ruft platform::Window; sie prüft
// restta_platformtest an einem unsichtbaren Fenster, weil restta_tests die Plattform mit Fenster nicht bindet.
#pragma once

#include "app/command_line.h"
#include "config/settings.h"
#include "core/debug_commands.h"
#include "platform/platform.h"
#include "render/display.h"

#include <algorithm>
#include <array>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace restta::app {

// Werte eines Laufs

// restta.ini mit den Startschaltern dieses Laufs (--mode vor dem alten --fullscreen vor Mode, --res, --integer,
// --borders, --mousecapture). Nur für den Lauf: gespeichert wird nie dieses Ergebnis.
inline config::DisplaySettings effective_display(const config::DisplaySettings& d, const CommandLine& cl) {
    config::DisplaySettings e = d;
    if (cl.mode)
        e.mode = *cl.mode;
    else if (cl.fullscreen)
        e.mode = config::ScreenMode::Fullscreen;
    e.fullscreen = e.mode == config::ScreenMode::Fullscreen;
    if (cl.res_width && cl.res_height) {
        e.width = *cl.res_width;
        e.height = *cl.res_height;
    }
    if (cl.integer_scale) e.integer_scale = *cl.integer_scale;
    if (cl.borders) e.borders = *cl.borders;
    if (cl.mouse_capture) e.mouse_capture = *cl.mouse_capture;
    return e;
}

// Größe des Startfensters ohne eigene Wahl (Handbuch 4): Weder --res noch eine andere Größe als die Vorgabe 640x480 in
// restta.ini, dann das größte ganze Vielfache davon, das auf den Bildschirm passt (scale aus platform::fitting_scale).
// Nie im Hintergrund, kopflos, im Schaufenster, mit Skript, Aufzeichnung oder Wiederholung (Läufe bleiben gleich).
// Eine ausdrückliche Größe 640x480 steht nur über --res; restta.ini kennt den Unterschied zur Vorgabe nicht.
inline std::optional<std::pair<int, int>> auto_start_size(const config::DisplaySettings& d, const CommandLine& cl,
                                                          bool background, int scale) {
    if (background || cl.headless || cl.showcase || cl.debug_interface() || !cl.record_path.empty() ||
        !cl.replay_path.empty())
        return std::nullopt;
    if (cl.res_width || cl.res_height) return std::nullopt;
    if (d.width != config::kMinWidth || d.height != config::kMinHeight || scale <= 1) return std::nullopt;
    return std::make_pair(config::kMinWidth * scale, config::kMinHeight * scale);
}

inline platform::WindowMode window_mode_of(config::ScreenMode m) {
    switch (m) {
        case config::ScreenMode::Window:
            return platform::WindowMode::Windowed;
        case config::ScreenMode::Borderless:
            return platform::WindowMode::Borderless;
        case config::ScreenMode::Fullscreen:
            return platform::WindowMode::Fullscreen;
    }
    return platform::WindowMode::Windowed;
}

// Fenstermodus aus Einstellung und Startschalter: --mode geht vor Mode; im Hintergrundmodus und im Schaufenster immer
// Fenster (nie Vollbild, Handbuch 31).
inline platform::WindowMode start_window_mode(const config::DisplaySettings& d, const CommandLine& cl,
                                              bool background) {
    if (background || cl.showcase) return platform::WindowMode::Windowed;
    return window_mode_of(effective_display(d, cl).mode);
}

// Vsync of this run. Never in speed mode, and never for a window nobody sees: with the display of a Mac switched off
// the buffer swap does not come back and the run stands still (RST-6673; assumed: SDL waits there for the display
// link).
inline bool start_vsync(const config::DisplaySettings& d, const CommandLine& cl, bool background) {
    return d.vsync && !background && !cl.no_vsync && !cl.speed_mode();
}

// Fenster dieses Laufs: Größe aus Width und Height bzw. --res, im Hintergrundmodus ohne Aktivierung, kopflos
// unsichtbar. Den Modus stellt DisplayControl::apply_start ein, darum nie fullscreen. Im Schaufenster steht es ohne
// Aktivierung (Alt+Enter und Vollbild sind damit aus, Window::set_window_mode) genau auf der Kachel aus
// -showcase-window (ohne den Schalter auf kDefaultShowcaseWindow); der Hintergrundmodus legt es dagegen nach hinten.
inline platform::WindowConfig start_window_config(const config::DisplaySettings& d, const CommandLine& cl,
                                                  bool background) {
    const config::DisplaySettings e = effective_display(d, cl);
    platform::WindowConfig wc;
    wc.width = e.width;
    wc.height = e.height;
    wc.fullscreen = false;
    wc.activate = !background && !cl.showcase;
    wc.visible = !cl.headless;
    if (cl.showcase && !background) {
        const ShowcaseWindow tile = cl.showcase_window.value_or(kDefaultShowcaseWindow);
        wc.placed = true;
        wc.x = tile.x;
        wc.y = tile.y;
        wc.outer_width = tile.width;
        wc.outer_height = tile.height;
    }
    return wc;
}

inline render::DisplayOptions render_options(const config::DisplaySettings& d) {
    render::DisplayOptions o;
    o.integer_scale = d.integer_scale;
    o.max_scale = d.max_scale;
    o.borders = d.borders == config::BorderStyle::Black ? render::Borders::Black : render::Borders::Blur;
    return o;
}

// Ziel von Alt+Enter: aus dem Fenster in den eingestellten Vollbildmodus (Vorgabe randlos), sonst zurück ins Fenster.
inline config::ScreenMode toggled_mode(platform::WindowMode now, config::ScreenMode fullscreen_mode) {
    if (now != platform::WindowMode::Windowed) return config::ScreenMode::Window;
    return fullscreen_mode == config::ScreenMode::Fullscreen ? config::ScreenMode::Fullscreen
                                                             : config::ScreenMode::Borderless;
}

// Mausfang

// Eingänge des Mausfangs (Handbuch 8 und 22, Pflichtfall 5).
struct CaptureInputs {
    bool allowed = false;     // MouseCapture bzw. --mousecapture
    bool playing = false;     // Einsatz läuft, keine Pause, kein Menü, keine Skriptfahrt
    bool armed = false;       // seit dem letzten Entschärfen ein Klick in den Bildbereich (im Vollbild immer)
    bool foreground = false;  // Fenster hat den Fokus
    bool minimized = false;
    bool background = false;  // Hintergrundmodus oder Debug-Skript
};

// Maus einfangen? Nur bei allem ja (und nicht minimiert, nicht im Hintergrund): true.
inline bool mouse_capture_wanted(const CaptureInputs& in) {
    return in.allowed && in.playing && in.armed && in.foreground && !in.minimized && !in.background;
}

// Scharf und entschärft aus Ereignissen und Spielzustand. Entschärfen löscht den Klick, sonst finge das nächste Bild
// sofort wieder (Handbuch 8).
class CaptureArm {
public:
    // image: Bildrechteck im Fenster. Linker oder rechter Klick darin schärft, FocusLost (auch beim Minimieren und
    // Ziehen des Fensters, platform.h) entschärft.
    void on_event(const platform::Event& e, const render::DisplayRect& image) {
        if (e.type == platform::EventType::FocusLost) {
            armed_ = false;
        } else if (e.type == platform::EventType::MouseDown &&
                   (e.button & (platform::MouseLeft | platform::MouseRight)) != 0 && e.x >= image.x && e.y >= image.y &&
                   e.x < image.x + image.width && e.y < image.y + image.height) {
            armed_ = true;
        }
    }
    // Je Bild. Der Wechsel vom Spiel ins Menü oder in die Pause entschärft; ein Klick dort (etwa "Weiter") schärft
    // wieder für die Rückkehr. frame.armed heißt hier Vollbild (randlos oder exklusiv), dann ohne Klick.
    bool update(const CaptureInputs& frame) {
        if (was_playing_ && !frame.playing) armed_ = false;
        was_playing_ = frame.playing;
        CaptureInputs in = frame;
        in.armed = armed_ || frame.armed;
        return mouse_capture_wanted(in);
    }
    bool armed() const { return armed_; }

private:
    bool armed_ = false;
    bool was_playing_ = false;
};

// Fangrechteck für Window::set_mouse_clip: Bild geschnitten mit dem Fensterinhalt (x, y, Breite, Höhe); leer: nichts.
inline std::optional<std::array<int, 4>> capture_rect(const render::DisplayRect& image, int window_w, int window_h) {
    const int x = std::max(image.x, 0), y = std::max(image.y, 0);
    const int w = std::min(image.x + image.width, window_w) - x, h = std::min(image.y + image.height, window_h) - y;
    if (w <= 0 || h <= 0) return std::nullopt;
    return std::array<int, 4>{x, y, w, h};
}

// Debug "display"

struct DisplayReport {
    platform::WindowMode mode = platform::WindowMode::Windowed;
    int window_width = 0, window_height = 0;
    int logical_width = 0, logical_height = 0;  // 0: unbekannt (keine Anzeige angehängt)
    render::DisplayRect image;
    render::DisplayOptions options;
    bool capture_allowed = false, capture_armed = false, capture_active = false;
};

// Zeilen "schlüssel: wert".
inline void print_display_report(const DisplayReport& r, debug::Output& out) {
    const char* mode = r.mode == platform::WindowMode::Windowed     ? "fenster"
                       : r.mode == platform::WindowMode::Borderless ? "randlos"
                                                                    : "vollbild";
    out.print("modus: %s", mode);
    out.print("fenster: %dx%d", r.window_width, r.window_height);
    if (r.logical_width > 0 && r.logical_height > 0) {
        out.print("logisch: %dx%d", r.logical_width, r.logical_height);
        out.print("faktor: %.3f", static_cast<double>(r.image.width) / r.logical_width);
    }
    out.print("bild: %d,%d %dx%d", r.image.x, r.image.y, r.image.width, r.image.height);
    out.print("ganzzahlig: %s", r.options.integer_scale ? "ja" : "nein");
    out.print("maxfaktor: %g", static_cast<double>(r.options.max_scale));
    const bool bars = r.image.x > 0 || r.image.y > 0 || r.image.x + r.image.width < r.window_width ||
                      r.image.y + r.image.height < r.window_height;
    out.print("ränder: %s", !bars ? "keine" : r.options.borders == render::Borders::Black ? "schwarz" : "unscharf");
    out.print("fang: erlaubt %s, scharf %s, aktiv %s", r.capture_allowed ? "ja" : "nein",
              r.capture_armed ? "ja" : "nein", r.capture_active ? "ja" : "nein");
}

// Klasse

class DisplayControl {
public:
    struct Links {
        platform::Window* window = nullptr;
        // restta.ini mit geändertem Modus schreiben (nach Alt+Enter); leer oder im Hintergrundmodus: nur im Speicher.
        std::function<void(const config::DisplaySettings&)> save;
        bool background = false;  // app::background_mode() oder Debug-Schnittstelle
    };

    // Meldet "display" an, wenn die Debug-Schnittstelle läuft (debug::active()).
    explicit DisplayControl(Links links);
    ~DisplayControl();  // gibt den Mausfang frei, solange das Fenster lebt
    DisplayControl(const DisplayControl&) = delete;
    DisplayControl& operator=(const DisplayControl&) = delete;
    DisplayControl(DisplayControl&&) = delete;
    DisplayControl& operator=(DisplayControl&&) = delete;

    // Nach dem Öffnen des Fensters: Modus nach start_window_mode, Werte für Alt+Enter und Fang merken.
    void apply_start(const config::DisplaySettings& d, const CommandLine& cl);
    // Anzeige des Renderers: bekommt Skalierung und Ränder dieses Laufs und liefert dem Debug-Befehl die logische
    // Größe. Ohne diesen Aufruf gelten die Vorgaben der Anzeige.
    void attach_display(render::Display& display);
    // Für "display shot PFAD": schreibt das Fenster samt Rändern und liefert den geschriebenen Pfad (leer: nicht
    // geschrieben). Ohne diesen Aufruf lehnt der Befehl "shot" ab.
    void set_window_shot(std::function<std::optional<std::string>(std::string_view path)> shot);
    // Je Ereignis vor der Eingabe. true: verbraucht (DisplayToggle). MouseDown im Bildbereich schärft den Fang,
    // FocusLost entschärft ihn.
    bool on_event(const platform::Event& e);
    // Je gezeichnetem Bild: Mausfang über platform::Window::set_mouse_clip nach mouse_capture_wanted; image ist das
    // Bildrechteck im Fenster (render::Display::viewport).
    void frame(bool mission_playing, const render::DisplayRect& image);

    // Debug-Befehl "display" (nur lesen): Modus, Fenstergröße, Faktor, Bildrechteck, Ränder, Fang (scharf, aktiv).
    void register_debug(debug::Registry& reg);

private:
    void toggle();
    DisplayReport report() const;

    Links links_;
    config::DisplaySettings settings_;   // wie in restta.ini; nur der Modus ändert sich (Alt+Enter)
    config::DisplaySettings effective_;  // mit den Startschaltern dieses Laufs
    render::Display* display_ = nullptr;
    render::DisplayRect image_;
    CaptureArm arm_;
    bool captured_ = false;
    std::function<std::optional<std::string>(std::string_view)> window_shot_;
    debug::Registration reg_;
};

}  // namespace restta::app

// Anzeige der Engine (seit der Vorbereitung von Welle 9, Handbuch 4 bis 8 und 22, Entscheidung 13.44; eingefroren,
// Umsetzung w9-anzeige in app/display_control.cpp, Platzhalter aus der Vorbereitung ohne Wirkung).
//
// Aufgaben: Fenstermodus beim Start (restta.ini [Display] Mode, Startschalter --mode, --res; im Hintergrundmodus nie
// Vollbild), Alt+Enter (platform::EventType::DisplayToggle) zwischen Fenster und FullscreenMode mit Speichern in
// restta.ini, Mausfang im laufenden Einsatz (Handbuch 8: erst nach Klick in den Bildbereich scharf, frei bei
// Fokusverlust, Minimieren, im Menü, in der Pause und bei Skripten), Debug-Befehl "display". Skalierung und Ränder
// rechnet render/display (re::fit aus common/, 10-%-Regel; unscharfe Ränder im Renderer), nicht diese Klasse.
//
// Reine Entscheidungen stehen als freie Funktionen hier und haben Tests ohne Fenster (Handbuch 22: getestet wird die
// Entscheidung, nie ClipCursor oder ein echter Moduswechsel im Test).
#pragma once

#include "app/command_line.h"
#include "config/settings.h"
#include "core/debug_commands.h"
#include "platform/platform.h"
#include "render/display.h"

#include <functional>

namespace restta::app {

// Fenstermodus aus Einstellung und Startschalter: --mode geht vor Mode; im Hintergrundmodus immer Fenster.
platform::WindowMode start_window_mode(const config::DisplaySettings& d, const CommandLine& cl, bool background);

// Maus einfangen (Handbuch 8 und 22, Pflichtfall 5)? allowed = MouseCapture bzw. --mousecapture; playing = Einsatz
// läuft, keine Pause, kein Menü, keine Skriptfahrt; armed = seit dem letzten Entschärfen ein Klick in den Bildbereich
// (im Vollbild immer); background = Hintergrundmodus oder Debug-Skript. Nur bei allem ja: true.
bool mouse_capture_wanted(bool allowed, bool playing, bool armed, bool foreground, bool minimized, bool background);

class DisplayControl {
public:
    struct Links {
        platform::Window* window = nullptr;
        // restta.ini mit geändertem Modus schreiben (nach Alt+Enter); leer oder im Hintergrundmodus: nur im Speicher.
        std::function<void(const config::DisplaySettings&)> save;
        bool background = false;  // app::background_mode() oder Debug-Schnittstelle
    };

    explicit DisplayControl(Links links);
    DisplayControl(const DisplayControl&) = delete;
    DisplayControl& operator=(const DisplayControl&) = delete;

    // Nach dem Öffnen des Fensters: Modus nach start_window_mode, Werte für Alt+Enter und Fang merken.
    void apply_start(const config::DisplaySettings& d, const CommandLine& cl);
    // Je Ereignis vor der Eingabe. true: verbraucht (DisplayToggle). MouseDown im Bildbereich schärft den Fang,
    // FocusLost entschärft ihn.
    bool on_event(const platform::Event& e);
    // Je gezeichnetem Bild: Mausfang über platform::Window::set_mouse_clip nach mouse_capture_wanted; image ist das
    // Bildrechteck im Fenster (render::Display::viewport).
    void frame(bool mission_playing, const render::DisplayRect& image);

    // Debug-Befehl "display" (nur lesen): Modus, Fenstergröße, Faktor, Bildrechteck, Ränder, Fang (scharf, aktiv).
    void register_debug(debug::Registry& reg);

private:
    Links links_;
    config::DisplaySettings settings_;
    bool armed_ = false;
    bool captured_ = false;
    debug::Registration reg_;
};

}  // namespace restta::app

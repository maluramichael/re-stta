// Hintergrundmodus für Testläufe (seit der Vorbereitung von Welle 9, Handbuch 18, Entscheidung 13.45).
//
// Ein: Umgebungsvariable RESTTA_BACKGROUND (jeder Wert außer leer und "0", re::background_mode aus common/) oder der
// Startschalter --background, der die Variable beim Start setzt (Engine-Konstruktor über platform::set_env), damit
// Kindprozesse (Launcher -> Engine, Testprogramm -> Engine) sie erben. --headless setzt sie ebenfalls.
//
// Wirkung (Umsetzung w9-anzeige, wo nicht anders gesagt): Fenster ohne Aktivierung hinter allen anderen bzw.
// unsichtbar, nie Vollbild, Alt+Enter wirkungslos, Maus nie einfangen, kein Ton, keine MessageBox, restta.ini nur mit
// --settings lesen und schreiben (sonst Werte nur im Speicher). Im Original-Modus (ohne Variable und Schalter) bleibt
// alles wie bisher.
#pragma once

#include "re/background.h"

namespace restta::app {

inline constexpr const char* kBackgroundEnv = "RESTTA_BACKGROUND";

inline bool background_mode() {
    return re::background_mode(kBackgroundEnv);
}

}  // namespace restta::app

// Routen laden (app/route.h): --script nimmt eine Datei NN_name.route oder einen Ordner mit solchen Dateien; der Leser
// übersetzt sie zu einem Debug-Skript, das die Engine statt einer Skriptdatei abarbeitet (Engine::open_debug).
//
// Umgebungsvariablen (Handbuch 30, wie RESTTA_BACKGROUND):
//   RESTTA_PLAY_FROM=<Abschnitt>  ab diesem Abschnitt spielen (Einstieg über den Spielstand des Vorgängers)
//   RESTTA_PLAY_TO=<Abschnitt>    nach diesem Abschnitt aufhören
//   RESTTA_PLAY_PROBE_GAPS=1      Zeilen hinter gap spielen; ein Durchlauf endet mit Exit-Code 21 (rot)
#pragma once

#include "app/route.h"

#include <string>

namespace restta::app {

inline constexpr const char* kPlayFromEnv = "RESTTA_PLAY_FROM";
inline constexpr const char* kPlayToEnv = "RESTTA_PLAY_TO";
inline constexpr const char* kPlayProbeGapsEnv = "RESTTA_PLAY_PROBE_GAPS";

// Ist path eine Route (Datei mit Endung .route) oder ein Ordner?
bool is_route_path(const std::string& path);
// Optionen aus der Umgebung (leer und "0" sind aus).
route::Options route_options_from_environment();
// Datei bzw. alle *.route im Ordner lesen und übersetzen. Nicht lesbar: Fehler im Plan.
route::Plan load_route(const std::string& path, const route::Options& options);

}  // namespace restta::app

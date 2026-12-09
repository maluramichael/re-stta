// Verben für Spezialaktionen in Routen (docs/autopilot.md 8 Nr. 6, Abschnitt 14): Heilen, Reparieren, Minen,
// Luftschlag, Snipe, Tarnung, Nuke, Nova-Bombe, Transportstein, Beacon, Trupp speichern und wählen, Benutzen. Jedes
// Verb löst dieselbe Eingabe aus wie der Spieler: die Taste des Sonderbefehls (0x727 mit a = 0 und dem Index des
// Befehls, input/bindings.h) und danach ein Klick auf das Ziel, oder die vorhandenen Verben der Route (weapon, attack,
// formation, move). Der Leser kennt nur die Eingabe; ob die Einheit den Befehl hat und was er bewirkt, entscheidet die
// Engine.
//
// Teil des Lesers (app/route_verbs.cpp ruft translate_special); nur Rechnung, Tests in
// tests/app/test_route_special.cpp.
#pragma once

#include "app/route_verbs.h"
#include "core/debug_commands.h"

#include <string>

namespace restta::app::route {

// Ist line ein Verb dieser Gruppe, schreibt die Funktion die Übersetzung oder den Fehler nach out und liefert true;
// sonst false und out bleibt unberührt.
bool translate_special(const debug::ParsedLine& line, Translation& out);

// Namen der Verben dieser Gruppe, "a, b, c" (für die Meldung "unbekanntes Verb").
std::string special_verb_names();

}  // namespace restta::app::route

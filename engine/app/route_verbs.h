// Die Verben einer Route und ihre Übersetzung in Befehle der Debug-Schnittstelle (Teil von app/route.h).
#pragma once

#include "app/help_counter.h"
#include "core/debug_commands.h"

#include <string>
#include <vector>

namespace restta::app::route {

// Eine Hilfe, die eine Zeile mit sich bringt; die Zeilennummer hängt der Aufrufer an.
struct Note {
    HelpKind kind = HelpKind::Insight;
    std::string what;
};

// Ergebnis für eine Zeile: die übersetzten Befehle, ihre Hilfen oder der Grund der Abweisung.
struct Translation {
    std::vector<std::string> script;
    std::vector<Note> helps;
    std::string error;  // nicht leer: kein Verb eines Spielers (script und helps gelten dann nicht)
};

// Zeile mit Verb (nicht gap und save: die gehören dem Leser des Abschnitts).
Translation translate_line(const debug::ParsedLine& line);

// Anführungszeichen um s, \ und " mit Rückstrich (debug::parse_line liest es wieder).
std::string quote_word(std::string_view s);

}  // namespace restta::app::route

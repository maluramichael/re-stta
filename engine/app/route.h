// Routen für den Autopiloten (Handbuch 30, Karte #3547, docs/autopilot.md): Dateien tests/playthrough/NN_name.route,
// eine je Abschnitt, zur Laufzeit gelesen (Änderungen ohne Neubau). Der Leser kennt nur Verben eines Spielers und
// weist alles andere ab; er übersetzt die Zeilen in die vorhandenen Befehle der Debug-Schnittstelle (docs/engine.md,
// "Debug-Schnittstelle") und baut daraus ein Skript für --script. Es gibt keinen zweiten Weg in die Spiellogik.
//
// Aufruf: restta.exe --script tests/playthrough[/NN_name.route] ... (Ordner oder einzelne Datei, app/route_host.h).
//
// Zeilen (# beginnt einen Kommentar, Leerzeilen zählen nicht; Wörter wie in debug::parse_line):
//   click NAME|X,Y|world:X,Y[,Z]|unit:NAME|field:N|item:NAME [right]
//                                                Klick auf ein sichtbares Widget (Name aus "ui"), einen
//                                                Bildschirmpunkt, einen Weltpunkt (Z: Höhe der Mitte des Ziels, ohne Z
//                                                der Boden), eine Figur nach ihrem Namen, das N-te Eingabefeld des
//                                                Bildschirms oder ein Gegenstand der Ausrüstungsseite nach dem Namen
//                                                seines Symbols (item:SUIT_SCOUT_2, item:WEAPON_MISSILE_0). Tasten der
//                                                HUD-Leiste (command_N, form_N, weapon_N) sind Widgets wie alle
//                                                anderen.
//   drag A B [left|right] [SCHRITTE]             Ziehen von Punkt A nach Punkt B (X,Y, world: oder unit:)
//   key NAME [TICKS]                             Taste (Namen wie --key), TICKS Ticks gehalten
//   type TEXT                                    Buchstaben, Ziffern und Leerzeichen als Tasten
//   select team|leader|special|rifles|squad:N    Auswahl wie die Tasten und Knöpfe der Leiste
//   move X,Y [F]  attack X,Y  formation N  behaviour normal|stealth|aggressive|berserk  weapon 1|2  hold  stop
//                                                Befehle des Spielers an die Auswahl (Weltpunkt in m)
//   heal|repair|medevac|airstrike|artillery|microrockets unit:NAME|world:X,Y[,Z]|X,Y
//   mines X,Y  detonate  cloak                   Spezialaktionen: Taste des Sonderbefehls, dann Klick auf das Ziel
//   snipe  look DX,DY|unit:NAME|X,Y,Z [TICKS]    sniper scope: open it, move the mouse in it (click shoots, right
//                                                click leaves)
//   spycam  fly forward|back|stop [TICKS]  pan DX,DY [TICKS]
//                                                spy cam: send it out (again: take it back), fly, turn
//   tech 1|2 [TARGET]  nuke 1|2 X,Y  transport X,Y  beacon X,Y  pickup X,Y  squad store|select N
//   use unit:NAME|world:X,Y,Z  pick unit:NAME|slot_N [unit:NAME|slot_N ...]
//                                                weitere Spielereingaben (app/route_special.h, docs/autopilot.md 14)
//   waitticks N                                  wait N logic ticks
//   waitfor text "X" [T] | waitfor ui NAME [T]   auf einen sichtbaren Text bzw. ein klickbares Widget warten
//   expect log "X" [T]                           Prüfung am Ende eines Abschnitts (Logzeile), zählt nicht als Hilfe;
//                                                like waitfor log it only sees lines of the current section (file)
//   step TEXT, shot PFAD, echo TEXT              Beschriftung (Schaufenster), Bild, Ausgabe
//   save off                                     keinen Spielstand nach diesem Abschnitt ablegen
//   gap MELDUNG                                  bekannte Lücke: der Abschnitt endet hier; Zeilen dahinter sind die
//                                                Probe (nur mit RESTTA_PLAY_PROBE_GAPS), sie enden mit einer Prüfung
//
// select and order verbs with no mission running (it has ended) are ignored, like input on the debrief screen.
//
// Als Hilfe gezählt (HelpKind::Insight, je Zeile eine): waitfor state und waitfor log (Zustand bzw. Log statt Bild),
// click mit Kennung statt Namen (Eingabefelder sind field:N), attack nearest:bug|bughole|structure (Zielsuche im
// Programm). Abgewiesen wird alles andere: state, units, objectives, nodes, team, teleport, god, waitcmd, quit,
// repeat/while/if (Ablaufsteuerung, die jede Abfrage einschmuggeln könnte), label:N und unit:ID als Ziel, unbekannte
// Verben. Der Einstieg mit -autopilot-from zählt als Direktstart.
//
// Nach jedem Abschnitt außer dem letzten der ganzen Strecke und außer einer Lücke legt der Lauf in der
// Kampagnenübersicht einen Spielstand ab (Platz LS_<n>, n aus der Nummer des Abschnitts) und lädt ihn sofort wieder.
// Jeder Abschnitt endet darum in der Übersicht (Knopf c4 aktiv) und beginnt dort. A green run
// from the start keeps these saves per section, -autopilot-from <section> loads the one of the section before through
// the main menu (app/route_states.h; same folder of the saves, same seed). A mission counts its ticks and milliseconds
// from its own first tick, so it plays the same from there, as long as the route counts its waits from the mission too:
// the first `waitfor` after `click LaunchTeam`, never the click (tools/test_scripts.py checks that).
//
// Nur Rechnung, ohne Fenster und ohne Spieldaten: Tests in tests/app/test_route.cpp und test_route_files.cpp.
#pragma once

#include "app/help_counter.h"

#include <string>
#include <string_view>
#include <vector>

namespace restta::app::route {

// Exit-Codes des Laufs (quit CODE des übersetzten Skripts; 3 und 4 sind Fehler und vorzeitiges Ende der Debug-
// Schnittstelle, 5 und 6 gehören --sweep, 124 der Wache der Tests).
inline constexpr int kExitGap = 20;        // der Lauf endet an einer bekannten Lücke (grün)
inline constexpr int kExitGapClosed = 21;  // Probe: der Abschnitt lief trotz Lücke durch, Zeile gap entfernen (rot)
// Plätze der Spielstände (Knöpfe LS_1 bis LS_10); der Platz eines Abschnitts dreht sich nach der Nummer.
inline constexpr int kSaveSlots = 10;

struct Source {
    std::string name;  // "02_c1m2", der Dateiname ohne ".route"
    std::string text;
};

struct Error {
    std::string where;  // "02_c1m2:14" bzw. der Abschnitt oder "route"
    std::string message;
    std::string text() const { return where + ": " + message; }
};

struct Options {
    std::string from;  // -autopilot-from: Abschnitt ("02", "2", "02_c1m2" oder "c1m2"), leer = der erste
    std::string to;    // -autopilot-to: letzter Abschnitt, leer = der letzte
    bool probe_gaps =
        false;  // RESTTA_PLAY_PROBE_GAPS: Zeilen hinter gap spielen (nur wo es welche gibt), Durchlauf ist rot
};

struct Plan {
    std::vector<std::string> sections;  // gespielte Abschnitte in Reihenfolge
    std::vector<std::string> script;    // das übersetzte Debug-Skript, eine Zeile je Eintrag
    std::vector<Error> errors;          // nicht lesbar oder kein Verb eines Spielers: dann ist script leer
    HelpCounter helps;                  // Hilfen der gespielten Zeilen und des Einstiegs
    std::string gap;                    // "NAME: MELDUNG", wenn der Lauf an einer Lücke endet (sonst leer)

    bool ok() const { return errors.empty(); }
    std::string text() const;  // script mit Zeilenumbrüchen
};

// "NN_name": zwei Ziffern, Unterstrich, Kleinbuchstaben, Ziffern, '_' oder '-'.
bool valid_section_name(std::string_view name);
// Nummer des Abschnitts aus dem Namen, -1 bei einem ungültigen Namen.
int section_number(std::string_view name);
// Platz des Spielstands nach dem Abschnitt mit dieser Nummer (1 bis kSaveSlots).
int save_slot(int section_number);

// Alle Quellen lesen und prüfen (auch die außerhalb von from bis to: ein Fehler fällt immer auf), dann das Skript der
// gewählten Abschnitte bauen. Die Quellen kommen in beliebiger Reihenfolge, gespielt wird nach dem Namen.
Plan make_plan(const std::vector<Source>& sources, const Options& options);

}  // namespace restta::app::route

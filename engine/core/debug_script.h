// Ablaufsteuerung der Debug-Skripte (Paket w9-autopilot, Entscheidung 13.46): Schleifen und Bedingungen über die
// Ausgaben der Abfragebefehle, dazu das stille Ausführen einer Abfrage (auch für den Befehl waitcmd).
//
// Syntax (eine Anweisung je Zeile, sonst die Regeln von debug::parse_line: Anführungszeichen, '#' Kommentar):
//
//   repeat N                                   N mal bis zum zugehörigen end (0 bis kMaxRepeat)
//     ...
//   end
//   while [not] cmd "BEFEHL" "TEXT" [MAX]      solange die Ausgabe von BEFEHL den TEXT (nicht) enthält; nach MAX
//     ...                                      Durchläufen (Vorgabe kDefaultLoopLimit) ist es ein Fehler
//   end
//   if [not] cmd "BEFEHL" "TEXT"
//     ...
//   else                                       wahlweise
//     ...
//   end
//
// Blöcke lassen sich beliebig schachteln. "Enthält" gilt wie bei waitfor je Zeile ohne Groß-/Kleinschreibung bei
// A bis Z. BEFEHL ist eine ganze Befehlszeile ("unit 12"; Anführungszeichen darin als \"), er läuft sofort und still:
// seine Ausgabe geht nicht ins Log, dort steht nur die Zeile der Bedingung mit "=> ja" bzw. "=> nein". BEFEHL darf
// nicht warten, nicht scheitern und nicht beenden, sonst bricht das Skript mit der Zeile ab (auch ein unbekannter
// Befehl: ein Schreibfehler fällt auf). Befehle des Einsatzes wie "team" gibt es nur im Einsatz: nach einem wartenden
// Befehl kann er zu Ende sein, dann vorher mit "state" fragen, z.B. if cmd "state" "einsatz: C1M2 läuft".
//
// Zwischen zwei Durchläufen einer Schleife vergeht ein Schritt des Abarbeiters (ein Bild, im Zeitraffer ein Tick):
// sonst hinge eine Schleife ohne wartenden Befehl in einem Bild fest und ihre Bedingung könnte sich nie ändern.
// Der Aufbau der Blöcke wird geprüft, bevor die erste Zeile der angehängten Zeilen läuft; Fehler nennen die Zeile.
//
// Einhängen in debug::Runner (core/debug_commands.*, macht die Integration): Runner hält ein Script statt seiner
// Zeilenliste, add_line ruft add, step holt je Schritt next(). Dieser Header braucht darum von debug_commands.h nur
// Vorwärtsdeklarationen und darf dort eingebunden werden.
#pragma once

#include "core/result.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace restta::debug {

class Registry;
class Output;
class Args;

inline constexpr int kDefaultLoopLimit = 10000;   // Durchläufe eines while ohne MAX
inline constexpr int kMaxRepeat = 100000;         // größtes N bzw. MAX
inline constexpr int kDefaultQueryTimeout = 900;  // Bilder bzw. Ticks von waitcmd (wie waitfor)

// Befehlszeile still ausführen und ihre Ausgabezeilen liefern. Fehler: Zeile nicht lesbar oder leer, Befehl unbekannt
// oder gescheitert, oder er will warten oder beenden.
Result<std::vector<std::string>> run_query(const Registry& registry, std::string_view command_line);
// Enthält eine der Zeilen text (ohne Groß-/Kleinschreibung bei A bis Z)?
bool any_line_contains(std::span<const std::string> lines, std::string_view text);

// Befehl "waitcmd "BEFEHL" "TEXT" [T]" an registry anmelden: warten, bis die Ausgabe von BEFEHL den TEXT enthält,
// höchstens T Schritte (Vorgabe kDefaultQueryTimeout). Ist BEFEHL beim Warten nicht mehr angemeldet (Einsatz zu Ende),
// läuft die Wartezeit weiter. Rückgabe: Registry::Handle. registry muss länger leben als ein laufendes Warten.
uint32_t add_waitcmd(Registry& registry);

// Ein Skript aus Zeilen mit Nummern und der Platz darin.
class Script {
public:
    enum class Kind : uint8_t {
        Done,     // nichts mehr da
        Command,  // text ist eine Befehlszeile (auch Leerzeilen und Kommentare)
        Yield,    // Ende eines Schleifendurchlaufs: einen Schritt warten, dann next() erneut
        Failed,   // text ist die Meldung (Aufbau der Blöcke, Bedingung, Grenze der Schleife)
    };
    struct Step {
        Kind kind = Kind::Done;
        int line = 0;  // Nummer der betroffenen Zeile, 0 ohne
        std::string text;
    };

    // Zeile hinten anhängen. Blöcke müssen in den Zeilen geschlossen sein, die vor dem nächsten next() anliegen.
    void add(int number, std::string_view text);
    // Der nächste Schritt. Bedingungen laufen hier selbst über registry und schreiben ihre Zeile nach out
    // (line_numbers: mit Nummer wie die Befehle eines Skripts). Nach Failed bleibt es dabei bis clear().
    Step next(const Registry& registry, Output& out, bool line_numbers);

    bool pending() const { return pc_ < lines_.size(); }
    int next_line() const { return pending() ? lines_[pc_].number : 0; }
    void clear();

private:
    enum class Op : uint8_t { Plain, Repeat, While, If, Else, End };
    struct Line {
        int number = 0;
        std::string text;
        Op op = Op::Plain;
        bool negate = false;
        int count = 0;        // repeat: N; while: MAX
        std::string command;  // Bedingung
        std::string needle;   // Bedingung
        size_t opener = 0;    // else, end: Zeile des Blockanfangs
        size_t other = 0;     // if: Zeile des else bzw. end
        size_t end = 0;       // Blockanfang und else: Zeile des end
    };
    struct Loop {
        size_t opener = 0;
        int count = 0;  // repeat: noch offene Durchläufe; while: begonnene
    };

    // Woran next() arbeitet: Register für Bedingungen, Ausgabe, Zeilennummern in der Ausgabe.
    struct Context {
        const Registry& registry;
        Output& out;
        bool line_numbers = false;
    };

    static Op op_of(std::string_view name);  // Blockbefehl nach Namen, sonst Plain
    bool check();                            // Zeilen ab checked_ lesen und Blöcke paaren; false: failure_ gesetzt
    bool check_block(Line& l, size_t i, const Args& a, std::vector<size_t>& open);
    bool check_repeat(Line& l, const Args& a);
    bool check_condition(Line& l, const Args& a);  // while, if
    bool check_else(Line& l, size_t i, const std::vector<size_t>& open);
    bool check_end(Line& l, size_t i, std::vector<size_t>& open);
    bool report_error(int line, std::string text);
    // Bedingung einer Zeile; nullopt: Abfrage gescheitert, failure_ gesetzt.
    std::optional<bool> evaluate(const Context& ctx, const Line& line);
    // Ein Platz weiter: Schritt für den Aufrufer, sonst nullopt und next() fährt bei pc_ fort.
    std::optional<Step> advance(const Context& ctx, size_t at, const Line& line);
    std::optional<Step> advance_while(const Context& ctx, size_t at, const Line& line);
    std::optional<Step> advance_end(const Line& line);

    std::vector<Line> lines_;
    std::vector<Loop> loops_;
    size_t pc_ = 0;
    size_t checked_ = 0;
    bool failed_ = false;
    Step failure_;
};

}  // namespace restta::debug

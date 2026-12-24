// Befehle der Debug-Schnittstelle (docs/engine.md, Abschnitt Debug-Schnittstelle; Wunsch 3.12.): Zerlegen
// einer Befehlszeile, Register name -> Handler, Ausgabe und ein Abarbeiter, der Zeilen Bild für Bild ausführt.
//
// Reine Logik ohne Fenster, Renderer und Dateien (getestet in tests/core/test_debug_commands.cpp). Die Engine setzt
// die Schnittstelle nur mit den Startschaltern --script oder --debug-dir zusammen (app/debug_console.h); ohne sie gibt
// es kein aktives Register und keine Kosten.
//
// Erweitern: Ein Paket hängt eigene Befehle an, ohne die Engine zu ändern. Es hält eine debug::Registration als
// Mitglied (meldet beim Zerstören ab) und meldet, wenn debug::active() ein Register liefert, mit
// debug::Registration(*r, r->add(name, usage, handler)) an. Der Handler bekommt debug::Args und debug::Output, schreibt
// mit out.line und liefert ein debug::Outcome (Beispiel: app/display_control.cpp).
//
// Der Handler läuft im Spielthread nach dem Zeichnen eines Bildes (vor dem swap). Im Normalfall liegt das zwischen
// zwei Ticks; beim Laden eines Einsatzes aber zeichnet MainLoop::loading_frame aus dem Ladeschritt heraus, dann läuft
// der Handler mitten im Tick, der lädt (Zustand halb aufgebaut). Er darf Zustand lesen und Eingaben über die Engine
// einspeisen, aber nicht zeichnen. Ein Handler, der auf etwas
// warten muss, liefert Outcome::pending; der Abarbeiter fragt dann je Bild nach.
//
// ABWEICHUNG von architektur.md 6 (keine Globals außer dem Log): debug::active() ist ein zweiter prozessweiter Zeiger.
// Grund: Pakete unterhalb von app sollen Befehle anhängen können, ohne dass jede Schnittstelle (FrontEndHost,
// MissionHost, ...) einen Debug-Einhänger bekommt. Gesetzt wird er nur von app::DebugConsole; ohne Schalter ist er
// nullptr.
#pragma once

#include "core/debug_script.h"
#include "core/log.h"
#include "core/result.h"

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace restta::debug {

// Punkt "X,Y" in logischen Pixeln.
struct Point {
    int x = 0, y = 0;
    bool operator==(const Point&) const = default;
};

// Ganze Zahl über das ganze Feld: dezimal mit Vorzeichen oder hexadezimal mit 0x. false bei Rest, leerem Feld oder
// Überlauf.
bool parse_int(std::string_view s, int& out);
// "X,Y" aus zwei ganzen Zahlen (parse_int, ohne Leerzeichen).
std::optional<Point> parse_point(std::string_view s);

// Argumente einer Befehlszeile (ohne den Befehlsnamen).
class Args {
public:
    Args() = default;
    void push(std::string word, bool quoted);

    size_t size() const { return words_.size(); }
    bool empty() const { return words_.empty(); }
    // Wort i, leer außerhalb.
    const std::string& operator[](size_t i) const;
    // Wort i stand in Anführungszeichen (dann ist es nie Zahl oder Punkt).
    bool quoted(size_t i) const;
    std::optional<int> integer(size_t i) const;
    std::optional<Point> point(size_t i) const;
    // Wörter ab i mit je einem Leerzeichen.
    std::string join(size_t from) const;

private:
    std::vector<std::string> words_;
    std::vector<bool> quoted_;
};

struct ParsedLine {
    std::string name;  // klein geschrieben; leer: Leerzeile oder Kommentar
    Args args;
};

// Eine Zeile zerlegen. Regeln: Wörter durch Leerzeichen oder Tabulator getrennt; ein Wort, das mit '"' beginnt, reicht
// bis zum nächsten '"' (darin \" und \\, andere Rückstriche bleiben, damit Windows-Pfade gehen); '#' am Anfang eines
// Worts beginnt einen Kommentar bis zum Zeilenende; '\r' am Ende und eine UTF-8-Kennung (BOM) am Anfang fallen weg.
// Fehler: Anführungszeichen ohne Ende, Zeichen direkt hinter dem schließenden Anführungszeichen.
Result<ParsedLine> parse_line(std::string_view line);

// Text cp1252 (Schrift, Locale) als UTF-8 für Log und Ausgabe; 0x80 bis 0x9f nach der Tabelle von Windows-1252,
// dort undefinierte Bytes als gleichnamiger Codepunkt.
std::string utf8_from_cp1252(std::string_view text);
// Enthält haystack needle, ohne Groß-/Kleinschreibung bei A bis Z? Leeres needle trifft immer.
bool contains_nocase(std::string_view haystack, std::string_view needle);

// Ausgabe eines Befehls. Jede Zeile geht sofort an die Senke (Log, Datei, Antwort des Live-Kanals) und bleibt in
// lines() für Tests.
class Output {
public:
    using Sink = std::function<void(std::string_view line, bool error)>;
    Output() = default;
    explicit Output(Sink sink) : sink_(std::move(sink)) {}

    void line(std::string_view text);   // Zeilenumbrüche im Text ergeben mehrere Zeilen
    void error(std::string_view text);  // als "FEHLER: text"
    void print(const char* fmt, ...) RESTTA_PRINTF(2, 3);

    const std::vector<std::string>& lines() const { return lines_; }
    bool has_error() const { return errors_ > 0; }
    void clear() {
        lines_.clear();
        errors_ = 0;
    }

private:
    void emit(std::string_view text, bool error);
    Sink sink_;
    std::vector<std::string> lines_;
    int errors_ = 0;
};

// Ergebnis eines Handlers.
class Outcome {
public:
    enum class Kind : uint8_t { Done, Pending, Failed, Quit };

    static Outcome done() { return Outcome(Kind::Done); }
    // Fehler: der Abarbeiter schreibt "FEHLER: message"; ein Skript bricht ab.
    static Outcome failed(std::string message);
    // Ende der Engine mit Exit-Code code.
    static Outcome quit(int code);
    // Warten: poll() wird ab dem nächsten Bild einmal je Bild gefragt; true beendet das Warten. Nach timeout_frames
    // Bildern ohne true ist es ein Fehler "Zeitüberschreitung ... what" (timeout_frames <= 0: ohne Grenze).
    static Outcome pending(std::function<bool()> poll, int timeout_frames, std::string what);
    // Warten über genau n Bilder (wait N); n <= 0 ist done().
    static Outcome frames(int n);

    Kind kind() const { return kind_; }
    const std::string& message() const { return message_; }
    int code() const { return code_; }
    int timeout_frames() const { return timeout_; }
    bool poll() const { return poll_ ? poll_() : true; }

private:
    explicit Outcome(Kind k) : kind_(k) {}
    Kind kind_;
    std::string message_;  // Fehlertext bzw. Beschreibung des Wartens
    int code_ = 0;
    int timeout_ = 0;
    std::function<bool()> poll_;
};

using Handler = std::function<Outcome(const Args& args, Output& out)>;

// Register der Befehle. Namen ohne Groß-/Kleinschreibung; ein später angemeldeter Name verdeckt einen früheren, bis er
// abgemeldet wird.
class Registry {
public:
    using Handle = uint32_t;  // 0 = keiner

    // usage: eine Zeile für "help", beginnend mit dem Aufruf, z.B. "click NAME|ID|X,Y [right]: ...".
    Handle add(std::string_view name, std::string_view usage, Handler handler);
    void remove(Handle handle);
    const Handler* find(std::string_view name) const;

    struct Info {
        std::string name, usage;
    };
    // Alle sichtbaren Befehle nach Namen sortiert.
    std::vector<Info> list() const;

    // Ziele "art:name" (Vorbereitung Welle 6)
    // Pakete melden Arten von Klickzielen an, die click, drag und waitfor ui auflösen (z.B. "unit:Reid" oder "unit:12"
    // zur Bildschirmlage einer Einheit, "world:300,150" zu einem Punkt der Karte). Der Resolver bekommt den Teil nach
    // dem Doppelpunkt und liefert den Punkt in logischen Pixeln oder leer mit Grund in error (nicht im Bild,
    // unbekannt). Später angemeldete Arten verdecken frühere gleichen Namens; remove(handle) meldet auch Ziele ab.
    using TargetResolver = std::function<std::optional<Point>(std::string_view name, std::string& error)>;
    Handle add_target(std::string_view kind, std::string_view usage, TargetResolver resolver);
    // word = "art:name". kind_known: die Art ist angemeldet (sonst ist word kein Ziel dieser Form und der Aufrufer
    // versucht die übrigen Formen). Leer bei unbekannter Art oder Fehler des Resolvers (Grund in error).
    std::optional<Point> resolve_target(std::string_view word, std::string& error, bool& kind_known) const;
    // Angemeldete Arten mit Aufruf (für help).
    std::vector<Info> targets() const;

private:
    struct Entry {
        Handle handle = 0;
        std::string name;
        std::string usage;
        Handler handler;
    };
    struct Target {
        Handle handle = 0;
        std::string kind;
        std::string usage;
        TargetResolver resolver;
    };
    std::vector<Entry> entries_;
    std::vector<Target> targets_;
    Handle next_ = 1;
};

// Abmeldung beim Zerstören (nur verschieben, nicht kopieren).
class Registration {
public:
    Registration() = default;
    Registration(Registry& registry, Registry::Handle handle) : registry_(&registry), handle_(handle) {}
    ~Registration() { reset(); }
    Registration(Registration&& o) noexcept : registry_(o.registry_), handle_(o.handle_) { o.registry_ = nullptr; }
    Registration& operator=(Registration&& o) noexcept {
        if (this != &o) {
            reset();
            registry_ = o.registry_;
            handle_ = o.handle_;
            o.registry_ = nullptr;
        }
        return *this;
    }
    Registration(const Registration&) = delete;
    Registration& operator=(const Registration&) = delete;
    void reset() {
        if (registry_) registry_->remove(handle_);
        registry_ = nullptr;
    }

private:
    Registry* registry_ = nullptr;
    Registry::Handle handle_ = 0;
};

// Aktives Register der laufenden Engine; nullptr ohne --script und --debug-dir. Nur im Spielthread benutzen.
Registry* active();
void set_active(Registry* registry);

// Arbeitet Befehlszeilen ab: je Aufruf von step (einmal je gezeichnetem Bild) alle Zeilen, bis eine wartet, scheitert
// oder die Engine beenden will. Ein Skript und der Live-Kanal haben je einen eigenen Abarbeiter. Schleifen und
// Bedingungen: core/debug_script.h.
class Runner {
public:
    enum class State : uint8_t { Idle, Waiting, Failed, Quit };

    // label: Herkunft für die Ausgabe ("Skript", "Live"); line_numbers: Zeilennummern in der Ausgabe (Skript).
    Runner(const Registry& registry, std::string label, bool line_numbers);

    // Text (mehrere Zeilen) bzw. eine Zeile hinten anhängen; die Nummerierung läuft weiter.
    void add_text(std::string_view text);
    void add_line(std::string_view line);

    // Ein Bild: Warten prüfen, dann Zeilen ausführen. Failed und Quit bleiben stehen bis clear().
    State step(Output& out);
    // Bricht ab, was noch aussteht (Fehlerzeile mit reason, Zustand Failed), z.B. wenn die Engine endet.
    void abandon(std::string_view reason, Output& out);
    void clear();  // alles verwerfen, Zustand Idle

    State state() const { return state_; }
    bool busy() const { return waiting_ || script_.pending(); }
    int quit_code() const { return quit_code_; }
    int line_number() const { return current_; }  // Zeile des zuletzt begonnenen Befehls (ab 1), 0 ohne
    const std::string& waiting_for() const;

private:
    void fail(Output& out, std::string_view text);
    // Warten aus einem früheren Bild: true, wenn es vorbei ist oder keins da war.
    bool poll_waiting(Output& out);
    void wait_for(Outcome o);
    // Eine Zeile des Skripts; true: weiter mit der nächsten im selben Bild.
    bool run(const Script::Step& line, Output& out);
    // Ergebnis eines Handlers; true: weiter mit der nächsten Zeile.
    bool finish(Outcome o, Output& out);
    std::string echo_text(const Script::Step& line) const;

    const Registry& registry_;
    std::string label_;
    bool line_numbers_ = false;
    Script script_;
    int numbered_ = 0;
    std::optional<Outcome> waiting_;
    int waited_ = 0;
    State state_ = State::Idle;
    int quit_code_ = 0;
    int current_ = 0;
};

}  // namespace restta::debug

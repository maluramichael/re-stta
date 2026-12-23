// Aufzeichnung und Wiederholung der Eingabe eines Einsatzes, Schnappschüsse mitten im Einsatz (seit der Vorbereitung
// von Welle 9, Entscheidung 13.43, Handbuch 29; Umsetzung w9-schnappschuss in app/replay.cpp).
//
// Ein Schnappschuss ist kein Speicherabbild aller Systeme, sondern die Wiederholung: Level, Saat, Zug und die
// Eingabe jedes Ticks seit dem ersten Tick des Einsatzes. Weil die Logik nur an Ticks, Saat und Eingabe hängt
// (architektur.md 4, 13.12), ergibt die Wiederholung denselben Zustand; geladen wird im Zeitraffer bis zum letzten
// aufgezeichneten Tick, danach geht es normal weiter (Entwicklerformat, ohne Gegenstück im Original). Der Test auf
// Determinismus vergleicht den Zustand (Debug-Befehl "simhash", w9-zeitraffer) nach Aufnahme in Echtzeit und nach
// kopfloser Wiederholung.
//
// Nicht in der Aufzeichnung: Befehle, die am Takt vorbei wirken (Autopilot select und order, teleport, god). Ein
// Einsatz, den ein Skript damit gesteuert hat, lässt sich nicht wiederholen.
//
// Datei (Text, UTF-8, Zeilen mit LF oder CRLF, '#' am Anfang eines Worts beginnt einen Kommentar):
//   restta-input 1
//   level C1M2
//   seed 1
//   training 0
//   platoon <Pfad oder ->       Rest der Zeile (Leerzeichen erlaubt, hier kein Kommentar)
//   area 640 480                 Cursorbereich der Aufnahme (logische Fläche des Einsatzes)
//   end <Tick>                   letzter aufgezeichneter Tick des Einsatzes (ab 1)
//   t <Tick> <Felder des Takts>  nur Takte, die sich vom vorigen unterscheiden oder Kanten, Text oder Rad haben
// Die sechs Kopfzeilen nach der ersten stehen vor dem ersten t, jede genau einmal. Takte ohne t-Zeile wiederholen den
// vorigen ohne Kanten (held_frame).
// Die Taktlänge (dt) steht in der Datei, die Wiederholung nimmt aber die der laufenden Uhr (dieselbe wie in FrameTime
// des Ticks); ihr Rauschen in den letzten Bits gilt beim Aufzeichnen nicht als Änderung.
//
// Felder einer t-Zeile als name=wert, jedes nur, wenn es von held_frame des vorigen Eintrags abweicht (beim ersten
// Eintrag von den Vorgaben von input::InputFrameData). Tastencodes hexadezimal (platform::Key), Listen mit Komma,
// "-" für die leere Liste:
//   down=, pressed=, released=   gehaltene Tasten und Kanten (Mengen, aufsteigend)
//   keys=                        Tastendrücke in der Reihenfolge des Eintreffens (mehrfach erlaubt)
//   mods=N                       input::Mod-Bits
//   pos=X,Y                      Spielcursor in logischen Pixeln
//   move=DX,DY, wheel=N          Rohbewegung und Rad dieses Takts
//   mb=, mbp=, mbr=              Maustasten gehalten, gedrückt, losgelassen (Bits)
//   text=                        Texteingabe als Hexbytes (cp1252)
//   dt=                          Taktlänge in Sekunden (kürzeste Form, die denselben double ergibt)
//   area=X,Y,B,H                 Cursorbereich
//   yz=, lost=, focus=           0 oder 1
#pragma once

#include "app/command_line.h"
#include "core/debug_commands.h"
#include "core/result.h"
#include "input/input_frame.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace restta::app {

struct InputLogHeader {
    int version = 1;
    std::string level;  // Name in der Leveltabelle
    uint32_t seed = 1;
    bool training = false;
    std::string platoon;  // --platoon der Aufnahme, leer = Vorgabe wie --mission
    int area_width = 640, area_height = 480;
};

struct InputLogEntry {
    uint64_t tick = 0;  // Tick des Einsatzes, 1 = erster Tick nach dem Laden
    input::InputFrameData frame;
};

struct InputLog {
    InputLogHeader header;
    std::vector<InputLogEntry> entries;  // aufsteigend nach tick
    uint64_t end_tick = 0;
};

// Error mit Zeilennummer bei jeder kaputten Zeile (nichts wird überlesen: eine halbe Eingabe ergäbe einen anderen
// Einsatz). format_input_log schreibt jeden Eintrag; parse(format(x)) == x.
Result<InputLog> parse_input_log(std::string_view source);
std::string format_input_log(const InputLog& log);

// Zustand, der ohne neue Eingabe im nächsten Takt gilt: ohne Kanten, Text, Rad, Rohbewegung und Fokusverlust.
input::InputFrameData held_frame(const input::InputFrameData& frame);
// Alle Felder gleich.
bool same_frame(const input::InputFrameData& a, const input::InputFrameData& b);

class ReplayControl {
public:
    struct Links {
        // Datei schreiben bzw. lesen (nativer Pfad); in der Engine über die Plattform, im Test Attrappen.
        std::function<bool(const std::string& path, const std::string& text)> write_file;
        std::function<std::optional<std::string>(const std::string& path)> read_file;
        // Pfad von "snapshot save" wie bei shot (DebugConsole::resolve_path). Leer: eigene Auflösung, "~/" als
        // Benutzerordner und relative Pfade ab dem Ordner von --script, sonst ab --debug-dir.
        std::function<std::string(std::string_view path)> resolve_path;
    };

    // Alle so viele Ticks des Einsatzes eine Logzeile "Eingabe: Einsatztick N" (nur während aufgezeichnet oder
    // wiederholt wird), damit Skripte mit waitfor log auf einen Tick warten können.
    static constexpr uint64_t kTickLogInterval = 300;

    ReplayControl(CommandLine cl, Links links);
    ReplayControl(const ReplayControl&) = delete;
    ReplayControl& operator=(const ReplayControl&) = delete;
    ReplayControl(ReplayControl&&) = delete;
    ReplayControl& operator=(ReplayControl&&) = delete;
    ~ReplayControl() = default;

    // Startablauf (Startschritt CommandLine, vor der Wahl des Einsatzes): liest --replay. Error, wenn die Datei fehlt
    // oder kaputt ist (der Start scheitert dann mit Exit-Code 1). Ohne --replay Ok und nullptr. Meldet die
    // Debug-Befehle am aktiven Register an (debug::active(), die Debug-Schnittstelle ist hier schon offen).
    Status load();
    // Kopf der geladenen Wiederholung (Level, Saat, Zug für den Start statt --mission, --seed, --platoon).
    const InputLogHeader* replay_header() const;

    // Einsatz beginnt bzw. endet (Kopf für die Aufnahme; beim Ende schreibt --record die Datei, ab dem zweiten
    // Einsatz eines Laufs mit "-2", "-3" vor der Endung). Wiederholt wird nur der erste Einsatz.
    void mission_started(const InputLogHeader& header);
    void mission_ended();

    // Phase Input: Takt aus der Abtastung; im Einsatz (in_mission) wird er aufgezeichnet bzw. bis zum Ende der
    // Wiederholung durch den aufgezeichneten ersetzt. tick ist der Tick der Spiel-Uhr; den Tick des Einsatzes zählt
    // die Klasse selbst ab dem ersten Takt nach mission_started. Hält die Wiederholung am Ende eine Taste, die die
    // Abtastung nicht hält, bekommt der erste Takt danach focus_lost (alles los, ohne Befehle auszulösen).
    input::InputFrame filter(const input::InputFrame& sampled, bool in_mission, uint64_t tick);
    // Wiederholung läuft noch (die Engine hält so lange den Zeitraffer, danach Speed des Laufs). Ab load() wahr,
    // falsch nach dem Takt end_tick oder wenn der wiederholte Einsatz vorher endet.
    bool replaying() const;

    // Debug-Befehle: "replay" (Zustand, nur lesen), "snapshot save PFAD" (bisherige Eingabe des Einsatzes als
    // Datei; ändert den Zustand nicht, darum auch ohne --dev). Aufgezeichnet wird ein Einsatz nur mit --record oder
    // wenn die Befehle bei seinem Beginn angemeldet sind (sonst kostet die Aufzeichnung nichts).
    void register_debug(debug::Registry& reg);

private:
    void finish_replay();
    // Teile von filter: Takt der Wiederholung (mit Ende und Flächenwarnung) bzw. der Abtastung (mit Loslassen nach
    // der Wiederholung).
    input::InputFrameData replayed_frame(const InputLog& replay, const input::InputFrame& sampled);
    input::InputFrameData live_frame(const input::InputFrame& sampled);
    void record(const input::InputFrameData& frame);
    bool write_log(const std::string& path, const InputLog& log) const;
    std::string resolve(std::string_view path) const;
    debug::Outcome snapshot_command(const debug::Args& args, debug::Output& out) const;

    CommandLine cl_;
    Links links_;
    std::optional<InputLog> replay_;
    InputLog record_;  // laufender bzw. letzter Einsatz
    bool in_mission_ = false;
    uint64_t mission_tick_ = 0;

    bool commands_registered_ = false;    // snapshot angemeldet
    bool recording_ = false;              // dieser Einsatz wird aufgezeichnet
    input::InputFrameData record_frame_;  // zuletzt aufgezeichneter Takt
    int records_written_ = 0;             // Dateien von --record in diesem Lauf

    bool replay_pending_ = false;  // geladen und noch nicht zu Ende
    bool replay_mission_ = false;  // der laufende Einsatz wird wiederholt
    bool area_warned_ = false;
    bool release_check_ = false;          // erster Takt nach der Wiederholung steht aus
    size_t replay_next_ = 0;              // nächster Eintrag
    input::InputFrameData replay_frame_;  // zuletzt gelieferter Takt der Wiederholung

    debug::Registration reg_replay_;
    debug::Registration reg_snapshot_;
};

}  // namespace restta::app

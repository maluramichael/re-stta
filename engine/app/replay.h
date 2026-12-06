// Aufzeichnung und Wiederholung der Eingabe eines Einsatzes, Schnappschüsse mitten im Einsatz (seit der Vorbereitung
// von Welle 9, Entscheidung 13.43, Handbuch 29; eingefroren, Umsetzung w9-schnappschuss in app/replay.cpp).
//
// Ein Schnappschuss ist kein Speicherabbild aller Systeme, sondern die Wiederholung: Level, Saat, Zug und die
// Eingabe jedes Ticks seit dem ersten Tick des Einsatzes. Weil die Logik nur an Ticks, Saat und Eingabe hängt
// (architektur.md 4, 13.12), ergibt die Wiederholung denselben Zustand; geladen wird im Zeitraffer bis zum letzten
// aufgezeichneten Tick, danach geht es normal weiter (Entwicklerformat, ohne Gegenstück im Original). Der Test auf
// Determinismus vergleicht den Zustand (Debug-Befehl "simhash", w9-zeitraffer) nach Aufnahme in Echtzeit und nach
// kopfloser Wiederholung.
//
// Datei (Text, UTF-8, Zeilen mit LF oder CRLF, '#' Kommentar):
//   restta-input 1
//   level C1M2
//   seed 1
//   training 0
//   platoon <Pfad oder ->
//   area 640 480                 Cursorbereich der Aufnahme (logische Fläche des Einsatzes)
//   end <Tick>                   letzter aufgezeichneter Tick des Einsatzes (ab 1)
//   t <Tick> <Felder des Takts>  nur Takte, die sich vom vorigen unterscheiden oder Kanten, Text oder Rad haben
// Das genaue Format der t-Zeilen legt die Umsetzung fest (alle Felder von input::InputFrameData); parse und format
// sind zueinander verlustfrei (Test).
#pragma once

#include "app/command_line.h"
#include "core/debug_commands.h"
#include "core/result.h"
#include "input/input_frame.h"

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace restta::app {

struct InputLogHeader {
    int version = 1;
    std::string level;    // Name in der Leveltabelle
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

Result<InputLog> parse_input_log(std::string_view text);
std::string format_input_log(const InputLog& log);

class ReplayControl {
public:
    struct Links {
        // Datei schreiben bzw. lesen (nativer Pfad); in der Engine über die Plattform, im Test Attrappen.
        std::function<bool(const std::string& path, const std::string& text)> write_file;
        std::function<std::optional<std::string>(const std::string& path)> read_file;
    };

    ReplayControl(const CommandLine& cl, Links links);
    ReplayControl(const ReplayControl&) = delete;
    ReplayControl& operator=(const ReplayControl&) = delete;

    // Startablauf (Startschritt CommandLine, vor der Wahl des Einsatzes): liest --replay. Error, wenn die Datei fehlt
    // oder kaputt ist (der Start scheitert dann mit Exit-Code 1). Ohne --replay Ok und nullptr.
    Status load();
    // Kopf der geladenen Wiederholung (Level, Saat, Zug für den Start statt --mission, --seed, --platoon).
    const InputLogHeader* replay_header() const;

    // Einsatz beginnt bzw. endet (Kopf für die Aufnahme; beim Ende schreibt --record die Datei).
    void mission_started(const InputLogHeader& header);
    void mission_ended();

    // Phase Input: Takt aus der Abtastung; im Einsatz (in_mission) wird er aufgezeichnet bzw. bis zum Ende der
    // Wiederholung durch den aufgezeichneten ersetzt. tick ist der Tick der Spiel-Uhr; den Tick des Einsatzes zählt
    // die Klasse selbst ab dem ersten Takt nach mission_started.
    input::InputFrame filter(const input::InputFrame& sampled, bool in_mission, uint64_t tick);
    // Wiederholung läuft noch (die Engine hält so lange den Zeitraffer, danach Speed des Laufs).
    bool replaying() const;

    // Debug-Befehle: "replay" (Zustand, nur lesen), "snapshot save PFAD" (bisherige Eingabe des Einsatzes als
    // Datei; ändert den Zustand nicht, darum auch ohne --dev).
    void register_debug(debug::Registry& reg);

private:
    CommandLine cl_;
    Links links_;
    std::optional<InputLog> replay_;
    InputLog record_;
    bool in_mission_ = false;
    uint64_t mission_tick_ = 0;
    debug::Registration reg_replay_;
    debug::Registration reg_snapshot_;
};

}  // namespace restta::app

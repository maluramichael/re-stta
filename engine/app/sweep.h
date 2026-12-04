// Durchlauf aller Einsätze (Startschalter --sweep [N], Entscheidung 13.19, Paket w7-ablauf). Eigener Testschalter
// ohne Gegenstück im Original: In einem Prozess lädt restta alle 25 Level der Leveltabelle 0x596478 in ihrer
// Reihenfolge, lässt jeden N Ticks laufen (Vorgabe 300) und beendet ihn dann mit Neustart (Ergebnis 4, Tabelle 3.7
// in docs/engine/start-schleife.md: Übergang wie nach LaunchTeam und neuer Einsatz), nach dem letzten endet das
// Programm mit Exit-Code 0.
//
// Gezählt wird ab dem ersten Tick der Szene (Phase E nach dem Entsperren durch die Wurzel), nicht ab Programmstart;
// Laden, Übergang und Schlussblende zählen nicht. Logzeilen:
//   vor dem Laden    "Durchlauf: Start i/25 NAME"
//   nach N Ticks     "Durchlauf: NAME fertig, N Ticks, Einheiten u (Strike-Team s, davon im Wegnetz w), Bugs b,
//                     Schaden d, Tote k, Fehler e"
//                    u lebende Einheiten, s lebende Soldaten des Strike-Teams (Partei Human, Platz im Zug), w davon
//                    mit Region im Wegnetz ("?" ohne Abfrage), b lebende Bugs, d Zahl der Ereignisse UnitDamaged,
//                    k Zahl der Ereignisse UnitKilled (beide seit dem ersten Tick), e Logzeilen der Stufe FEHLER seit
//                    der Startzeile
//   am Ende          "Durchlauf: 25 von 25 Einsätzen gelaufen"
//   Ladefehler       "Durchlauf: Ladefehler in NAME (i/25), Ende mit Exit-Code 5"
// Meldet die Steuerung vor N Ticks selbst einen Ausgang (Sieg, Niederlage), steht davor eine Zeile "... Skript meldet
// Ausgang ..." und der Einsatz endet ebenfalls mit Neustart; sonst ginge die Wurzel ins Front End und der Durchlauf
// stünde still.
//
// Kein Absturzschutz (13.19): keine Ausnahmen, keine strukturierten Ausnahmen; ein Absturz beendet den Lauf, die letzte
// Startzeile im Log nennt den Einsatz. Der Durchlauf erzwingt nur das Ende nach N Ticks und ist kein Prüfweg für Siege
// (13.13).
//
// Die Logik (Liste, Zähler, nächster Schritt) steht hier ohne Engine und ist testbar (tests/app/test_sweep.cpp). Die
// Engine verbindet sie (app/engine.cpp): Startschalter (Schritt CommandLine) -> start() wählt den ersten Level wie
// --mission; EngineMissionHost::make_scene -> mission_created; Einhänger der Phase E der Szene -> tick, bei true
// MissionRuntime::request_end(Restart); Abbau der Szene -> scene_closed; nach der Hauptschleife halt und exit_code.
#pragma once

#include "core/debug_commands.h"
#include "core/log.h"
#include "core/math.h"
#include "game/events.h"
#include "game/units/unit.h"
#include "mission/level_table.h"
#include "mission/mission_task.h"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace restta::app {

inline constexpr int kDefaultSweepTicks = 300;   // Vorgabe von --sweep ohne Zahl (13.19)
inline constexpr int kExitSweepLoadFailed = 5;   // ein Einsatz ließ sich nicht laden
inline constexpr int kExitSweepUnfinished = 6;   // Programmende vor dem letzten Einsatz (--frames, Fenster zu)

struct SweepLevel {
    std::string name;       // Name der Leveltabelle ("C1M1A")
    bool training = false;  // unter den Levelnamen der Trainingsknöpfe (mission::training_levels())
};
// Alle Einträge von levels in ihrer Reihenfolge; Training wie resolve_mission (ohne Groß-/Kleinschreibung).
std::vector<SweepLevel> sweep_levels(std::span<const mission::LevelEntry> levels,
                                     std::span<const std::string_view> training);

// Liegt p im Wegnetz (nav::NavMesh::region_at)? Leer: unbekannt.
using NavQuery = std::function<bool(vec3 p)>;

// Zählung der Einheiten am Ende eines Einsatzes (nur lebende).
struct SweepCounts {
    int units = 0;           // alle lebenden Einheiten
    int strike_team = 0;     // Partei Human mit Platz im Zug (platoon_slot >= 0, wie make_mission_result)
    int strike_in_nav = -1;  // davon im Wegnetz; -1 ohne Abfrage
    int bugs = 0;            // UnitKind::Bug
};
SweepCounts count_units(const game::units::UnitList& units, const NavQuery& in_nav);

// Ereignisse des laufenden Einsatzes seit seinem ersten Tick.
struct SweepEvents {
    uint32_t damaged = 0;  // UnitDamaged
    double damage = 0.0;   // Summe GameEvent::value der UnitDamaged
    uint32_t killed = 0;   // UnitKilled
};

// Was der Durchlauf von der Engine braucht. Leere Einträge: keine Wirkung (log: log::info).
struct SweepHooks {
    std::function<void(std::string_view line)> log;
    std::function<uint64_t()> errors;                 // Logzeilen der Stufe FEHLER seit Programmstart
    std::function<void(const SweepLevel& level)> select;  // nächsten Einsatz wählen (EngineFrontEndHost::preselect_mission)
    std::function<void()> quit;                       // Hauptschleife beenden
};

class Sweep {
public:
    enum class State : uint8_t {
        Waiting,  // Level gewählt, Szene noch nicht angelegt
        Loading,  // Szene angelegt (Startzeile geschrieben), noch kein Tick
        Running,  // Ticks zählen
        Ending,   // Ende verlangt, nächster Level gewählt, wartet auf den Abbau der Szene
        Done,     // alle Level gelaufen
        Failed,   // Ladefehler oder Ende von außen
    };

    // ticks_per_mission unter 1 wird zur Vorgabe 300.
    Sweep(std::vector<SweepLevel> levels, int ticks_per_mission, SweepHooks hooks);

    // Wählt den ersten Level (hooks.select). false ohne Level.
    bool start();
    // Szene des Einsatzes angelegt, vor dem ersten Ladeschritt: Startzeile, Zähler und Fehlerstand neu. Ein anderer
    // Name als erwartet ergibt eine Warnung im Log (gezählt wird trotzdem).
    void mission_created(std::string_view level);
    // Je Tick der Szene (Ende von Phase E): Ereignisse seit dem letzten Aufruf zählen, nach N Ticks oder bei einem
    // Ausgang der Steuerung (script_outcome != Running) Zeile "fertig" schreiben und den nächsten Level wählen.
    // Rückgabe true: Ende mit Neustart verlangen (MissionRuntime::request_end(Restart)). Nach dem letzten Level
    // schreibt der Durchlauf die Schlusszeile, ruft hooks.quit und liefert false.
    bool tick(const game::units::UnitList& units, const game::EventQueue& events, mission::MissionOutcome script_outcome,
              const NavQuery& in_nav);
    // Szene abgebaut (Destruktor). started: start() der Szene lief. Ohne verlangtes Ende ist das ein Ladefehler
    // (nicht gestartet) bzw. ein Ende von außen: Logzeile, hooks.quit, Exit-Code ungleich 0.
    void scene_closed(bool started);
    // Nach dem Ende der Hauptschleife: danach keine Meldungen mehr (Abbau beim Herunterfahren). Lief der Durchlauf
    // noch, Logzeile "abgebrochen" und Exit-Code kExitSweepUnfinished.
    void halt();
    // Exit-Code des Programms: loop_code, wenn alle Level gelaufen sind, sonst der Code des Fehlers.
    int exit_code(int loop_code) const;

    // ---------------------------------------------------------------- Abfragen
    State state() const { return state_; }
    bool active() const { return !halted_ && state_ != State::Done && state_ != State::Failed; }
    size_t index() const { return index_; }  // 0-basiert, Level des laufenden bzw. nächsten Einsatzes
    size_t total() const { return levels_.size(); }
    size_t finished() const { return finished_; }
    int ticks() const { return ticks_; }
    int target_ticks() const { return target_; }
    const SweepLevel* current() const { return index_ < levels_.size() ? &levels_[index_] : nullptr; }
    const SweepEvents& events() const { return events_; }
    uint64_t mission_errors() const;  // Fehlerzeilen seit der Startzeile des laufenden Einsatzes
    const std::vector<std::string>& early() const { return early_; }  // vom Skript vor N Ticks beendet

    // Zeilen "schlüssel: wert" für den Debug-Befehl sweep: aktiv, zustand, einsatz i/25, level, ticks, ziel_ticks,
    // fertig, fehler, schaden, tote.
    std::vector<std::string> debug_lines() const;

private:
    void log(std::string_view line) const;
    void fail(std::string_view line, int code);
    uint64_t errors_now() const { return hooks_.errors ? hooks_.errors() : 0; }

    std::vector<SweepLevel> levels_;
    int target_ = kDefaultSweepTicks;
    SweepHooks hooks_;
    State state_ = State::Waiting;
    size_t index_ = 0;
    size_t finished_ = 0;
    int ticks_ = 0;
    uint64_t cursor_ = 0;        // Leser der EventQueue des laufenden Einsatzes
    uint64_t errors_start_ = 0;  // Fehlerzeilen bei der Startzeile
    SweepEvents events_;
    std::vector<std::string> early_;
    std::string mission_;  // Name aus mission_created
    bool halted_ = false;
    int code_ = 0;  // Exit-Code bei Failed
};

const char* sweep_state_name(Sweep::State s);

// Debug-Befehl "sweep" (nur lesen, Entscheidung 13.13): Zeilen aus Sweep::debug_lines, ohne Durchlauf "aktiv: nein".
// sweep liefert den Durchlauf zur Zeit des Aufrufs (die Engine legt ihn erst im Startschritt CommandLine an).
debug::Registry::Handle register_sweep_debug(debug::Registry& registry, std::function<const Sweep*()> sweep);

// Zählt Logzeilen der Stufe Error über log::set_sink (threadsicher; der Ton-Thread loggt auch). Die Engine setzt die
// Senke nur ohne Debug-Schnittstelle; mit ihr zählt app::DebugConsole in ihrer eigenen Senke (der Log hat nur eine).
class LogErrorCounter {
public:
    static void sink(log::Level level, const char* text, void* user);
    uint64_t count() const { return errors_.load(std::memory_order_relaxed); }

private:
    std::atomic<uint64_t> errors_{0};
};

}  // namespace restta::app

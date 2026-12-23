// Einsatz-Task, Klasse 4 (Handler 0x4edb00, eingetragen in tables_register_all_4ed8e0; docs/engine/start-schleife.md
// 3.5 und 3.7, docs/engine/ki-missionen.md 3.1; Vorbereitung Welle 5). Eingefroren seit der Vorbereitung von Welle 5,
// Umsetzung Paket w5-einsatz (mission/mission_task.cpp). MissionHost setzt die Engine um (Paket w5-zusammenbau),
// MissionScene baut die Integration aus Welt, Terrain, Kamera und Eingabe (architektur.md 14 Verbindungen).
//
// Ablauf mit der Wurzel (game/flow.cpp): Ist der Übergang nach dem Front End eingeblendet (TransitionShown von 0x22),
// legt die Wurzel den Einsatz mit ab(0, 0) an und schickt danach TransitionNext an den Übergang. Der Einsatz lädt
// synchron in seinem Create (fn_4edb00) und zeichnet zwischen den Ladeschritten den kleinen Frame
// (MissionHost::loading_frame, frame_step_402410, 11 Aufrufe im Original). Den Balken des Ladebildschirms speist er
// über die Felder des Übergangs: TransitionFlagA = Zahl der Schritte, TransitionFlagB = erledigte Schritte
// (game::transition_swap_flag_a/b, ui/loading_screen.h). Nach TransitionNext des Übergangs hebt die Wurzel die Sperre
// des Einsatzes auf (receivers_unblock_538370) und blendet ein. Ende über finish(self, Ergebnis) an die Wurzel
// (Ergebnisse 0..4, game/flow.h; belegt von w5-einsatz: 0 Abbruch, 1 Ziele erreicht, 2 Ziele verfehlt, 3 Leutnant tot,
// 4 Neustart, Logzeilen 0x585048, 0x584fbc, 0x584f40, 0x584ee0, 0x584e74).
//
// Ergänzungen der Vorbereitung von Welle 6 (additiv, alle neuen virtuellen Funktionen mit Vorgabe, damit vorhandene
// Umsetzungen und Attrappen weiter bauen): MissionOutcome::LieutenantDead, MissionHost::add_tick (Tick unabhängig von
// Pause und Sperre), set_loading_text (Text 1 des Ladebildschirms je Abschnitt), begin_end_fade und end_fade_done
// (Schlussblende vor dem Ende). Umsetzung der Engine-Seite und der Nutzung im Task: Paket w6-zusammenbau.
#pragma once

#include "core/frame_clock.h"
#include "core/interp.h"
#include "core/result.h"
#include "core/tasks.h"
#include "input/input_frame.h"
#include "mission/level_table.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <string_view>

namespace restta::mission {

// Ausgang eines Einsatzes, wie ihn die Szene meldet. Running: läuft weiter.
// LieutenantDead (Ergebnis 3) seit der Vorbereitung von Welle 6, hinten angehängt (Werte der übrigen bleiben).
enum class MissionOutcome : uint8_t { Running, Won, Lost, Aborted, Restart, LieutenantDead };

// Ein Einsatz zur Laufzeit: Welt, Terrain, Kamera, Einheiten, Skript. Umsetzung bei der Integration (im Test eine
// Attrappe). Alle Aufrufe im Spielthread.
class MissionScene {
public:
    MissionScene() = default;
    MissionScene(const MissionScene&) = default;
    MissionScene& operator=(const MissionScene&) = default;
    MissionScene(MissionScene&&) = default;
    MissionScene& operator=(MissionScene&&) = default;
    virtual ~MissionScene() = default;

    // Ladeschritte in der Reihenfolge von fn_4edb00 (ki-missionen.md 3.1, welt-terrain.md 3.1). Der Task ruft
    // load_step(0) bis load_step(n - 1) und zwischen zwei Schritten MissionHost::loading_frame.
    virtual int load_step_count() const = 0;
    virtual std::string_view load_step_name(int step) const = 0;  // für das Log
    // Error: Der Einsatz bricht ab (Logzeile mit dem Grund, Ergebnis an die Wurzel wie bei Abbruch).
    virtual Status load_step(int step, Diagnostics* diag) = 0;
    // Nach dem letzten Ladeschritt, vor dem ersten Tick: Startpose der Kamera, Zwischenbilder zurücksetzen.
    virtual void start() = 0;

    // Je Tick, erst nach start(): Eingabe in Phase::Input, Welt in den Phasen WorldA bis WorldE (phase 0 bis 4).
    virtual void input(const input::InputFrame& in, const FrameTime& t) = 0;
    virtual void world_phase(int phase, const FrameTime& t) = 0;
    // Je gezeichnetem Bild (Zeichenebene Welt, vor Oberfläche, Blende und Mauszeiger).
    virtual void draw(const DrawTime& t) = 0;

    // Nach jedem Tick gefragt; ungleich Running beendet den Task mit dem Ergebnis aus outcome_result.
    virtual MissionOutcome outcome() const = 0;
};

// Was der Einsatz-Task von außen braucht. Umsetzung app::EngineMissionHost (w5-zusammenbau), im Test eine Attrappe.
class MissionHost {
public:
    MissionHost() = default;
    MissionHost(const MissionHost&) = default;
    MissionHost& operator=(const MissionHost&) = default;
    MissionHost(MissionHost&&) = default;
    MissionHost& operator=(MissionHost&&) = default;
    virtual ~MissionHost() = default;

    // Gewählter Einsatz: Levelname aus ui::frontend::FrontEndHost::mission_selected bzw. dem Kampagnenstand, als
    // Eintrag der Leveltabelle 0x596478. nullptr: keiner gewählt, der Task endet sofort mit Abbruch.
    virtual const LevelEntry* selected_level() const = 0;
    virtual bool training() const = 0;
    // Neue, noch nicht geladene Szene für den Einsatz; nullptr bei Fehler (Task endet mit Abbruch).
    virtual std::unique_ptr<MissionScene> make_scene(const LevelEntry& level) = 0;

    // Hauptschleife
    // MainLoop::loading_frame: ein Bild mit den Zeichnern (Ladebildschirm), ohne Eingabe, Zeitgeber und Welt.
    // false: Programm soll enden (Task bricht das Laden ab).
    virtual bool loading_frame() = 0;
    virtual void settle_clock() = 0;                 // frame_stats_warmup 0x533f50 nach dem Laden
    virtual void set_world_paused(bool paused) = 0;  // Global 0x5b18a8

    // Einhänger, solange der Task lebt (architektur.md 3). add_input schaltet zugleich den Empfänger der
    // Eingabe-Phase auf den Einsatz (Engine::set_input_receiver), remove schaltet zurück auf das Front End.
    using InputFn = std::function<void(const input::InputFrame& in, const FrameTime& t)>;
    using TickFn = std::function<void(const FrameTime& t)>;
    using DrawFn = std::function<void(const DrawTime& t)>;
    virtual uint32_t add_input(InputFn fn) = 0;
    virtual uint32_t add_world_phase(int phase, TickFn fn) = 0;  // phase 0..4 = app::Phase::WorldA..WorldE
    virtual uint32_t add_draw(DrawFn fn) = 0;                    // Ebene Welt, vor Oberfläche und Blende
    virtual void remove(uint32_t handle) = 0;
    // Je Tick auch bei angehaltener Welt und gesperrtem Einsatz (im Original der eigene Art-8-Zeitgeber des Einsatzes,
    // timer_add_537610; Pausenmenü 0x34, Schlussblende). Vorgabe: kein Einhänger (0).
    // Wert, weil die Umsetzungen die Funktion behalten.
    virtual uint32_t add_tick(TickFn fn) {  // NOLINT(performance-unnecessary-value-param)
        (void)fn;
        return 0;
    }

    // Übergang 0x3b der Wurzel (game::Flow::transition) für den Fortschritt; ungültig, wenn keiner läuft.
    virtual TaskId transition() const = 0;
    // Text 1 des Ladebildschirms je Abschnitt (fn_4edb00: Locale 0x415 bis 0x41e über den Übergang). Vorgabe: nichts.
    virtual void set_loading_text(int locale_line) { (void)locale_line; }
    // Schlussblende (input_dispatch_1014_5b7e88_4f2140: auf Schwarz in 0x5b7f10 = 1.0 s, danach FadeDone). true: die
    // Blende läuft, der Task wartet auf end_fade_done() und beendet sich erst dann. Vorgabe false: sofort beenden.
    virtual bool begin_end_fade(double seconds) {
        (void)seconds;
        return false;
    }
    virtual bool end_fade_done() const { return true; }

    // Log: Zeilen des Originals ohne Zeilenumbruch; checkpoint für Profiler-Marken.
    virtual void log_line(std::string_view line) = 0;
    virtual void checkpoint(std::string_view name) { (void)name; }
};

// Ergebnis an die Wurzel (b von ChildEnded) zu einem Ausgang; Werte nach game/flow.h (0..4), Zuordnung belegt
// w5-einsatz am Nachbau. Running ergibt -1 (kein Ende).
int64_t outcome_result(MissionOutcome outcome);

// Trägt Klasse 4 (game::kMissionClass) beim Kern ein (Teil von tables_register_all_4ed8e0). host muss länger leben
// als der Kern.
void register_mission_class(TaskKernel& kernel, MissionHost& host);

}  // namespace restta::mission

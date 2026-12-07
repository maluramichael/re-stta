// mission::MissionHost der Engine (Paket w5-zusammenbau), Zeichenebenen der Engine und Ladebildschirm des Übergangs.
//
// EngineMissionHost setzt mission::MissionHost (mission/mission_task.h, eingefroren) um, ohne Fenster testbar wie
// EngineFlowHost: Hauptschleife, Eingabe-Empfänger, Übergang, Szene und Log kommen als std::function-Einhänger
// (Links), die app::Engine mit MainLoop, Engine::set_input_receiver und game::Flow füllt. Ohne Einhänger hat ein
// Aufruf keine Wirkung (Rückgaben bei den einzelnen Funktionen).
//
//   selected_level   Wahl aus ui::frontend::FrontEndHost::mission_selected (EngineFrontEndHost merkt sie sich), als
//                    mission::level_by_name auf links().levels (Engine: mission::level_table(), 0x596478)
//   make_scene       links().make_scene; ohne Einhänger nullptr mit Logzeile. Die Szene (app/mission_scene, Welt,
//                    Terrain, Kamera, Eingabe) steckt die Integration von Welle 5 ein (architektur.md 14 Verbindungen)
//   loading_frame    MainLoop::loading_frame (frame_step_402410: Zeichner mit alpha 1, swap, flush)
//   add_input        eigener Empfänger der Eingabe-Phase: das erste add_input schaltet Engine::set_input_receiver
//                    auf den Einsatz, das remove des letzten Eingabe-Griffs zurück auf das Front End
//   add_world_phase  MainLoop::add_phase(Phase::WorldA + phase), phase 0..4
//   add_draw         Zeichenebene Welt: eine feste Ebene der Engine direkt nach Renderer::begin_frame und vor der
//                    Oberfläche ruft draw_world (MainLoop::add_draw hängte hinten an, nach end_frame)
//   remove           jeder Griff dieses Hosts (eigene Nummern, unabhängig von denen der MainLoop)
//   transition       game::Flow::transition (0x5b191c), ungültig ohne Übergang
//
// Zeichenebenen (add_draw_layers, Reihenfolge wie architektur.md 3 und renderer.md 3.2): begin_frame, Welt,
// Oberfläche, Ladebildschirm, Blende der Wurzel, Mauszeiger, end_frame, Bildschirmfoto, Testschalter.
//
// LoadingLayer: Ladebildschirm 0x3b (ui::LoadingScreen, Rahmen aus Interface/Interface.b2d), solange der Übergang der
// Wurzel lebt, mit apply(game::TransitionState) je Bild. Eigene Bildschirmverwaltung, weil die des Front Ends mit
// dem Task 0x22 endet; gezeichnet wird der Bildschirm direkt, ohne die Blende der Verwaltung (die Blende des
// Übergangs ist die der Wurzel, Ebene danach).
//
// Welle 6 (w6-zusammenbau), Engine-Seite der Ergänzungen an mission::MissionHost:
//   add_tick          links().add_phase(Phase::Input): die Eingabe-Phase läuft in jedem Tick, auch bei angehaltener
//                     Welt, und kennt keine Sperre des Kerns (im Original der eigene Art-8-Zeitgeber des Einsatzes,
//                     timer_add_537610(self, 1, 0, 1) in fn_4edb00; die Sperre hält ihn dort zurück, die Nutzer im
//                     Neubau entscheiden selbst, start-schleife.md 3.5.3)
//   set_loading_text  Text 1 des Übergangs (send_1115_to_5b191c_52c990(locale_get_string(Zeile), -1), 0x1115 an
//                     0x5b191c) über game::transition_set_text1 mit dem Text aus links().locale_text
//   begin_end_fade    Blende der Wurzel auf 0.0 in seconds (input_dispatch_1014_5b7e88_4f2140: 0x1014 an 0x5b1bb0,
//   end_fade_done     Dauer 0x5b7f10 = 1.0); fertig, wenn die Blende angehalten hat (fade_step Reached)
// Eingabe im Einsatz über den Eingabe-Task Klasse 2 (Entscheidung w6-zusammenbau, Beleg unten bei route_input): Das
// erste add_input setzt den Empfänger des Tasks (send_15_479fc0) auf deliver_input, die Engine reicht den InputFrame
// über route_input an InputTask::deliver (Sperre 0x5b1cd4, Cursorbereich 0x5b1cd0). Das Front End bleibt beim
// direkten Weg (EngineFrontEndHost::deliver_input), weil seine Bildschirmverwaltung Sperren selbst führt.
//
// Welle 7 (w7-ablauf): Ergebnis des Einsatzes (store_result, last_result, Logzeile, Debug-Befehl result) für die
// Nachbesprechung über FrontEndHost::last_mission_result.
#pragma once

#include "app/front_end_host.h"
#include "app/loop.h"
#include "core/debug_commands.h"
#include "core/files.h"
#include "core/frame_clock.h"
#include "core/interp.h"
#include "core/result.h"
#include "core/tasks.h"
#include "game/transition.h"
#include "game_data/platoon_file.h"
#include "input/input_frame.h"
#include "input/input_task.h"
#include "mission/level_table.h"
#include "mission/mission_result.h"
#include "mission/mission_task.h"
#include "ui/canvas.h"
#include "ui/loading_screen.h"
#include "ui/text.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace restta::ui {
class ScreenManager;
}

namespace restta::app {

// Empfänger der Eingabe-Phase je Tick (Engine::set_input_receiver): Front End oder Einsatz.
using InputReceiver = std::function<void(const input::InputFrame& in, const FrameTime& t)>;

class EngineMissionHost final : public mission::MissionHost {
public:
    struct Links {
        std::function<std::span<const mission::LevelEntry>()> levels;  // Engine: mission::level_table()
        // Szene des Einsatzes (Integration Welle 5: app/mission_scene, setzt mission::MissionScene um).
        std::function<std::unique_ptr<mission::MissionScene>(const mission::LevelEntry&)> make_scene;
        std::function<bool()> loading_frame;                    // MainLoop::loading_frame
        std::function<void()> settle_clock;                     // MainLoop::settle_clock
        std::function<void(bool)> set_world_paused;             // MainLoop::set_world_paused
        std::function<uint32_t(Phase, PhaseFn)> add_phase;      // MainLoop::add_phase
        std::function<void(uint32_t)> remove_phase;             // MainLoop::remove_phase
        std::function<void(InputReceiver)> set_input_receiver;  // Engine::set_input_receiver; leer = Front End
        std::function<TaskId()> transition;                     // game::Flow::transition
        std::function<void(std::string_view)> log;              // ohne: log::info
        std::function<void(std::string_view)> checkpoint;       // Profiler; ohne: Logzeile wie profile_checkpoint
        // Seit Welle 6 (w6-zusammenbau):
        TaskKernel* kernel = nullptr;                 // Übergang (Ladetext) und Blende der Wurzel; ohne: keine Wirkung
        std::function<std::string(int)> locale_text;  // Locale-Zeile (Engine: LocaleTable::line); ohne: leerer Text
        std::function<TaskId()> fade;                 // game::Flow::fade (0x5b1bb0); ohne: keine Schlussblende
        std::function<input::InputTask*()> input_task;     // Klasse 2 der Wurzel; ohne: Eingabe direkt an den Einsatz
        input::InputSampler* sampler = nullptr;            // für InputTask::deliver (Cursorbereich)
        std::function<void(int& w, int& h)> display_size;  // logische Fläche der Anzeige (Cursorbereich)
    };

    // front_end muss länger leben als der Host (Besitz: app::Engine).
    explicit EngineMissionHost(const EngineFrontEndHost& front_end);
    ~EngineMissionHost() override;
    EngineMissionHost(const EngineMissionHost&) = delete;
    EngineMissionHost& operator=(const EngineMissionHost&) = delete;

    Links& links() { return links_; }

    // ---------------------------------------------------------------- mission::MissionHost
    const mission::LevelEntry* selected_level() const override;
    bool training() const override;
    std::unique_ptr<mission::MissionScene> make_scene(const mission::LevelEntry& level) override;
    bool loading_frame() override;
    void settle_clock() override;
    void set_world_paused(bool paused) override;
    uint32_t add_input(InputFn fn) override;
    uint32_t add_world_phase(int phase, TickFn fn) override;  // 0 bei phase außerhalb 0..4
    uint32_t add_draw(DrawFn fn) override;
    void remove(uint32_t handle) override;
    TaskId transition() const override;
    void log_line(std::string_view line) override;
    void checkpoint(std::string_view name) override;
    // Seit Welle 6 (Header-Ergänzungen der Vorbereitung, Engine-Seite hier).
    uint32_t add_tick(TickFn fn) override;  // Phase::Input, auch bei Pause und Sperre
    void set_loading_text(int locale_line) override;
    bool begin_end_fade(float seconds) override;
    bool end_fade_done() const override;

    // ---------------------------------------------------------------- für die Engine
    // Zeichenebene Welt: alle angemeldeten Zeichner in Reihenfolge des Anmeldens.
    void draw_world(const DrawTime& t);
    // Eingabe-Phase, solange der Empfänger auf dem Einsatz steht: alle Eingabe-Empfänger des Einsatzes.
    void deliver_input(const input::InputFrame& in, const FrameTime& t);
    // Empfänger der Engine (set_input_receiver) im Einsatz: über den Eingabe-Task Klasse 2 (InputTask::deliver:
    // gesperrt nichts, sonst Cursorbereich und Empfänger), ohne Task direkt deliver_input. Beleg: Im Einsatz geht jede
    // Gerätenachricht über den Task 0x479580 an st_UserInput; set_input_locked_52cfe0 sperrt (0x5b1cd4 = 0) bei
    // Skriptfahrten der Kamera (camera_control_flag1_set_4f19e0) und gibt mit Empfänger und Cursorbereich wieder frei
    // (camera_control_end_4f1bc0: 0x5b1cd4 = 1, 0x5b1cd0 = 1, send_15_479fc0(0x5b7ed0)). C1M1A fährt die Kamera beim
    // Beginn 10 s (camera_control_setup_4f18b0); ohne Sperre über den Task könnte ein Prüflauf währenddessen
    // eingreifen.
    void route_input(const input::InputFrame& in, const FrameTime& t);
    // Gegenstück zu set_input_locked_52cfe0 für die Integration (Skriptfahrten der Kamera über ScriptHost): false
    // sperrt die Eingabe im Task, true gibt sie frei, lässt den Cursorbereich der Anzeige folgen und setzt den
    // Empfänger wieder auf den Einsatz. Rückgabe: ob sie vorher frei war (ohne Task: true, keine Wirkung).
    bool set_input_enabled(bool on);
    bool input_enabled() const;                          // ohne Task: true
    bool input_active() const { return input_active_; }  // Empfänger der Eingabe-Phase steht auf dem Einsatz
    size_t input_count() const;
    size_t draw_count() const;
    size_t phase_count() const;
    size_t tick_count() const;
    int loading_text_line() const { return loading_text_line_; }  // zuletzt gesetzte Zeile, -1 ohne
    bool end_fade_running() const { return end_fade_ && !end_fade_done(); }

    // ---------------------------------------------------------------- Ergebnis des Einsatzes (seit Welle 7, w7-ablauf)
    // Beim Ende eines Einsatzes (Ausgang ungleich Running, vor dem Abbau der Szene; Engine: MissionSceneServices::ended
    // mit MissionRuntime::result) merken und als Logzeile "Ergebnis des Einsatzes: ..." (mission_result_line)
    // schreiben. Das Front End liest es über FrontEndHost::last_mission_result (Engine: EngineFrontEndHost::Links::
    // last_mission_result = last_result). Im Original schreibt der Einsatz seinen Stand in die Kopie des Zugs (+0x304
    // des Front Ends, mission/mission_result.h).
    void store_result(mission::MissionResult result);
    // nullptr, solange in diesem Lauf kein Einsatz endete.
    const mission::MissionResult* last_result() const { return last_result_ ? &*last_result_ : nullptr; }
    // Debug-Befehl "result" (nur lesen, 13.13): mission_result_lines des letzten Ergebnisses, sonst "ergebnis: keins".
    debug::Registry::Handle register_debug(debug::Registry& registry);

private:
    enum class Kind : uint8_t { Input, Phase, Draw, Tick };
    struct Entry {
        uint32_t handle = 0;
        Kind kind = Kind::Draw;
        bool alive = true;
        uint32_t loop_handle = 0;  // Kind::Phase: Griff der MainLoop
        InputFn input;
        DrawFn draw;
    };
    size_t count(Kind kind) const;
    void compact();
    input::InputTask* task() const { return links_.input_task ? links_.input_task() : nullptr; }
    void hook_task(input::InputTask& t);

    const EngineFrontEndHost& front_end_;
    Links links_;
    std::vector<Entry> entries_;
    uint32_t next_handle_ = 1;
    int depth_ = 0;  // laufende Aufrufe (Abmelden währenddessen nur markieren)
    bool input_active_ = false;
    const input::InputTask* hooked_task_ = nullptr;  // Task, dessen Empfänger auf dem Einsatz steht
    FrameTime tick_time_;                            // Zeit des laufenden Ticks für den Empfänger des Tasks
    int loading_text_line_ = -1;
    bool end_fade_ = false;
    std::optional<mission::MissionResult> last_result_;
};

// Name eines Ausgangs für Log und Debug ("gewonnen", "verloren", "abgebrochen", "Neustart", "Leutnant tot", "läuft").
const char* mission_outcome_text(mission::MissionOutcome outcome);
// "Ergebnis des Einsatzes: LEVEL ausgang, n Soldaten (t tot), f Feinde tot, s s"
std::string mission_result_line(const mission::MissionResult& result);
// Zeilen "schlüssel: wert" für den Debug-Befehl result: level, ausgang, grund, training, sekunden, soldaten, tote,
// feinde_tot, dann je Soldat eine Zeile "soldat: platz P einheit U typ T lebt ja|nein leutnant ja|nein gesundheit
// H/M abschüsse K schüsse S".
std::vector<std::string> mission_result_lines(const mission::MissionResult& result);

// ---------------------------------------------------------------- Zug des Einsatzes

// Spielstand, den der Einsatz lädt (fn_4edb00: fn_4af440(0x5bb1a8); im Training schreibt das Front End vorher
// platoons/training.plt aus der Vorlage, sonst gilt platoons/inplay.plt der Kampagne, game_data/platoon_file.h).
int mission_platoon_slot(bool training);
struct MissionPlatoon {
    game_data::PlatoonFile file;
    bool from_preset = false;  // aus der Vorlage erzeugt (training.plt fehlt)
    std::string source;        // Pfad bzw. "Vorlage 0" für das Log
};
// Zug für --mission und das Laden des Einsatzes: der Spielstand nach mission_platoon_slot über fs (eigene Stände nach
// 13.14 zuerst); im Training ohne lesbares training.plt die Vorlage 0 aus training_preset (wie TR_1 über
// platoon_new_preset_4af160(0), 0x58bf4c). Error, wenn beides fehlt.
Result<MissionPlatoon> load_mission_platoon(const files::FileSystem& fs, bool training,
                                            const std::function<Result<game_data::PlatoonFile>()>& training_preset,
                                            Diagnostics* diag = nullptr);
// Fester Trupp (--platoon DATEI, seit der Vorbereitung von Welle 9): .plt an einem nativen Pfad statt training.plt
// bzw. inplay.plt. bytes ist der Inhalt der Datei (die Engine liest ihn), path nur für Fehler und das Log.
Result<MissionPlatoon> mission_platoon_from_bytes(std::span<const uint8_t> bytes, const std::string& path,
                                                  Diagnostics* diag = nullptr);

// ---------------------------------------------------------------- Zeichenebenen der Engine

// Die Ebenen eines Bildes in ihrer festen Reihenfolge. Leere Einträge werden nicht eingehängt.
struct DrawLayers {
    DrawFn begin_frame;  // Renderer::begin_frame
    DrawFn world;        // Welt: EngineMissionHost::draw_world (Kartenobjekte, Terrain, später Modelle)
    DrawFn surface;      // Oberfläche und HUD (FrontEndHost-Zeichner), danach Flush
    DrawFn loading;      // Ladebildschirm des Übergangs 0x3b (LoadingLayer)
    DrawFn fade;         // Blende der Wurzel (fadeblank.ppm)
    DrawFn cursor;       // Mauszeiger samt Tooltip
    DrawFn end_frame;    // Renderer::end_frame
    DrawFn shot;         // Bildschirmfoto (--shot)
    DrawFn scripted;     // Ereignisse der Testschalter (--click, --key)
};
// Hängt die Ebenen über add (MainLoop::add_draw bzw. TickRunner::add_draw) in der Reihenfolge von DrawLayers ein.
// Rückgabe: die Griffe in dieser Reihenfolge.
std::vector<uint32_t> add_draw_layers(const std::function<uint32_t(DrawFn)>& add, const DrawLayers& layers);

// ---------------------------------------------------------------- Ladebildschirm des Übergangs

class LoadingLayer {
public:
    // fs: Spieldateien (Interface/Interface.b2d); textures: Texturkennung je Spielpfad. Beide müssen länger leben.
    LoadingLayer(const files::FileSystem& fs, ui::TextureLookup textures);
    ~LoadingLayer();
    LoadingLayer(const LoadingLayer&) = delete;
    LoadingLayer& operator=(const LoadingLayer&) = delete;

    // Je Bild: Zustand des Übergangs (game::transition_state) und seine Id. Ein neuer Übergang baut den Bildschirm
    // neu (Rahmen und Texturen nach GraphicsReload frisch), nullptr gibt ihn frei. text: Schrift für die Zeilen
    // (nullptr ohne Schrift). Rückgabe: ob ein Ladebildschirm zu zeichnen ist.
    bool update(const game::TransitionState* state, TaskId transition, const ui::TextRenderer* text);
    // Zeichnet ihn auf canvas, gestreckt auf die logische Fläche w x h (0x52c760 rechnet mit Anzeige / 640 und / 480,
    // 0x55c6f0 und 0x55c968; im Front End also 1). Ohne aktiven Bildschirm nichts.
    void draw(ui::Canvas& canvas, int logical_width, int logical_height) const;

    bool active() const { return screen_ != nullptr; }
    const ui::LoadingScreen* screen() const { return screen_; }
    void clear();  // Bildschirm und Verwaltung freigeben (Herunterfahren, vor dem Freigeben der Texturen)

private:
    const files::FileSystem& fs_;
    ui::TextureLookup textures_;
    std::unique_ptr<ui::ScreenManager> manager_;
    ui::LoadingScreen* screen_ = nullptr;  // gehört manager_
    TaskId transition_;
};

// Canvas, der alle Lagen (Ziel, Beschneiden, Drehpunkt) um sx, sy streckt und an target weitergibt; UV, Farbe und
// Ebene bleiben. Für Bildschirme mit fester Fläche 640x480 auf einer größeren Anzeige (LoadingLayer::draw).
class ScaledCanvas final : public ui::Canvas {
public:
    ScaledCanvas(ui::Canvas& target, float sx, float sy) : target_(target), sx_(sx), sy_(sy) {}
    void quad(ui::TextureId texture, const ui::RectF& dst, const ui::RectF& uv, ui::Argb colour) override;
    void quad_rotated(ui::TextureId texture, const ui::RectF& dst, const ui::RectF& uv, ui::Argb colour, float angle,
                      float pivot_x, float pivot_y) override;
    void push_clip(const ui::RectF& r) override;
    void pop_clip() override;
    void set_layer(int sort_key) override;

private:
    ui::RectF scaled(const ui::RectF& r) const { return {r.x0 * sx_, r.y0 * sy_, r.x1 * sx_, r.y1 * sy_}; }
    ui::Canvas& target_;
    float sx_, sy_;
};

}  // namespace restta::app

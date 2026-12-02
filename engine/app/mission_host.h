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
#pragma once

#include "app/front_end_host.h"
#include "app/loop.h"
#include "core/files.h"
#include "core/frame_clock.h"
#include "core/interp.h"
#include "core/tasks.h"
#include "game/transition.h"
#include "input/input_frame.h"
#include "mission/level_table.h"
#include "mission/mission_task.h"
#include "ui/canvas.h"
#include "ui/loading_screen.h"
#include "ui/text.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <span>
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
        std::function<bool()> loading_frame;           // MainLoop::loading_frame
        std::function<void()> settle_clock;            // MainLoop::settle_clock
        std::function<void(bool)> set_world_paused;    // MainLoop::set_world_paused
        std::function<uint32_t(Phase, PhaseFn)> add_phase;  // MainLoop::add_phase
        std::function<void(uint32_t)> remove_phase;    // MainLoop::remove_phase
        std::function<void(InputReceiver)> set_input_receiver;  // Engine::set_input_receiver; leer = Front End
        std::function<TaskId()> transition;            // game::Flow::transition
        std::function<void(std::string_view)> log;     // ohne: log::info
        std::function<void(std::string_view)> checkpoint;  // Profiler; ohne: Logzeile wie profile_checkpoint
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

    // ---------------------------------------------------------------- für die Engine
    // Zeichenebene Welt: alle angemeldeten Zeichner in Reihenfolge des Anmeldens.
    void draw_world(const DrawTime& t);
    // Eingabe-Phase, solange der Empfänger auf dem Einsatz steht: alle Eingabe-Empfänger des Einsatzes.
    void deliver_input(const input::InputFrame& in, const FrameTime& t);
    bool input_active() const { return input_active_; }  // Empfänger der Eingabe-Phase steht auf dem Einsatz
    size_t input_count() const;
    size_t draw_count() const;
    size_t phase_count() const;

private:
    enum class Kind : uint8_t { Input, Phase, Draw };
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

    const EngineFrontEndHost& front_end_;
    Links links_;
    std::vector<Entry> entries_;
    uint32_t next_handle_ = 1;
    int depth_ = 0;  // laufende Aufrufe (Abmelden währenddessen nur markieren)
    bool input_active_ = false;
};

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

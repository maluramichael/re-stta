// Szene des Einsatzes (Integration Welle 5, architektur.md 14 Verbindungen 2; seit Welle 6 vorbereitet von
// w6-zusammenbau für die Verbindungen 1 bis 4 der Welle 6): setzt mission::MissionScene aus Welt (world::World),
// Terrainnetz (world::build_terrain_batch, render::TerrainRenderer), Kamera (world::GameCamera, input::CameraControl),
// Einsatz-Eingabe (input::MissionInput) und dem Laufzeitzustand MissionRuntime zusammen. Erzeugt über den Einhänger
// make_scene von EngineMissionHost (app/engine.cpp).
//
// Ladeschritte in der Reihenfolge der Abschnitte von fn_4edb00 (ki-missionen.md 3.1, mission/mission_task.cpp Kopf),
// zehn wie dort, damit Flags und Ladetexte des Übergangs dieselben sind (MissionLoadStep). Jeder Schritt hat eine
// benannte Funktion in mission_scene.cpp und eine Einhängestelle (add_load_hook) für die Systeme der übrigen Pakete:
//   0 Zug            Spielstand nach mission_platoon_slot (training.plt bzw. Vorlage 0, sonst inplay.plt)
//   1 Szene          Ansicht des Einsatzes (Sichtweite, Nebel aus der Leveltabelle)
//   2 Texturen       terrain_precache_4024e0 (hier nichts; Texturen lädt der Renderer beim ersten Zeichnen)
//   3 Karte          terrain_load_4efc80: World::load, Terrainnetz, Kamera auf dem Höhenfeld
//   4 Wegnetz        net_construct_48da00         Integration: nav::load_nav_file, NavMesh::build
//   5 Verwaltung     Verwaltungsobjekte, zone_reset_4f29c0   Integration: Missionsdateien (mission::load_*)
//   6 Ton            voice_samples_load_4f45d0     Integration: app/mission_audio (Ladegruppen, Sprache)
//   7 Objekte        placement_file_import_487a90, Wanzenlöcher   Integration: mission/units (placement, Knoten),
//                                                  mission/bugholes
//   8 Strike-Team    misscont_create_units_4f00e0, HUD, Game/Game.b2d   Integration: mission/units (Zug),
//                                                  game::WeaponSystem::equip, ui/ingame (HUD), GameCamera::set_members
//   9 Skript         Missionsskript der Klasse aus Leveltabelle +0   Integration: mission/controller, script_registry
//
// Je Tick (MissionRuntime, Phasen wie architektur.md 3 und 14 Verbindungen 2): Phase Input beginnt mit
// EventQueue::begin_tick, dann die Einhänger der Phase Input (HUD, Gesten), dann MissionInput mit Kamera; Phasen A bis
// E (world_phase 0 bis 4) rufen die Einhänger ihrer Phase (A Bewegung und Geschosse, B Bug-KI und Wanzenlöcher,
// C Waffen und Schaden, D Missionssteuerung und Skript, E Aufräumen). outcome() ist MissionStatus::outcome, seit Welle
// 7 (w7-ablauf) davor ein von außen verlangtes Ende (request_end, --sweep); beim ersten Ausgang ungleich Running meldet
// die Szene einmal MissionSceneServices::ended (Ergebnis des Einsatzes für die Nachbesprechung). Je Bild (Zeichenebene
// Welt): make_camera_view aus der interpolierten Pose, set_view, Terrainkacheln, Kartenobjekte und Himmel, dann die
// Zeichen-Einhänger (Einheiten über game/units/unit_draw, Geschosse), flush(false), flush_alpha. Die Ansicht der Pose
// des letzten Kameratakts (last_view, seit Integration Welle 9 nicht mehr das gezeichnete Zwischenbild) ist die Quelle
// der Treffertests, der Klickziele unit: und world: (Debug-Schnittstelle) und des Kamerapunkts der Wanzenlöcher;
// kopflos und mit Fenster gleich.
//
// Nutzt Renderer und TerrainRenderer (GL-Teil): Die Klasse EngineMissionScene darf kein Test brauchen
// (architektur.md 10). MissionRuntime und strike_team_centre stehen darum vollständig hier im Header (inline) und
// sind in Tests direkt nutzbar.
#pragma once

#include "app/mission_host.h"
#include "core/files.h"
#include "core/frame_clock.h"
#include "core/interp.h"
#include "core/random.h"
#include "game/events.h"
#include "game/units/unit.h"
#include "game_data/locale.h"
#include "input/camera_control.h"
#include "input/mission_input.h"
#include "mission/commands.h"
#include "mission/level_table.h"
#include "mission/mission_result.h"
#include "mission/mission_task.h"
#include "mission/script.h"
#include "render/renderer.h"
#include "render/scene_sink.h"
#include "render/terrain_batch.h"
#include "render/terrain_renderer.h"
#include "ui/canvas.h"
#include "ui/debug_ui.h"
#include "ui/text.h"
#include "world/camera.h"
#include "world/terrain_mesh.h"
#include "world/world.h"

#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace restta::app {

// Laufzeitzustand (ohne GL, inline)

// Phasen eines Ticks im Einsatz (architektur.md 3): Input, dann die Welt-Phasen A bis E (app::Phase::WorldA..E).
enum class MissionStage : uint8_t { Input, A, B, C, D, E };
inline constexpr int kMissionStageCount = 6;
inline const char* mission_stage_name(MissionStage s) {
    switch (s) {
        case MissionStage::Input:
            return "Input";
        case MissionStage::A:
            return "A";
        case MissionStage::B:
            return "B";
        case MissionStage::C:
            return "C";
        case MissionStage::D:
            return "D";
        case MissionStage::E:
            return "E";
    }
    return "?";
}

// Was die Systeme eines Einsatzes teilen (architektur.md 6: gehört dem Einsatz, endet mit ihm): Einheiten, Ereignisse,
// Zufall (eine Instanz je Einsatz, Entscheidung 13.12), Zustand der Missionssteuerung und die Befehle an die
// Einheiten. Dazu je Phase eine Liste von Einhängern in Reihenfolge des Anmeldens (Abmelden auch aus einem laufenden
// Einhänger heraus).
class MissionRuntime {
public:
    using StageFn = std::function<void(const FrameTime& t)>;

    MissionRuntime(std::string level, uint32_t seed) : rng(seed), seed_(seed) { status.level = std::move(level); }
    MissionRuntime(const MissionRuntime&) = delete;
    MissionRuntime& operator=(const MissionRuntime&) = delete;

    // Reihenfolge zählt: commands hält Referenzen auf units und events.
    game::units::UnitList units;
    game::EventQueue events;
    MsvcRand rng;
    mission::MissionStatus status;
    mission::DirectCommandSink commands{units, &events};

    uint32_t seed() const { return seed_; }
    uint64_t tick() const { return tick_; }
    // Ausgang des Einsatzes: ein von außen verlangtes Ende (request_end) vor dem Stand der Steuerung
    // (MissionStatus::outcome, den MissionSystems je Tick in Phase D aus der Steuerung kopiert; ein Setzen dort würde
    // überschrieben).
    mission::MissionOutcome outcome() const {
        return requested_ != mission::MissionOutcome::Running ? requested_ : status.outcome;
    }
    // Ende von außen verlangen (seit Welle 7, w7-ablauf: --sweep endet nach N Ticks mit Neustart, 13.19). Nur das erste
    // Verlangen zählt, Running ist ohne Wirkung. Der Einsatz-Task sieht es nach dem Tick über MissionScene::outcome.
    void request_end(mission::MissionOutcome o) {
        if (o != mission::MissionOutcome::Running && requested_ == mission::MissionOutcome::Running) requested_ = o;
    }
    bool end_requested() const { return requested_ != mission::MissionOutcome::Running; }
    // Ergebnis für die Nachbesprechung (mission/mission_result.h) mit dem Ausgang aus outcome(): bei einem verlangten
    // Ende stünde in status.outcome noch Running.
    mission::MissionResult result(bool training) const {
        mission::MissionStatus s = status;
        s.outcome = outcome();
        return mission::make_mission_result(units, s, training);
    }

    // Anfang eines Ticks (Phase Input, architektur.md 14 Verbindungen 2): EventQueue::begin_tick. Mehrfach im selben
    // Tick ohne Wirkung (die Szene ruft es auch in Phase A, falls die Eingabe gesperrt war).
    void begin_tick(uint64_t tick) {
        if (begun_ && tick == tick_) return;
        begun_ = true;
        tick_ = tick;
        events.begin_tick(tick);
    }

    uint32_t add(MissionStage stage, StageFn fn) {
        const uint32_t h = next_++;
        hooks_[static_cast<size_t>(stage)].push_back(Hook{h, true, std::move(fn)});
        return h;
    }
    void remove(uint32_t handle) {
        for (auto& list : hooks_)
            for (Hook& e : list)
                if (e.handle == handle) e.alive = false;
        if (depth_ == 0) compact();
    }
    size_t count(MissionStage stage) const {
        size_t n = 0;
        for (const Hook& e : hooks_[static_cast<size_t>(stage)]) n += e.alive ? 1 : 0;
        return n;
    }
    // Alle Einhänger der Phase; neue, die währenddessen dazukommen, erst ab dem nächsten Aufruf.
    void run(MissionStage stage, const FrameTime& t) {
        auto& list = hooks_[static_cast<size_t>(stage)];
        ++depth_;
        const size_t n = list.size();
        for (size_t i = 0; i < n && i < list.size(); ++i) {
            if (!list[i].alive || !list[i].fn) continue;
            const StageFn fn = list[i].fn;
            fn(t);
        }
        if (--depth_ == 0) compact();
    }

private:
    struct Hook {
        uint32_t handle = 0;
        bool alive = true;
        StageFn fn;
    };
    void compact() {
        for (auto& list : hooks_) {
            size_t w = 0;
            for (size_t r = 0; r < list.size(); ++r)
                if (list[r].alive) {
                    // Nicht auf sich selbst verschieben: ein std::function nach Selbstzuweisung ist in libc++ leer.
                    if (w != r) list[w] = std::move(list[r]);
                    ++w;
                }
            list.resize(w);
        }
    }

    uint32_t seed_ = 1;
    uint64_t tick_ = 0;
    bool begun_ = false;
    mission::MissionOutcome requested_ = mission::MissionOutcome::Running;
    std::array<std::vector<Hook>, kMissionStageCount> hooks_;
    uint32_t next_ = 1;
    int depth_ = 0;
};

// Ziel der Startpose über dem Strike-Team (architektur.md 14 Verbindungen 4, Entscheidung 13.9: "ab Meilenstein 6
// folgt die Kamera dem Strike-Team"): Mitte der lebenden Einheiten der Partei Human mit Platz im Zug
// (platoon_slot >= 0, misscont_create_units_4f00e0). Leer ohne solche Einheiten (dann gilt 13.9 ohne Einheiten).
// Die Mitte ist vermutet: Das Original setzt die Kamera über die Gruppe (camera_update_47bfa0 mit Auswahl), die
// genaue Regel liefert GameCamera::set_members (w6-einsatzeinheiten).
inline std::optional<vec3> strike_team_centre(const game::units::UnitList& units) {
    vec3 sum;
    int n = 0;
    units.for_each([&](const game::units::Unit& u) {
        if (!u.alive() || u.side != game::units::Side::Human || u.platoon_slot < 0) return;
        sum = sum + u.position;
        ++n;
    });
    if (n == 0) return std::nullopt;
    const float k = 1.0f / static_cast<float>(n);
    return vec3{sum.x * k, sum.y * k, sum.z * k};
}

// Szene der Engine (Renderer, nicht in Tests)

// Ladeschritte (Abschnitte von fn_4edb00, Kopf dieser Datei).
enum class MissionLoadStep : uint8_t {
    Platoon,
    Scene,
    Textures,
    Map,
    Nav,
    Managers,
    Sound,
    Objects,
    StrikeTeam,
    Script,
};
inline constexpr int kMissionLoadSteps = 10;

class EngineMissionScene;

// Was die Szene von der Engine braucht; alles lebt länger als die Szene.
struct MissionSceneServices {
    const files::FileSystem* files = nullptr;
    render::Renderer* renderer = nullptr;
    render::TerrainRenderer* terrain = nullptr;  // nullptr: Terrain wird nicht gezeichnet (Logzeile)
    world::TextureLookup textures;               // gfx::TextureRegistry::get_id
    // Seit Welle 6 (w6-zusammenbau):
    const game_data::LocaleTable* locale = nullptr;  // Namen der Vorlagensoldaten (Vorlage 0, 13.10)
    bool training = false;                           // MissionHost::training (Zug training.plt bzw. Vorlage 0)
    uint32_t seed = 1;                               // Saat des Einsatzes (mission_seed, 13.12)
    bool seed_from_command_line = false;             // für die Logzeile
    // Nach dem Abbau der Szene (Ende des Einsatzes): die Engine gibt danach die Texturen frei (">Purging all texture
    // data...", fn_4edb00 Destroy), beim nächsten Rundruf GraphicsReload der Wurzel.
    std::function<void()> released;
    // Seit Welle 7 (w7-ablauf):
    // Einmal, sobald outcome() nach einem Tick nicht mehr Running ist (Ende der Eingabe bzw. der Phase E, dort fragt
    // auch der Einsatz-Task), vor der Schlussblende und dem Abbau: Ergebnis des Einsatzes (MissionRuntime::result).
    std::function<void(const EngineMissionScene& scene)> ended;
    // Am Anfang des Destruktors, vor dem Abbau der Systeme (started() unterscheidet Ladefehler und Ende; --sweep).
    std::function<void(const EngineMissionScene& scene)> closing;
    // Seit der Vorbereitung von Welle 9: fester Trupp (--platoon, mission_platoon_from_bytes); leer: Vorgabe.
    std::string platoon_path;
};

// Systeme der Integration, die die Szene besitzt (app/mission_systems.h, Integration Welle 6). Die Szene baut die
// Erweiterung als Erstes ab (vor Welt, Kamera und Laufzeitzustand, auf die sie zeigt) und reicht Oberfläche und
// Debug-Ebenen an sie weiter.
class SceneExtension {
public:
    virtual ~SceneExtension() = default;
    // Ebene Oberfläche (nach dem Front End, vor dem Abschicken): HUD des Einsatzes.
    virtual void draw_surface(ui::Canvas& canvas, const ui::TextRenderer& text) {
        (void)canvas;
        (void)text;
    }
    // Ebenen für die Debug-Schnittstelle (ui, click, waitfor ui).
    virtual void debug_layers(std::vector<ui::DebugLayer>& out) const { (void)out; }
};

class EngineMissionScene;
// Platz, an dem sich die laufende Szene einträgt (Konstruktor) und wieder austrägt (Destruktor); für Logzeilen der
// Engine. nullptr: keiner.
using ActiveSceneSlot = EngineMissionScene**;

// Zählung des letzten gezeichneten Bildes (Logzeile je --shot, architektur.md 14 Verbindungen 4).
struct MissionSceneStats {
    world::WorldDrawStats world;
    render::TerrainDrawStats terrain;
    uint32_t visible_tiles = 0;
    uint64_t frame_tick = 0;  // DrawTime::tick des Bildes
    input::CameraPose pose;   // gezeichnete Pose
};

class EngineMissionScene final : public mission::MissionScene {
public:
    // Einhänger eines Ladeschritts (nach der eigenen Arbeit des Schritts). Error bricht den Einsatz ab.
    using LoadHook = std::function<Status(Diagnostics* diag)>;
    // Zeichner der Welt nach Terrain und Kartenobjekten, vor dem Abschicken (Einheiten, Geschosse).
    using DrawHook = std::function<void(render::SceneSink& sink, const world::CameraView& view, const DrawTime& t)>;

    EngineMissionScene(const MissionSceneServices& services, const mission::LevelEntry& level,
                       ActiveSceneSlot active = nullptr);
    ~EngineMissionScene() override;
    EngineMissionScene(const EngineMissionScene&) = delete;
    EngineMissionScene& operator=(const EngineMissionScene&) = delete;

    int load_step_count() const override;
    std::string_view load_step_name(int step) const override;
    Status load_step(int step, Diagnostics* diag) override;
    void start() override;
    void input(const input::InputFrame& in, const FrameTime& t) override;
    void world_phase(int phase, const FrameTime& t) override;
    void draw(const DrawTime& t) override;
    mission::MissionOutcome outcome() const override { return runtime_.outcome(); }

    // Einhängestellen der Integration
    // Eingabe des Ticks (Phase Input) nach den Einhängern der Phase Input und vor der Kamera (HUD, Gesten).
    using InputHook = std::function<void(const input::InputFrame& in, const FrameTime& t)>;
    void add_load_hook(MissionLoadStep step, LoadHook hook);
    void add_draw_hook(DrawHook hook) { draw_hooks_.push_back(std::move(hook)); }
    void add_input_hook(InputHook hook) { input_hooks_.push_back(std::move(hook)); }
    // Changes the camera pose of a picture only (the shake of game/effects); the simulation keeps the pose of the tick.
    using PosePicture = std::function<void(input::CameraPose& pose)>;
    void set_picture_pose(PosePicture hook) { picture_pose_ = std::move(hook); }
    // Search lights of the frame (render/lighting.h), asked before the terrain is drawn; torch is their ground texture.
    using LampSource = std::function<std::span<const render::Lamp>(const DrawTime& t)>;
    void set_lamp_source(LampSource source, render::TextureId torch) {
        lamp_source_ = std::move(source);
        torch_ = torch;
    }
    // Aktionen der Belegung ohne Kamera (Befehle, Modi, Trupps) aus input::MissionInput; leer: nur Debug-Log.
    void set_action_sink(input::ActionSink sink) { action_sink_ = std::move(sink); }
    // A view that takes the place of the mission camera (sniper scope): asked once per tick after the input hooks.
    // While it answers, the camera rests and the bindings are in state 0xf; afterwards the camera is back where it was.
    struct EyeView {
        input::CameraPose pose;
        float fov = world::MissionViewSettings{}.fov;
    };
    using EyeViewSource = std::function<std::optional<EyeView>()>;
    void set_eye_view(EyeViewSource source) { eye_source_ = std::move(source); }
    // Systeme der Integration (Integration Welle 6); werden vor allem anderen abgebaut.
    // A dialog of the mission (pause menu, result screen): the hook sees the input first; true: it took the tick,
    // no hooks, key bindings or camera run. Empty: none.
    void set_modal(std::function<bool(const input::InputFrame& in)> modal) { modal_ = std::move(modal); }
    void attach(std::unique_ptr<SceneExtension> ext) { ext_ = std::move(ext); }
    SceneExtension* extension() { return ext_.get(); }
    const SceneExtension* extension() const { return ext_.get(); }
    const mission::LevelEntry& level() const { return *level_; }
    // Seit Welle 7 (w7-ablauf): Training wie beim Anlegen (MissionSceneServices::training; die Wahl des Front Ends
    // kann beim Ende schon auf dem nächsten Einsatz stehen, --sweep).
    bool training() const { return services_.training; }
    // Ende von außen verlangen (MissionRuntime::request_end); outcome() liefert es vor dem Stand der Steuerung.
    void request_end(mission::MissionOutcome o) { runtime_.request_end(o); }
    // Abfrage "im Wegnetz" für Zählungen (--sweep). Das Wegnetz besitzt die Integration (app/mission_systems), sie
    // setzt die Abfrage nach dem Laden (nav::NavMesh::region_at); leer: unbekannt.
    using NavQuery = std::function<bool(vec3 p)>;
    void set_nav_query(NavQuery q) { nav_query_ = std::move(q); }
    const NavQuery& nav_query() const { return nav_query_; }
    MissionRuntime& runtime() { return runtime_; }
    const MissionRuntime& runtime() const { return runtime_; }
    world::World& world() { return world_; }
    const world::World& world() const { return world_; }
    world::GameCamera* camera() { return camera_.get(); }
    input::CameraControl& camera_control() { return control_; }
    const std::optional<MissionPlatoon>& platoon() const { return platoon_; }

    // Abfragen (Log, Debug-Schnittstelle)
    const MissionSceneStats& stats() const { return stats_; }
    const std::string& map_name() const { return map_; }
    bool started() const { return started_; }
    // Ansicht der Pose des letzten Kameratakts (Quelle der Klickziele unit: und world:); nullptr vor dem ersten Takt.
    const world::CameraView* last_view() const { return has_view_ ? &last_view_ : nullptr; }
    // Bodenhöhe mit Kartenobjekten (world:X,Y ohne Z); leer außerhalb der Karte oder vor dem Laden.
    std::optional<float> ground_height(float x, float y) const;

private:
    Status load_platoon(Diagnostics* diag);
    Status load_map(Diagnostics* diag);
    Status run_load_hooks(MissionLoadStep step, Diagnostics* diag);
    // MissionInput mit Kamera und Veröffentlichen der Pose; aus input() und, ohne Eingabe im Tick, aus Phase E.
    void camera_tick(const input::InputFrame& in, const FrameTime& t);
    // Shows the eye view of this tick; false without one (then the mission camera is back).
    bool eye_view_tick(const input::InputFrame& in, const FrameTime& t, const input::ActionSink& sink);
    void leave_eye_view();
    // Ausgang nicht mehr Running: einmal services_.ended (Ergebnis des Einsatzes).
    void report_end();

    MissionSceneServices services_;
    ActiveSceneSlot active_ = nullptr;
    std::string map_;  // Kartenordner (Levelname, Schreibweise egal)
    world::MissionViewSettings view_settings_;
    MissionRuntime runtime_;
    world::World world_;  // vor camera_: GameCamera hält eine Referenz auf das Höhenfeld
    bool map_loaded_ = false;
    render::TerrainBatch batch_;  // Kacheln mit Hüllkästen für visible_tiles (Puffer im TerrainRenderer)
    std::unique_ptr<world::GameCamera> camera_;
    input::CameraControl control_;
    input::MissionInput input_;
    Interpolated<input::CameraPose> pose_;
    EyeViewSource eye_source_;
    std::optional<input::CameraPose> pose_before_eye_;  // set while an eye view is on
    Interpolated<float> fov_{world::MissionViewSettings{}.fov};
    std::vector<uint32_t> tiles_;
    MissionSceneStats stats_;
    std::optional<MissionPlatoon> platoon_;
    std::array<std::vector<LoadHook>, kMissionLoadSteps> load_hooks_;
    std::vector<DrawHook> draw_hooks_;
    LampSource lamp_source_;
    PosePicture picture_pose_;
    render::TextureId torch_ = render::kNoTexture;
    world::CameraView last_view_;
    bool has_view_ = false;
    bool started_ = false;
    uint64_t camera_tick_ = 0;  // Tick, in dem die Kamera zuletzt lief
    bool script_ride_ = false;  // Skriptfahrt der Kamera lief im letzten Tick (Integration Welle 7)
    const mission::LevelEntry* level_ = nullptr;
    std::vector<InputHook> input_hooks_;
    input::ActionSink action_sink_;
    std::function<bool(const input::InputFrame& in)> modal_;
    NavQuery nav_query_;
    bool end_reported_ = false;
    std::unique_ptr<SceneExtension> ext_;  // zuletzt: wird zuerst abgebaut (Destruktor setzt es zusätzlich zurück)
};

// Sichtweite und Nebelfarbe eines Levels (Leveltabelle 0x596478 +0x58 und +0x24, Befund w5-kamera; seit der
// Vorbereitung von Welle 6 aus mission::LevelEntry::view_distance und level_colour).
world::MissionViewSettings mission_view_settings(const mission::LevelEntry& level);

}  // namespace restta::app

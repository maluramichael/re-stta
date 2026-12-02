// Szene des Einsatzes (Integration Welle 5, architektur.md 14 Verbindungen 2): setzt mission::MissionScene aus Welt
// (world::World), Terrainnetz (world::build_terrain_batch, render::TerrainRenderer), Kamera (world::GameCamera,
// input::CameraControl) und Einsatz-Eingabe (input::MissionInput) zusammen. Erzeugt über den Einhänger make_scene von
// EngineMissionHost (app/engine.cpp).
//
// Ladeschritte (Teil von fn_4edb00, welt-terrain.md 3.1): 0 Karte (terrain_load_4efc80: terrain.ter, Höhenfeld,
// Kartenobjekte, Himmel, Texturen anmelden), 1 Terrainnetz (fn_543820, fn_544720; Puffer im TerrainRenderer),
// 2 Kamera (Startpose nach Entscheidung 13.9). Wegnetz, Verwaltungsobjekte, Einheiten, Wanzenlöcher und Skript fehlen
// bis Meilenstein 6.
//
// Je Tick (Phase::Input, nur wenn die Wurzel den Einsatz entsperrt hat): MissionInput::tick mit CameraControl und
// GameCamera, danach CameraControl::publish in die Zwischenbilder. Je Bild (Zeichenebene Welt): make_camera_view aus der
// interpolierten Pose, set_view, sichtbare Terrainkacheln, Kartenobjekte und Himmel, flush(false), flush_alpha.
//
// Nutzt Renderer und TerrainRenderer (GL-Teil): Diese Datei darf kein Test brauchen (architektur.md 10).
#pragma once

#include "core/files.h"
#include "core/interp.h"
#include "input/camera_control.h"
#include "input/mission_input.h"
#include "mission/level_table.h"
#include "mission/mission_task.h"
#include "render/renderer.h"
#include "render/terrain_batch.h"
#include "render/terrain_renderer.h"
#include "world/camera.h"
#include "world/terrain_mesh.h"
#include "world/world.h"

#include <memory>
#include <string>
#include <vector>

namespace restta::app {

// Was die Szene von der Engine braucht; alles lebt länger als die Szene.
struct MissionSceneServices {
    const files::FileSystem* files = nullptr;
    render::Renderer* renderer = nullptr;
    render::TerrainRenderer* terrain = nullptr;  // nullptr: Terrain wird nicht gezeichnet (Logzeile)
    world::TextureLookup textures;               // gfx::TextureRegistry::get_id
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
    mission::MissionOutcome outcome() const override { return mission::MissionOutcome::Running; }

    const MissionSceneStats& stats() const { return stats_; }
    const std::string& map_name() const { return map_; }
    bool started() const { return started_; }

private:
    MissionSceneServices services_;
    ActiveSceneSlot active_ = nullptr;
    std::string map_;                       // Kartenordner (Levelname, Schreibweise egal)
    world::MissionViewSettings view_settings_;
    world::World world_;                     // vor camera_: GameCamera hält eine Referenz auf das Höhenfeld
    render::TerrainBatch batch_;             // Kacheln mit Hüllkästen für visible_tiles (Puffer im TerrainRenderer)
    std::unique_ptr<world::GameCamera> camera_;
    input::CameraControl control_;
    input::MissionInput input_;
    Interpolated<input::CameraPose> pose_;
    std::vector<uint32_t> tiles_;
    MissionSceneStats stats_;
    bool started_ = false;
};

// Sichtweite und Nebelfarbe eines Levels (Leveltabelle 0x596478 +0x58 und +0x24, Befund w5-kamera). Belegt nur für
// C1M1A bis C1M1D (Sichtweite 1200) und die Nebelfarbe von C1M1A (0xff6d6f65); sonst die Vorgaben von
// world::MissionViewSettings (offen, bis LevelEntry die Felder hat).
world::MissionViewSettings mission_view_settings(const mission::LevelEntry& level);

}  // namespace restta::app

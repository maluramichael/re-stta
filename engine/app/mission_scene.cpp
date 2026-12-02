// Szene des Einsatzes (app/mission_scene.h).
#include "app/mission_scene.h"

#include "core/log.h"
#include "render/scene_sink.h"

#include <utility>

namespace restta::app {

namespace {

constexpr int kStepMap = 0;
constexpr int kStepTerrainMesh = 1;
constexpr int kStepCamera = 2;
constexpr int kStepCount = 3;

}  // namespace

world::MissionViewSettings mission_view_settings(const mission::LevelEntry& level) {
    world::MissionViewSettings s;
    // Leveltabelle 0x596478 +0x58 (Sichtweite) und +0x24 (Nebelfarbe), gelesen von w5-kamera aus der Nvidia-Exe.
    // Offen: Die Felder fehlen in LevelEntry (Änderungswunsch an mission/level_table.h); bis dahin nur die Werte der
    // Trainingskarten, die belegt sind.
    const std::string_view n = level.name;
    if (files::iequals(n, "C1M1A") || files::iequals(n, "C1M1B") || files::iequals(n, "C1M1C") ||
        files::iequals(n, "C1M1D"))
        s.view_distance = 1200.0f;
    if (files::iequals(n, "C1M1A")) s.fog_colour = world::mission_fog_colour(0xff6d6f65u);
    return s;
}

EngineMissionScene::EngineMissionScene(const MissionSceneServices& services, const mission::LevelEntry& level,
                                       ActiveSceneSlot active)
    : services_(services), active_(active), map_(level.name), view_settings_(mission_view_settings(level)) {
    if (active_) *active_ = this;
}

EngineMissionScene::~EngineMissionScene() {
    if (active_ && *active_ == this) *active_ = nullptr;
    // Puffer der Karte frei (Destroy von fn_4edb00 gibt die Szene frei); ohne GL-Kontext ruft release kein GL.
    if (services_.terrain) services_.terrain->release();
}

int EngineMissionScene::load_step_count() const { return kStepCount; }

std::string_view EngineMissionScene::load_step_name(int step) const {
    switch (step) {
        case kStepMap: return "Karte";
        case kStepTerrainMesh: return "Terrainnetz";
        case kStepCamera: return "Kamera";
        default: return "?";
    }
}

Status EngineMissionScene::load_step(int step, Diagnostics* diag) {
    switch (step) {
        case kStepMap: {
            if (!services_.files) return Error{"keine Dateischicht"};
            const Status st = world_.load(*services_.files, map_, services_.textures, diag);
            if (!st) return st;
            const world::MapFile& m = world_.map();
            log::info("Karte %s: %zu Modelle, %zu Instanzen, %zu Materialien", map_.c_str(), m.models.size(),
                      m.instances.size(), m.materials.size());
            for (const world::Instance& in : m.instances) {
                const vec3 p = transform_point(in.to_world, m.models[in.model].bounds.center);
                log::debug("Karte %s: Instanz %s (%s), Mitte (%.1f, %.1f, %.1f), Radius %.1f", map_.c_str(),
                           in.name.c_str(), in.class_name.c_str(), p.x, p.y, p.z,
                           m.models[in.model].bounds.radius * in.scale);
            }
            return Ok{};
        }
        case kStepTerrainMesh: {
            auto batch = world::build_terrain_batch(world_.map(), world_.heightfield(), services_.textures, diag);
            if (!batch) return Error{batch.error()};
            batch_ = batch.take();
            log::info("Terrainnetz %s: %zu Kacheln", map_.c_str(), batch_.tiles.size());
            if (!services_.terrain) {
                log::warn("Terrainnetz %s: kein TerrainRenderer, Terrain wird nicht gezeichnet", map_.c_str());
                return Ok{};
            }
            if (const Status st = services_.terrain->upload(batch_); !st) return st;
            return Ok{};
        }
        case kStepCamera: {
            camera_ = std::make_unique<world::GameCamera>(world_.heightfield());
            camera_->set_ground_height([this](float x, float y) { return world_.ground_height(x, y); });
            return Ok{};
        }
        default:
            return Error{"unbekannter Ladeschritt"};
    }
}

void EngineMissionScene::start() {
    if (!camera_) return;
    // Entscheidung 13.9 in der Fassung der Integration Welle 5: Ziel über der Kartenobjekt-Instanz, die der Mitte der
    // Kartenobjekte am nächsten liegt und höchstens den Startabstand der Kamera als Radius hat (passt ins Bild), auf
    // Bodenhöhe; ohne solche Instanz über der Mitte selbst. Winkel und Abstand aus den Vorgaben von input::CameraPose.
    // Grund: Über der Mitte allein zeigte c1m1a nur Hallenboden (Bild mit und ohne Kartenobjekte Pixel für Pixel gleich).
    const vec3 c = world_.objects_centre();
    const vec3 target = world_.nearest_object(vec2{c.x, c.y}, input::CameraControl::kMidDistance).value_or(c);
    control_.cut(camera_->start_pose(vec2{target.x, target.y}));
    input_.reset();
    pose_.reset(control_.pose());
    (void)control_.take_jump();
    started_ = true;
    const input::CameraPose& p = control_.pose();
    log::info("Kamera %s: Ziel (%.1f, %.1f, %.1f), Auge (%.1f, %.1f, %.1f), Abstand %.1f, Gieren %.2f, Nicken %.2f",
              map_.c_str(), p.target.x, p.target.y, p.target.z, p.eye.x, p.eye.y, p.eye.z, p.distance, p.yaw,
              p.pitch);
}

void EngineMissionScene::input(const input::InputFrame& in, const FrameTime& t) {
    if (!started_ || !services_.renderer) return;
    const render::Display& d = services_.renderer->display();
    const float before = control_.pose().distance;
    // Aktionen ohne Kamera (Befehle, Menüs) haben bis Meilenstein 6 keinen Empfänger; sie stehen im Debug-Log.
    const input::ActionSink sink = [](const input::ActionEvent& e) {
        log::debug("Einsatz: Aktion %u", static_cast<unsigned>(e.action));
    };
    input_.tick(in, t.seconds, d.logical_width(), d.logical_height(), control_, *camera_, sink);
    control_.publish(pose_, t.tick);
    if (control_.pose().distance != before)
        log::info("Kamera: Abstand %.1f -> %.1f (Tick %u)", before, control_.pose().distance, t.tick);
}

void EngineMissionScene::world_phase(int /*phase*/, const FrameTime& /*t*/) {
    // Einheiten, KI, Skript und Effekte kommen mit Meilenstein 6.
}

void EngineMissionScene::draw(const DrawTime& t) {
    if (!started_ || !services_.renderer || !services_.renderer->ready()) return;
    render::Renderer& r = *services_.renderer;
    const render::Display& d = r.display();
    const input::CameraPose pose = pose_.at(t);
    const world::CameraView cv = world::make_camera_view(pose, d.logical_width(), d.logical_height(), view_settings_);
    render::RendererSceneSink sink(r, services_.terrain);
    // Ansichtsknoten view_draw 0x5363c0 mit den Zeichenrückrufen aus fn_4edb00 (render/scene_sink.h).
    sink.set_view(cv.view);
    world::visible_tiles(batch_, cv.frustum, tiles_);
    sink.draw_terrain(tiles_);
    world_.draw(sink, cv, &stats_.world);
    sink.flush(false);
    sink.flush_alpha();
    stats_.terrain = services_.terrain ? services_.terrain->stats() : render::TerrainDrawStats{};
    stats_.visible_tiles = static_cast<uint32_t>(tiles_.size());
    stats_.frame_tick = t.tick;
    stats_.pose = pose;
}

}  // namespace restta::app

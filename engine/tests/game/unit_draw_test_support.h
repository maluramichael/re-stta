// Gemeinsames der Tests zu UnitDrawer (Pakete w6-einheit, w7-strukturen): erfundene Modelle im Temp-Ordner, Ansicht
// nach world/camera.h, Einheiten und Zeichnen über render::RecordingSceneSink.
#pragma once

#include "test.h"

#include "assets/materials.h"
#include "assets/pdo.h"
#include "core/files.h"
#include "core/frame_clock.h"
#include "game/units/unit.h"
#include "game/units/unit_draw.h"
#include "gfx/model_library.h"
#include "render/scene_sink.h"
#include "render/scene_state.h"
#include "unit_draw_models.h"
#include "world/camera.h"
#include "world/frustum.h"
#include "world/units.h"

#include <cmath>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace restta::game::units::draw_test {

inline vec4 rot_z(float a) {
    return {0, 0, std::sin(a / 2), std::cos(a / 2)};
}

// Pools: Lage 0; Drehung 0 bei Zeit 0, 90 Grad bei kAnimLength.
inline assets::KeyPools test_pools() {
    assets::KeyPools p;
    p.pos.push_back({vec3{}});
    p.rot.push_back({vec4{0, 0, 0, 1}, 0.0f, 1.0f / kAnimLength});
    p.rot.push_back({rot_z(1.5707963f), static_cast<float>(kAnimLength), 0.0f});
    return p;
}

inline assets::MaterialNames test_materials() {
    assets::MaterialNames m;
    m.paths.push_back("EXPORT/Pows/tsource\\probe.ppm");
    return m;
}

// Soldat mit Anhängepunkt "p" (Knoten 2, eine Einheit vor dem Körper), Namen aus beiden Klassen.
inline const std::vector<std::string> probe_anims = {"H1_idle_lkaround", "H1_run", "H1_fire1", "H1_death1",
                                                     "stationary",       "walk",   "attack1",  "death1"};
inline const std::vector<NodeSpec> probe_nodes = {
    {"Scene Root", -1, 0, {}, false, false},
    {"Body", 0, 0, {}, true, true},
    {"p", 1, 2, {1.0f, 0.0f, 0.0f}, false, false},
};
// Waffe: Punkt "H1" (Knoten 1) in der Ruhelage bei (0, 0, 0.5), Körper als Kind ohne Verschiebung.
inline const std::vector<NodeSpec> weapon_nodes = {
    {"Scene Root", -1, 0, {}, false, false},
    {"H1", 0, 2, {0.0f, 0.0f, 0.5f}, false, false},
    {"W", 1, 0, {}, true, false},
};

struct Scene {
    files::FileSystem fs;
    gfx::ModelLibrary lib;
    explicit Scene(const char* dir)
        : fs(test::temp_dir(dir)), lib(fs, [](std::string_view) -> render::TextureId { return 1; }) {
        REQUIRE(fs.write_all("export/pows/probe.pdo", build_pdo("probe", probe_anims, probe_nodes)));
        REQUIRE(fs.write_all("export/pows/h1_wlr1m.pdo", build_pdo("h1_wlr1m", {"H1_WLR1M"}, weapon_nodes)));
        lib.set_shared(test_pools(), test_materials());
    }
};

// Ansicht nach der Konvention aus world/camera.h (wie world::look_at_view, ferne Ebene 200 m).
inline world::CameraView make_view(vec3 eye, vec3 target, int width = 640, int height = 480) {
    world::CameraView cv;
    cv.width = width;
    cv.height = height;
    cv.eye = eye;
    cv.forward = normalize(target - eye);
    cv.world_to_view = mat4::look_at(eye, eye + cv.forward, world::kUp);
    const render::DepthLayer& layer = render::depth_layer(world::kMissionDepthLayer);
    const float hfov = world::kMissionHfov;
    const float vfov = world::vertical_fov(hfov, static_cast<float>(height) / static_cast<float>(width));
    world::FrustumCamera fc;
    fc.eye = eye;
    fc.forward = cv.forward;
    fc.up = world::kUp;
    fc.hfov = hfov;
    fc.vfov = vfov;
    fc.near_m = layer.near_z;
    fc.far_m = 200.0f;
    cv.frustum = world::Frustum::from_camera(fc);
    render::ViewParams& p = cv.view;
    p.near_z = layer.near_z;
    p.far_z = 200.0f;
    p.depth_min = layer.depth_min;
    p.depth_max = layer.depth_max;
    p.scale_x = (static_cast<float>(width) * 0.5f) / std::tan(hfov * 0.5f);
    p.scale_y = -(static_cast<float>(height) * 0.5f) / std::tan(vfov * 0.5f);
    p.center_x = static_cast<float>(width) * 0.5f;
    p.center_y = static_cast<float>(height) * 0.5f;
    p.model = mat4::identity();
    p.view = cv.world_to_view;
    p.clip_plane_count = static_cast<uint32_t>(cv.frustum.plane_count());
    for (int k = 0; k < cv.frustum.plane_count(); ++k) {
        const world::Plane& pl = cv.frustum.plane(k);
        p.clip_planes[static_cast<size_t>(k)].normal = transform_dir(cv.world_to_view, pl.normal);
        p.clip_planes[static_cast<size_t>(k)].point = transform_point(cv.world_to_view, pl.normal * pl.d);
    }
    return cv;
}

inline Unit make_unit(UnitKind kind, TypeId type, vec3 at, const char* label) {
    Unit u;
    u.kind = kind;
    u.type = type;
    u.label = label;
    u.model = "Export/Pows/probe.pow";
    u.place(at, 0.0f);
    return u;
}

inline Unit structure_unit(TypeId type, vec3 at, UnitKind kind = UnitKind::Structure) {
    Unit u;
    u.kind = kind;
    u.type = type;
    u.place(at, 0.0f);
    return u;
}

inline bool near3(vec3 a, vec3 b, float eps = 1e-3f) {
    return std::fabs(a.x - b.x) <= eps && std::fabs(a.y - b.y) <= eps && std::fabs(a.z - b.z) <= eps;
}

inline FrameTime tick_time(uint32_t n) {
    FrameTime t;
    t.tick = n;
    return t;
}

// Weltpunkt der ersten Ecke eines aufgezeichneten Polygons.
inline vec3 world_of(const world::CameraView& view, const render::RecordingSceneSink::Polygon& p) {
    return transform_point(inverse(view.world_to_view), p.vertices[0].pos);
}

// Ecke 1 des ersten Polygons in der Welt (die Spur dreht sie um die Lage).
inline vec3 corner1(const world::CameraView& view, const render::RecordingSceneSink& s) {
    return transform_point(inverse(view.world_to_view), s.polygons.at(0).vertices.at(1).pos);
}

// Zeichnet und liefert die Aufzeichnung.
inline render::RecordingSceneSink draw_once(UnitDrawer& drawer, const UnitList& units, const world::CameraView& view,
                                            uint64_t tick) {
    render::RecordingSceneSink sink;
    drawer.draw(units, sink, view, DrawTime{tick, 1.0f, tick, 0.0});
    return sink;
}

// Zeichnet und liefert die Zählung.
inline UnitDrawStats draw_stats(UnitDrawer& drawer, const UnitList& units, const world::CameraView& view,
                                uint64_t tick) {
    render::RecordingSceneSink sink;
    UnitDrawStats st;
    drawer.draw(units, sink, view, DrawTime{tick, 1.0f, tick, 0.0}, &st);
    return st;
}

constexpr TypeId kTypeMi0 = 122;         // ST_UNIT_TYPE_TERRAN_MI_0
constexpr TypeId kTypeWarrior = 26;      // ST_UNIT_TYPE_BUG_WARRIOR
constexpr TypeId kTypeWorker = 27;       // ST_UNIT_TYPE_BUG_WORKER
constexpr TypeId kTypeLightRifle = 167;  // ST_UNIT_TYPE_WEAPON_LIGHTRIFLE_0
constexpr TypeId kTypePopRed = 44;
constexpr TypeId kTypeGeothermal = 71;

}  // namespace restta::game::units::draw_test

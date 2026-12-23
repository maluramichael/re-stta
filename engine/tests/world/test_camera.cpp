// Kamera des Einsatzes (world/camera.h): Konvention für Sichtraum und Bildschirm, Ansichtsfelder wie
// view_driver_call_74_534d80, Sichtpyramide, Regeln von camera_update_47bfa0 ohne Auswahl, Zwischenbilder und alle 25
// Karten der Installation (ohne RESTTA_DATA übersprungen).
#include "test.h"

#include "core/files.h"
#include "core/interp.h"
#include "core/math.h"
#include "core/random.h"
#include "exe_image.h"
#include "input/camera_control.h"
#include "render/projection.h"
#include "render/scene_state.h"
#include "world/camera.h"
#include "world/frustum.h"
#include "world/heightfield.h"
#include "world/terrain_file.h"

#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

using namespace restta;
using namespace restta::world;

namespace {

constexpr int kW = 640;
constexpr int kH = 480;

// Höhenfeld cells_x x cells_y Zellen (20 m), Höhe je Gitterpunkt aus f(x, y) in m.
Heightfield make_field(uint32_t cells_x, uint32_t cells_y, const std::function<float(float, float)>& f) {
    HeightfieldDesc d;
    d.cells_x = cells_x;
    d.cells_y = cells_y;
    const uint32_t px = cells_x * 4 + 1, py = cells_y * 4 + 1;
    d.heights.resize(static_cast<size_t>(px) * py);
    for (uint32_t y = 0; y < py; ++y)
        for (uint32_t x = 0; x < px; ++x)
            d.heights[static_cast<size_t>(y) * px + x] =
                f(static_cast<float>(x) * kGridStep, static_cast<float>(y) * kGridStep);
    Heightfield h;
    const Status st = h.build(d);
    if (!st) test::fail(__FILE__, __LINE__, st.error());
    return h;
}

float hills(float x, float y) {
    return 5.0f + 3.0f * std::sin(x / 30.0f) * std::cos(y / 40.0f);
}

render::ScreenVertex project(const CameraView& cv, vec3 world) {
    return render::project(render::derive_terms(cv.view), transform_point(cv.world_to_view, world));
}

// Abstände eines Punkts im Sichtraum zu den Clip-Ebenen der Ansicht (wie der Renderer sie aus ViewParams ableitet).
std::array<float, 6> view_distances(const CameraView& cv, vec3 view_pos) {
    const render::ViewDerived d = render::derive_view(cv.view);
    std::array<float, 6> r{};
    for (size_t i = 0; i < 6; ++i) r[i] = render::plane_distance(d.planes[i], view_pos);
    return r;
}

bool in_bounds(vec3 p, const Box& b, float margin) {
    return p.x >= b.min.x + margin - 1e-3f && p.x <= b.max.x - margin + 1e-3f && p.y >= b.min.y + margin - 1e-3f &&
           p.y <= b.max.y - margin + 1e-3f;
}

bool finite(const mat4& m) {
    for (const float v : m.m)
        if (!std::isfinite(v)) return false;
    return true;
}

// Orbit um das Ziel; pose_at legt den Augpunkt fest.
input::CameraPose orbit(vec3 target, float yaw, float pitch, float distance) {
    input::CameraPose p;
    p.target = target;
    p.yaw = yaw;
    p.pitch = pitch;
    p.distance = distance;
    return p;
}

input::CameraPose pose_at(const Heightfield& field, input::CameraPose p) {
    GameCamera cam(field);
    cam.follow(p, 0, -1, 1.0 / 30.0);
    return p;
}

// follow für ein Gieren mit drei Abständen: Ziel in der Bildmitte, Abstand, Boden, Grenzen, Blickwinkel.
void check_follow(GameCamera& cam, const Heightfield& field, const Box& b, float yaw) {
    for (const float distance : {15.0f, 32.5f, 50.0f}) {
        input::CameraPose pose;
        pose.target = {120.0f, 100.0f, hills(120.0f, 100.0f)};
        pose.yaw = yaw;
        pose.distance = distance;
        cam.follow(pose, 0, -1, 1.0 / 30.0);
        const CameraView cv = make_camera_view(pose, kW, kH);
        const render::ScreenVertex c = project(cv, pose.target);
        CHECK_NEAR(c.x, 320.0, 1e-2);
        CHECK_NEAR(c.y, 240.0, 1e-2);
        CHECK_NEAR(restta::distance(pose.eye, pose.target), distance, 1e-3);
        const std::optional<float> g = field.height_at(pose.eye.x, pose.eye.y);
        REQUIRE(g.has_value());
        CHECK(pose.eye.z >= *g + kCameraGroundClearance - 1e-4f);
        CHECK(in_bounds(pose.target, b, kCameraBoundsMargin));
        CHECK(in_bounds(pose.eye, b, kCameraBoundsMargin));
        // Blickwinkel aus dem Orbit (0x47bd50): Blickgieren = Gieren + pi, Blicknicken = pi/2 - Nicken.
        CHECK_NEAR(pose.look_yaw, yaw + kPi, 1e-5);
        CHECK_NEAR(pose.look_pitch, kPi / 2 - pose.pitch, 1e-4);
    }
}

}  // namespace

TEST("world: Kamera Konvention Bildmitte, rechts, oben, Tiefe, hinter der Kamera") {
    const Heightfield field = make_field(10, 10, [](float, float) { return 3.0f; });
    for (const float yaw : {kPi, 0.3f, -2.0f, 4.5f}) {
        for (const float pitch : {0.5f, 0.2f, 1.2f}) {
            const input::CameraPose pose = pose_at(field, orbit({100.0f, 100.0f, 3.0f}, yaw, pitch, 32.5f));
            const CameraView cv = make_camera_view(pose, kW, kH);
            const vec3 f = cv.forward;
            const vec3 right = normalize(cross(f, kUp));
            const vec3 up = cross(right, f);
            const vec3 ahead = cv.eye + f * 50.0f;
            const render::ScreenVertex c = project(cv, ahead);
            CHECK_NEAR(c.x, kW / 2.0, 1e-3);
            CHECK_NEAR(c.y, kH / 2.0, 1e-3);
            CHECK(project(cv, ahead + right * 5.0f).x > c.x + 1.0f);
            CHECK(project(cv, ahead + up * 5.0f).y < c.y - 1.0f);
            // Nah 1 m ergibt depth_min, 500 m vor der Kamera fast depth_max (fern ist sqrt(z² + 500²) >= 500).
            CHECK_NEAR(project(cv, cv.eye + f * 1.0f).depth, 0.2, 1e-5);
            const float d500 = project(cv, cv.eye + f * 500.0f).depth;
            CHECK(d500 <= 0.9999f + 1e-6f);
            CHECK_NEAR(d500, 0.9999, 1e-4);
            // Hinter der Kamera: außerhalb der nahen Ebene (Index 0), auch knapp vor der Kamera unter 1 m.
            const vec3 behind = transform_point(cv.world_to_view, cv.eye - f * 10.0f);
            CHECK(!render::plane_inside(view_distances(cv, behind)[Frustum::Near]));
            const vec3 close = transform_point(cv.world_to_view, cv.eye + f * 0.5f);
            CHECK(!render::plane_inside(view_distances(cv, close)[Frustum::Near]));
            CHECK(!cv.frustum.contains(cv.eye - f * 10.0f));
            CHECK(cv.frustum.contains(ahead));
        }
    }
}

TEST("world: Kamera Ränder der Fläche liegen auf den Seitenebenen") {
    // Ein Punkt auf der linken bzw. oberen Ebene landet auf dem Rand der Fläche (x = 0 bzw. y = 0).
    const Heightfield field = make_field(10, 10, [](float, float) { return 0.0f; });
    const input::CameraPose pose = pose_at(field, orbit({100.0f, 100.0f, 0.0f}, kPi, 0.5f, 32.5f));
    for (const auto& [w, h] : {std::pair{640, 480}, std::pair{1024, 576}, std::pair{800, 600}}) {
        const CameraView cv = make_camera_view(pose, w, h);
        const render::ViewDerived d = render::derive_view(cv.view);
        // Richtung entlang der linken Ebene im Sichtraum: senkrecht zu ihrer Normale, z = -1.
        const vec3 nl = cv.view.clip_planes[Frustum::Left].normal;
        const vec3 left_dir{nl.z / nl.x, 0.0f, -1.0f};  // n · dir = 0
        const render::ScreenVertex l = render::project(d.terms, left_dir * 40.0f);
        CHECK_NEAR(l.x, 0.0, 1e-3);
        const vec3 nt = cv.view.clip_planes[Frustum::Top].normal;
        const vec3 top_dir{0.0f, nt.z / nt.y, -1.0f};
        const render::ScreenVertex t = render::project(d.terms, top_dir * 40.0f);
        CHECK_NEAR(t.y, 0.0, 1e-3);
        CHECK(top_dir.y > 0.0f);  // oben im Sichtraum ist +y
        const vec3 nb = cv.view.clip_planes[Frustum::Bottom].normal;
        CHECK_NEAR(render::project(d.terms, vec3{0.0f, nb.z / nb.y, -1.0f} * 40.0f).y, static_cast<double>(h), 1e-3);
        const vec3 nr = cv.view.clip_planes[Frustum::Right].normal;
        CHECK_NEAR(render::project(d.terms, vec3{nr.z / nr.x, 0.0f, -1.0f} * 40.0f).x, static_cast<double>(w), 1e-3);
    }
}

TEST("world: Kamera Ansichtsfelder wie view_driver_call_74_534d80") {
    input::CameraPose pose;
    pose.eye = {10.0f, 20.0f, 30.0f};
    pose.look_yaw = 1.0f;
    pose.look_pitch = 1.1f;
    const CameraView cv = make_camera_view(pose, kW, kH);
    const render::ViewParams& v = cv.view;
    // Maske 0x31fff: Schalter 0..0x1fff übernommen, RGB weiß (0x10000), Alpha ungesetzt (0x20000).
    CHECK_EQ(v.flags & 0x31fffu, 0x31fffu);
    CHECK_EQ(v.flags & render::kViewRgbFromColour, 0u);
    CHECK_EQ(v.near_z, 1.0f);
    CHECK_NEAR(v.far_z, std::sqrt(30.0 * 30.0 + 500.0 * 500.0), 1e-3);
    CHECK_EQ(v.depth_min, render::depth_layer(kMissionDepthLayer).depth_min);
    CHECK_EQ(v.depth_max, render::depth_layer(kMissionDepthLayer).depth_max);
    CHECK_EQ(MissionViewSettings{}.view_distance, render::depth_layer(kMissionDepthLayer).far_z);
    CHECK_EQ(v.center_x, 320.0f);
    CHECK_EQ(v.center_y, 240.0f);
    // ORIGINAL: 40 Grad senkrecht, waagerecht mit doppeltem Tangens (0x535640): scale_x / |scale_y| =
    // tan(20°) / tan(tan(20°)) unabhängig vom Seitenverhältnis.
    const double t20 = std::tan(kMissionHfov * 0.5);
    CHECK_NEAR(v.scale_y, -240.0 / t20, 1e-2);
    CHECK_NEAR(v.scale_x / -v.scale_y, t20 / std::tan(t20), 1e-5);
    CHECK_NEAR(v.scale_x / -v.scale_y, 0.9555, 1e-4);
    const CameraView wide = make_camera_view(pose, 1024, 576);
    CHECK_NEAR(wide.view.scale_x / -wide.view.scale_y, t20 / std::tan(t20), 1e-5);
    CHECK_NEAR(wide.view.scale_y, -288.0 / t20, 1e-2);
    // Matrizen nach der Konvention, sechs Ebenen, Feld 14 = 0x3f, 15 bis 18 Winkel und Tangens.
    CHECK(near_equal(v.model, mat4::identity(), 0.0f));
    CHECK(near_equal(v.view, cv.world_to_view, 0.0f));
    CHECK_EQ(v.clip_plane_count, 6u);
    CHECK_EQ(v.unknown_14, 0x3fu);
    const float fov_x = vertical_fov_like_original(kMissionHfov, 640.0f / 480.0f);
    CHECK_EQ(v.unknown_15, std::bit_cast<uint32_t>(fov_x * 0.5f));
    CHECK_EQ(v.unknown_16, std::bit_cast<uint32_t>(kMissionHfov * 0.5f));
    CHECK_NEAR(std::bit_cast<float>(v.unknown_17), 320.0 / v.scale_x, 1e-6);
    CHECK_NEAR(std::bit_cast<float>(v.unknown_18), t20, 1e-6);
    CHECK_EQ(v.fog_colour, render::kDefaultFogColour);
    // Ebenen 0 und 1 durch (0, 0, -nah) bzw. (0, 0, -fern), Seiten durch den Augpunkt.
    CHECK_NEAR(v.clip_planes[0].point.z, -1.0, 0.0);
    CHECK_NEAR(v.clip_planes[1].point.z, -v.far_z, 0.0);
    CHECK_NEAR(v.clip_planes[0].normal.z, -1.0, 0.0);
    CHECK_NEAR(v.clip_planes[1].normal.z, 1.0, 0.0);
    for (int i = 2; i < 6; ++i) CHECK_NEAR(length(v.clip_planes[i].normal), 1.0, 1e-6);

    // Mit Werten des Levels: Sichtweite +0x58 und Nebelfarbe aus +0x24 (C1M1A: 1200, 0xff6d6f65).
    MissionViewSettings s;
    s.view_distance = 1200.0f;
    s.fog_colour = mission_fog_colour(0xff6d6f65u);
    CHECK_EQ(s.fog_colour, 0x00a6a8a0u);  // trunc(sqrt(c/255)·255): 0x6d -> 166, 0x6f -> 168, 0x65 -> 160
    const CameraView lv = make_camera_view(pose, kW, kH, s);
    CHECK_NEAR(lv.view.far_z, std::sqrt(30.0 * 30.0 + 1200.0 * 1200.0), 1e-2);
    CHECK_EQ(lv.view.fog_colour, 0x00a6a8a0u);
    CHECK_EQ(mission_fog_colour(0xff000000u), 0u);
    CHECK_EQ(mission_fog_colour(0x00ffffffu), 0x00ffffffu);
    // Leere Fläche teilt nicht durch 0.
    const CameraView empty = make_camera_view(pose, 0, 0);
    CHECK(std::isfinite(empty.view.scale_x) && std::isfinite(empty.view.scale_y));
}

TEST("world: Kamera Blick wie look_at, Draufsicht bleibt endlich") {
    for (const float ly : {0.0f, 1.0f, kPi, -2.5f}) {
        for (const float lp : {0.2f, 1.0f, 1.5707964f, 2.5f}) {
            input::CameraPose pose;
            pose.eye = {50.0f, 60.0f, 20.0f};
            pose.look_yaw = ly;
            pose.look_pitch = lp;
            const CameraView cv = make_camera_view(pose, kW, kH);
            // Verschiebung bis 1e-3: look_at rechnet die Richtung aus (Augpunkt + Blick) - Augpunkt nach.
            CHECK(near_equal(cv.world_to_view, mat4::look_at(pose.eye, pose.eye + cv.forward, kUp), 1e-3f));
            CHECK_NEAR(length(cv.forward), 1.0, 1e-6);
            // Blicknicken 0 schaut senkrecht nach unten, pi/2 waagerecht.
            CHECK_NEAR(cv.forward.z, -std::cos(lp), 1e-6);
        }
        // Draufsicht (Voreinstellung 5: Nicken pi/2, Blicknicken 0): look_at mit kUp wäre unbestimmt.
        input::CameraPose top;
        top.eye = {50.0f, 60.0f, 40.0f};
        top.look_yaw = ly;
        top.look_pitch = 0.0f;
        const CameraView cv = make_camera_view(top, kW, kH);
        CHECK(finite(cv.world_to_view));
        CHECK_NEAR(cv.forward.z, -1.0, 1e-6);
        const render::ScreenVertex below = project(cv, top.eye - vec3{0.0f, 0.0f, 30.0f});
        CHECK_NEAR(below.x, 320.0, 1e-3);
        CHECK_NEAR(below.y, 240.0, 1e-3);
        // Oben im Bild liegt die Richtung des Blickgierens (-sin, cos, 0).
        const vec3 ahead = top.eye + vec3{-std::sin(ly), std::cos(ly), 0.0f} * 5.0f - vec3{0.0f, 0.0f, 30.0f};
        CHECK(project(cv, ahead).y < 240.0f);
    }
}

TEST("world: Kamera Sichtpyramide in Welt und Sichtraum gleich (1000 Punkte)") {
    const Heightfield field = make_field(10, 10, hills);
    MsvcRand rnd(5251);
    auto frand = [&](float lo, float hi) {
        return lo + (hi - lo) * static_cast<float>(rnd.next()) / static_cast<float>(MsvcRand::kMax);
    };
    int inside = 0, outside = 0, skipped = 0, compared = 0;
    for (int k = 0; k < 4; ++k) {
        // Die drei frand-Aufrufe bleiben Argumente eines Aufrufs (Auswertungsreihenfolge wie bisher).
        const input::CameraPose pose = pose_at(field, orbit({100.0f, 100.0f, hills(100.0f, 100.0f)}, frand(-6.0f, 6.0f),
                                                            frand(0.0f, 1.5707964f), frand(15.0f, 50.0f)));
        const CameraView cv = make_camera_view(pose, kW, kH);
        bool ok = false;
        const mat4 to_world = inverse(cv.world_to_view, &ok);
        REQUIRE(ok);
        for (int i = 0; i < 250; ++i) {
            const float z = frand(-650.0f, 30.0f);
            const float r = std::fabs(z) * 0.6f + 20.0f;
            const vec3 pv{frand(-r, r), frand(-r, r), z};
            const std::array<float, 6> dist = view_distances(cv, pv);
            bool near_plane = false, in_view = true;
            for (const float d : dist) {
                if (std::fabs(d) < 1e-3f * (1.0f + std::fabs(z))) near_plane = true;
                if (!render::plane_inside(d)) in_view = false;
            }
            if (near_plane) {
                ++skipped;
                continue;
            }
            ++compared;
            const vec3 pw = transform_point(to_world, pv);
            CHECK_EQ(cv.frustum.contains(pw), in_view);
            (in_view ? inside : outside) += 1;
        }
        // Gleiche Ebenen in gleicher Reihenfolge.
        REQUIRE(cv.frustum.plane_count() == 6);
        const render::ViewDerived d = render::derive_view(cv.view);
        for (int i = 0; i < 6; ++i) {
            const vec3 nw = normalize(transform_dir(to_world, d.planes[static_cast<size_t>(i)].normal));
            CHECK_NEAR(dot(nw, cv.frustum.plane(i).normal), 1.0, 1e-5);
        }
    }
    CHECK(compared + skipped == 1000);
    CHECK(skipped < 20);
    CHECK(inside > 100);
    CHECK(outside > 100);
}

TEST("world: Kamera follow Ziel in der Bildmitte, Abstand, Boden, Grenzen") {
    const Heightfield field = make_field(12, 10, hills);
    GameCamera cam(field);
    const Box b = cam.bounds();
    for (const float yaw : {kPi, 0.0f, 1.0f, -2.2f, 5.0f}) check_follow(cam, field, b, yaw);
}

TEST("world: Kamera hebt den Augpunkt an, Blickwinkel bleiben (ORIGINAL)") {
    // Nicken 0: Augpunkt auf Höhe des Ziels, Boden eben auf Zielhöhe. obj_raise_to_ground_47c390 hebt um 2 m, die
    // Blickwinkel stammen von vorher (0x47bfa0), das Ziel rutscht unter die Bildmitte.
    const Heightfield field = make_field(10, 10, [](float, float) { return 4.0f; });
    GameCamera cam(field);
    input::CameraPose pose;
    pose.target = {100.0f, 100.0f, 4.0f};
    pose.pitch = 0.0f;
    cam.follow(pose, 0, -1, 1.0 / 30.0);
    CHECK_NEAR(pose.eye.z, 4.0 + kCameraGroundClearance, 1e-5);
    CHECK_NEAR(pose.look_pitch, kPi / 2, 1e-5);
    const render::ScreenVertex c = project(make_camera_view(pose, kW, kH), pose.target);
    CHECK_NEAR(c.x, 320.0, 1e-2);
    CHECK(c.y > 245.0f);
    // Schalter 2 der Verwaltung (CameraFlag02) schaltet das Anheben ab (test byte [eax], 2).
    input::CameraPose free_of_ground = pose;
    cam.follow(free_of_ground, input::CameraFlag02, -1, 1.0 / 30.0);
    CHECK_NEAR(free_of_ground.eye.z, 4.0, 1e-5);
    // Nur echt größer hebt an: Augpunkt genau 2 m über dem Boden bleibt.
    input::CameraPose exact;
    exact.target = {100.0f, 100.0f, 6.0f};
    exact.pitch = 0.0f;
    cam.follow(exact, 0, -1, 1.0 / 30.0);
    CHECK_EQ(exact.eye.z, 6.0f);
    // Nur das Höhenfeld zählt (0x544540), nicht die Bodenhöhe mit Kartenobjekten.
    cam.set_ground_height([](float, float) { return std::optional<float>(80.0f); });
    input::CameraPose objects = pose;
    cam.follow(objects, 0, -1, 1.0 / 30.0);
    CHECK_NEAR(objects.eye.z, 6.0, 1e-5);
}

TEST("world: Kamera klemmt Ziel und Augpunkt mit Rand 15") {
    const Heightfield field = make_field(10, 10, [](float, float) { return 0.0f; });
    GameCamera cam(field);
    const Box b = cam.bounds();
    // camera_points_4f02a0: max = Punkte · 5 (41 · 5 = 205), ein Schritt über das Gitter (200) hinaus.
    CHECK_EQ(b.max.x, 205.0f);
    CHECK_EQ(b.max.z, 1000.0f);
    input::CameraPose pose;
    pose.target = {-50.0f, 500.0f, 0.0f};
    cam.follow(pose, 0, -1, 1.0 / 30.0);
    CHECK_EQ(pose.target.x, 15.0f);
    CHECK_EQ(pose.target.y, 190.0f);
    // Gieren pi: Augpunkt südlich des Ziels (y kleiner), x bleibt.
    CHECK(pose.eye.y < pose.target.y);
    CHECK(in_bounds(pose.eye, b, kCameraBoundsMargin));
    // Augpunkt jenseits des Rands: geklemmt, der Blick bleibt der des Orbits.
    input::CameraPose edge;
    edge.target = {100.0f, 20.0f, 0.0f};
    cam.follow(edge, 0, -1, 1.0 / 30.0);
    CHECK_EQ(edge.eye.y, 15.0f);
    CHECK_NEAR(edge.look_yaw, kPi + kPi, 1e-5);
    CHECK(field.height_at(edge.eye.x, edge.eye.y).has_value());
}

TEST("world: Kamera freier Modus und Blick-Modus behalten die Blickwinkel") {
    const Heightfield field = make_field(10, 10, [](float, float) { return 0.0f; });
    GameCamera cam(field);
    input::CameraPose pose;
    pose.target = {80.0f, 90.0f, 30.0f};
    pose.distance = 0.0f;  // freier Modus: Abstand 0, Augpunkt = Ziel
    pose.look_pitch = 0.7f;
    pose.look_yaw = 2.0f;
    cam.follow(pose, input::CameraFree, -1, 1.0 / 30.0);
    CHECK(pose.eye == pose.target);
    CHECK_EQ(pose.look_pitch, 0.7f);
    CHECK_EQ(pose.look_yaw, 2.0f);
    input::CameraPose look;
    look.target = {80.0f, 90.0f, 0.0f};
    look.look_pitch = 0.3f;
    look.look_yaw = -1.0f;
    cam.follow(look, input::CameraLook, -1, 1.0 / 30.0);
    CHECK_EQ(look.look_pitch, 0.3f);
    CHECK_EQ(look.look_yaw, -1.0f);
    CHECK_NEAR(restta::distance(look.eye, look.target), 32.5, 1e-3);
}

TEST("world: Kamera ohne Einheiten hat keine Gruppen") {
    const Heightfield field = make_field(4, 4, [](float, float) { return 0.0f; });
    GameCamera cam(field);
    bool created = false;
    CHECK_EQ(cam.next_group(-1, created), -1);
    CHECK(!created);
    vec3 dir{1.0f, 2.0f, 3.0f};
    CHECK(!cam.group_direction(0, dir));
    CHECK(dir == (vec3{1.0f, 2.0f, 3.0f}));
    // Leertaste und Voreinstellung über CameraControl ändern nichts an Gruppe und Gieren.
    input::CameraControl ctl;
    ctl.center_next_group(cam);
    CHECK_EQ(ctl.group(), -1);
    CHECK_EQ(ctl.groups_created(), 0);
    const float yaw = ctl.pose().yaw;
    ctl.preset(3, cam);
    CHECK_EQ(ctl.pose().yaw, yaw);
}

TEST("world: Kamera Startpose über einem Punkt (Entscheidung 13.9)") {
    const Heightfield field = make_field(12, 10, hills);
    GameCamera cam(field);
    const input::CameraPose p = cam.start_pose({130.0f, 90.0f});
    const input::CameraPose defaults;
    CHECK_EQ(p.target.x, 130.0f);
    CHECK_EQ(p.target.y, 90.0f);
    CHECK_NEAR(p.target.z, *field.height_at(130.0f, 90.0f), 1e-5);
    CHECK_EQ(p.distance, defaults.distance);
    CHECK_EQ(p.yaw, defaults.yaw);
    CHECK_EQ(p.pitch, defaults.pitch);
    CHECK_NEAR(restta::distance(p.eye, p.target), 32.5, 1e-3);
    const render::ScreenVertex c = project(make_camera_view(p, kW, kH), p.target);
    CHECK_NEAR(c.x, 320.0, 1e-2);
    CHECK_NEAR(c.y, 240.0, 1e-2);
    // Mit Bodenhöhe der Welt (Kartenobjekte) liegt das Ziel darauf; außerhalb der Karte geklemmt.
    cam.set_ground_height([](float x, float) { return x < 100.0f ? std::optional<float>(42.0f) : std::nullopt; });
    const input::CameraPose q = cam.start_pose({-30.0f, 90.0f});
    CHECK_EQ(q.target.x, 15.0f);
    CHECK_EQ(q.target.z, 42.0f);
    const input::CameraPose r = cam.start_pose({150.0f, 90.0f});
    CHECK_NEAR(r.target.z, *field.height_at(150.0f, 90.0f), 1e-5);
}

TEST("world: Kamera Zwischenbild zwischen zwei Ticks") {
    const Heightfield field = make_field(12, 10, hills);
    GameCamera cam(field);
    input::CameraControl ctl;
    ctl.cut(cam.start_pose({120.0f, 100.0f}));
    Interpolated<input::CameraPose> pose;
    ctl.tick(1.0 / 30.0, cam);
    ctl.publish(pose, 1);     // Sprung: reset
    ctl.drag_rotate(10, 10);  // 0,1 rad Gieren und Nicken in einem Takt
    ctl.tick(1.0 / 30.0, cam);
    ctl.publish(pose, 2);
    const input::CameraPose a = pose.previous();
    const input::CameraPose b = pose.current();
    REQUIRE(!(a.eye == b.eye));
    const CameraView va = make_camera_view(pose.at(DrawTime{2, 0.0f}), kW, kH);
    const CameraView vm = make_camera_view(pose.at(DrawTime{2, 0.5f}), kW, kH);
    const CameraView vb = make_camera_view(pose.at(DrawTime{2, 1.0f}), kW, kH);
    CHECK(near_equal(va.world_to_view, make_camera_view(a, kW, kH).world_to_view, 1e-5f));
    CHECK(near_equal(vb.world_to_view, make_camera_view(b, kW, kH).world_to_view, 1e-5f));
    const vec3 mid = (a.eye + b.eye) * 0.5f;
    CHECK_NEAR(vm.eye.x, mid.x, 1e-4);
    CHECK_NEAR(vm.eye.y, mid.y, 1e-4);
    CHECK_NEAR(vm.eye.z, mid.z, 1e-4);
    // Blick dazwischen: Winkel zu beiden Seiten kleiner als zwischen den Enden, Summe gleich.
    const float ab = std::acos(clamp(dot(va.forward, vb.forward), -1.0f, 1.0f));
    const float am = std::acos(clamp(dot(va.forward, vm.forward), -1.0f, 1.0f));
    const float mb = std::acos(clamp(dot(vm.forward, vb.forward), -1.0f, 1.0f));
    CHECK(ab > 0.05f);
    CHECK(am > 0.0f && mb > 0.0f);
    CHECK_NEAR(am + mb, ab, 1e-3);
    // Ziel (gleich in beiden Ticks) bleibt im Zwischenbild nahe der Mitte. Nicht genau: input::interpolate führt den
    // Augpunkt auf der Sehne statt auf der Kreisbahn (bei 0,4 rad je Takt rund 6 Pixel daneben).
    const render::ScreenVertex c = project(vm, b.target);
    CHECK_NEAR(c.x, 320.0, 1.0);
    CHECK_NEAR(c.y, 240.0, 1.0);
}

TEST("world: Kamera Konstanten und Levelwerte der Exe") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    CHECK_EQ(exe.f32(0x55c358), kCameraGroundClearance);  // obj_raise_to_ground_47c390
    CHECK_EQ(exe.f32(0x55c4e4), kCameraBoundsMargin);     // clamp_to_camera_42fd80
    CHECK_EQ(exe.f32(0x55c3e8), 1000.0f);                 // camera_points_4f02a0, z
    CHECK_EQ(exe.u32(0x55c3c0), 0x3fc90fdbu);             // pi/2 in 0x47bd50, 0x47bda0
    CHECK_EQ(exe.u32(0x55c338), 0x40490fdbu);             // pi in 0x47bd50
    CHECK_EQ(exe.f32(0x55c9c8), 1.0f / 255.0f);           // Nebelfarbe in 0x534d80
    CHECK_EQ(exe.f32(0x55c314), 255.0f);
    // Leveltabelle 0x596478 (200 Byte je Eintrag): +0x58 Sichtweite, +0x24 Farbe (fn_4edb00 kopiert nach 0x5b7f28).
    CHECK_EQ(exe.cstring(exe.u32(0x596478 + 4)), std::string("C1M1A"));
    CHECK_EQ(exe.f32(0x596478 + 0x58), 1200.0f);
    CHECK_EQ(exe.u32(0x596478 + 0x24), 0xff6d6f65u);
    int at500 = 0;
    for (uint32_t i = 0; i < 25; ++i) {
        const float far_m = exe.f32(0x596478 + i * 200 + 0x58);
        CHECK(far_m >= 100.0f && far_m <= 1200.0f);
        if (far_m == 500.0f) ++at500;
    }
    CHECK_EQ(at500, 12);
}

TEST("world: Kamera auf allen 25 Karten") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const char* const maps[] = {"c1m1a", "c1m1b", "c1m1c", "c1m1d", "c1m2", "c1m3", "c1m4",   "c1m5", "c1m6",
                                "c1m7",  "c2m1",  "c2m2",  "c2m3",  "c2m4", "c2m5", "c2m6",   "c2m7", "c3m1",
                                "c3m2",  "c3m3",  "c3m4",  "c3m5",  "c3m6", "c3m7", "endgame"};
    const files::FileSystem fs(dir);
    int done = 0;
    for (const char* name : maps) {
        auto m = load_map_file(fs, name);
        if (!m) {
            test::fail(__FILE__, __LINE__, std::string(name) + ": " + m.error());
            continue;
        }
        const TerrainFile& t = m->terrain;
        Heightfield field;
        REQUIRE(field.build(heightfield_desc(t)).ok());
        GameCamera cam(field);
        const Box b = cam.bounds();
        // camera_points_4f02a0: min = Versatz, max = Punkte · Schritt + Versatz, z + 1000.
        CHECK_EQ(b.min.x, t.offset.x);
        CHECK_EQ(b.min.y, t.offset.y);
        CHECK_EQ(b.min.z, t.offset.z);
        CHECK_EQ(b.max.x, static_cast<float>(t.cells_x * 4 + 1) * t.step + t.offset.x);
        CHECK_EQ(b.max.y, static_cast<float>(t.cells_y * 4 + 1) * t.step + t.offset.y);
        CHECK_EQ(b.max.z, t.offset.z + 1000.0f);
        // Startpose über der Kartenmitte: in den Grenzen, über dem Boden.
        const vec2 centre{(b.min.x + b.max.x) * 0.5f, (b.min.y + b.max.y) * 0.5f};
        const input::CameraPose start = cam.start_pose(centre);
        CHECK(in_bounds(start.target, b, kCameraBoundsMargin));
        CHECK(in_bounds(start.eye, b, kCameraBoundsMargin));
        const std::optional<float> g = field.height_at(start.eye.x, start.eye.y);
        REQUIRE(g.has_value());
        CHECK(start.eye.z >= *g + kCameraGroundClearance - 1e-4f);
        // Nach Ziffernblock - (Zoomstufe 3, Abstand 50) und einem Takt ist die Ansicht eine andere.
        input::CameraControl ctl;
        ctl.cut(start);
        ctl.tick(1.0 / 30.0, cam);
        const CameraView before = make_camera_view(ctl.pose(), kW, kH);
        ctl.zoom_out();
        ctl.tick(1.0 / 30.0, cam);
        const CameraView after = make_camera_view(ctl.pose(), kW, kH);
        CHECK_EQ(ctl.pose().distance, 50.0f);
        CHECK(!near_equal(before.world_to_view, after.world_to_view, 1e-3f));
        const std::optional<float> g2 = field.height_at(after.eye.x, after.eye.y);
        REQUIRE(g2.has_value());
        CHECK(after.eye.z >= *g2 + kCameraGroundClearance - 1e-4f);
        CHECK(in_bounds(after.eye, b, kCameraBoundsMargin));
        ++done;
    }
    CHECK_EQ(done, 25);
}

// Tests der Skriptfahrten der Kamera (world/camera_script.cpp, Paket w7-hud-ton). Belege im Kopf von camera_script.cpp.
#include "test.h"

#include "core/debug_commands.h"
#include "core/math.h"
#include "input/camera_control.h"
#include "mission/scripts/c1m1a.h"
#include "world/camera.h"
#include "world/heightfield.h"

#include <cmath>
#include <string>
#include <vector>

using namespace restta;
using namespace restta::world;

namespace {

Heightfield flat_field() {
    HeightfieldDesc d;
    d.cells_x = 8;
    d.cells_y = 8;
    d.heights.assign(static_cast<size_t>(33) * 33, 0.0f);
    Heightfield h;
    const Status st = h.build(d);
    if (!st) test::fail(__FILE__, __LINE__, st.error());
    return h;
}

vec3 rot(vec4 q, vec3 v) {
    const vec3 u{q.x, q.y, q.z};
    const vec3 t = cross(u, v) * 2.0f;
    return v + t * q.w + cross(u, t);
}

vec4 norm4(vec4 q) {
    const float l = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    return q / l;
}

// quat_nlerp_53cde0 direkt aus den Quaternionen der Exe-Tabelle (Gegenrechnung ohne den Umweg über Blickwinkel).
vec4 nlerp_ref(vec4 a, vec4 b, float t) {
    if (a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w < 0.0f) b = -b;
    return norm4(a + (b - a) * t);
}

// Blickrichtung einer Pose wie camera_basis in world/camera.cpp.
vec3 pose_forward(const input::CameraPose& p) {
    return {-std::sin(p.look_yaw) * std::sin(p.look_pitch), std::cos(p.look_yaw) * std::sin(p.look_pitch),
            -std::cos(p.look_pitch)};
}

constexpr float kTargetDistance = 32.5f;

vec3 key_target(const mission::scripts::C1m1aCameraKey& k) {
    return k.eye + rot(norm4(k.rotation), vec3{0.0f, 0.0f, -1.0f}) * kTargetDistance;
}

bool near3(vec3 a, vec3 b, float eps) {
    return std::fabs(a.x - b.x) <= eps && std::fabs(a.y - b.y) <= eps && std::fabs(a.z - b.z) <= eps;
}

// Setzt das aktive Debug-Register beim Verlassen des Tests zurück.
struct ActiveGuard {
    ActiveGuard() = default;
    ActiveGuard(const ActiveGuard&) = delete;
    ActiveGuard& operator=(const ActiveGuard&) = delete;
    ActiveGuard(ActiveGuard&&) = delete;
    ActiveGuard& operator=(ActiveGuard&&) = delete;
    ~ActiveGuard() { debug::set_active(nullptr); }
};

}  // namespace

TEST("world: Skriptfahrt Halte von C1M1A ohne Rollen") {
    // Voraussetzung für die Abbildung Ziel/Augpunkt -> Quaternion: die rechte Achse bleibt waagerecht.
    for (const auto& k : mission::scripts::c1m1a_camera_keys()) {
        const vec3 right = rot(norm4(k.rotation), vec3{1.0f, 0.0f, 0.0f});
        CHECK_NEAR(right.z, 0.0f, 1e-4f);
    }
}

TEST("world: Skriptfahrt C1M1A Anfang, Mitte und Ende wie camera_control_update_4f1c20") {
    const Heightfield field = flat_field();
    GameCamera cam(field);
    const auto keys = mission::scripts::c1m1a_camera_keys();
    const auto& a = keys[0];
    const auto& b = keys[1];
    CHECK(!cam.script_active());
    cam.begin_script({key_target(a), a.eye}, {key_target(b), b.eye},
                     10.0f);  // c1m1a_begin_mission_4e7ab0: erste Fahrt 10 s
    CHECK(cam.script_active());

    input::CameraPose pose;
    pose.yaw = 1.25f;
    pose.distance = 50.0f;
    // Anfang: Schritt mit dt 0 liefert die Pose "von".
    CHECK(!cam.step_script(pose, 0.0));
    CHECK(near3(pose.eye, a.eye, 1e-3f));
    CHECK(near3(pose_forward(pose), rot(norm4(a.rotation), vec3{0, 0, -1}), 1e-4f));
    CHECK(near3(pose.target, key_target(a), 1e-2f));
    CHECK_NEAR(pose.yaw, 1.25f, 0.0f);  // Orbit der Verwaltung bleibt
    CHECK_NEAR(pose.distance, 50.0f, 0.0f);

    // Mitte: 150 Schritte zu 1/30 s = 5 s, Anteil 0,5.
    bool ended = false;
    for (int i = 0; i < 150; ++i) ended = cam.step_script(pose, 1.0 / 30.0) || ended;
    CHECK(!ended);
    const vec3 mid_eye = a.eye + (b.eye - a.eye) * 0.5f;
    CHECK(near3(pose.eye, mid_eye, 0.05f));
    const vec4 q = nlerp_ref(norm4(a.rotation), norm4(b.rotation), 0.5f);
    CHECK(near3(pose_forward(pose), rot(q, vec3{0, 0, -1}), 1e-3f));

    // Ende genau einmal: bis 10 s kein Ende, im Tick über 10 s true, danach nie wieder.
    int ends = 0;
    int tick_of_end = -1;
    for (int i = 150; i < 400; ++i)
        if (cam.step_script(pose, 1.0 / 30.0)) {
            ++ends;
            tick_of_end = i + 1;
        }
    CHECK_EQ(ends, 1);
    CHECK(tick_of_end == 300 || tick_of_end == 301);  // float-Zeit wie 0x5b85fc
    CHECK(near3(pose.eye, b.eye, 1e-3f));
    CHECK(near3(pose_forward(pose), rot(norm4(b.rotation), vec3{0, 0, -1}), 1e-4f));
    // Die Kamera hält danach (C1M1A setzt Bit 7), bis end_script.
    CHECK(cam.script_active());
    cam.end_script();
    CHECK(!cam.script_active());
    input::CameraPose untouched;
    CHECK(!cam.step_script(untouched, 1.0 / 30.0));
    CHECK(near3(untouched.eye, input::CameraPose{}.eye, 0.0f));
}

TEST("world: Skriptfahrt end_script bricht ab, ohne Ende zu melden") {
    const Heightfield field = flat_field();
    GameCamera cam(field);
    cam.begin_script({{10, 0, 0}, {0, 0, 0}}, {{10, 10, 0}, {0, 10, 0}}, 4.0f);
    input::CameraPose pose;
    for (int i = 0; i < 30; ++i) CHECK(!cam.step_script(pose, 1.0 / 30.0));
    CHECK(near3(pose.eye, {0, 2.5f, 0}, 1e-3f));  // 1 s von 4 s
    cam.end_script();
    CHECK(!cam.script_active());
    for (int i = 0; i < 200; ++i) CHECK(!cam.step_script(pose, 1.0 / 30.0));
    // Neue Fahrt nach dem Abbruch beginnt bei 0.
    cam.begin_script({{10, 0, 0}, {0, 0, 0}}, {{10, 10, 0}, {0, 10, 0}}, 1.0f);
    int ends = 0;
    for (int i = 0; i < 60; ++i) ends += cam.step_script(pose, 1.0 / 30.0) ? 1 : 0;
    CHECK_EQ(ends, 1);
}

TEST("world: Skriptfahrt ohne Weg steht und endet nicht von selbst (ORIGINAL)") {
    const Heightfield field = flat_field();
    GameCamera cam(field);
    // Gleicher Augpunkt (C1M7 0x4d1380, C1M1D 0x4ebe00): Bit 3 fehlt, Zeit bleibt 0, Kamera auf "von".
    cam.begin_script({{20, 0, 0}, {0, 0, 5}}, {{0, 20, 0}, {0, 0, 5}}, 4.0f);
    input::CameraPose pose;
    int ends = 0;
    for (int i = 0; i < 600; ++i) ends += cam.step_script(pose, 1.0 / 30.0) ? 1 : 0;
    CHECK_EQ(ends, 0);
    CHECK(cam.script_active());
    CHECK(near3(pose.eye, {0, 0, 5}, 0.0f));
    CHECK(near3(pose_forward(pose), normalize(vec3{20, 0, -5}), 1e-4f));  // Drehung "von", nie "nach"
    cam.end_script();
    CHECK(!cam.script_active());
}

TEST("world: Skriptfahrt ohne Dauer endet im ersten Schritt auf der Pose von (ORIGINAL)") {
    const Heightfield field = flat_field();
    GameCamera cam(field);
    // C3M3 0x4dadd0: Dauer 0 ist ein Schnitt auf "von".
    cam.begin_script({{20, 0, 0}, {0, 0, 5}}, {{40, 0, 0}, {30, 0, 5}}, 0.0f);
    input::CameraPose pose;
    CHECK(cam.step_script(pose, 1.0 / 30.0));
    CHECK(near3(pose.eye, {0, 0, 5}, 0.0f));
    CHECK(!cam.step_script(pose, 1.0 / 30.0));
    CHECK(cam.script_active());
}

TEST("world: Skriptfahrt Debug-Befehl camera") {
    debug::Registry reg;
    debug::set_active(&reg);
    const ActiveGuard guard{};  // auch bei REQUIRE: aktives Register vor reg zurücksetzen (ein restta_tests für alle)
    {
        const Heightfield field = flat_field();
        GameCamera cam(field);
        CHECK(!cam.script_active());  // meldet "camera" an
        const debug::Handler* h = reg.find("camera");
        REQUIRE(h != nullptr);
        cam.begin_script({{10, 0, 0}, {0, 0, 0}}, {{10, 10, 0}, {0, 10, 0}}, 2.0f);
        input::CameraPose pose;
        for (int i = 0; i < 30; ++i) cam.step_script(pose, 1.0 / 30.0);
        debug::Output out;
        (void)(*h)(debug::Args{}, out);
        const std::vector<std::string>& l = out.lines();
        REQUIRE(l.size() >= 12);
        CHECK_EQ(l[0], std::string("fahrt: fährt"));
        CHECK_EQ(l[2], std::string("dauer: 2.000"));
        CHECK_EQ(l[3], std::string("anteil: 0.500"));
        CHECK_EQ(l[8], std::string("auge: 0.00,5.00,0.00"));
        CHECK_EQ(l[11], std::string("eingabe_gesperrt: ja"));
    }
    CHECK(reg.find("camera") == nullptr);  // mit der Kamera abgemeldet
    debug::set_active(nullptr);
}

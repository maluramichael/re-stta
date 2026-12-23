// Tests für render/lighting.h mit handgerechneten Werten (docs/engine/renderer.md 3.8, 5.1).
#include "test.h"

#include "render/lighting.h"

#include <cmath>
#include <limits>

using namespace restta;
using namespace restta::render;

namespace {

// Bit 0 der Fläche: beidseitig sichtbar (face_visible).
constexpr bool kTwoSided = true;
constexpr bool kOneSided = false;

bool vnear(vec3 a, vec3 b, float eps = 1e-5f) {
    return near_equal(a.x, b.x, eps) && near_equal(a.y, b.y, eps) && near_equal(a.z, b.z, eps);
}

NodeLighting base(std::span<const ModelLight> lights = {}) {
    NodeLighting l;
    l.ambient = {100, 50, 25, 255};
    l.lights = lights;
    return l;
}

}  // namespace

TEST("render: Licht nur Grundfarbe") {
    CHECK_EQ(vertex_colour(base(), {0, 0, 1}), argb(255, 100, 50, 25));
    NodeLighting l = base();
    l.ambient = {10.5f, 11.5f, 0.4f, 128};  // Runden: .5 zur geraden
    CHECK_EQ(vertex_colour(l, {0, 0, 1}), argb(128, 10, 12, 0));
}

TEST("render: Licht frontal, schräg und abgewandt") {
    const ModelLight front{{0, 0, 1}, 0.5f, {100, 60, 20}};
    // n · L = 1: + 0.5 · (100, 60, 20) = (50, 30, 10)
    CHECK_EQ(vertex_colour(base({&front, 1}), {0, 0, 1}), argb(255, 150, 80, 35));
    // 60 Grad: n · L = 0.5: + (25, 15, 5)
    const vec3 n60{0.0f, std::sqrt(3.0f) / 2.0f, 0.5f};
    CHECK_EQ(vertex_colour(base({&front, 1}), n60), argb(255, 125, 65, 30));
    // abgewandt und genau senkrecht: kein Beitrag
    CHECK_EQ(vertex_colour(base({&front, 1}), {0, 0, -1}), argb(255, 100, 50, 25));
    CHECK_EQ(vertex_colour(base({&front, 1}), {1, 0, 0}), argb(255, 100, 50, 25));
    // zwei Lichter addieren sich
    const ModelLight two[2] = {front, {{1, 0, 0}, 1.0f, {0, 0, 100}}};
    CHECK_EQ(vertex_colour(base(two), normalize(vec3{1, 0, 1})),
             argb(255, 100 + 35, 50 + 21, 25 + 7 + 71));  // 0.7071 · 0.5 · (100, 60, 20) + 0.7071 · (0, 0, 100)
}

TEST("render: Licht klemmt auf 255") {
    const ModelLight hot{{0, 0, 1}, 10.0f, {100, 100, 100}};
    CHECK_EQ(vertex_colour(base({&hot, 1}), {0, 0, 1}), argb(255, 255, 255, 255));
    // Alpha kommt nur aus der Grundfarbe; ABWEICHUNG: über 255 geklemmt, unter 0 wird 0.
    NodeLighting l = base({&hot, 1});
    l.ambient = {-50, 0, 0, 300};
    CHECK_EQ(vertex_colour(l, {0, 0, -1}), argb(255, 0, 0, 0));
}

TEST("render: Gegenrichtung hellt auf") {
    NodeLighting l = base();
    l.back_direction = {0, 0, -1};
    l.back_colour = {10, 20, 30};
    // c · n = -1 < 0: rgb -= (-1) · g, also + (10, 20, 30)
    CHECK_EQ(vertex_colour(l, {0, 0, 1}), argb(255, 110, 70, 55));
    // c · n = +1: kein Beitrag
    CHECK_EQ(vertex_colour(l, {0, 0, -1}), argb(255, 100, 50, 25));
    // c · n = 0: kein Beitrag (nur echt kleiner)
    CHECK_EQ(vertex_colour(l, {1, 0, 0}), argb(255, 100, 50, 25));
    // NaN-Normale zählt beim Gegenlicht als "kleiner" (Wert wird NaN, geklemmt 0), Lichter nicht
    const float nan = std::numeric_limits<float>::quiet_NaN();
    CHECK_EQ(vertex_colour(l, {nan, nan, nan}), argb(255, 0, 0, 0));
}

TEST("render: Richtungen in den Modellraum") {
    // Einheitsmatrix: nur Vorzeichen (Faktor -1.0 aus 0x1002881c).
    CHECK(vnear(view_to_model_negated(mat4::identity(), {1, 2, 3}), {-1, -2, -3}));
    // Drehung um z um 90 Grad: R bildet x auf y ab, R^T · (1, 0, 0) = (0, -1, 0), negiert (0, 1, 0).
    const mat4 rz = mat4::rotate_z(deg_to_rad(90.0f));
    CHECK(vnear(view_to_model_negated(rz, {1, 0, 0}), {0, 1, 0}));
    // Licht, das im Sichtraum entlang -z fällt, beleuchtet im Modellraum Flächen mit Normale +z (ohne Drehung).
    const ModelLight ml = light_to_model(mat4::identity(), Light{{0, 0, -1}, 2.0f, {1, 2, 3}});
    CHECK(vnear(ml.to_light, {0, 0, 1}));
    CHECK_EQ(ml.intensity, 2.0f);
    CHECK(ml.colour == (vec3{1, 2, 3}));
}

TEST("render: Augpunkt im Modellraum") {
    const mat4 t = mat4::translate({0, 0, -10});
    CHECK(vnear(eye_in_model(t), {0, 0, 10}));
    // Mit Drehung: der Augpunkt landet nach der Modell-zu-Sicht-Matrix im Ursprung.
    const mat4 mv = mat4::translate({1, 2, -10}) * mat4::rotate_y(deg_to_rad(90.0f));
    const vec3 eye = eye_in_model(mv);
    CHECK(vnear(transform_point(mv, eye), {0, 0, 0}, 1e-4f));
    CHECK(vnear(eye, transform_point(inverse(mv), {0, 0, 0}), 1e-4f));
}

TEST("render: Rückseitentest") {
    const vec3 n{0, 0, 1}, v0{0, 0, 0};
    CHECK(face_visible(n, v0, {0, 0, 5}, kOneSided));
    CHECK(!face_visible(n, v0, {0, 0, -5}, kOneSided));
    CHECK(face_visible(n, v0, {0, 0, -5}, kTwoSided));  // beidseitig (Bit 0)
    CHECK(!face_visible(n, v0, {3, 4, 0}, kOneSided));  // in der Ebene: 0 gilt als Rückseite
    CHECK(face_visible(n, {1, 1, 1}, {0, 0, 1.5f}, kOneSided));
    const float nan = std::numeric_limits<float>::quiet_NaN();
    CHECK(!face_visible(n, v0, {nan, 0, 0}, kOneSided));
}

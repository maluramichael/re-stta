#include "test.h"

#include "core/clock.h"
#include "core/math.h"
#include "core/tone.h"

#include <cmath>
#include <cstdint>
#include <vector>

using namespace restta;

namespace {
bool vnear(vec3 a, vec3 b, float eps = 1e-5f) {
    return near_equal(a.x, b.x, eps) && near_equal(a.y, b.y, eps) && near_equal(a.z, b.z, eps);
}
}  // namespace

TEST("math: Vektoren") {
    const vec3 a{1, 2, 3}, b{4, 5, 6};
    CHECK(a + b == (vec3{5, 7, 9}));
    CHECK(b - a == (vec3{3, 3, 3}));
    CHECK(a * 2.0f == (vec3{2, 4, 6}));
    CHECK(2.0f * a == (vec3{2, 4, 6}));
    CHECK_EQ(dot(a, b), 32.0f);
    CHECK(cross(vec3{1, 0, 0}, vec3{0, 1, 0}) == (vec3{0, 0, 1}));
    CHECK_NEAR(length(vec3{3, 4, 0}), 5.0, 1e-6);
    CHECK(vnear(normalize(vec3{0, 0, 7}), vec3{0, 0, 1}));
    CHECK(normalize(vec3{}) == vec3{});  // Nullvektor bleibt
    CHECK(lerp(vec2{0, 0}, vec2{10, 20}, 0.5f) == (vec2{5, 10}));
    CHECK_NEAR(lerp(1.0f, 3.0f, 0.25f), 1.5, 1e-6);
    CHECK_EQ(clamp(5, 0, 3), 3);
    CHECK_NEAR(deg_to_rad(180.0f), kPi, 1e-6);
    CHECK((vec4{1, 2, 3, 4}.xyz() == vec3{1, 2, 3}));
}

TEST("math: mat4 Grundlagen") {
    const mat4 i = mat4::identity();
    CHECK(transform_point(i, {1, 2, 3}) == (vec3{1, 2, 3}));
    const mat4 t = mat4::translate({10, 20, 30});
    CHECK(transform_point(t, {1, 2, 3}) == (vec3{11, 22, 33}));
    CHECK(transform_dir(t, {1, 2, 3}) == (vec3{1, 2, 3}));  // Richtungen verschiebt nichts
    CHECK_EQ(t.m[12], 10.0f);                               // spaltenweise wie OpenGL: Verschiebung in m[12..14]
    const mat4 s = mat4::scale({2, 3, 4});
    CHECK(transform_point(s * t, {0, 0, 0}) == (vec3{20, 60, 120}));  // erst t, dann s
    CHECK(vnear(transform_point(mat4::rotate_z(kPi / 2), {1, 0, 0}), {0, 1, 0}));
    CHECK(vnear(transform_point(mat4::rotate_x(kPi / 2), {0, 1, 0}), {0, 0, 1}));
    CHECK(vnear(transform_point(mat4::rotate_y(kPi / 2), {0, 0, 1}), {1, 0, 0}));
    CHECK(near_equal(mat4::rotate({0, 0, 5}, 0.7f), mat4::rotate_z(0.7f)));
    CHECK(near_equal(transpose(transpose(t)), t));
}

TEST("math: mat4 Inverse") {
    const mat4 m = mat4::translate({1, -2, 3}) * mat4::rotate({1, 1, 0}, 0.9f) * mat4::scale({2, 0.5f, 4});
    bool ok = false;
    const mat4 inv = inverse(m, &ok);
    CHECK(ok);
    CHECK(near_equal(m * inv, mat4::identity(), 1e-5f));
    CHECK(near_equal(inv * m, mat4::identity(), 1e-5f));
    const mat4 singular = mat4::scale({1, 0, 1});
    inverse(singular, &ok);
    CHECK(!ok);
}

TEST("math: Projektionen wie OpenGL") {
    // glOrtho(0, 640, 480, 0, -1, 1): Bildschirmpixel auf NDC, y nach unten wie das Front End.
    const mat4 o = mat4::ortho({0, 640, 480, 0, -1, 1});
    CHECK(vnear(transform_point(o, {0, 0, 0}), {-1, 1, 0}));
    CHECK(vnear(transform_point(o, {640, 480, 0}), {1, -1, 0}));
    // Perspektive: Punkt auf der nahen Ebene landet bei z = -1, auf der fernen bei z = +1.
    const mat4 p = mat4::perspective(deg_to_rad(90.0f), 1.0f, 1.0f, 100.0f);
    CHECK(vnear(transform_point(p, {0, 0, -1}), {0, 0, -1}));
    CHECK(vnear(transform_point(p, {0, 0, -100}), {0, 0, 1}, 1e-4f));
    CHECK(vnear(transform_point(p, {1, 1, -1}), {1, 1, -1}));  // 90 Grad: Rand der nahen Ebene
    // look_at: Kamera bei (0,0,5) blickt auf den Ursprung -> Ursprung liegt bei z = -5 im Kameraraum.
    const mat4 v = mat4::look_at({0, 0, 5}, {0, 0, 0}, {0, 1, 0});
    CHECK(vnear(transform_point(v, {0, 0, 0}), {0, 0, -5}));
    CHECK(vnear(transform_point(v, {1, 0, 0}), {1, 0, -5}));
}

TEST("clock: feste Schritte") {
    FixedClock c(0.1, 5);
    c.reset(10.0);
    CHECK_EQ(c.advance(10.0), 1);   // Schritt bei 10.0 fällig
    CHECK_EQ(c.advance(10.05), 0);  // nächster erst bei 10.1
    CHECK_NEAR(c.wait_seconds(10.05), 0.05, 1e-9);
    CHECK_NEAR(c.alpha(10.05), 0.5, 1e-9);
    CHECK_EQ(c.advance(10.1), 1);
    CHECK_EQ(c.advance(10.35), 2);  // 10.2 und 10.3
    CHECK_EQ(c.steps(), 4u);
    CHECK_EQ(c.dropped(), 0u);
}

TEST("clock: kein Aufholen nach langer Pause") {
    FixedClock c(0.1, 5);
    c.reset(0.0);
    CHECK_EQ(c.advance(0.0), 1);
    CHECK_EQ(c.advance(10.0), 5);  // höchstens max_steps
    CHECK(c.dropped() > 90u);      // der Rest von etwa 100 Schritten ist verworfen
    CHECK_EQ(c.advance(10.0), 0);  // danach im Takt ab jetzt
    CHECK_EQ(c.advance(10.1), 1);
}

TEST("clock: erster advance ohne reset") {
    FixedClock c(1.0 / 30.0);
    CHECK_EQ(c.advance(123.0), 1);
    CHECK_EQ(c.advance(123.0), 0);
}

TEST("tone: Sinus mit richtiger Frequenz") {
    // 441 Hz bei 44100 Hz: genau 100 Samples je Periode, 1 Sekunde hat 441 Perioden.
    SineTone t(441.0, 44100.0, 0.5);
    std::vector<int16_t> buf(44100 * 2);
    t.render(buf.data(), 44100, 2);
    int crossings = 0;
    for (size_t i = 2; i < buf.size(); i += 2) {
        if (buf[i - 2] < 0 && buf[i] >= 0) ++crossings;  // Nulldurchgänge nach oben, linker Kanal
        CHECK(buf[i] == buf[i + 1]);                     // beide Kanäle gleich
    }
    CHECK(crossings >= 440 && crossings <= 441);
    int16_t peak = 0;
    for (const int16_t v : buf) peak = v > peak ? v : peak;
    CHECK(peak > 16000 && peak <= 16384);  // Amplitude 0.5
}

// The 32-bit Windows build computes float math in double and rounds (MSVC headers); Linux has to do the same
// (platform/posix_math.cpp, RST-6051), else one bit in a yaw lets a fight with the same seed run differently.
TEST("math: float functions round like the double ones") {
    int different = 0;
    for (int i = 1; i <= 100000; ++i) {
        const volatile float v = static_cast<float>(i) * 1e-5f;  // volatile: nothing is computed at compile time
        const float x = v, y = 1.5f - x;
        const double dx = x, dy = y;
        const auto same = [&different](float got, double want) { different += got != static_cast<float>(want); };
        same(std::sin(x), std::sin(dx));
        same(std::cos(x), std::cos(dx));
        same(std::tan(x), std::tan(dx));
        same(std::asin(x), std::asin(dx));
        same(std::acos(x), std::acos(dx));
        same(std::atan(x), std::atan(dx));
        same(std::atan2(y, x), std::atan2(dy, dx));
        same(std::exp(x), std::exp(dx));
        same(std::log(x), std::log(dx));
        same(std::log10(x), std::log10(dx));
        same(std::pow(x, y), std::pow(dx, dy));
    }
    CHECK_EQ(different, 0);
}

// Tests für audio/spatial.h (ton-video.md 5.1 "Spatial").
#include "test.h"

#include "audio/spatial.h"

#include <cmath>
#include <limits>

using namespace restta;
using namespace restta::audio;

TEST("audio: Verstärkung 1 bis zum Mindestabstand") {
    CHECK_EQ(distance_gain(0.0f, 10.0f), 1.0f);
    CHECK_EQ(distance_gain(5.0f, 10.0f), 1.0f);
    CHECK_EQ(distance_gain(10.0f, 10.0f), 1.0f);
    CHECK(distance_gain(10.5f, 10.0f) < 1.0f);
    const Listener l;
    const Spatial s = compute_spatial(l, {vec3{0, 0, -9}, vec3{}, 10.0f});
    CHECK_EQ(s.gain, 1.0f);
}

TEST("audio: Rolloff 4 halbiert bei 1,25 mal Mindestabstand (Annahme bis T12)") {
    CHECK_EQ(kRolloff, 4.0f);  // sound_init_4f3ab0, FSOUND_3D_Listener_SetRolloffFactor(4.0)
    CHECK_NEAR(distance_gain(12.5f, 10.0f), 0.5, 1e-6);
    CHECK_NEAR(distance_gain(20.0f, 10.0f), 10.0 / 50.0, 1e-6);
    float last = 1.0f;
    for (int step = 10; step < 3000; step += 7) {
        const float d = static_cast<float>(step);
        const float g = distance_gain(d, 10.0f);
        CHECK(g <= last);
        CHECK(g > 0.0f);
        last = g;
    }
    // Schutz: Mindestabstand 0 teilt nicht durch 0.
    const float g0 = distance_gain(5.0f, 0.0f);
    CHECK(g0 >= 0.0f && g0 < 0.001f);
    CHECK_EQ(distance_gain(0.0f, 0.0f), 1.0f);
}

TEST("audio: Panorama links und rechts") {
    Listener l;  // Blick entlang -z, oben +y: rechts ist +x
    CHECK_NEAR(direction_pan(l, vec3{10, 0, 0}), 1.0, 1e-6);
    CHECK_NEAR(direction_pan(l, vec3{-10, 0, 0}), -1.0, 1e-6);
    CHECK_NEAR(direction_pan(l, vec3{0, 0, -10}), 0.0, 1e-6);
    CHECK_NEAR(direction_pan(l, vec3{0, 0, 10}), 0.0, 1e-6);
    CHECK_NEAR(direction_pan(l, vec3{10, 0, -10}), std::sqrt(0.5), 1e-6);
    CHECK_EQ(direction_pan(l, l.pos), 0.0f);
    // Gedrehter Hörer: Blick entlang +x, rechts ist dann +z.
    l.pos = vec3{100, 5, 100};
    l.forward = vec3{1, 0, 0};
    CHECK(direction_pan(l, vec3{100, 5, 120}) > 0.99f);
    CHECK(direction_pan(l, vec3{100, 5, 80}) < -0.99f);
    // Verstärkung je Kanal
    PanGains g = pan_gains(0.0f);
    CHECK_EQ(g.left, 1.0f);
    CHECK_EQ(g.right, 1.0f);
    g = pan_gains(1.0f);
    CHECK_EQ(g.left, 0.0f);
    CHECK_EQ(g.right, 1.0f);
    g = pan_gains(-0.5f);
    CHECK_EQ(g.left, 1.0f);
    CHECK_EQ(g.right, 0.5f);
    g = pan_gains(std::numeric_limits<float>::quiet_NaN());
    CHECK_EQ(g.left, 1.0f);
    CHECK_EQ(g.right, 1.0f);
}

namespace {

vec3 flip_x(vec3 v) {
    return {-v.x, v.y, v.z};
}

// Panorama so, wie FMOD/DirectSound3D es linkshändig sieht: rechts = cross(oben, vorn).
float fmod_style_pan(const Listener& l, vec3 src) {
    const vec3 p = flip_x(l.pos), f = flip_x(l.forward), u = flip_x(l.up), s = flip_x(src);
    const vec3 right = normalize(cross(u, f));
    return dot(normalize(s - p), right);
}

}  // namespace

TEST("audio: Händigkeit wie FMOD nach x-Negation") {
    // 0x4f4910 und 0x4f4f60 negieren x für FMOD. Das linkshändige Panorama auf den negierten Werten muss dem
    // rechtshändigen auf den Spielwerten gleichen.
    const vec3 forwards[] = {{0, 0, -1}, {1, 0, 0}, {0.6f, -0.3f, 0.74f}, {-0.2f, 0.1f, -0.97f}};
    const vec3 srcs[] = {{10, 0, 0}, {-3, 2, 7}, {50, -10, -40}, {0.5f, 0, 0.1f}};
    for (const vec3 f : forwards) {
        Listener l;
        l.pos = vec3{1, 2, 3};
        l.forward = normalize(f);
        l.up = normalize(cross(cross(l.forward, vec3{0, 1, 0}), l.forward));
        for (const vec3 s : srcs) CHECK_NEAR(direction_pan(l, s), fmod_style_pan(l, s), 1e-5);
    }
}

TEST("audio: Ausschluss erst über der Reichweite") {
    const Listener l;
    const vec3 src{300, 400, 0};     // Abstand 500
    CHECK(!culled(l, src, 500.0f));  // Gleichheit spielt noch (0x4f4910, test ah, 0x41)
    CHECK(!culled(l, src, 600.0f));
    CHECK(culled(l, src, 499.9f));
    // Reichweite 0: 2D-Ton, keine Prüfung (Vergleich gegen 0 in 0x4f4910 vorher).
    CHECK(!culled(l, vec3{1e6f, 0, 0}, 0.0f));
    // Negative Reichweite: kein Sonderfall im Original, der Abstand ist immer größer.
    CHECK(culled(l, vec3{}, -1.0f));
    CHECK(!culled(l, src, std::numeric_limits<float>::quiet_NaN()));
    // NaN als Abstand spielt (ungeordneter Vergleich springt im Original in den Spielzweig).
    const float nan = std::numeric_limits<float>::quiet_NaN();
    CHECK(!culled(l, vec3{nan, 0, 0}, 10.0f));
}

TEST("audio: Doppler") {
    Listener l;
    const vec3 src{0, 0, -100};
    CHECK_EQ(doppler_pitch(l, src, vec3{}), 1.0f);
    // Quelle kommt mit 34 Einheiten/s auf den Hörer zu: 340 / (340 - 34).
    CHECK_NEAR(doppler_pitch(l, src, vec3{0, 0, 34}), 340.0 / 306.0, 1e-5);
    CHECK(doppler_pitch(l, src, vec3{0, 0, -34}) < 1.0f);
    // Quer zur Blickachse: kein Doppler.
    CHECK_NEAR(doppler_pitch(l, src, vec3{50, 0, 0}), 1.0, 1e-6);
    // Begrenzung: auch absurd schnelle Quellen bleiben endlich.
    const float hi = doppler_pitch(l, src, vec3{0, 0, 1e9f});
    const float lo = doppler_pitch(l, src, vec3{0, 0, -1e9f});
    CHECK_NEAR(hi, 2.0, 1e-5);        // 340 / (340 - 170)
    CHECK_NEAR(lo, 2.0 / 3.0, 1e-5);  // 340 / (340 + 170)
    // Hörer bewegt sich auf die Quelle zu.
    l.velocity = vec3{0, 0, -34};
    CHECK_NEAR(doppler_pitch(l, src, vec3{}), 374.0 / 340.0, 1e-5);
    const Spatial s = compute_spatial(l, {src, vec3{}, 10.0f});
    CHECK_NEAR(s.pitch, 374.0 / 340.0, 1e-5);
    CHECK_NEAR(s.gain, 10.0 / (10.0 + 4.0 * 90.0), 1e-6);
    CHECK_NEAR(s.pan, 0.0, 1e-6);
}

// 3D-Hörer an der Kamera (audio/listener.h): Lage und Richtung aus der Sichtmatrix des Einsatzes (Welt in m, z oben,
// Sichtraum mit Blick entlang -z, x rechts, y oben; world/camera.h), Zustand wie 0x5ba06c, Weitergabe an den Mischer.
#include "test.h"

#include "audio/listener.h"
#include "audio/sound_def.h"
#include "audio/sound_system.h"
#include "audio/sound_tables.h"
#include "audio/spatial.h"
#include "core/files.h"
#include "core/math.h"

#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

using namespace restta;

namespace {

void put16(std::vector<uint8_t>& b, uint32_t v) {
    b.push_back(static_cast<uint8_t>(v));
    b.push_back(static_cast<uint8_t>(v >> 8));
}
void put32(std::vector<uint8_t>& b, uint32_t v) {
    put16(b, v & 0xffff);
    put16(b, v >> 16);
}
void put_tag(std::vector<uint8_t>& b, const char* t) {
    b.insert(b.end(), t, t + 4);
}

std::vector<uint8_t> pcm_wav(int frames, int rate, int16_t value) {
    const uint32_t data = static_cast<uint32_t>(frames * 2);
    std::vector<uint8_t> b;
    put_tag(b, "RIFF");
    put32(b, 36 + data);
    put_tag(b, "WAVE");
    put_tag(b, "fmt ");
    put32(b, 16);
    put16(b, 1);
    put16(b, 1);
    put32(b, static_cast<uint32_t>(rate));
    put32(b, static_cast<uint32_t>(rate * 2));
    put16(b, 2);
    put16(b, 16);
    put_tag(b, "data");
    put32(b, data);
    for (int i = 0; i < frames; ++i) put16(b, static_cast<uint16_t>(value));
    return b;
}

bool near3(const vec3& a, const vec3& b, float eps = 1e-5f) {
    return std::fabs(a.x - b.x) <= eps && std::fabs(a.y - b.y) <= eps && std::fabs(a.z - b.z) <= eps;
}

}  // namespace

TEST("audio: Hörer aus der Sichtmatrix, Lage und Richtung") {
    // Kamera über der Karte, blickt schräg nach Norden (+y) hinunter, z oben (Welt des Einsatzes).
    const vec3 eye{100.0f, 50.0f, 30.0f};
    const vec3 target{100.0f, 80.0f, 0.0f};
    const mat4 view = mat4::look_at(eye, target, vec3{0, 0, 1});
    const audio::Listener l = audio::listener_from_view(eye, view);
    CHECK(near3(l.pos, eye));
    CHECK(near3(l.forward, normalize(target - eye)));
    CHECK_NEAR(length(l.up), 1.0, 1e-5);
    CHECK_NEAR(dot(l.up, l.forward), 0.0, 1e-5);
    CHECK(l.up.z > 0.0f);  // oben zeigt zum Himmel
    CHECK(near3(l.velocity, vec3{}));
    // Oben ist die Sicht-y-Achse in der Welt: transform_dir(view, up) = (0,1,0).
    CHECK(near3(transform_dir(view, l.up), vec3{0, 1, 0}));
    CHECK(near3(transform_dir(view, l.forward), vec3{0, 0, -1}));
}

TEST("audio: Hörer rechts im Bild ist rechts im Panorama") {
    const vec3 eye{10.0f, 10.0f, 20.0f};
    const mat4 view = mat4::look_at(eye, vec3{40.0f, 10.0f, 0.0f}, vec3{0, 0, 1});  // Blick nach Osten (+x)
    const audio::Listener l = audio::listener_from_view(eye, view);
    // Ein Punkt mit Sicht-x > 0 (Bildschirm rechts) muss rechts klingen.
    const vec3 right_of_view = transform_point(inverse(view), vec3{5.0f, 0.0f, -10.0f});
    CHECK(transform_point(view, right_of_view).x > 0.0f);
    CHECK(audio::direction_pan(l, right_of_view) > 0.4f);  // cos = 5 / sqrt(125)
    const vec3 left_of_view = transform_point(inverse(view), vec3{-5.0f, 0.0f, -10.0f});
    CHECK(audio::direction_pan(l, left_of_view) < -0.4f);
    // Blick nach Osten mit z oben: Süden (-y) liegt rechts.
    CHECK(audio::direction_pan(l, eye + vec3{0, -10, 0}) > 0.9f);
    const vec3 ahead = eye + l.forward * 10.0f;
    CHECK_NEAR(audio::direction_pan(l, ahead), 0.0, 1e-5);
}

TEST("audio: Hörer aus Kamera mit schiefem oder leerem Oben") {
    const audio::Listener l = audio::listener_from_camera(vec3{1, 2, 3}, vec3{0, 2, 0}, vec3{0, 1, 1});
    CHECK(near3(l.forward, vec3{0, 1, 0}));
    CHECK(near3(l.up, vec3{0, 0, 1}));
    const audio::Listener z = audio::listener_from_camera(vec3{1, 2, 3}, vec3{}, vec3{0, 0, 1});
    CHECK(near3(z.pos, vec3{1, 2, 3}));
    CHECK(near3(z.forward, audio::Listener{}.forward));  // Vorgabe
    const audio::Listener p = audio::listener_from_camera(vec3{}, vec3{0, 0, 1}, vec3{0, 0, 5});
    CHECK(near3(p.up, audio::Listener{}.up));  // Oben parallel zum Blick: Vorgabe
}

TEST("audio: ListenerTracker Zustand wie 0x5ba06c") {
    audio::ListenerTracker t;
    CHECK(!t.has_listener());
    const mat4 view = mat4::look_at(vec3{0, 0, 10}, vec3{0, 10, 0}, vec3{0, 0, 1});
    t.update(vec3{0, 0, 10}, view);
    CHECK(t.has_listener());
    CHECK_EQ(t.updates(), 1u);
    CHECK(near3(t.previous_position(), vec3{0, 0, 10}));  // erstes Update: vorige = eigene Lage
    const mat4 view2 = mat4::look_at(vec3{5, 0, 10}, vec3{5, 10, 0}, vec3{0, 0, 1});
    t.update(vec3{5, 0, 10}, view2);
    CHECK(near3(t.previous_position(), vec3{0, 0, 10}));
    CHECK(near3(t.listener().pos, vec3{5, 0, 10}));
    CHECK(near3(t.listener().velocity, vec3{}));  // ORIGINAL: Geschwindigkeit verworfen
    t.reset();                                    // sound_init_block_4f4f40
    CHECK(!t.has_listener());
    t.update(vec3{7, 0, 10}, view2);
    CHECK(near3(t.previous_position(), vec3{7, 0, 10}));
}

TEST("audio: ListenerTracker gibt den Hörer an den Mischer") {
    files::FileSystem fs(test::temp_dir("audio_listener_mix"));
    // Ein positionierter Effekt (Modus 0x1000) ohne Schleife, Mindestabstand 1.
    int id = -1;
    for (int i = 0; i < audio::kEffectCount; ++i)
        if (audio::effect_def(i)->mode == audio::kModePositional) {
            id = i;
            break;
        }
    REQUIRE(id >= 0);
    std::string def = "[SoundEffectRunTimeBindingData]\r\n";
    for (int n = 0; n < audio::kSoundDefCount; ++n) def += "File" + std::to_string(n) + "=200,255,1,0,10000   ;T\r\n";
    REQUIRE(fs.write_text(audio::kSoundDefPath, def));
    REQUIRE(fs.write_all(audio::effect_def(id)->path, pcm_wav(20000, 44100, 10000)));

    audio::ListenerTracker off;
    audio::SoundSystem not_ready;
    off.update(vec3{}, mat4::identity());
    off.apply(not_ready);  // ohne Tonsystem: nichts

    audio::SoundSystem snd;
    REQUIRE(snd.init(fs, audio::SoundConfig{}, 44100, 2).ok());
    const vec3 eye{0, 0, 5};
    const mat4 view = mat4::look_at(eye, vec3{0, 20, 0}, vec3{0, 0, 1});  // Blick nach Norden
    audio::ListenerTracker t;
    t.update(eye, view);
    t.apply(snd);
    // Quelle im Osten (+x) liegt bei Blick nach Norden rechts.
    REQUIRE(snd.play_at(id, vec3{3, 2, 5}) != audio::kNoChannel);
    std::vector<int16_t> buf(1024 * 2);
    snd.mixer().render(buf.data(), 1024);
    double left = 0, right = 0;
    for (size_t i = 0; i < buf.size(); i += 2) {
        left += std::fabs(static_cast<double>(buf[i]));
        right += std::fabs(static_cast<double>(buf[i + 1]));
    }
    CHECK(right > left * 2.0);
    snd.shutdown();
}

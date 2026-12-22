// 3D-Hörer an der Kamera (Schnittstelle und Belege in audio/listener.h).
#include "audio/listener.h"

#include "audio/sound_system.h"

namespace restta::audio {

namespace {

bool same(const vec3& a, const vec3& b) {
    return a.x == b.x && a.y == b.y && a.z == b.z;
}

bool same(const Listener& a, const Listener& b) {
    return same(a.pos, b.pos) && same(a.forward, b.forward) && same(a.up, b.up) && same(a.velocity, b.velocity);
}

}  // namespace

Listener listener_from_camera(const vec3& eye, const vec3& forward, const vec3& up) {
    Listener l;
    l.pos = eye;
    const float fl = length(forward);
    if (!(fl > 0.0f)) return l;
    const vec3 f = forward / fl;
    // Oben senkrecht zur Blickrichtung (Gram-Schmidt); die Matrix des Originals ist schon orthonormal.
    const vec3 u = up - f * dot(up, f);
    const float ul = length(u);
    if (!(ul > 0.0f)) return l;
    l.forward = f;
    l.up = u / ul;
    return l;
}

Listener listener_from_view(const vec3& eye, const mat4& world_to_view) {
    // Zeilen des Drehteils: 0 rechts, 1 oben, 2 hinten (Sichtraum: Blick entlang -z).
    const vec3 up{world_to_view.at(1, 0), world_to_view.at(1, 1), world_to_view.at(1, 2)};
    const vec3 back{world_to_view.at(2, 0), world_to_view.at(2, 1), world_to_view.at(2, 2)};
    return listener_from_camera(eye, vec3{-back.x, -back.y, -back.z}, up);
}

void ListenerTracker::reset() {
    // sound_init_block_4f4f40: {1, 0, 0, 0}.
    has_ = false;
    first_ = true;
    previous_ = vec3{};
    listener_ = Listener{};
    sent_ = false;
}

const Listener& ListenerTracker::update(const Listener& l) {
    // sound_listener_update_4f4f60: beim ersten Update gilt die eigene Position als vorige.
    if (first_) {
        first_ = false;
        previous_ = l.pos;
    } else {
        previous_ = listener_.pos;
    }
    listener_ = l;
    // ORIGINAL: Die Geschwindigkeit aus (Position - vorige) / Bildzeit wird verworfen, FMOD bekommt (0,0,0).
    listener_.velocity = vec3{};
    has_ = true;
    ++updates_;
    return listener_;
}

const Listener& ListenerTracker::update(const vec3& eye, const mat4& world_to_view) {
    return update(listener_from_view(eye, world_to_view));
}

void ListenerTracker::apply(SoundSystem& sound) {
    if (!has_ || !sound.ready()) return;
    if (sent_ && same(sent_listener_, listener_)) return;
    sound.mixer().set_listener(listener_);
    sent_listener_ = listener_;
    sent_ = true;
}

}  // namespace restta::audio

// 3D-Hörer an der Kamera (docs/engine/ton-video.md 3.6; Paket w6-ton-einsatz).
//
// Belegt am Original (sound_listener_update_4f4f60 0x4f4f60, Nachbau src/re/game/text_4f.cpp; einziger Aufrufer der
// Rückruf 0x4edb00 des Weltbilds): Blickrichtung (0,0,-1) und Oben (0,1,0) durch die Kameramatrix, Position aus der
// Matrix +0x30 (Augpunkt). Ein Zustand zu 16 Byte (0x5ba06c, angelegt von sound_init_block_4f4f40 mit {1,0,0,0}) merkt
// "erstes Update" und die letzte Position; die daraus berechnete Hörergeschwindigkeit wirft das Original weg und gibt
// FMOD (0,0,0). Das x wird für FMOD negiert; audio/spatial.h rechnet ohne diese Negation (rechts = vorn x oben).
//
// Hier wird der Hörer aus der Sicht des Einsatzes gebildet: world_to_view bildet Welt in den Sichtraum ab (Blick
// entlang -z, x rechts, y oben; world/camera.h). Die Zeilen ihres Drehteils sind die Achsen der Kamera in der Welt:
// Zeile 0 rechts, Zeile 1 oben, Zeile 2 hinten. Ohne Abhängigkeit von world (architektur.md 2): app/mission_audio
// reicht CameraView::world_to_view und CameraView::eye herein.
//
// Takt: das Original setzt den Hörer je gezeichnetem Bild (vermutet), die Engine je Tick (Logik und Ton laufen mit
// 30 Hz, der Mischer bekommt den Hörer über seine Befehlswarteschlange).
#pragma once

#include "audio/spatial.h"
#include "core/math.h"

#include <cstdint>

namespace restta::audio {

class SoundSystem;

// Hörer aus Augpunkt und Sichtmatrix (Welt -> Sichtraum). Geschwindigkeit 0 wie im Original.
Listener listener_from_view(const vec3& eye, const mat4& world_to_view);
// Hörer aus Augpunkt, Blickrichtung und Oben (werden normiert; Oben wird zur Blickrichtung senkrecht gemacht).
// Liefert die Vorgaben von Listener für Blick oder Oben der Länge 0.
Listener listener_from_camera(const vec3& eye, const vec3& forward, const vec3& up);

// Hörerzustand eines Einsatzes (0x5ba06c).
class ListenerTracker {
public:
    // sound_init_block_4f4f40: erstes Update steht aus, kein Hörer (Missionsskripte rufen es beim Anlegen).
    void reset();
    // Je Tick mit der Kamera (sound_listener_update_4f4f60). Rückgabe: der neue Hörer.
    const Listener& update(const vec3& eye, const mat4& world_to_view);
    const Listener& update(const Listener& l);
    // An den Mischer des Tonsystems (FSOUND_3D_Listener_SetAttributes); nichts ohne bereites Tonsystem oder ohne
    // Hörer. Schickt nur, wenn sich der Hörer seit dem letzten Senden geändert hat.
    void apply(SoundSystem& sound);

    bool has_listener() const { return has_; }
    const Listener& listener() const { return listener_; }
    // Position beim vorigen Update (Zustand +0x04..+0x0c); gleich der aktuellen nach dem ersten Update.
    const vec3& previous_position() const { return previous_; }
    uint64_t updates() const { return updates_; }

private:
    bool has_ = false;
    bool first_ = true;  // Zustand +0x00
    vec3 previous_;
    Listener listener_;
    uint64_t updates_ = 0;
    bool sent_ = false;
    Listener sent_listener_;
};

}  // namespace restta::audio

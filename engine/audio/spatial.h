// Räumlicher Ton: Hörer, Dämpfung, Panorama, Doppler, Ausschluss. Reine Mathematik, ohne Zustand und ohne Plattform.
// Spezifikation: docs/engine/ton-video.md 3.4, 3.6, 4.2 (Paket T4). Vektoren sind restta::vec3 (architektur.md 7).
//
// Koordinaten: Spielwelt wie OpenGL (Rechtssystem, y oben, Blick des unveränderten Hörers entlang -z). Das Original
// negiert x, bevor es Positionen an FMOD gibt (sound_sample_play_4f4910 0x4f4910, sound_3d_update_4f4df0 0x4f4df0,
// sound_listener_update_4f4f60 0x4f4f60), weil FMOD wie DirectSound3D linkshändig rechnet. Hier wird nicht an FMOD
// übergeben, also auch nicht negiert: rechts vom Hörer ist cross(forward, up), für den unveränderten Hörer +x.
// Das ergibt dasselbe Links/Rechts wie das Original (Test "audio: Händigkeit wie FMOD nach x-Negation").
#pragma once

#include "core/math.h"

namespace restta::audio {

struct Listener {
    vec3 pos;
    vec3 forward{0, 0, -1};  // 0x4f4f60: (0,0,-1) durch die Kameramatrix
    vec3 up{0, 1, 0};        // 0x4f4f60: (0,1,0) durch die Kameramatrix
    // Belegt: 0x4f4f60 berechnet eine Hörergeschwindigkeit, gibt FMOD aber immer (0,0,0). Wer das Original
    // nachbildet, lässt velocity auf 0; der Wert wirkt nur auf den Doppler.
    vec3 velocity;
};

struct Spatial {
    float gain = 1.0f;   // 0..1
    float pan = 0.0f;    // -1 ganz links .. +1 ganz rechts
    float pitch = 1.0f;  // Doppler-Faktor auf die Abspielrate
};

// Belegt: sound_init_4f3ab0 0x4f3ab0 ruft FSOUND_3D_Listener_SetRolloffFactor(4.0) (IAT 0x55c2c8).
constexpr float kRolloff = 4.0f;
// Annahme (nicht gemessen, ton-video.md 7.4): Schallgeschwindigkeit in Spieleinheiten je Sekunde für den Doppler,
// FMOD-3-Vorgabe bei Abstandsfaktor 1 (1 Einheit = 1 m). Ob eine Spieleinheit ein Meter ist, ist offen.
constexpr float kSpeedOfSound = 340.0f;
// Annahme: Die Geschwindigkeitsanteile entlang der Sichtlinie werden auf die halbe Schallgeschwindigkeit begrenzt,
// damit der Doppler endlich bleibt (Tonhöhe 1/3 bis 3). Ob und wie FMOD 3 begrenzt, ist nicht geprüft.
constexpr float kDopplerSpeedLimit = 0.5f;  // Anteil von speed_of_sound

// Verstärkung über den Abstand. Annahme bis zur Messung T12 (ton-video.md 3.6): wie DirectSound3D,
// 1 bis einschließlich min, danach min / (min + rolloff * (d - min)). Bei Rolloff 4 halbiert sich die Verstärkung
// bei d = 1,25 * min. min <= 0 wird wie ein sehr kleiner Mindestabstand behandelt (Schutz gegen Division durch 0).
float distance_gain(float distance, float min_distance, float rolloff = kRolloff);

// Panorama aus der Richtung zur Quelle: Kosinus zwischen Richtung und Rechts-Achse des Hörers, -1..1.
// Annahme (ton-video.md 3.6): FMOD 3 nimmt den Winkel zur Rechts-Achse; das Gesetz ist nicht gemessen.
float direction_pan(const Listener& l, const vec3& src);

// Verstärkung je Ausgabekanal aus dem Panorama. Annahme: lineares Balance-Gesetz, Mitte = 1 auf beiden Kanälen
// (ein 2D-Ton in der Mitte bleibt unverändert laut), ganz rechts: links 0, rechts 1.
struct PanGains {
    float left = 1.0f;
    float right = 1.0f;
};
PanGains pan_gains(float pan);

// Doppler-Faktor. Hörer bewegt sich auf die Quelle zu oder Quelle auf den Hörer zu: größer als 1.
float doppler_pitch(const Listener& l, const vec3& src, const vec3& src_velocity, float speed_of_sound = kSpeedOfSound);

// Positionierte Quelle: Lage, Geschwindigkeit und Mindestabstand (Spalte 3 der sounddef.txt).
struct SpatialSource {
    vec3 pos;
    vec3 velocity;
    float min_distance = 1.0f;
};

// Alles zusammen für eine positionierte Stimme.
Spatial compute_spatial(const Listener& l, const SpatialSource& src, float rolloff = kRolloff);

// Ausschluss beim Start (0x4f4910): Abstand Hörer zu Quelle größer als die Reichweite: nicht spielen.
// Gleichheit spielt noch (fcomp mit test ah, 0x41). Reichweite genau 0 heißt 2D-Ton, dort prüft das Original nicht
// (Vergleich gegen 0 bei 0x55c324, test ah, 0x40). Wie im Original: eine negative Reichweite schließt immer aus,
// NaN als Abstand oder Reichweite spielt (ungeordneter Vergleich springt in den Spielzweig).
bool culled(const Listener& l, const vec3& src, float max_distance);

}  // namespace restta::audio

// Einheiten, Achsen und Grundformen der Welt (docs/engine/welt-terrain.md 3.2, 4.1).
//
// Festlegung für die ganze Engine:
// - Längen in Metern. Die Kartendatei rechnet in Zentimetern; der Leser nimmt jeden Wert genau einmal mal 0.01
//   (Konstante 0x55c31c, fn_544720 STTA 0x544720 und model_data_load_546210 STTA 0x546210).
// - z zeigt nach oben (Bodenstrahlen laufen von z = 600 bzw. 1000 nach unten, ground_height_objects_488fd0
//   STTA 0x488fd0). Rechtshändig; x Ost, y Nord ist vermutet (Bildvergleich steht aus, Spezifikation Frage 11).
// - Gitterschritt 5 m (TERI+0x1c = 500 cm in allen 25 Karten), Zellkante 4 Schritte = 20 m (Unterteilungsstufe
//   TERI+0x10 = 2, Faktor 4.0 aus 0x55c3b0 in fn_544720).
//
// Matrizen: Die Datei speichert Zeilenvektor-Matrizen zeilenweise (p' = p · M, Verschiebung in der 4. Zeile,
// FOBI+0x34, belegt durch die Messung in welt-terrain.md 2.5). Die Engine nutzt Spaltenvektoren und speichert
// spaltenweise wie OpenGL (core/math.h, p' = M · p). Die Engine-Matrix ist also transpose(M_datei); weil beide
// Formen genau entgegengesetzt gespeichert sind, liegt sie im Speicher in derselben Reihenfolge wie die Datei.
// matrix_from_file stellt deshalb durch Kopieren um und rechnet nur die Verschiebung von cm in m. Das ist die
// einzige Stelle, an der umgestellt wird.
//
// Grundformen (Ray, Sphere, Box) liegen hier, weil Höhenfeld, Kugelbaum und Sichtpyramide sie gemeinsam brauchen.
#pragma once

#include "core/math.h"

#include <cstdint>

namespace restta::world {

// ---------------------------------------------------------------- Einheiten

inline constexpr float kCmToM = 0.01f;            // 0x55c31c
inline constexpr int kStepsPerCell = 4;           // 1 << TERI+0x10 (Stufe 2 in allen Karten), 0x55c3b0 = 4.0
inline constexpr float kGridStep = 5.0f;          // 500 cm (TERI+0x1c), Terrainfeld +0x1da8
inline constexpr float kCellEdge = kGridStep * kStepsPerCell;  // 20 m, Terrainfeld +0x1db0
inline constexpr float kHalfCellEdge = kCellEdge * 0.5f;       // 10 m, Terrainfeld +0x1db8
inline constexpr uint32_t kMaxGridPoints = 257;   // je Achse; größte Karte 257 x 257 = 66049 Punkte (3.2)

inline constexpr vec3 kUp{0.0f, 0.0f, 1.0f};

constexpr float cm_to_m(float cm) { return cm * kCmToM; }
constexpr vec3 cm_to_m(vec3 cm) { return cm * kCmToM; }

// Matrix der Datei (16 float in Dateireihenfolge, Zeilenvektor-Form, Verschiebung in cm) in die Engine-Form
// (Spaltenvektor, spaltenweise, Verschiebung in m). Die übrigen 12 Werte bleiben, weil Eckpunkte schon beim Lesen
// in Meter umgerechnet werden: 0.01 · (p_cm · R + t) = p_m · R + 0.01 · t.
inline mat4 matrix_from_file(const float (&f)[16]) {
    mat4 r;
    for (int i = 0; i < 16; ++i) r.m[i] = f[i];
    r.m[12] *= kCmToM;
    r.m[13] *= kCmToM;
    r.m[14] *= kCmToM;
    return r;
}

// ---------------------------------------------------------------- Grundformen

// Strahl p(t) = origin + t · dir. Ob dir normiert sein muss, sagt die jeweilige Abfrage.
struct Ray {
    vec3 origin;
    vec3 dir;
    vec3 at(float t) const { return origin + dir * t; }
};

struct Sphere {
    vec3 center;
    float radius = 0.0f;
};

// Achsparalleler Kasten, min <= max je Achse.
struct Box {
    vec3 min;
    vec3 max;
};

}  // namespace restta::world

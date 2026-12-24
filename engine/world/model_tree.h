// Strahltest gegen Kartenobjekte über den Kugelbaum eines Modellteils (docs/engine/welt-terrain.md 2.5, 3.7,
// Arbeitspaket W5). Der Baum kommt fertig aus der Datei (FOBJ-Knoten, world/terrain_file.h); es gibt keine
// Teilungsebenen, nur Kugeln (die Namen bsp_* des Nachbaus sind irreführend).
//
// Belege:
// - ray_triangle_hit_549880 STTA 0x549880: Dreieckstest nach Möller-Trumbore, einseitig. Mit e1 = v1 - v0,
//   e2 = v2 - v0, p = d × e1 ist det = p · e2; kein Treffer bei det < 1e-5 (0x55c5f8) oder NaN. Dann u = (o - v0) · p
//   in [0, det], q = (o - v0) × e2, v = q · d >= 0, u + v <= det. Trefferpunkt v0 + (u/det)·e2 + (v/det)·e1; liegt
//   er hinter dem Anfang ((punkt - o) · d < 0), kein Treffer. Ergebnis ist das Abstandsquadrat |punkt - o|².
// - bsp_ray_walk_548dc0 STTA 0x548dc0: Lauf ab dem letzten Knoten. Liegt der Strahlanfang außerhalb der Kugel, muss
//   der Lotfußpunkt t >= 0 sein und der Abstand zur Geraden kleiner als der Radius; sonst endet der Zweig. Innere
//   Knoten steigen in Kind +0x1c, dann +0x20 ab. Ein Blatt prüft seine Fläche als Fächer (v[0], v[i], v[i-1]) für
//   i = 2 .. Indizes-1; der erste Treffer, dessen Abstandsquadrat mal Faktor kleiner als das bisher beste ist, wird
//   übernommen, und das Blatt endet.
// - fn_548fb0 STTA 0x548fb0: Weltstrahl mit FOBI+0x74 (Kehrmatrix) ins Modell, Faktor = 1 / |Richtung im Modell|²,
//   Richtung danach normiert; Treffer mit FOBI+0x34 zurück in die Welt. Das Abstandsquadrat mal Faktor ist das
//   Quadrat der Weltlänge (bei gleichmäßiger Skalierung); Aufrufer starten mit dem Quadrat der Strahllänge
//   (z.B. ray_or_ground_check_41ebe0 STTA 0x41ebe0).
// - ORIGINAL: fn_548fb0 nimmt nur den ersten Teil des Modells (Modell +0x64 zeigt auf das Feld der Teile, gelesen wird
//   Teil 0); weitere Teile sind für Strahltests unsichtbar. Instanzflag Bit 2 (keine Strahltests) prüft der Aufrufer.
#pragma once

#include "core/math.h"
#include "world/terrain_file.h"
#include "world/units.h"

#include <array>
#include <cstdint>
#include <optional>

namespace restta::world {

inline constexpr float kRayTriangleMinDet = 1e-5f;  // 0x55c5f8

struct TriangleHit {
    vec3 point;            // Trefferpunkt aus den baryzentrischen Koordinaten
    float dist_sq = 0.0f;  // |point - origin|²
};

// Strahl (dir normiert) gegen das Dreieck (v0, v1, v2) wie ray_triangle_hit_549880; trifft nur, wenn
// dir · ((v1 - v0) × (v2 - v0)) >= 1e-5.
std::optional<TriangleHit> ray_triangle(const Ray& ray, vec3 v0, vec3 v1, vec3 v2);

struct PartHit {
    vec3 point;            // in Modellkoordinaten
    float dist_sq = 0.0f;  // Abstandsquadrat im Modell mal Faktor (das neue best)
    uint32_t face = 0;
    std::array<uint32_t, 3> vertex{};  // Eckpunkte in Testreihenfolge (v[0], v[i], v[i-1])
};

// Strahl in Modellkoordinaten (dir normiert) gegen einen Teil über dessen Knotenbaum wie bsp_ray_walk_548dc0.
// factor: Faktor für das Abstandsquadrat; best: bisher bestes Abstandsquadrat, wird bei einem besseren Treffer
// gesenkt. Rückgabe: der beste Treffer, der best unterbot, leer ohne (auch bei Teil ohne Knoten).
std::optional<PartHit> raycast_part(const ModelPart& part, const Ray& local, float factor, float& best);

// Gleiche Regel ohne Baum: alle Flächen der Reihe nach (für Tests und als Vergleich).
std::optional<PartHit> raycast_part_brute_force(const ModelPart& part, const Ray& local, float factor, float& best);

struct InstanceHit {
    vec3 point;                        // in der Welt (m)
    float dist_sq = 0.0f;              // Quadrat der Weltlänge (Faktor eingerechnet)
    uint32_t face = 0;                 // Fläche in Teil 0
    std::array<uint32_t, 3> vertex{};  // Eckpunkte in Testreihenfolge
    std::array<uint32_t, 3> colour{};  // Eckpunktfarben der Instanz dazu (0, wenn sie fehlen)
};

// Weltstrahl (dir normiert) gegen eine Instanz wie fn_548fb0, nur Teil 0. best: Quadrat der bisher besten Länge,
// anfangs Strahllänge².
std::optional<InstanceHit> raycast_instance(const Model& model, const Instance& inst, const Ray& world, float& best);
// Dasselbe mit den Flächen ohne Baum (Vergleich).
std::optional<InstanceHit> raycast_instance_brute_force(const Model& model, const Instance& inst, const Ray& world,
                                                        float& best);

// Punkt bzw. Richtung mit einer Matrix der Datei in Engine-Form (affin, ohne Division durch w) wie vec3_transform
// und matrix_transform_vec3_53c7d0.
vec3 affine_point(const mat4& m, vec3 p);
vec3 affine_dir(const mat4& m, vec3 d);

}  // namespace restta::world

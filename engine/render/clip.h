// Clipping der CPU-Pipeline: Polygone (Farbe und UV mitgeschnitten) und Linien an bis zu 32 Ebenen, dazu die
// Umrechnung der Farbkanäle zwischen ARGB und float, die Clipping, Projektion und Licht gemeinsam nutzen.
//
// Belege (docs/engine/renderer.md 3.4, Nachbau src/d3d/game/d3d_00.cpp):
// - clip_polygon_10001320: Sutherland-Hodgman, je Ebene ein Durchlauf über alle Kanten, Abstand n · p - d
//   (plane_dist_x87), innen heißt Abstand >= 0, NaN zählt als außen, t = dp / (dp - dc), Farben als float
//   mitgeschnitten und erst am Ende zurück nach ARGB.
// - clip_line_10001000: Strecke, je Ebene Fall (B außen) * 2 | (A außen); 3 verwirft, 1 ersetzt A, 2 ersetzt B.
// - Ebenen: nur die ersten "Anzahl" Ebenen des Ansichtszustands zählen (Schleife i < 0x100baaac), Bit i der Maske
//   wählt Ebene i; Maske 0xffffffff heißt alle.
// - colour_float4_to_argb_10015a60: Kanal + 2^23 (0x10028808) als float, unteres Byte; also Runden zur nächsten
//   ganzen Zahl, bei genau .5 zur geraden.
#pragma once

#include "core/math.h"
#include "render/types.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace restta::render {

// Platz für Ebenen im Systemzustand des Originals (0x100bac6c, 32 x 3 float).
inline constexpr int kMaxClipPlanes = 32;
// Höchstzahl der Ecken eines Polygons vor und nach jedem Schnitt. Hergeleitet aus dem Original: die beiden
// Eckenlisten 0x10032d28 und 0x10033528 liegen 0x800 Byte auseinander, je Eintrag 8 Byte, also 256 Einträge.
inline constexpr int kMaxClipVertices = 256;
// Alle Ebenen (wie planes = -1 bei quad_submit).
inline constexpr uint32_t kAllClipPlanes = 0xffffffffu;

// Ebene: Abstand eines Punkts p ist dot(normal, p) - dist, innen heißt Abstand >= 0.
struct Plane {
    vec3 normal;
    float dist = 0;
};

// Ebene durch point mit Normale normal; dist = n0·p0 + n1·p1 + n2·p2 in dieser Reihenfolge (dot3_012_x87 in
// set_render_state_10003810).
Plane plane_through(vec3 normal, vec3 point);

// Abstand in der Reihenfolge von plane_dist_x87: ((n1·p1 + n0·p0) + n2·p2) - d.
float plane_distance(const Plane& plane, vec3 p);

// Innen heißt Abstand >= 0; NaN zählt als außen (FCOMP mit C0 bei "kleiner" und "ungeordnet").
constexpr bool plane_inside(float distance) {
    return distance >= 0.0f;
}

// Farbkanäle

// ARGB in vier float-Kanäle R, G, B, A (0..255, exakt).
void channels_from_argb(Argb c, float rgba[4]);
// Vier float-Kanäle R, G, B, A zurück nach ARGB, gerundet wie 0x10015a60 (nächste ganze Zahl, .5 zur geraden).
// ABWEICHUNG: Werte unter 0 (und NaN) werden 0, über 255 werden 255. Das Original nimmt das untere Byte des
// Bitmusters, negative oder zu große Werte würden umlaufen; seine Aufrufer klemmen nur teilweise.
Argb argb_from_channels(const float rgba[4]);

// Linien

struct LineSegment {
    vec3 a, b;
    Argb colour_a = 0xffffffff, colour_b = 0xffffffff;
};

// Schneidet die Strecke an den Ebenen planes[i] mit gesetztem Bit i in mask (i < 32). Liefert nichts, wenn sie an
// einer Ebene ganz außen liegt. Farben werden immer mitgeschnitten; bei gleichen Endfarben bleibt die Farbe gleich
// (das Original schneidet sie dann gar nicht, SPPD_RenderLine ohne c1).
std::optional<LineSegment> clip_line(const LineSegment& line, std::span<const Plane> planes, uint32_t mask);

// Polygone

// Schneidet Polygone ohne Allokation je Aufruf: zwei feste Puffer wechseln je Ebene wie die Listen des Originals.
// Ein Clipper gehört seinem Benutzer (z.B. dem Renderer); das Ergebnis gilt bis zum nächsten clip().
class PolygonClipper {
public:
    // Schneidet das Polygon in an den Ebenen planes[i] mit gesetztem Bit i in mask (i < 32 und i < planes.size()).
    // Reihenfolge der Ecken wie clip_polygon_10001320: je Kante (vorige, aktuelle), beginnend mit (letzte, erste);
    // innen nach innen gibt die aktuelle Ecke aus, innen nach außen den Schnittpunkt, außen nach innen den
    // Schnittpunkt und dann die aktuelle Ecke.
    // Ergebnis leer, wenn weniger als 3 Ecken übrig bleiben (die Aufrufer im Original, z.B. 0x1000aa00, zeichnen
    // dann nichts) oder wenn der Platz nicht reicht (overflowed()).
    std::span<const PolyVertex> clip(std::span<const PolyVertex> in, std::span<const Plane> planes, uint32_t mask);

    // ABWEICHUNG: Das Original prüft die Grenze von 256 Ecken nicht und schreibt über seine Listen hinaus. Hier
    // verwirft clip() das Polygon und setzt dieses Kennzeichen.
    bool overflowed() const { return overflow_; }

private:
    // Ecke während des Schneidens: Farbe als float, gerundet wird erst am Ende (wie im Original).
    struct Work {
        vec3 pos;
        float rgba[4] = {0, 0, 0, 0};
        float u = 0, v = 0;
    };

    // Ein Durchlauf an einer Ebene von in nach out; Rückgabe: Zahl der Ecken in out, leer, wenn der Platz nicht reicht.
    static std::optional<std::size_t> clip_plane(const Plane& plane, std::span<const Work> in, Work* out);

    std::array<Work, kMaxClipVertices> a_{};
    std::array<Work, kMaxClipVertices> b_{};
    std::array<PolyVertex, kMaxClipVertices> out_{};
    bool overflow_ = false;
};

}  // namespace restta::render

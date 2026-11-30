// Sichtpyramide mit Ebenenmaske (docs/engine/welt-terrain.md 3.4, 3.6, Pyramide aus Arbeitspaket W6).
//
// Ebenen zeigen nach innen: Ein Punkt p liegt innen, wenn dot(n, p) - d > 0. Die Normalen sind normiert, damit der
// Abstand mit einem Radius verglichen werden kann. Die Seite einer Kugel bestimmt dieselbe Regel wie
// plane_side_54ad60 STTA 0x54ad60: s = dot(n, c) - d; s > r ganz innen (Bit löschen), s < -r ganz außen (verwerfen),
// sonst schneidet sie (Bit bleibt). Die Maske hat Bit k für Ebene k; ein gelöschtes Bit muss im Teilbaum nicht mehr
// geprüft werden (bsp_node_walk_54adc0 STTA 0x54adc0).
#pragma once

#include "core/math.h"
#include "world/units.h"

#include <array>
#include <cstdint>

namespace restta::world {

struct Plane {
    vec3 normal;   // normiert, zeigt nach innen
    float d = 0.0f;
    float distance(vec3 p) const { return dot(normal, p) - d; }
};

// Werte wie die Rückgabe von plane_side_54ad60.
enum class Side : int {
    Outside = 0,
    Inside = 1,
    Intersect = -1,
};

Side classify(const Plane& p, const Sphere& s);
Side classify(const Plane& p, const Box& b);

// Waagerechtes Sichtfeld des Einsatzes: 0.6981317 rad = 40 Grad (0x3f32b8c2 in fn_4edb00, welt-terrain.md 3.4).
inline constexpr float kMissionHfov = 0.6981317f;

// Senkrechtes Sichtfeld aus dem waagerechten und dem Verhältnis Höhe zu Breite: 2 · atan(ratio · tan(hfov / 2)).
float vertical_fov(float hfov, float height_over_width);

// Rechenweg von atan_ratio_tan_tan_535640 STTA 0x535640, wie ihn der Nachbau (src/re/game/text_53.cpp) belegt:
// 2 · atan(ratio · tan(tan(hfov / 2))). Der Tangens wird zweimal genommen (fpu_tan 0x53c5b0 zweimal hintereinander).
// ratio ist Feld +0x10 durch Feld +0x14 des Anzeigeobjekts; welches Feld Höhe und welches Breite ist, ist offen.
// ORIGINAL: nachgebildet, damit die Kamera (W6) nach dem Bildvergleich wählen kann; Test pinnt den Wert.
float vertical_fov_like_original(float hfov, float ratio);

// Senkrechtes Sichtfeld zu kMissionHfov bei 4:3 (640 x 480), vertical_fov(kMissionHfov, 0.75).
inline constexpr float kMissionVfov43 = 0.5329705f;

// Kamera für die Pyramide: Lage, Blickrichtung und Oben (beide normiert, nicht parallel), Sichtfelder in rad,
// nahe und ferne Ebene in m. Nahe Ebene 1.0 ist vermutet, die ferne offen (welt-terrain.md 3.4, Frage 4).
// vfov setzt der Aufrufer aus dem Seitenverhältnis (vertical_fov); Vorgabe ist der Wert für 4:3.
struct FrustumCamera {
    vec3 eye;
    vec3 forward{1.0f, 0.0f, 0.0f};
    vec3 up = kUp;
    float hfov = kMissionHfov;
    float vfov = kMissionVfov43;
    float near_m = 1.0f;
    float far_m = 1000.0f;
};

class Frustum {
public:
    static constexpr int kMaxPlanes = 32;  // Clipping des Renderers bis 32 Ebenen (renderer.md R 4.1)
    // Reihenfolge der Ebenen aus Kamera und Matrix (eigene Festlegung): nah, fern, links, rechts, unten, oben.
    enum PlaneIndex { Near = 0, Far, Left, Right, Bottom, Top };

    Frustum() = default;
    static Frustum from_camera(const FrustumCamera& cam);
    // Aus einer Matrix Welt nach Clip-Raum in OpenGL-Form (-w <= x, y, z <= w), z.B. projection · view.
    static Frustum from_matrix(const mat4& world_to_clip);

    // Ebene anhängen (wird normiert); false, wenn schon kMaxPlanes Ebenen da sind oder die Normale 0 ist.
    bool add_plane(vec3 normal, float d);
    int plane_count() const { return count_; }
    const Plane& plane(int i) const { return planes_[static_cast<size_t>(i)]; }
    uint32_t full_mask() const { return count_ >= 32 ? 0xffffffffu : (1u << count_) - 1u; }

    // Prüfen gegen die Ebenen mit gesetztem Bit in mask. false: ganz außerhalb einer Ebene (mask unverändert).
    // true: sichtbar; Bits der Ebenen, vor denen die Form ganz innen liegt, sind gelöscht (mask 0 = ganz innen).
    bool test_sphere(const Sphere& s, uint32_t& mask) const;
    bool test_box(const Box& b, uint32_t& mask) const;
    bool contains(vec3 p) const;

private:
    std::array<Plane, kMaxPlanes> planes_{};
    int count_ = 0;
};

}  // namespace restta::world

// Körper einer Einheit aus ihrem Modell: Dreiecke für Strahlen (Sichtlinie) und Längen der Animationen (Paket
// w10-gefecht-original). Ohne Fenster und ohne OpenGL, testbar mit selbst gebauten Modellen.
//
// Belege (Nvidia-Stand, Basis 0x400000, Ghidra read-only):
// - Sichtprobe fn_4a6340: erst die Welt (ray_vs_bounds_54a280), dann der Kugelbaum (ray_sphere_tree_trace_549420,
//   fn_5492c0): je Blatt prüft fn_548fb0 den Strahl im Raum des Objekts gegen dessen Dreiecke (bsp_ray_walk_548dc0).
//   Sichtbar ist das Ziel, wenn nichts getroffen wird oder der erste Treffer zum Ziel gehört (Knoten +0xc8). Einheiten
//   verdecken also nur dort, wo ihr Modell Dreiecke hat, nicht mit ihrem Hüllkreis.
// - Lage des Modells: yaw_sincos_set_420980 dreht um z mit Unit::yaw + pi/2 (wie units::unit_model_to_world).
//
// ABWEICHUNG: Das Original prüft die Dreiecke der laufenden Pose. Hier eine Pose je Modell (erstes Bild der Ruhe-
// Animation "H1_idle_lkaround" bzw. "stationary", Abschnitt 0), einmal gerechnet und gehalten.
#pragma once

#include "assets/anim_keys.h"
#include "assets/pdo.h"
#include "core/math.h"
#include "game/units/unit.h"

#include <cstdint>
#include <functional>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace restta::gfx {
class ModelLibrary;
}

namespace restta::game::units {

struct HitTriangle {
    vec3 a, b, c;
    bool head = false;  // the part of the model has "head" in its name (sniper, trace_hit_effect_46a3d0)
};

// Dreiecke eines Modells in seinem Raum, mit Hüllquader zum Verwerfen.
struct HitMesh {
    std::vector<HitTriangle> triangles;
    vec3 lo;
    vec3 hi;
};

// Dreiecke des Abschnitts 0 in der Pose des ersten Bildes der ersten vorhandenen Ruhe-Animation (sonst Ruhelage).
HitMesh build_hit_mesh(const assets::PdoModel& model, const assets::KeyPools& pools);

// Kleinstes t in [0, 1], an dem die Strecke from -> to (Modellraum) ein Dreieck trifft (beide Seiten); leer ohne.
std::optional<float> segment_mesh(const HitMesh& mesh, vec3 from, vec3 to);

// The same with the part that was hit.
struct MeshHit {
    float t = 0.0f;
    bool head = false;
};
std::optional<MeshHit> segment_mesh_part(const HitMesh& mesh, vec3 from, vec3 to);

// Welt in den Modellraum einer Einheit mit Lage position und Blick yaw (Umkehrung von unit_model_to_world, 0x420980).
vec3 world_to_unit_model(vec3 p, vec3 position, float yaw);

// Senkrechter Zylinder: Mitte in x und y von centre, Radius, Höhe z0 bis z1.
struct Cylinder {
    vec3 centre;
    float radius = 0.0f;
    float z0 = 0.0f;
    float z1 = 0.0f;
};

// Kleinstes t in [0, 1], an dem die Strecke a -> b den Zylinder berührt; leer ohne. Für Geschosse und als Ersatz der
// Sicht ohne Modell.
std::optional<float> segment_cylinder(vec3 a, vec3 b, const Cylinder& cylinder);
// Stands in for the model of a unit without one.
Cylinder body_cylinder(const Unit& u);

// Woher game::WeaponSystem Körper und Animationslängen nimmt.
class UnitBodies {
public:
    UnitBodies() = default;
    UnitBodies(const UnitBodies&) = delete;
    UnitBodies& operator=(const UnitBodies&) = delete;
    UnitBodies(UnitBodies&&) = delete;
    UnitBodies& operator=(UnitBodies&&) = delete;
    virtual ~UnitBodies() = default;
    // Dreiecke der Einheit oder nullptr (dann gilt der Rumpfzylinder).
    virtual const HitMesh* mesh(const Unit& u) = 0;
    // No line farther than this (in xy) from the unit's position hits mesh(u) or, without one, body_cylinder(u).
    // Infinite if unknown.
    virtual float reach(const Unit& /*u*/) { return std::numeric_limits<float>::infinity(); }
    // Länge der Animation clip des Modells in Sekunden (bei Tempo 1), leer ohne Modell oder Animation.
    virtual std::optional<float> clip_seconds(const Unit& u, std::string_view clip) = 0;
};

// False if the segment passes the unit so far away that it cannot meet it: cheap, test it before UnitBodies::mesh.
bool near_body(UnitBodies* bodies, const Unit& u, const vec3& from, const vec3& to);
// Where the segment meets the mesh of the unit, or its cylinder without one: 0 at from, 1 at to.
std::optional<float> meet_body(const HitMesh* mesh, const Unit& u, const vec3& from, const vec3& to);
// Both in one, bodies may be missing.
std::optional<float> body_hit(UnitBodies* bodies, const Unit& u, const vec3& from, const vec3& to);

// Körper aus der Modellbibliothek des Einsatzes. model_path nennt das Modell einer Einheit (Engine:
// UnitDrawer::model_path). Es wird nur nachgeschlagen, was schon geladen ist: Der Zeichner lädt die Modelle mit dem
// Maßstab ihrer Klasse; ein eigenes Laden hier legte sie mit Maßstab 1 an.
class ModelBodies final : public UnitBodies {
public:
    using ModelPathFn = std::function<std::string(const Unit&)>;
    // Cheap key of everything model_path reads besides Unit::model (Engine: UnitDrawer::model_key).
    using ModelKeyFn = std::function<uint64_t(const Unit&)>;
    // models lebt länger als dieses Objekt.
    ModelBodies(const gfx::ModelLibrary& models, ModelPathFn model_path, ModelKeyFn model_key);

    const HitMesh* mesh(const Unit& u) override;
    float reach(const Unit& u) override;
    std::optional<float> clip_seconds(const Unit& u, std::string_view clip) override;
    size_t cached() const { return meshes_.size(); }

private:
    const gfx::ModelLibrary& models_;
    ModelPathFn model_path_;
    ModelKeyFn model_key_;
    std::unordered_map<int32_t, HitMesh> meshes_;  // je Modellkennung
    // Reach of the mesh per Unit::model, else per model_key; negative: no mesh, the body cylinder counts.
    std::unordered_map<std::string, float> reach_by_model_;
    std::unordered_map<uint64_t, float> reach_by_key_;
};

}  // namespace restta::game::units

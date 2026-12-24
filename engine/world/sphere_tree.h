// Hüllkugelbaum über Kugeln, z.B. die Instanzen der Kartenobjekte (docs/engine/welt-terrain.md 3.6, 3.7,
// Arbeitspaket W4). Im Original heißen die Läufe bsp_*, es gibt aber keine Teilungsebenen, nur Kugeln.
//
// Aufbau wie bounding_sphere_tree_build_54a750 STTA 0x54a750: Die Blätter stehen in Eingabereihenfolge in einer
// Liste. Der vorderste Eintrag wird herausgenommen und mit dem Partner zusammengefasst, dessen gemeinsame Hülle am
// kleinsten ist (sphere_pair_extent_54a6c0 STTA 0x54a6c0); der neue Knoten kommt ans Listenende. Das wiederholt
// sich, bis ein Knoten übrig ist (Wurzel).
//
// Masken: Jedes Blatt trägt eine Maske (im Original das Klassenflagbyte, feature_class_lookup_4f2070); innere
// Knoten tragen das ODER ihrer Kinder (tree_mask_collect_54a430 STTA 0x54a430). Kugel- und Strahllauf steigen nur
// in Knoten ab, deren Maske die Abfragemaske schneidet (Strahlmaske 0x40 im Original, 0x5ad720).
#pragma once

#include "core/math.h"
#include "world/frustum.h"
#include "world/units.h"

#include <cstdint>
#include <functional>
#include <span>
#include <vector>

namespace restta::world {

// Kleinste Kugel um a und b wie bounding_sphere_merge_54a520 STTA 0x54a520 (liegt eine in der anderen, die größere).
Sphere merge_spheres(const Sphere& a, const Sphere& b);
// Radius dieser Hülle wie sphere_pair_extent_54a6c0 (Maß für das nächste Paar).
float merged_radius(const Sphere& a, const Sphere& b);

class SphereTree {
public:
    static constexpr int32_t kNone = -1;

    struct Node {
        Sphere sphere;
        uint32_t mask = 0;
        int32_t parent = kNone;
        int32_t child[2] = {kNone, kNone};
        int32_t leaf = kNone;  // Blattnummer (Index der Eingabe), kNone bei innerem Knoten
    };

    // Baut den Baum. masks leer: alle Blattmasken 0xffffffff, sonst eine Maske je Blatt.
    void build(std::span<const Sphere> leaves, std::span<const uint32_t> masks = {});

    bool empty() const { return nodes_.empty(); }
    int32_t root() const { return root_; }
    size_t leaf_count() const { return leaf_node_.size(); }
    const std::vector<Node>& nodes() const { return nodes_; }
    int32_t leaf_node(uint32_t leaf) const { return leaf_node_[leaf]; }

    // Blattmaske setzen und die ODER-Masken der Vorfahren neu bilden (Bits können auch wegfallen).
    void set_leaf_mask(uint32_t leaf, uint32_t mask);

    // Alle Blätter, deren Kugel die Kugel s schneidet (Abstand² < (r + R)², tree_sphere_walk_549740 STTA 0x549740)
    // und deren Maske mask schneidet. cb liefert false, um den Lauf abzubrechen. Rückgabe: mindestens ein Blatt.
    bool visit_sphere(const Sphere& s, uint32_t mask, const std::function<bool(uint32_t leaf)>& cb) const;

    // Strahl mit normierter Richtung gegen die Blätter (fn_5492c0 STTA 0x5492c0): Liegt der Anfang in der Kugel,
    // geht es weiter; sonst muss der Lotfußpunkt t >= 0 sein und der Abstand zur Geraden kleiner als r. Zusätzlich
    // (eigene Regel, das Original prüft die Länge erst am Modell) muss die Kugel vor max_t beginnen.
    // cb bekommt Blatt und aktuelles max_t und liefert das neue max_t (Abstand eines Treffers oder unverändert).
    // Rückgabe: das letzte max_t.
    float visit_ray(const Ray& r, float max_t, uint32_t mask,
                    const std::function<float(uint32_t leaf, float max_t)>& cb) const;

    // Sichtpyramide mit Ebenenmaske wie bsp_node_walk_54adc0 STTA 0x54adc0: Start mit allen Ebenen, je Knoten und
    // gesetztem Bit: ganz innen löscht das Bit, ganz außen verwirft den Zweig, schneidend behält das Bit.
    // cb bekommt jedes sichtbare Blatt mit den noch offenen Ebenen. Klassenmaske und Instanzflags (im Original
    // Bits 2 und 3 der Instanz) prüft der Aufrufer.
    void visit_frustum(const Frustum& f, const std::function<void(uint32_t leaf, uint32_t plane_mask)>& cb) const;

    // Kugel des Strahltests: liefert true, wenn der Strahl die Kugel nach der Regel von visit_ray trifft.
    static bool ray_hits_sphere(const Ray& r, const Sphere& s, float max_t);

private:
    // Lauf von visit_sphere; go_on wird false, sobald cb abbricht.
    struct SphereWalk {
        const Sphere& s;
        uint32_t mask = 0;
        const std::function<bool(uint32_t)>& cb;
        bool go_on = true;
    };
    // Lauf von visit_ray; max_t sinkt mit jedem näheren Treffer.
    struct RayWalk {
        const Ray& r;
        float max_t = 0.0f;
        uint32_t mask = 0;
        const std::function<float(uint32_t, float)>& cb;
    };
    bool sphere_walk(int32_t id, SphereWalk& w) const;
    void ray_walk(int32_t id, RayWalk& w) const;
    void frustum_walk(int32_t id, const Frustum& f, uint32_t planes,
                      const std::function<void(uint32_t, uint32_t)>& cb) const;

    std::vector<Node> nodes_;
    std::vector<int32_t> leaf_node_;
    int32_t root_ = kNone;
};

}  // namespace restta::world

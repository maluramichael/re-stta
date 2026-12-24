// Navigationsnetz zur Laufzeit aus der Wegnetz-Datei (docs/engine/ki-missionen.md 2.2, 3.2, Arbeitspaket P2).
//
// Ablauf wie net_construct_48da00 STTA 0x48da00 (Nvidia-Stand), ohne Halde und Zeiger:
//   1. Graph wie fn_48c240 STTA 0x48c240 mit graph_node_find_or_add_48bc80 STTA 0x48bc80: Knoten in der Reihenfolge,
//      in der sie zuerst vorkommen (als N-Zeile oder als Ziel einer Kante, dann als Platzhalter mit Bit 1), je
//      Knotenpaar eine ungerichtete Kante.
//   2. Regionen wie fn_48a240 STTA 0x48a240: je Typ-0-Knoten ein Ring aus Eckpunkten per Randverfolgung
//      (edge_loop_trace_48a830 STTA 0x48a830), danach gemeinsame Ringkanten benachbarter Regionen als Portale.
//   3. Kugelbäume wie tree_build_1c_48a080 STTA 0x48a080 (Regionen) und tree_build_24_489ed0 STTA 0x489ed0
//      (Typ-2-Knoten). Beide fassen wie world::SphereTree den Listenkopf mit dem Partner der kleinsten Hülle zusammen
//      (tree_merge_loop im Nachbau, radius_blend_489e40 = world::merged_radius, bounding_sphere_merge_489c90 =
//      world::merge_spheres); darum nutzt nav den Kugelbaum der Welt.
//
// Fehlerzeilen des Originals (Fehlerpuffer ab Netz +0x2c, höchstens 60 Zeilen, Zähler +0x3c2c), hier Diagnosen mit
// dem Text im Format des Originals (Kennungen sind eigene):
//   nav.region   Ring mit 0 oder mindestens 40 Ecken: "N%x,L(%6.0f,%6.0f,%6.0f)" (0x56a8f8), Knotenkennung hex
//   nav.portal   zwei Regionen teilen mehr als eine Ringkante: "GEx%d:N%x,L(...)" (0x56a8d8)
// Eigene Diagnosen:
//   nav.placeholder       Kante zu einem Knoten ohne N-Zeile (Platzhalter mit Flags 2 an (0,0,0), Typ 0)
//   nav.portal_conflict   Ringkante passt zu zwei verschiedenen Nachbarn (erster bleibt, siehe nav_mesh.cpp)
//   nav.object            F-Zeile nennt ein Weltobjekt, das die Welt nicht kennt (link_objects)
// Fehler (Result ohne Wert) nur, wenn die Datei keinen einzigen Knoten hat; jede Fehlerzeile ist nur eine Diagnose.
//
// Welt: nav kennt die Welt nur über NavWorld (unten); das höhere Modul (world bzw. mission) setzt sie um
// (architektur.md 2).
#pragma once

#include "core/math.h"
#include "core/result.h"
#include "nav/nav_file.h"
#include "world/sphere_tree.h"
#include "world/units.h"

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace restta::nav {

using NodeIndex = uint32_t;    // Index in NavMesh::nodes(), Reihenfolge wie die Knotenliste des Originals (Netz +8)
using LinkIndex = uint32_t;    // Index in NavMesh::links()
using RegionIndex = uint32_t;  // Index in NavMesh::regions()
inline constexpr uint32_t kNoIndex = 0xffffffffu;
inline constexpr uint32_t kNoObject = 0xffffffffu;

// Knotentypen (Bits 16..23 der Flags, ki-missionen.md 2.2).
inline constexpr uint8_t kTypeRegion = 0;    // Saatpunkt einer Region (0x48a240 nimmt alle Knoten mit Typ 0)
inline constexpr uint8_t kTypeCorner = 1;    // Eckpunkt (Randverfolgung sucht die Startkante nur hier, 0x48a830)
inline constexpr uint8_t kTypeSphere = 2;    // Kugel (Baum 0x489ed0), auch dynamische Netzobjekte (0x489930)
inline constexpr uint8_t kTypeWaypoint = 7;  // nearest_type7_waypoint_438c90
inline constexpr uint8_t kTypeBughole = 9;   // misscont_spawn_uber_bugholes_4f1330

// Knotenflags zur Laufzeit (nach loaded_node_flags).
inline constexpr uint32_t kNodePlaceholder = 0x2u;    // nur als Kantenziel bekannt (0x48bc80, Vorlage buf[1] = 2)
inline constexpr uint32_t kNodeFlag31 = 0x80000000u;  // per Notiz geschaltet (set_flag_bit31_4884e0 STTA 0x4884e0)

// Kantenflags zur Laufzeit (Kante +0x14).
inline constexpr uint32_t kLinkNoWeightBA = 0x1u;  // Gewicht b->a fehlt noch (0x48bc80; aus Dateien nie gesetzt)
inline constexpr uint32_t kLinkNoWeightAB = 0x2u;  // Gewicht a->b fehlt noch
inline constexpr uint32_t kLinkBlocked = 0x4u;     // für die Wegsuche gesperrt (fn_48b3c0, link_set_dir_488240)
inline constexpr uint32_t kLinkPortal = 0x100u;    // Eckkante ist Portal zwischen zwei Regionen (link_mark_pair_488420)

// Ungerichtete Kante. a ist der Knoten, unter dem sie zuerst stand (Kante +0xc), b der Nachbar (+0x10).
struct NavLink {
    NodeIndex a = kNoIndex;
    NodeIndex b = kNoIndex;
    float weight_ab = 1000.0f;  // +0: Gewicht von a nach b (Vorgabe 1000.0, 0x447a0000)
    float weight_ba = 1000.0f;  // +4: Gewicht von b nach a
    int32_t cost_class = 1;     // +8: Kostenklasse (fn_48b3c0 vergleicht vorzeichenlos mit der Höchstklasse)
    uint32_t flags = 0;         // +0x14: kLink*

    NodeIndex other(NodeIndex n) const { return n == a ? b : a; }
    // Gewicht, wenn die Wegsuche von n aus über die Kante geht (fn_48b3c0: +0 von a aus, sonst +4).
    float weight_from(NodeIndex n) const { return n == a ? weight_ab : weight_ba; }
    bool blocked() const { return (flags & kLinkBlocked) != 0; }
    bool portal() const { return (flags & kLinkPortal) != 0; }
};

struct NavNode {
    int32_t id = 0;
    uint32_t flags = 0;  // nach loaded_node_flags; Bits 16..23 Typ, 24..31 Schalter
    vec3 pos;
    float radius = 0.0f;
    uint32_t binding = 0;          // B: (hi << 16) | lo, Kennungen zweier Eckpunkte; wählt die Startkante der Region
    std::string note;              // A: Notiz (dynamische Objekte: höchstens 7 Zeichen)
    std::vector<LinkIndex> links;  // Reihenfolge wie die Kantenliste des Knotens im Original
    std::vector<std::string> objects;      // F: Namen von Weltobjekten (Reihenfolge der Datei)
    std::vector<uint32_t> object_handles;  // nach link_objects: Griffe der Welt, ohne die unbekannten
    RegionIndex region = kNoIndex;         // nur Typ 0 mit gültigem Ring
    int line = 0;                          // N-Zeile in der Datei, 0 bei Platzhalter und dynamischem Objekt
    bool dynamic = false;                  // per add_dynamic_object angelegt
    bool removed = false;                  // per remove_dynamic_object entfernt (Index bleibt gültig)

    uint8_t type() const { return node_type(flags); }
};

// Kante des Rings von corners[i - 1] nach corners[i] (für i = 0 vom letzten Eckpunkt aus). Ohne Nachbarn ist sie Wand.
struct RegionEdge {
    NodeIndex neighbor = kNoIndex;  // Saatknoten der Region auf der anderen Seite
    LinkIndex link = kNoIndex;      // Kante zwischen den beiden Saatknoten (Sperre und Klasse kommen von dort)

    bool portal() const { return neighbor != kNoIndex; }
};

struct NavRegion {
    NodeIndex node = kNoIndex;       // Saatknoten (Typ 0)
    std::vector<NodeIndex> corners;  // Ring wie 0x48a830, im Uhrzeigersinn um den Saatpunkt, höchstens 39 Ecken
    std::vector<RegionEdge> edges;   // edges[i]: Kante corners[i - 1] -> corners[i]
    float z_min = 0.0f;              // Knoten +0x3c (Startwert 1000, siehe nav_mesh.cpp)
    float z_max = 0.0f;              // Knoten +0x38 (Startwert -1000)
    vec2 min;                        // +0x4c, +0x50 (Startwert 10000)
    vec2 max;                        // +0x54, +0x58 (Startwert -10000)
    world::Sphere bounds;            // Mittel der Ecken und größter Abstand (poly_centroid_radius_489ac0)
};

// Zahlen des Aufbaus (für Log und Tests).
struct NavBuildReport {
    int nodes = 0;          // Knoten nach dem Aufbau (mit Platzhaltern)
    int links = 0;          // ungerichtete Kanten
    int placeholders = 0;   // Knoten ohne N-Zeile
    int region_seeds = 0;   // Knoten mit Typ 0
    int regions = 0;        // davon mit gültigem Ring
    int region_errors = 0;  // Zeilen "N%x,L(...)"
    int portal_errors = 0;  // Zeilen "GEx%d:..."
    int portal_conflicts = 0;
    int portal_edges = 0;  // Ringkanten mit Nachbar (je Region gezählt)
    int portal_links = 0;  // Eckkanten mit kLinkPortal
};

// Abfragen an die Welt. Setzt das höhere Modul um (Welt bzw. Einsatz).
class NavWorld {
public:
    virtual ~NavWorld() = default;
    // Weltobjekt mit diesem Namen (F-Zeile: tree_find_by_scanned_key_48c150 STTA 0x48c150 sucht im Objektbaum der
    // Welt, 0x54a410); kNoObject, wenn es keins gibt.
    virtual uint32_t find_object(std::string_view name) const = 0;

protected:
    NavWorld() = default;
    NavWorld(const NavWorld&) = default;
    NavWorld& operator=(const NavWorld&) = default;
    NavWorld(NavWorld&&) = default;
    NavWorld& operator=(NavWorld&&) = default;
};

// Treffer eines Strahls auf ein dynamisches Netzobjekt.
struct DynamicHit {
    NodeIndex node = kNoIndex;
    float t = 0.0f;  // Abstand entlang der (normierten) Richtung
    vec3 point;
};

class NavMesh {
public:
    // Höchstzahl der Ecken einer Region + 1 (0x48a240 nimmt Ringe mit 0 < n < 0x28).
    static constexpr uint32_t kMaxRegionCorners = 0x28;
    // Schrittgrenze der Randverfolgung (Puffer 0x1388 Zeiger in 0x48a240).
    static constexpr uint32_t kTraceLimit = 0x1388;
    // Höhenfenster der Startkante: beide Enden echt innerhalb z +- 9.5 (0x55c788).
    static constexpr float kTraceZWindow = 9.5f;
    // Höchstzahl der Kandidaten in region_at (0x488dc0 sammelt bis 500 nach 0x5b2944).
    static constexpr uint32_t kMaxRegionCandidates = 500;
    // Länge der Notiz dynamischer Objekte (strncpy 7 in 0x489930).
    static constexpr size_t kDynamicNoteLength = 7;

    // Netz aus der Datei bauen (Ablauf oben). diag bekommt Fehlerzeilen und eigene Meldungen.
    static Result<NavMesh> build(const NavFile& file, Diagnostics* diag = nullptr);

    const std::vector<NavNode>& nodes() const { return nodes_; }
    const std::vector<NavLink>& links() const { return links_; }
    const std::vector<NavRegion>& regions() const { return regions_; }
    const NavBuildReport& report() const { return report_; }
    const NavNode& node(NodeIndex n) const { return nodes_[n]; }
    const NavLink& link(LinkIndex l) const { return links_[l]; }
    const NavRegion& region(RegionIndex r) const { return regions_[r]; }

    // Knoten mit dieser Kennung, sonst kNoIndex.
    NodeIndex find_id(int32_t id) const;
    // Erste Kante des Knotens n, die einen Knoten mit Kennung id berührt (find_edge_by_end_48b840 STTA 0x48b840).
    LinkIndex find_link(NodeIndex n, int32_t id) const;
    // Kante zwischen zwei Knoten (in beliebiger Richtung), sonst kNoIndex.
    LinkIndex link_between(NodeIndex a, NodeIndex b) const;

    // Erster Knoten mit dieser Notiz, ohne Groß-/Kleinschreibung (foreach_result_488110 STTA 0x488110 mit
    // list_find_name_488140 STTA 0x488140), sonst kNoIndex.
    NodeIndex find_by_note(std::string_view note) const;
    // Alle Knoten mit dieser Notiz in Listenreihenfolge (list_foreach_named_488170 STTA 0x488170); fn liefert false,
    // um abzubrechen.
    void for_each_by_note(std::string_view note, const std::function<bool(NodeIndex)>& fn) const;
    // Alle Knoten, deren Notiz mit den ersten len Zeichen von prefix übereinstimmt (list_foreach_name_prefix_4881d0
    // STTA 0x4881d0, Vergleich wie _strnicmp).
    void for_each_by_note_prefix(std::string_view prefix, size_t len, const std::function<bool(NodeIndex)>& fn) const;
    // Alle Knoten eines Typs in Listenreihenfolge.
    void for_each_of_type(uint8_t type, const std::function<bool(NodeIndex)>& fn) const;

    // Region unter dem Punkt wie find_entry_containing_point_488dc0 STTA 0x488dc0: Kandidaten aus dem Regionenbaum
    // (Kugel enthält p), nach Höhenabstand zu [z_min, z_max] sortiert (0x489350), erste mit Punkt im Ring (0x489230).
    std::optional<RegionIndex> region_at(vec3 p) const;
    // Punkt (x, y) im Ring der Region wie point_in_polygon_489230 STTA 0x489230 (erst Kasten, dann Kreuzungen).
    bool region_contains(RegionIndex r, vec3 p) const;
    // Höhenabstand von z zu [z_min, z_max] wie clamp_dist_489350 STTA 0x489350 (0 innerhalb).
    float region_z_distance(RegionIndex r, float z) const;

    // Kante sperren (blocked) oder öffnen wie link_set_dir_488240 STTA 0x488240 (v = 0 sperrt, v = 1 öffnet).
    // Rückgabe: true, wenn sich etwas geändert hat.
    bool set_link_blocked(LinkIndex l, bool blocked);
    // Kostenklasse einer Kante setzen (link_set_bits22_488330 STTA 0x488330). Rückgabe: alte Klasse.
    int32_t set_link_class(LinkIndex l, int32_t cost_class);
    // Bit 31 des Knotens setzen oder löschen (set_flag_bit31_4884e0).
    void set_node_flag31(NodeIndex n, bool on);

    // Dynamisches Netzobjekt wie net_object_add_489930 STTA 0x489930: neuer Typ-2-Knoten ohne Kanten mit der
    // nächsten freien Kennung, Notiz = name (höchstens 7 Zeichen), Kugel im Baum der dynamischen Objekte.
    NodeIndex add_dynamic_object(vec3 pos, float radius, std::string_view name);
    // Objekt entfernen wie list_remove_item_clear_20_489900 STTA 0x489900 (Knoten aus der Liste, Kugel fällt beim
    // nächsten Neuaufbau weg). Nur für dynamische Objekte; Rückgabe false sonst.
    bool remove_dynamic_object(NodeIndex n);
    // Nächstes dynamisches Objekt entlang eines Strahls (dir normiert) bis max_t, wie tree_ray_cast_489650
    // STTA 0x489650 (Eintritt in die Kugel bei t > 0, Start in der Kugel zählt nicht). Siehe ABWEICHUNG in der .cpp.
    std::optional<DynamicHit> raycast_dynamic(vec3 origin, vec3 dir, float max_t) const;

    // F-Zeilen an Weltobjekte binden (0x48c240 mit obj_link_pair_48ad00 STTA 0x48ad00). Unbekannte Namen: nav.object.
    void link_objects(const NavWorld& world, Diagnostics* diag = nullptr);

    // Kugelbäume: Regionen (Blatt = Index in regions()), Typ-2-Knoten der Datei und dynamische Objekte (Blatt = Index
    // in sphere_nodes() bzw. dynamic_nodes()).
    const world::SphereTree& region_tree() const { return region_tree_; }
    const world::SphereTree& sphere_tree() const { return sphere_tree_; }
    const std::vector<NodeIndex>& sphere_nodes() const { return sphere_nodes_; }
    const world::SphereTree& dynamic_tree() const;
    const std::vector<NodeIndex>& dynamic_nodes() const;

private:
    // Ringkante edge der Region region wird Portal zum Saatknoten neighbor über die Kante link.
    struct PortalSide {
        RegionIndex region = kNoIndex;
        size_t edge = 0;
        NodeIndex neighbor = kNoIndex;
        LinkIndex link = kNoIndex;
    };

    // Schritte von build (Ablauf oben).
    void build_graph(const NavFile& file, Diagnostics* diag);
    void build_regions(Diagnostics* diag);
    void build_portals(Diagnostics* diag);
    void join_regions(NodeIndex i, LinkIndex li, Diagnostics* diag);
    void set_portal_edge(const PortalSide& side, Diagnostics* diag);
    void mark_portal_links(NodeIndex c0, NodeIndex c1);
    void build_trees();
    void count_report();
    void rebuild_dynamic() const;

    std::vector<NavNode> nodes_;
    std::vector<NavLink> links_;
    std::vector<NavRegion> regions_;
    NavBuildReport report_;
    world::SphereTree region_tree_;
    world::SphereTree sphere_tree_;
    std::vector<NodeIndex> sphere_nodes_;
    std::vector<NodeIndex> dynamic_objects_;  // angelegt, in Anlegereihenfolge
    int32_t next_id_ = 0;                     // nächste Kennung für dynamische Objekte (g_5b312c im Original)
    // Baum der dynamischen Objekte, bei Bedarf neu gebaut (tree_rebuild_4897a0 STTA 0x4897a0).
    mutable world::SphereTree dynamic_tree_;
    mutable std::vector<NodeIndex> dynamic_leaves_;
    mutable bool dynamic_dirty_ = false;
};

}  // namespace restta::nav

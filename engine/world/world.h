// Welt-Fassade eines Einsatzes (docs/engine/welt-terrain.md 3.1, 3.3, 3.5 bis 3.7, Arbeitspakete W5, W9, W10;
// Vorbereitung Welle 5). Eingefroren seit der Vorbereitung von Welle 5, Umsetzung Paket w5-welt (world/world.cpp,
// world/map_objects.h/.cpp).
//
// Besitzt für einen Einsatz: Kartendatei (world/terrain_file.h), Höhenfeld, Kartenobjekte mit Klassenwerten und
// Instanzbaum, Himmel. Zeichnet Kartenobjekte und Himmel als Polygone über render::SceneSink (CPU-Weg, architektur.md
// 10), also ohne OpenGL und testbar mit render::RecordingSceneSink. Das Terrainnetz gehört nicht hierher: es baut
// world::build_terrain_batch aus map() und heightfield(), und render::TerrainRenderer zeichnet es (die Szene des
// Einsatzes hält beides neben der Welt, architektur.md 14 Verbindungen).
//
// Belegte Abläufe: terrain_load_4efc80 (Laden, Logzeilen, Himmel nach 0x5c7dc4), fn_546480 (Modelle, Instanzen,
// Skalierung), feature_class_lookup_4f2070 und tree_mask_collect_field_ec_54a480 (Klassenwerte im Instanzbaum),
// Strahlmaske 0x40 (0x5ad720), vertex_array_recenter_scale_4efa50 (Himmel einpassen), bsp_render_begin_54c710,
// bsp_render_walk_54aeb0, bsp_node_walk_54adc0, bsp_leaf_process_54bc90 (Zeichnen mit Sichtprüfung, Detailstufe nach
// Entfernung level_by_threshold_535860, Eckpunktfarben der Instanz), ground_height_max_5061e0,
// ground_height_objects_488fd0 (Bodenhöhe mit Objekten), ray_sphere_tree_trace_549420 (Strahl gegen Objekte).
#pragma once

#include "core/files.h"
#include "core/math.h"
#include "core/result.h"
#include "render/lighting.h"
#include "render/scene_sink.h"
#include "world/camera.h"
#include "world/heightfield.h"
#include "world/object_class_table.h"
#include "world/sphere_tree.h"
#include "world/terrain_file.h"
#include "world/terrain_mesh.h"  // world::TextureLookup
#include "world/units.h"

#include <cstdint>
#include <memory>
#include <optional>
#include <string_view>

namespace restta::world {

// Instanzflags zur Laufzeit (Instanz +0x20, welt-terrain.md 3.3).
// Bit 2 (Wert 0x4) hat zwei Wirkungen: fn_548fb0 nimmt die Instanz aus Strahl- und Bodenabfragen, bsp_node_walk_54adc0
// zeichnet sie nicht ((+0x20 & 0xc) != 0). Die Missionsskripte verbergen Objekte mit genau diesem Wert (Befund
// w5-welt). Vorbereitung Welle 6: kInstanceHidden ist darum derselbe Wert; die frühere 0x10 passte zu keiner Stelle.
inline constexpr uint32_t kInstanceNoRayTest = 0x4;  // aus Strahl- und Bodenabfragen ausgeschlossen
inline constexpr uint32_t kInstanceHidden = 0x4;     // nicht gezeichnet (Skripte; gleiches Bit wie kInstanceNoRayTest)

// Treffer einer Abfrage gegen Terrain und Kartenobjekte.
struct WorldHit {
    float t = 0.0f;  // Strahlparameter
    vec3 point;
    vec3 normal;
    int32_t instance = -1;  // Index in map().instances, -1 = Terrain
};

// Zählung des letzten draw (für das Log und die Abnahme).
struct WorldDrawStats {
    uint32_t instances_drawn = 0;   // Instanzen mit mindestens einem Polygon
    uint32_t instances_culled = 0;  // von der Sichtpyramide verworfen
    uint32_t polygons = 0;          // an den Sink gegebene Polygone
    bool sky = false;               // Himmel gezeichnet
};

class World {
public:
    World();
    ~World();
    World(const World&) = delete;
    World& operator=(const World&) = delete;
    World(World&&) = delete;
    World& operator=(World&&) = delete;

    // Ladeablauf 3.1 ohne Terrainnetz: load_map_file, Höhenfeld, Klassenwerte je Modell (object_class_flags),
    // Instanzbaum mit Klassenmaske (instance_leaves, SphereTree), Himmel einpassen, Texturen der Materialien über
    // textures anmelden. Logzeilen sinngemäß wie das Original ("Loading terrain: [%s]..."). Fehler: Karte fehlt oder
    // ist unbrauchbar, Höhenfeld baut nicht. Ersetzt eine vorher geladene Karte.
    Status load(const files::FileSystem& fs, std::string_view map, const TextureLookup& textures,
                Diagnostics* diag = nullptr);
    // Dasselbe aus schon gelesenen Daten (Tests mit erfundenen Karten).
    Status load(MapFile map, const TextureLookup& textures, Diagnostics* diag = nullptr);
    void unload();
    // View distance of the level (level table +0x58): the sky dome of the next load is fitted to it.
    void set_view_distance(float metres) { view_distance_ = metres; }
    bool loaded() const;

    const MapFile& map() const;
    const Heightfield& heightfield() const;
    const SphereTree& instance_tree() const;

    // Abfragen (welt-terrain.md 3.7)
    // Bodenhöhe an (x, y): größere von Gitterhöhe und Treffer eines Strahls von z = 600 nach unten (Länge 1000) gegen
    // Kartenobjekte ohne kInstanceNoRayTest (ground_height_max_5061e0); leer außerhalb der Karte.
    std::optional<float> ground_height(float x, float y) const;
    // Bodenhöhe unter einem Punkt (seit der Integration von Welle 9): wie ground_height, aber der Strahl gegen die
    // Kartenobjekte beginnt bei z_from statt bei 600; Decken über z_from (Tunnel) zählen nicht. ABWEICHUNG (Näherung):
    // Das Original (ground_height_objects_488fd0) prüft für Einheiten nur die Objekte am Wegnetzknoten (F-Zeilen).
    std::optional<float> ground_below(float x, float y, float z_from) const;
    // Nächster Treffer gegen Terrain und Kartenobjekte, deren Klassenwert class_mask schneidet (Vorgabe Strahlmaske
    // 0x40); dir muss nicht normiert sein.
    // skip_instance: Instanz, die der Strahl übergeht (-1: keine); fn_4a6340 lässt das Kartenobjekt des Ziels zu
    // (Knoten +0xc8 = Ziel).
    std::optional<WorldHit> raycast(const Ray& ray, float max_t, uint32_t class_mask = kClassRayTest,
                                    int32_t skip_instance = -1) const;

    // Instanzen
    uint32_t instance_flags(uint32_t instance) const;
    void set_instance_flags(uint32_t instance, uint32_t set, uint32_t clear);
    // Mitte der Hüllkugeln aller Instanzen außer dem Himmel (Startpose der Kamera, Entscheidung 13.9); Mitte der
    // Karte, wenn es keine gibt.
    vec3 objects_centre() const;
    // Mitte der Hüllkugel der Instanz (ohne Himmel) mit Radius höchstens max_radius, die xy in der Ebene am nächsten
    // liegt; bei gleichem Abstand die erste in Dateireihenfolge. Leer ohne solche Instanz. Ergänzung der Integration
    // Welle 5 für die Startpose der Kamera (Entscheidung 13.9 in der Fassung der Integration): über objects_centre
    // allein liegt in c1m1a nur freier Hallenboden im Bild.
    std::optional<vec3> nearest_object(vec2 xy, float max_radius) const;

    // Zeichnen
    // Kartenobjekte (Instanzbaum gegen view.frustum, Instanzen mit kInstanceHidden übergangen, Detailstufe nach
    // Entfernung, Eckpunktfarben der Instanz, Materialtexturen) und Himmel, Punkte mit view.world_to_view in den
    // Sichtraum gerechnet, über sink.submit_polygon. Ruft weder set_view noch flush: Die Szene setzt vorher die Ansicht
    // und zeichnet das Terrain, danach flush(false) und flush_alpha() (Reihenfolge in render/scene_sink.h).
    void draw(render::SceneSink& sink, const CameraView& view, WorldDrawStats* stats = nullptr,
              std::span<const render::Lamp> lamps = {}) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
    float view_distance_ = MissionViewSettings{}.view_distance;
};

}  // namespace restta::world

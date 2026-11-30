// Kartendatei export/terrain/<karte>/terrain.ter und dobjsample.dat als reine Daten (docs/engine/welt-terrain.md
// 2.3 bis 2.6, 3.1, Arbeitspaket W2). Der POW-Container kommt aus data/pow.h; hier steht nur die Deutung der Blöcke
// TERR (TERI, TZFD, TSUR), MATF (MATS) und FOBF (FOBJ, FOBI).
//
// Belege: terrain_load_4efc80 STTA 0x4efc80 (Ablauf, dobjsample.dat), fn_545d60 STTA 0x545d60 (TERR, MATS der
// Terrainzellen), fn_546480 STTA 0x546480 (FOBF, MATS der Kartenobjekte), model_data_load_546210 STTA 0x546210
// (Modellteil), fn_544720 STTA 0x544720 (Farben je Gitterpunkt), bounding_sphere_tree_build_54a750 STTA 0x54a750
// (Kugeln der Instanzen).
//
// Einheiten (world/units.h): Alle Längen der Datei sind Zentimeter und werden beim Lesen genau einmal mal 0.01
// genommen (Lagen, Radien, Höhen, Gitterschritt, Versatz, Verschiebung der Matrizen). Normalen bleiben. Die
// Matrizen der Datei (Zeilenvektor-Form) werden mit matrix_from_file genau einmal in die Engine-Form gebracht.
//
// Zuordnung (belegt, fn_546480): Ein Modell ist durch das Paar (Modellname, Klassenname) der FOBJ bestimmt, Vergleich
// mit strncmp über 20 Zeichen (list_e4_find_slot_546140 STTA 0x546140). Eine FOBI gehört zu dem Modell, dessen FOBJ
// zuletzt gelesen wurde, also dem Modell ihres FOBF-Blocks; ihr Name (FOBI+0x00) ist der Name der Instanz, nicht der
// des Modells (in 570 der 2771 Instanzen verschieden, z.B. TargetBaseRed06 im Block von TargetBaseRed01).
#pragma once

#include "core/files.h"
#include "core/math.h"
#include "core/result.h"
#include "world/heightfield.h"
#include "world/units.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace restta::world {

// ---------------------------------------------------------------- Größen der Rohsätze in der Datei

inline constexpr size_t kTeriSize = 0x30;          // TERI
inline constexpr size_t kTsurHeaderSize = 0x18;    // TSUR, danach je Zelle ein u32
inline constexpr size_t kMatsHeaderSize = 0x60;    // MATS bis zur Zahl der Verweise
inline constexpr size_t kMatsTextureRefSize = 0x104;  // je Texturverweis in der Datei: i32 Art, char[256] Pfad
inline constexpr size_t kFobjHeaderSize = 0x80;    // FOBJ bis zu den Daten
inline constexpr size_t kFobjFaceBaseSize = 0x14;  // Fläche ohne Indizes: i32 Material, 3 f32 Normale, u32 Flags
inline constexpr size_t kFobjNodeSize = 0x24;      // Knoten des Kugelbaums eines Modellteils
inline constexpr size_t kFobiHeaderSize = 0xb4;    // FOBI bis zu den Eckpunktfarben

inline constexpr uint32_t kMaxModels = 500;        // fn_546480: idx >= 0x1f4 bricht ab
inline constexpr uint32_t kMissingPointColour = 0xff000000u;  // Punkt ohne Bilddaten (Puffer mit Nullen)

// ---------------------------------------------------------------- Terrain (TERR, dobjsample.dat)

struct TerrainFile {
    uint32_t level = 0;              // TERI+0x10, Unterteilungsstufe (in allen Karten 2)
    uint32_t cells_x = 0;            // TERI+0x14
    uint32_t cells_y = 0;            // TERI+0x18
    float step = kGridStep;          // TERI+0x1c in m
    vec3 offset;                     // TERI+0x20..0x28 in m
    uint32_t terrain_materials = 0;  // TERI+0x2c: die ersten n MATS sind Terrainmaterialien
    std::vector<float> heights;      // TZFD in m, (4·cells_x+1)·(4·cells_y+1), x innen
    std::vector<uint32_t> surface;   // TSUR je Zelle: Bits 0..28 Material, 29..31 Ausrichtung
    // Farbe je Gitterpunkt 0xAARRGGBB aus dobjsample.dat wie fn_544720; leer, wenn die Datei fehlt.
    std::vector<uint32_t> colours;
    uint32_t sample_width = 0;       // Kopf von dobjsample.dat (0 ohne Datei)
    uint32_t sample_height = 0;

    uint32_t points_x() const { return cells_x * kStepsPerCell + 1; }
    uint32_t points_y() const { return cells_y * kStepsPerCell + 1; }
};

// dobjsample.dat: Text-Kopf " %d %d " (0x5853cc, fscanf, Datei "rb"), dann Breite·Höhe·3 Byte RGB.
struct PointSamples {
    uint32_t width = 0;   // wie fscanf es zuweist, 0 ohne Zuweisung
    uint32_t height = 0;
    std::vector<uint8_t> rgb;  // alle Bytes hinter dem Kopf (Länge ungeprüft)
};

// Liest den Kopf über data::Scanner. Kein Fehler: Was fscanf nicht zuweist, bleibt 0 (Diagnose), wie im Original.
// ORIGINAL: Das Leerzeichen am Ende des Formats verschluckt auch Bildbytes, die wie Leerraum aussehen (0x09..0x0d,
// 0x20). In allen 25 Dateien folgt dem Kopf genau ein '\n' und dann ein Byte, das kein Leerraum ist.
Result<PointSamples> parse_point_samples(std::span<const uint8_t> bytes, Diagnostics* diag = nullptr);

// Farben aller Gitterpunkte wie terrain_load_4efc80 und fn_544720: Es zählen höchstens so viele Bildpunkte, wie
// das Gitter hat (min(Punkte, Breite·Höhe)); ein Punkt (x, y) nimmt das Bildpixel (min(x, Breite-1),
// min(y, Höhe-1)), Bildpunkte ohne Daten sind schwarz (kMissingPointColour).
std::vector<uint32_t> point_colours(const PointSamples& s, uint32_t points_x, uint32_t points_y);

// ---------------------------------------------------------------- Materialien (MATF, MATS)

struct Material {
    uint32_t id = 0;                    // +0x00, Materialnummer
    std::string name;                   // +0x04, char[64] (z.B. "_0.bmp")
    std::array<uint32_t, 6> values{};   // +0x44, drei Farben 00RRGGBB und weitere Werte (Bedeutung vermutet)
    uint32_t texture_count = 0;         // +0x5c, Zahl der Texturverweise k
    // ORIGINAL: Beide Lader übernehmen nur den ersten Verweis (fn_545d60 und fn_546480 kopieren 0x108 Byte ab
    // +0x60); Kartenobjekte suchen danach Art 1 unter k Verweisen, finden aber nur diesen ersten.
    // In der Datei ist ein Verweis 0x104 Byte lang (i32 Art, char[256] Pfad): MATS mit k = 1 haben 0x164 Byte, mit
    // k = 2 0x268 Byte (alle 1670 MATS der 25 Karten). Die 0x108 Byte der Kopie reichen 4 Byte über den Verweis
    // hinaus (in den zweiten Verweis bzw. hinter den Eintrag); der Pfad endet vorher an seinem Nullbyte.
    int32_t texture_kind = 0;           // erster Verweis +0x00 (1 = bevorzugt)
    std::string texture;                // erster Verweis +0x04, Pfad relativ zum Kartenordner ("tsource/_0.ppm")
    bool has_texture() const { return texture_count > 0; }
};

// ---------------------------------------------------------------- Kartenobjekte (FOBF: FOBJ, FOBI)

struct ModelVertex {
    vec3 pos;   // m
    vec2 uv;    // erster UV-Satz
};

struct ModelFace {
    int32_t material = -1;              // Index in MapFile::materials, -1 = ohne Textur (fn_546480 setzt dann 0)
    vec3 normal;                        // Flächennormale
    uint32_t flags = 0;                 // 1 oder 0x80000001, Bedeutung offen
    std::array<uint32_t, 3> index{};    // Eckpunkte (< Zahl der Eckpunkte)
};

// Knoten des Kugelbaums über die Flächen eines Teils (36 Byte in der Datei). Die Suche beginnt am letzten Knoten.
struct ModelNode {
    int32_t self = -1;                  // +0x00, eigener Index
    int32_t face = -1;                  // +0x04, Fläche des Blatts, -1 bei innerem Knoten
    Sphere sphere;                      // +0x08 Mitte, +0x14 Radius (m)
    int32_t parent = -1;                // +0x18, -1 an der Wurzel
    int32_t child[2] = {-1, -1};        // +0x1c, +0x20, -1 am Blatt
};

struct ModelPart {
    uint32_t index = 0;                 // FOBJ+0x30
    uint32_t unknown_34 = 0;            // FOBJ+0x34, immer 0
    Sphere bounds;                      // FOBJ+0x60, Hüllkugel des Teils (m)
    std::vector<ModelVertex> vertices;  // nv
    std::vector<vec3> normals;          // nv
    std::vector<ModelFace> faces;       // nf
    std::vector<ModelNode> nodes;       // nn = 2·nf - 1; leer, wenn der Baum unbrauchbar ist (Diagnose)
    bool loaded = false;                // ein FOBJ für diesen Teil wurde gelesen
};

struct Model {
    std::string name;                   // FOBJ+0x00
    std::string class_name;             // FOBJ+0x14 (Building, Tree, Sky ...)
    uint32_t key = 0;                   // FOBJ+0x28, Bedeutung offen
    Sphere bounds;                      // FOBJ+0x70, Hüllkugel des ganzen Modells (m)
    std::vector<ModelPart> parts;       // FOBJ+0x2c Stück, nach FOBJ+0x30 einsortiert
};

struct Instance {
    std::string name;                   // FOBI+0x00, Name der Instanz
    std::string class_name;             // FOBI+0x14
    uint32_t key = 0;                   // FOBI+0x28, wie FOBJ+0x28
    uint32_t id = 0;                    // FOBI+0x30, Instanznummer
    uint32_t model = 0;                 // Index in MapFile::models (Modell des FOBF-Blocks)
    mat4 to_world;                      // FOBI+0x34, Objekt nach Welt (Engine-Form, m)
    mat4 to_local;                      // FOBI+0x74, Welt nach Objekt (Kehrmatrix aus der Datei)
    float scale = 1.0f;                 // größte Achslänge von to_world (fn_546480 +0xac), 1 bei 0
    std::vector<std::vector<uint32_t>> colours;  // je Teil nv Eckpunktfarben 0xAARRGGBB
};

struct MapFile {
    std::string map;                    // Kartenname (Ordner unter Export/Terrain)
    TerrainFile terrain;
    std::vector<Material> materials;    // alle MATS in Dateireihenfolge
    std::vector<Model> models;          // in der Reihenfolge, in der fn_546480 sie anlegt
    std::vector<Instance> instances;    // in Dateireihenfolge
};

// ---------------------------------------------------------------- Lesen

// Pfad einer Datei im Kartenordner, wie der Code ihn baut ("Export/Terrain/%s/terrain.ter", 0x585480).
std::string map_path(std::string_view map, std::string_view file);

// terrain.ter aus Bytes. Fehler (unbrauchbar): POW kaputt, kein TERR mit TERI ("Fail to find the terrain", 0x5ad530),
// Höhen- oder Zellzahl passt nicht zu TERI, keine Instanz (Original: "Fail to initialise the terrain feature tree",
// 0x585394). Alles andere (fehlende Texturverweise, falsche Längen einzelner Einträge, Indizes außerhalb, mehr als
// 500 Modelle, Achsprüfungen) übersteht der Leser als Diagnose; Kennung ist die Adresse der Originalmeldung, wo es
// eine gibt, sonst "terrain.ter".
Result<MapFile> parse_terrain_ter(std::span<const uint8_t> bytes, Diagnostics* diag = nullptr);

// Ganze Karte über die Dateischicht: terrain.ter (Fehler, wenn sie fehlt) und dobjsample.dat (fehlt sie: Diagnose,
// Farben leer, Heightfield nimmt dann kDefaultPointColour wie fn_544720).
Result<MapFile> load_map_file(const files::FileSystem& fs, std::string_view map, Diagnostics* diag = nullptr);

// ---------------------------------------------------------------- Umwandlung für Welle-2-Module

// Eingabe für Heightfield::build.
HeightfieldDesc heightfield_desc(const TerrainFile& t);

// Größte Achslänge einer Matrix in Engine-Form (Länge der Bilder der drei Basisvektoren) wie fn_546480; 0 möglich.
float max_axis_length(const mat4& m);

// Hüllkugel einer Instanz in der Welt wie bounding_sphere_tree_build_54a750: Modellkugelmitte mit to_world
// verschoben, Radius mal Instanz-Skalierung.
Sphere instance_sphere(const Model& model, const Instance& inst);

// Blätter für SphereTree::build in der Reihenfolge von bounding_sphere_tree_build_54a750: Modelle in ihrer
// Reihenfolge, je Modell seine Instanzen in Dateireihenfolge, ohne die Instanz der Klasse "Sky" (Vergleich ohne
// Groß-/Kleinschreibung, 0x5ad724). Maske je Blatt ist der Klassenwert des Modells (object_class_table.h,
// feature_class_lookup_4f2070); unbekannte Klassen bekommen 0 und eine Diagnose (0x585790).
struct InstanceLeaves {
    std::vector<Sphere> spheres;
    std::vector<uint32_t> masks;
    std::vector<uint32_t> instances;   // je Blatt der Index in MapFile::instances
    int32_t sky = -1;                  // Instanz der Klasse Sky (die letzte, wie 0x5c7dc4), -1 ohne
};
InstanceLeaves instance_leaves(const MapFile& map, Diagnostics* diag = nullptr);

}  // namespace restta::world

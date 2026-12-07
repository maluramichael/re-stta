// Modellformat .pdo (SPW_PACKDOBJ): Kopf, Animationen mit Spuren gepackter Schlüssel (assets/anim_keys.h),
// Abschnitte (vermutet Detailstufen) mit je einem Knotenbaum, Eckpunkten und Dreiecken.
//
// Belege (docs/engine/grafik-assets.md 2.9, docs/engine/dateien-formate.md 2.9):
// - spw_object_file_load_5344a0 (0x5344a0): Längenwort, dann der Rest; der Block beginnt mit dem Wort, alle Offsets
//   in der Datei zählen also ab Dateianfang.
// - spw_type_build_5340e0 (0x5340e0): läuft den Block der Reihe nach ab (Kopf 0x44, A Animationen zu 0x24, je
//   Animation N Paare (anzahl, offset) und die Schlüssel, S Abschnitte zu 0x10, je Abschnitt N Knoten zu 0x7c und je
//   Knoten seine Eckpunkte und Dreiecke zu je 0x24), verschiebt die Offsets um die Ladeadresse, multipliziert
//   Positionen, Radius und Ausdehnung mit dem Maßstab, setzt Eltern- und erste Kindverweise.
// - Daten: alle 322 Dateien der Installation, jeder Offset zeigt genau auf die Stelle, an der der Ablauf steht, Ende =
//   Dateigröße = Längenwort.
//
// Hier gibt es keine Zeiger: Eltern und Kinder sind Indizes in PdoLevel::nodes, Spuren und Geometrie hängen direkt an
// ihren Besitzern. Der Materialindex der Dreiecke bleibt ein Index in materials.dat (assets/materials.h); die
// Auflösung zur Textur-ID macht die Modellbibliothek.
//
// Umsetzung: Paket w2-modelle.
#pragma once

#include "core/math.h"
#include "core/result.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace restta::assets {

inline constexpr size_t kPdoHeaderBytes = 0x44;
inline constexpr size_t kPdoAnimationBytes = 0x24;
inline constexpr size_t kPdoTrackEntryBytes = 8;  // (u32 anzahl, u32 offset)
inline constexpr size_t kPdoLevelBytes = 0x10;
inline constexpr size_t kPdoNodeBytes = 0x7c;
inline constexpr size_t kPdoVertexBytes = 0x24;
inline constexpr size_t kPdoTriangleBytes = 0x24;
inline constexpr size_t kPdoNameBytes = 0x14;           // Kopf +0x04
inline constexpr size_t kPdoAnimationNameBytes = 0x18;  // Animation +0x00
inline constexpr size_t kPdoNodeNameBytes = 0x14;       // Knoten +0x0c

inline constexpr uint32_t kTriDoubleSided = 0x1;  // Dreieck +0x10 Bit 0: kein Rückseitentest (0x1000bec0)
inline constexpr uint32_t kNodeKindStatic = 0x2;  // Knoten +0x28 Bit 1: Spur wird nicht abgetastet (0x53f5d0)
inline constexpr uint32_t kNodeKindAttach = 2;    // Knoten +0x28 == 2: benannter Anhängepunkt (0x541890)
inline constexpr uint32_t kNodeFlagNoFade = 0x4;  // Knoten +0x2c Bit 2: Ausblendung über +0x78 aus (0x1000ccf0)

struct PdoVertex {
    vec3 pos;                 // +0x00, apply_scale multipliziert
    vec3 normal;              // +0x0c, vermutet Eckpunktnormale (Daten: Länge 1), vom Zeichnen nicht gelesen
    uint32_t unknown_18 = 0;  // vermutet Farbe, Daten: immer 0x00ffffff
    float u = 0, v = 0;       // +0x1c, +0x20 (asm_1000bec0)
};

struct PdoTriangle {
    uint32_t material = 0;        // +0x00, Index in materials.dat
    vec3 normal;                  // +0x04 Flächennormale (Rückseitentest 0x1000bec0, Licht 0x1000bd90)
    uint32_t flags = 0;           // +0x10, kTriDoubleSided
    std::array<uint32_t, 3> v{};  // +0x14.. Eckpunktindizes im Knoten, beim Lesen geprüft
    uint32_t unknown_20 = 0;      // Daten: immer 0
};

struct PdoNode {
    std::string name;          // +0x0c (z.B. "Scene Root")
    uint32_t child_count = 0;  // +0x00
    uint32_t bone = 0;         // +0x04 Knochen der Instanz (0x541200, 0x5422a0)
    uint32_t unknown_08 = 0;
    int parent = -1;          // +0x24 als Index; zeigt er auf den Knoten selbst, ist es die Wurzel (-1)
    int first_child = -1;     // wie 0x5340e0: kleinster Index mit diesem Elternknoten, nur bei child_count > 0
    uint32_t kind = 0;        // +0x28: kNodeKindStatic, kNodeKindAttach
    uint32_t flags = 0;       // +0x2c: kNodeFlagNoFade
    uint32_t unknown_30 = 0;  // Wurzel in box.pdo: 0xffffffff
    std::array<uint32_t, kPdoNodeBytes / 4> raw{};  // ganzer Satz wie in der Datei (offene Felder +0x3c..+0x60,
                                                    // +0x6c..+0x78; Offsets ab Dateianfang)
    std::vector<PdoVertex> vertices;                // +0x34 Anzahl, +0x64 Offset
    std::vector<PdoTriangle> triangles;             // +0x38 Anzahl, +0x68 Offset
};

struct PdoLevel {
    uint32_t node_count = 0;  // +0x00, Daten: gleich der Knotenzahl im Kopf (das Original nimmt die aus dem Kopf)
    uint32_t unknown_04 = 0;  // Daten 1 bis 10
    uint32_t unknown_08 = 0;  // Daten 0
    std::vector<PdoNode> nodes;
};

struct PdoTrack {
    std::vector<uint32_t> keys;  // gepackt, rot_index/pos_index aus assets/anim_keys.h
};

struct PdoAnimation {
    std::string name;              // +0x00 (z.B. "walk")
    uint32_t unknown_18 = 0;       // Daten: immer 30, vermutet Bilder je Sekunde der Vorlage
    uint32_t length_ticks = 0;     // +0x1c (0x5422a0)
    std::vector<PdoTrack> tracks;  // eine je Knoten
};

struct PdoModel {
    std::string name;         // +0x04 (z.B. "box"); die Suche nach Namen geht im Original über den Dateinamen
    uint32_t node_count = 0;  // +0x20, Knoten je Abschnitt und Spuren je Animation
    uint32_t unknown_24 = 0;  // Daten: immer 0x3f800000 (1.0f)
    uint32_t flags_28 = 0;    // Bit 0 = Platz belegt (0x5456e0); Daten: immer 1
    uint32_t unknown_2c = 0;  // Daten: immer 0
    uint32_t unknown_30 = 0;  // Daten: immer 0
    float radius = 0;         // +0x34
    vec3 extent;              // +0x38, vermutet Halbachsen
    float scale = 1.0f;       // Produkt aller apply_scale (Original: Art +0x58, Positionen der Schlüssel mal Maßstab)
    std::vector<PdoAnimation> animations;  // Kopf +0x18 Anzahl
    std::vector<PdoLevel> levels;          // Kopf +0x1c Anzahl
};

// Ganze Datei samt Längenwort. Liest feldweise in der Reihenfolge von 0x5340e0 und prüft jede Anzahl gegen die
// verbleibenden Bytes, jeden gespeicherten Offset gegen die Lage, Elternindizes und Eckpunktindizes gegen ihre Grenzen.
// Das Ende muss genau auf das Längenwort fallen.
Result<PdoModel> parse_pdo(std::span<const uint8_t> file);

// Wie 0x5340e0: Eckpunktpositionen, Radius und Ausdehnung mal s; scale merkt sich den Faktor für die Schlüssel.
void apply_scale(PdoModel& m, float s);

// Verweise nach außen prüfen: Schlüsselindizes gegen die Poolgrößen, Materialindizes gegen die Materialliste.
// Das Original prüft nichts davon (Lesen außerhalb der Pools).
Status check_references(const PdoModel& m, size_t pos_keys, size_t rot_keys, size_t materials);

}  // namespace restta::assets

// Zeichen-Warteschlange: sammelt je Bild fertig projizierte Polygone je Durchgang und zerlegt sie beim Flush in
// Zeichenbatches für den GL-Teil (docs/engine/renderer.md 3.5, Paket R6). Ohne OpenGL.
//
// Vorbild im Original (D3D.dll): je Durchgang 0x400 Fächer, Fach = Textur-ID; je Fach eine Kette von
// Vertex-Batches mit 16-Bit-Indizes (node_acquire_vertex_batch_10009950, batch_with_room/fan_indices im Nachbau
// zu render_polygon_biased_1000aa00), abgeschickt per DrawIndexedPrimitiveVB als Dreiecksliste
// (node_draw_batches_10009b00). Der sortierte Durchgang (Schlüssel 700) sortiert jedes Polygon in eines von 0x400
// Fächern nach Tiefe (bucket_insert_sorted_1000d040) und zeichnet von Fach 0x3ff abwärts je Polygon einen Fächer
// (bucket_draw_fans_10009c80, feature_flush_sorted_10009e30).
#pragma once

#include "render/passes.h"
#include "render/types.h"

#include <array>
#include <cstdint>
#include <span>
#include <unordered_map>
#include <vector>

namespace restta::render {

// Größe eines neuen Vertex-Batches.
struct BatchLimits {
    uint32_t vertices;
    uint32_t indices;
};
// Polygone und Modelle: 1000 / 3000 (Aufrufe von node_acquire_vertex_batch_10009950 mit 0x3e8 / 0xbb8).
inline constexpr BatchLimits kPolygonBatchLimits{1000, 3000};
// Terrain: 0x100 / 0x300 (terrain_fill_patch_dual_1000dc80).
inline constexpr BatchLimits kTerrainBatchLimits{0x100, 0x300};

// Fächer des sortierten Durchgangs (feature_create_10009870 mit 0x400).
inline constexpr int kSortBins = 0x400;

// Werte für die Fachberechnung, vom Aufrufer aus dem Ansichtszustand: near_z = rs[1] (0x100baa84), scale = k aus
// Feld +0x18 des Objekts hinter Kamera +8 (vermutet 1 / (far - near), renderer.md 7 Frage 6).
struct SortParams {
    float near_z = 1.0f;
    float scale = 1.0f;
};

// Sortierwert s = (Summe(-z) / n - near) * k aus den Sichtraum-z der Ecken (negativ vor der Kamera, also -z =
// Entfernung). Gerechnet in float wie das Original (Renderphase mit einfacher Genauigkeit). Leere Liste: 0.
float sort_value(std::span<const float> view_z, SortParams p);
// Fach für s: round(0x400 * s) mit Rundung zur nächsten geraden Zahl (fistp), höchstens 0x3ff.
int sort_bin(float s);

enum class FlushKind : uint8_t {
    All,       // SPPD_Flush: alle unsortierten Durchgänge, auch HUD
    NoHud,     // SPPD_FlushNoHud: alle unsortierten ohne Schlüssel 800
    Alpha,     // SPPD_FlushAlpha: nur sortierte
    Hud,       // SPPD_FlushHUD: nur Schlüssel 800
    EndScene,  // SPPD_EndScene 0x10003670: wie All, dann Alpha, dann noch einmal HUD (dann leer)
};

enum class Primitive : uint8_t {
    Triangles,  // Dreiecksliste mit 16-Bit-Indizes
    Fan,        // ein Dreiecksfächer über die Vertices, ohne Indizes (sortierter Durchgang)
};

// Ein Zeichenaufruf für den GL-Teil.
struct DrawBatch {
    Pass pass = Pass::World;
    BlendMode blend = BlendMode::Opaque1;  // Mischart des Durchgangs
    bool multiply = false;  // Mischart 0 bei eingeschaltetem Durchgang 5: DESTCOLOR / ZERO statt ONE / ZERO
    bool cull = false;      // Rückseiten (auf dem Bildschirm im Uhrzeigersinn) weg
    TextureId texture = kNoTexture;
    Primitive primitive = Primitive::Triangles;
    uint32_t first_vertex = 0;  // in DrawList::vertices
    uint32_t vertex_count = 0;
    uint32_t first_index = 0;  // in DrawList::indices (nur Triangles)
    uint32_t index_count = 0;
};

// Ergebnis eines oder mehrerer Flushes. Indizes zählen ab first_vertex ihres Batches (0 = erster Vertex des
// Batches), weil GL 2.1 kein Zeichnen mit Basis-Vertex kennt: der GL-Teil setzt die Attributzeiger je Batch auf
// first_vertex. Ein Batch hat höchstens 0x10000 Vertices.
struct DrawList {
    std::vector<ScreenVertex> vertices;
    std::vector<uint16_t> indices;
    std::vector<DrawBatch> batches;

    void clear() {
        vertices.clear();
        indices.clear();
        batches.clear();
    }
};

// The fan batches from list.batches[first] on that share texture and state, as one triangle list: indices counts from
// the run's first vertex and keeps the order of the fans, so one call gives the picture of one call per fan. A fight
// has thousands of one-triangle fans (sorted pass), and a draw call each was what the frame time went into.
struct FanRun {
    size_t end;             // first batch behind the run
    uint32_t vertex_count;  // vertices of the run, from first_vertex of its first batch on
};
FanRun join_fans(const DrawList& list, size_t first, std::vector<uint16_t>& indices);

class DrawQueue {
public:
    DrawQueue();

    // SPPD_EnableLayer: ausgeschaltete Durchgänge sammeln weiter, verwerfen beim Flush aber alles. Alle starten
    // eingeschaltet (feature_create_10009870: +0xc = 1). Durchgang 5 schaltet zugleich die Multiplikation von
    // Mischart 0 (feature_set_render_state_100093a0).
    void enable_pass(Pass p, bool on);
    bool pass_enabled(Pass p) const;

    // Polygon (Fächer) in einen unsortierten Durchgang; Batchgrenzen kPolygonBatchLimits. false: sortierter
    // Durchgang, weniger als 3 oder mehr als 0x10000 Ecken.
    bool submit(Pass p, TextureId t, std::span<const ScreenVertex> polygon);

    // Fertige Dreiecksliste (Indizes ab 0 auf vertices) in einen unsortierten Durchgang, mit eigenen Grenzen für
    // neue Batches (Terrain: kTerrainBatchLimits). false: sortierter Durchgang, leere oder falsche Indizes.
    struct TriangleList {
        std::span<const ScreenVertex> vertices;
        std::span<const uint16_t> indices;
    };
    bool submit_triangles(Pass p, TextureId t, TriangleList triangles, BatchLimits limits);

    // Polygon in den sortierten Durchgang AlphaSorted. view_z: Sichtraum-z je Ecke (gleiche Anzahl, negativ vor
    // der Kamera), daraus Sortierwert und Fach. false: Anzahl passt nicht, weniger als 3 Ecken.
    bool submit_sorted(TextureId t, std::span<const ScreenVertex> polygon, std::span<const float> view_z,
                       SortParams params);

    // Schickt die Durchgänge der Flush-Art in Schlüsselreihenfolge ab und hängt ihre Batches an out an.
    // Ausgeschaltete Durchgänge liefern nichts, ihr Inhalt ist danach verworfen. Batches, die Durchgänge mit
    // Flag 0x1000000 schon beim Sammeln abgeschickt haben, kommen zuerst, bei jeder Flush-Art.
    void flush(FlushKind kind, DrawList& out);

    // Alles Gesammelte verwerfen.
    void clear();

    // Noch nicht abgeschickte Vertices eines Durchgangs (für Tests und Statistik).
    uint32_t pending_vertices(Pass p) const;

private:
    struct Batch {
        std::vector<ScreenVertex> vertices;
        std::vector<uint16_t> indices;
        BatchLimits capacity{};
    };
    struct Node {
        TextureId texture = kNoTexture;
        std::vector<uint32_t> batches;  // Indizes in PassQueue::pool, letzter = aktueller
    };
    struct PassQueue {
        bool enabled = true;
        std::vector<Node> nodes;  // Reihenfolge der ersten Nutzung; gültig bis node_count
        uint32_t node_count = 0;
        std::unordered_map<TextureId, uint32_t> lookup;
        std::vector<Batch> pool;  // gültig bis pool_used, Speicher bleibt über Bilder erhalten
        uint32_t pool_used = 0;
        std::vector<uint32_t> free;  // im Bild schon abgeschickte Batches (Flag 0x1000000), wiederverwendbar
    };
    struct SortedPoly {
        TextureId texture;
        float s;
        uint32_t first;
        uint32_t count;
        int32_t next;  // nächster Eintrag im Fach, -1 = Ende
    };

    // Batch mit Platz für need (Vertices, Indizes) im Fach der Textur t; neue Batches mit Größe limits.
    Batch& batch_for(Pass p, TextureId t, BatchLimits need, BatchLimits limits);
    static uint32_t node_for(PassQueue& q, TextureId t);  // Fach der Textur, neu am Ende der Liste
    static uint32_t take_batch(PassQueue& q);             // freier oder neuer Batch aus dem Vorrat
    void release_node(Pass p, Node& node);                // volle Batches sofort abschicken (Flag 0x1000000)
    void emit_node(Pass p, const Node& node, DrawList& out);
    void flush_unsorted(Pass p, DrawList& out);
    void flush_sorted(DrawList& out);
    DrawBatch batch_header(Pass p, TextureId t) const;

    std::array<PassQueue, kPassCount> passes_;
    DrawList early_;  // schon beim Sammeln abgeschickt (Flag 0x1000000), kommt beim nächsten Flush zuerst

    std::vector<ScreenVertex> sorted_vertices_;
    std::vector<SortedPoly> sorted_polys_;
    std::array<int32_t, kSortBins> sorted_heads_{};
};

}  // namespace restta::render

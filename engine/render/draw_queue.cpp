// Zeichen-Warteschlange (docs/engine/renderer.md 3.5).
#include "render/draw_queue.h"

#include <algorithm>
#include <cmath>

namespace restta::render {

namespace {

// Höchstzahl Vertices je Batch: 16-Bit-Indizes ab dem ersten Vertex des Batches.
constexpr uint32_t kMaxBatchVertices = 0x10000;

size_t pass_slot(Pass p) {
    return static_cast<size_t>(p);
}

// src an dst anhängen, Bereiche der Batches verschoben.
void append_list(DrawList& dst, const DrawList& src) {
    const uint32_t vbase = static_cast<uint32_t>(dst.vertices.size());
    const uint32_t ibase = static_cast<uint32_t>(dst.indices.size());
    dst.vertices.insert(dst.vertices.end(), src.vertices.begin(), src.vertices.end());
    dst.indices.insert(dst.indices.end(), src.indices.begin(), src.indices.end());
    for (DrawBatch b : src.batches) {
        b.first_vertex += vbase;
        b.first_index += ibase;
        dst.batches.push_back(b);
    }
}

}  // namespace

float sort_value(std::span<const float> view_z, SortParams p) {
    if (view_z.empty()) return 0.0f;
    // Summe von -z, durch die Eckenzahl, minus near, mal k (render_fvf_polygon_alpha_1000b970,
    // render_tri_sorted_1000c0d0); alles float wie die Renderphase des Originals.
    float sum = 0.0f;
    for (const float z : view_z) sum += -z;
    const float mean = sum / static_cast<float>(view_z.size());
    return (mean - p.near_z) * p.scale;
}

int sort_bin(float s) {
    // bucket_insert_sorted_1000d040: Anzahl der Fächer per fild, mal s, als float gespeichert, dann fistp.
    // ORIGINAL: fistp rundet im Vorgabemodus zur nächsten geraden Zahl (0.5 -> 0, 1.5 -> 2, 2.5 -> 2), Test
    // "render: Fach rundet zur geraden Zahl".
    const float product = s * static_cast<float>(kSortBins);
    // ABWEICHUNG: NaN, negative Werte (Polygon vor der nahen Ebene) und Werte außerhalb von int32 ergeben im
    // Original einen negativen Index (fistp liefert 0x80000000) und schreiben vor das Fächerfeld; hier Fach 0
    // bzw. das letzte Fach.
    if (std::isnan(product)) return 0;
    if (product >= 2147483648.0f) return kSortBins - 1;
    if (product <= -2147483648.0f) return 0;
    const long rounded = std::lrint(product);
    if (rounded < 0) return 0;
    if (rounded >= kSortBins) return kSortBins - 1;  // höchstens 0x3ff wie im Original
    return static_cast<int>(rounded);
}

FanRun join_fans(const DrawList& list, size_t first, std::vector<uint16_t>& indices) {
    indices.clear();
    const DrawBatch& head = list.batches[first];
    FanRun run{first, 0};
    for (; run.end < list.batches.size(); ++run.end) {
        const DrawBatch& b = list.batches[run.end];
        if (b.primitive != Primitive::Fan || b.texture != head.texture || b.blend != head.blend ||
            b.multiply != head.multiply || b.cull != head.cull ||
            b.first_vertex != head.first_vertex + run.vertex_count ||
            run.vertex_count + b.vertex_count > kMaxBatchVertices)
            break;
        for (uint32_t i = 1; i + 1 < b.vertex_count; ++i) {
            indices.push_back(static_cast<uint16_t>(run.vertex_count));
            indices.push_back(static_cast<uint16_t>(run.vertex_count + i));
            indices.push_back(static_cast<uint16_t>(run.vertex_count + i + 1));
        }
        run.vertex_count += b.vertex_count;
    }
    return run;
}

DrawQueue::DrawQueue() {
    sorted_heads_.fill(-1);
}

void DrawQueue::enable_pass(Pass p, bool on) {
    passes_[pass_slot(p)].enabled = on;
}

bool DrawQueue::pass_enabled(Pass p) const {
    return passes_[pass_slot(p)].enabled;
}

DrawBatch DrawQueue::batch_header(Pass p, TextureId t) const {
    const PassDesc& d = pass_desc(p);
    DrawBatch b;
    b.pass = p;
    b.blend = d.blend;
    // feature_set_render_state_100093a0: Mischart 0 nimmt DESTCOLOR statt ONE, solange Durchgang 5 an ist.
    b.multiply = d.blend == BlendMode::Opaque0 && passes_[pass_slot(Pass::Layer5)].enabled;
    b.cull = d.cull;
    b.texture = t;
    return b;
}

void DrawQueue::emit_node(Pass p, const Node& node, DrawList& out) {
    const PassQueue& q = passes_[pass_slot(p)];
    for (const uint32_t bi : node.batches) {
        const Batch& b = q.pool[bi];
        if (b.vertices.empty() || b.indices.empty()) continue;
        DrawBatch h = batch_header(p, node.texture);
        h.primitive = Primitive::Triangles;
        h.first_vertex = static_cast<uint32_t>(out.vertices.size());
        h.vertex_count = static_cast<uint32_t>(b.vertices.size());
        h.first_index = static_cast<uint32_t>(out.indices.size());
        h.index_count = static_cast<uint32_t>(b.indices.size());
        out.vertices.insert(out.vertices.end(), b.vertices.begin(), b.vertices.end());
        out.indices.insert(out.indices.end(), b.indices.begin(), b.indices.end());
        out.batches.push_back(h);
    }
}

uint32_t DrawQueue::node_for(PassQueue& q, TextureId t) {
    // Fach der Textur; neu angelegt kommt es ans Ende der Liste der ersten Nutzung (node_acquire_vertex_batch_10009950:
    // ohne alten Batch in die Liste Typ+0x34).
    // ABWEICHUNG: beliebige Textur-IDs; das Original adressiert das Fach mit der ID ohne Prüfung in einem Feld von
    // 0x400 Fächern (renderer.md 3.9, Grenzfall).
    if (auto it = q.lookup.find(t); it != q.lookup.end()) return it->second;
    const uint32_t ni_node = q.node_count++;
    if (q.nodes.size() < q.node_count) q.nodes.emplace_back();
    q.nodes[ni_node].texture = t;
    q.nodes[ni_node].batches.clear();
    q.lookup.emplace(t, ni_node);
    return ni_node;
}

uint32_t DrawQueue::take_batch(PassQueue& q) {
    if (!q.free.empty()) {
        const uint32_t bi = q.free.back();
        q.free.pop_back();
        return bi;
    }
    const uint32_t bi = q.pool_used++;
    if (q.pool.size() < q.pool_used) q.pool.emplace_back();
    return bi;
}

void DrawQueue::release_node(Pass p, Node& node) {
    PassQueue& q = passes_[pass_slot(p)];
    if (q.enabled) emit_node(p, node, early_);
    for (const uint32_t bi : node.batches) {
        q.pool[bi].vertices.clear();
        q.pool[bi].indices.clear();
        q.free.push_back(bi);
    }
    node.batches.clear();
}

DrawQueue::Batch& DrawQueue::batch_for(Pass p, TextureId t, BatchLimits need, BatchLimits limits) {
    PassQueue& q = passes_[pass_slot(p)];
    Node& node = q.nodes[node_for(q, t)];
    const uint32_t nv = need.vertices, ni = need.indices;

    if (!node.batches.empty()) {
        Batch& cur = q.pool[node.batches.back()];
        // batch_with_room: Platz für nv Vertices und ni Indizes im aktuellen Batch. Ein Fächer meldet nur n Indizes
        // an (siehe submit); mischt ein Fach Fächer und Dreieckslisten, kann der Batch über seine Indexgrenze
        // wachsen (im Original Pufferüberlauf), darum der Rest nie unter 0.
        const size_t vrem =
            cur.vertices.size() < cur.capacity.vertices ? cur.capacity.vertices - cur.vertices.size() : 0;
        const size_t irem = cur.indices.size() < cur.capacity.indices ? cur.capacity.indices - cur.indices.size() : 0;
        if (nv <= vrem && ni <= irem) return cur;
        // Batchwechsel. ORIGINAL: Durchgänge mit Flag 0x1000000 (Index 0 und 5) zeichnen dabei die vollen Batches
        // des Fachs sofort (feature_node_release_10009360 -> node_draw_batches_10009b00(node, 0)), ausgeschaltet
        // werden sie verworfen (vertex_batch_detach_10009a60). Das Fach behält seinen Platz in der Liste.
        // Test "render: Flag 0x1000000 zeichnet volle Batches sofort".
        if (pass_desc(p).release_draws) release_node(p, node);
    }

    // Neuer Batch. ABWEICHUNG: feste Größe aus limits; das Original nimmt zuerst einen freien Batch aus der Liste
    // +0x120 des Geräts, egal mit welcher Größe er angelegt wurde. Ein Polygon größer als die Grenze bekommt hier
    // einen eigenen, passend großen Batch (im Original Pufferüberlauf).
    const uint32_t bi = take_batch(q);
    Batch& b = q.pool[bi];
    b.vertices.clear();
    b.indices.clear();
    b.capacity.vertices = std::min(std::max(limits.vertices, nv), kMaxBatchVertices);
    b.capacity.indices = std::max(limits.indices, ni);
    node.batches.push_back(bi);
    return b;
}

bool DrawQueue::submit(Pass p, TextureId t, std::span<const ScreenVertex> polygon) {
    if (pass_desc(p).sorted) return false;
    // ABWEICHUNG: weniger als 3 Ecken verworfen; das Original legt bei 2 Ecken Vertices ohne Indizes ab und läuft
    // bei 0 Ecken in eine fast endlose Schleife (fan_indices).
    if (polygon.size() < 3 || polygon.size() > kMaxBatchVertices) return false;
    const uint32_t n = static_cast<uint32_t>(polygon.size());
    // ORIGINAL: batch_with_room prüft die Eckenzahl n gegen den freien Platz für Vertices und für Indizes (nicht
    // 3 * (n - 2)); bei Grenzen im Verhältnis 1:3 bindet so immer die Vertexgrenze.
    Batch& b = batch_for(p, t, BatchLimits{n, n}, kPolygonBatchLimits);
    const uint16_t base = static_cast<uint16_t>(b.vertices.size());
    b.vertices.insert(b.vertices.end(), polygon.begin(), polygon.end());
    // fan_indices: für i = 1 .. n - 2 die Dreiecke (base, base + i, base + i + 1).
    for (uint32_t i = 1; i + 1 < n; ++i) {
        b.indices.push_back(base);
        b.indices.push_back(static_cast<uint16_t>(base + i));
        b.indices.push_back(static_cast<uint16_t>(base + i + 1));
    }
    return true;
}

bool DrawQueue::submit_triangles(Pass p, TextureId t, TriangleList triangles, BatchLimits limits) {
    const std::span<const ScreenVertex> vertices = triangles.vertices;
    const std::span<const uint16_t> indices = triangles.indices;
    if (pass_desc(p).sorted) return false;
    if (vertices.empty() || vertices.size() > kMaxBatchVertices) return false;
    if (indices.empty() || indices.size() % 3 != 0) return false;
    for (const uint16_t i : indices) {
        if (i >= vertices.size()) return false;
    }
    // ABWEICHUNG: geprüft wird der wirkliche Bedarf; das Terrain des Originals reserviert je Feld fest 0x22
    // Vertices und 0x60 Indizes (terrain_fill_patch_dual_1000dc80).
    Batch& b = batch_for(
        p, t, BatchLimits{static_cast<uint32_t>(vertices.size()), static_cast<uint32_t>(indices.size())}, limits);
    const uint32_t base = static_cast<uint32_t>(b.vertices.size());
    b.vertices.insert(b.vertices.end(), vertices.begin(), vertices.end());
    for (const uint16_t i : indices) b.indices.push_back(static_cast<uint16_t>(base + i));
    return true;
}

bool DrawQueue::submit_sorted(TextureId t, std::span<const ScreenVertex> polygon, std::span<const float> view_z,
                              SortParams params) {
    if (polygon.size() < 3 || polygon.size() != view_z.size() || polygon.size() > kMaxBatchVertices) return false;
    const float s = sort_value(view_z, params);
    const int bin = sort_bin(s);

    SortedPoly rec{t, s, static_cast<uint32_t>(sorted_vertices_.size()), static_cast<uint32_t>(polygon.size()), -1};
    sorted_vertices_.insert(sorted_vertices_.end(), polygon.begin(), polygon.end());
    const int32_t id = static_cast<int32_t>(sorted_polys_.size());

    // bucket_insert_sorted_1000d040: vor den ersten Eintrag des Fachs mit kleinerem s, sonst ans Ende. Gleiche
    // Werte bleiben so in Reihenfolge des Abschickens.
    // ABWEICHUNG: Vergleich als float; das Original vergleicht die Bitmuster als uint32, was nur für s >= 0 gleich
    // ist (negative s landen dort ohnehin außerhalb der Fächer, siehe sort_bin).
    int32_t prev = -1;
    int32_t cur = sorted_heads_[static_cast<size_t>(bin)];
    while (cur >= 0 && !(s > sorted_polys_[static_cast<size_t>(cur)].s)) {
        prev = cur;
        cur = sorted_polys_[static_cast<size_t>(cur)].next;
    }
    rec.next = cur;
    sorted_polys_.push_back(rec);
    if (prev < 0) {
        sorted_heads_[static_cast<size_t>(bin)] = id;
    } else {
        sorted_polys_[static_cast<size_t>(prev)].next = id;
    }
    return true;
}

void DrawQueue::flush_unsorted(Pass p, DrawList& out) {
    PassQueue& q = passes_[pass_slot(p)];
    // feature_flush_10009dc0: eingeschaltet je Fach in Reihenfolge der ersten Nutzung alle Batches zeichnen
    // (node_draw_batches_10009b00), sonst nur lösen (vertex_batch_detach_10009a60).
    if (q.enabled) {
        for (uint32_t i = 0; i < q.node_count; ++i) emit_node(p, q.nodes[i], out);
    }
    for (uint32_t i = 0; i < q.pool_used; ++i) {
        q.pool[i].vertices.clear();
        q.pool[i].indices.clear();
    }
    for (uint32_t i = 0; i < q.node_count; ++i) q.nodes[i].batches.clear();
    q.node_count = 0;
    q.pool_used = 0;
    q.free.clear();
    q.lookup.clear();
}

void DrawQueue::flush_sorted(DrawList& out) {
    const Pass p = Pass::AlphaSorted;
    // feature_flush_sorted_10009e30: Fächer von 0x3ff abwärts, je Eintrag ein Fächer (bucket_draw_fans_10009c80,
    // DrawPrimitive TRIANGLEFAN); ausgeschaltet nur leeren. Die Textur setzt der GL-Teil nur bei Wechsel.
    if (passes_[pass_slot(p)].enabled) {
        for (int bin = kSortBins - 1; bin >= 0; --bin) {
            for (int32_t i = sorted_heads_[static_cast<size_t>(bin)]; i >= 0;
                 i = sorted_polys_[static_cast<size_t>(i)].next) {
                const SortedPoly& rec = sorted_polys_[static_cast<size_t>(i)];
                DrawBatch h = batch_header(p, rec.texture);
                h.primitive = Primitive::Fan;
                h.first_vertex = static_cast<uint32_t>(out.vertices.size());
                h.vertex_count = rec.count;
                out.vertices.insert(out.vertices.end(), sorted_vertices_.begin() + rec.first,
                                    sorted_vertices_.begin() + rec.first + rec.count);
                out.batches.push_back(h);
            }
        }
    }
    sorted_heads_.fill(-1);
    sorted_polys_.clear();
    sorted_vertices_.clear();
}

void DrawQueue::flush(FlushKind kind, DrawList& out) {
    // Was Durchgänge mit Flag 0x1000000 schon beim Sammeln gezeichnet haben, liegt vor allem anderen.
    if (!early_.batches.empty() || !early_.vertices.empty()) {
        append_list(out, early_);
        early_.clear();
    }
    // Listen nach Schlüssel wie dev+0x118 (features_flush_opaque_10009eb0, features_flush_no_hud_10009f00,
    // feature_flush_hud_10009f50, features_flush_sorted_10009f70).
    auto unsorted = [&](bool with_hud) {
        for (const Pass p : submit_order()) {
            if (pass_desc(p).sorted) continue;
            if (!with_hud && p == Pass::Hud) continue;
            flush_unsorted(p, out);
        }
    };
    switch (kind) {
        case FlushKind::All:
            unsorted(true);
            break;
        case FlushKind::NoHud:
            unsorted(false);
            break;
        case FlushKind::Alpha:
            flush_sorted(out);
            break;
        case FlushKind::Hud:
            flush_unsorted(Pass::Hud, out);
            break;
        case FlushKind::EndScene:
            // SPPD_EndScene 0x10003670: unsortierte (mit HUD), sortierter, HUD noch einmal (ist dann leer).
            unsorted(true);
            flush_sorted(out);
            flush_unsorted(Pass::Hud, out);
            break;
    }
}

void DrawQueue::clear() {
    // Wie ein Flush mit allen Durchgängen ausgeschaltet: nichts ausgeben, alles leeren.
    DrawList sink;
    std::array<bool, kPassCount> on{};
    for (size_t i = 0; i < passes_.size(); ++i) {
        on[i] = passes_[i].enabled;
        passes_[i].enabled = false;
    }
    for (const Pass p : submit_order()) {
        if (pass_desc(p).sorted) {
            flush_sorted(sink);
        } else {
            flush_unsorted(p, sink);
        }
    }
    for (size_t i = 0; i < passes_.size(); ++i) passes_[i].enabled = on[i];
    early_.clear();
}

uint32_t DrawQueue::pending_vertices(Pass p) const {
    if (pass_desc(p).sorted) return static_cast<uint32_t>(sorted_vertices_.size());
    const PassQueue& q = passes_[pass_slot(p)];
    uint32_t n = 0;
    for (uint32_t i = 0; i < q.node_count; ++i) {
        for (const uint32_t bi : q.nodes[i].batches) n += static_cast<uint32_t>(q.pool[bi].vertices.size());
    }
    return n;
}

}  // namespace restta::render

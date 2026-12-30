#include "assets/pdo.h"

#include "assets/anim_keys.h"
#include "core/binary.h"
#include "data/blob.h"

#include <cstdio>
#include <string>

namespace restta::assets {

namespace {

std::string hex(uint64_t v) {
    char buf[24];
    std::snprintf(buf, sizeof buf, "0x%llx", static_cast<unsigned long long>(v));
    return buf;
}

// Passen count Sätze zu je bytes noch in den Leser? In 64 Bit gerechnet, damit große Anzahlen unter Win32 nicht
// überlaufen und keine riesigen Vektoren angelegt werden.
bool fits(const BinaryReader& r, uint64_t count, uint64_t bytes) {
    return count * bytes <= r.remaining();
}

// Gespeicherter Offset muss auf die Stelle zeigen, an der der Ablauf von 0x5340e0 steht.
bool offset_ok(const BinaryReader& r, uint32_t stored) {
    return stored == r.pos();
}

PdoVertex read_vertex(BinaryReader& r) {
    PdoVertex v;
    v.pos = {r.f32(), r.f32(), r.f32()};
    v.normal = {r.f32(), r.f32(), r.f32()};
    v.unknown_18 = r.u32();
    v.u = r.f32();
    v.v = r.f32();
    return v;
}

PdoTriangle read_triangle(BinaryReader& r) {
    PdoTriangle t;
    t.material = r.u32();
    t.normal = {r.f32(), r.f32(), r.f32()};
    t.flags = r.u32();
    t.v = {r.u32(), r.u32(), r.u32()};
    t.unknown_20 = r.u32();
    return t;
}

// Knotensatz (0x7c) ohne Geometrie; parent_raw bekommt den Index aus +0x24.
PdoNode read_node(BinaryReader& r, uint32_t& parent_raw) {
    PdoNode n;
    const auto rec = r.bytes(kPdoNodeBytes);
    if (rec.size() != kPdoNodeBytes) return n;
    for (size_t i = 0; i < n.raw.size(); ++i) n.raw[i] = load_le32(rec.data() + i * 4);
    BinaryReader f(rec);
    n.child_count = f.u32();
    n.bone = f.u32();
    n.unknown_08 = f.u32();
    n.name = f.fixed_string(kPdoNodeNameBytes);
    f.u32();  // +0x20 erstes Kind, wird nur zur Laufzeit gesetzt
    parent_raw = f.u32();
    n.kind = f.u32();
    n.flags = f.u32();
    n.unknown_30 = f.u32();
    return n;
}

// Spurtabelle und Schlüssel der Animation i (n Knoten).
Status read_tracks(BinaryReader& r, PdoAnimation& a, uint32_t i, uint32_t n) {
    std::vector<uint32_t> counts(n), offsets(n);
    for (uint32_t j = 0; j < n; ++j) {
        counts[j] = r.u32();
        offsets[j] = r.u32();  // bei anzahl 0 bedeutungslos, 0x5340e0 setzt dann 0
    }
    a.tracks.resize(n);
    for (uint32_t j = 0; j < n; ++j) {
        if (!counts[j]) continue;
        if (!offset_ok(r, offsets[j]))
            return Error{"pdo: Schlüssel von Animation " + std::to_string(i) + ", Spur " + std::to_string(j) + " bei " +
                         hex(offsets[j]) + " statt " + hex(r.pos())};
        if (!fits(r, counts[j], 4)) return Error{"pdo: Schlüssel von Animation " + std::to_string(i) + " passen nicht"};
        auto& keys = a.tracks[j].keys;
        keys.resize(counts[j]);
        for (uint32_t& k : keys) k = r.u32();
    }
    return Ok{};
}

// Animationen (0x24), danach je Animation die Spurtabelle und die Schlüssel.
Status read_animations(BinaryReader& r, PdoModel& m, uint32_t anim_count) {
    const uint32_t n = m.node_count;
    if (!fits(r, anim_count, kPdoAnimationBytes))
        return Error{"pdo: " + std::to_string(anim_count) + " Animationen passen nicht"};
    m.animations.resize(anim_count);
    std::vector<uint32_t> track_offsets(anim_count);
    for (uint32_t i = 0; i < anim_count; ++i) {
        PdoAnimation& a = m.animations[i];
        a.name = r.fixed_string(kPdoAnimationNameBytes);
        a.unknown_18 = r.u32();
        a.length_ticks = r.u32();
        track_offsets[i] = r.u32();
    }
    for (uint32_t i = 0; i < anim_count; ++i) {
        if (!offset_ok(r, track_offsets[i]))
            return Error{"pdo: Spurtabelle von Animation " + std::to_string(i) + " bei " + hex(track_offsets[i]) +
                         " statt " + hex(r.pos())};
        if (!fits(r, n, kPdoTrackEntryBytes))
            return Error{"pdo: Spurtabelle von Animation " + std::to_string(i) + " passt nicht"};
        if (Status st = read_tracks(r, m.animations[i], i, n); !st) return st;
    }
    return Ok{};
}

// Eckpunkte und Dreiecke eines Knotens; at: Stelle für Meldungen.
Status read_geometry(BinaryReader& r, PdoNode& node, const std::string& at) {
    const uint32_t nv = node.raw[0x34 / 4], nt = node.raw[0x38 / 4];
    if (nv) {
        if (!offset_ok(r, node.raw[0x64 / 4]))
            return Error{"pdo: Eckpunkte von " + at + " bei " + hex(node.raw[0x64 / 4]) + " statt " + hex(r.pos())};
        if (!fits(r, nv, kPdoVertexBytes)) return Error{"pdo: Eckpunkte von " + at + " passen nicht"};
        node.vertices.resize(nv);
        for (PdoVertex& v : node.vertices) v = read_vertex(r);
    }
    if (!nt) return Ok{};
    if (!offset_ok(r, node.raw[0x68 / 4]))
        return Error{"pdo: Dreiecke von " + at + " bei " + hex(node.raw[0x68 / 4]) + " statt " + hex(r.pos())};
    if (!fits(r, nt, kPdoTriangleBytes)) return Error{"pdo: Dreiecke von " + at + " passen nicht"};
    node.triangles.resize(nt);
    for (PdoTriangle& t : node.triangles) {
        t = read_triangle(r);
        // ABWEICHUNG: Das Original liest die Eckpunkte ungeprüft (0x1000bec0: idx * 0x24 ab [node+0x64]).
        for (const uint32_t vi : t.v)
            if (vi >= nv) return Error{"pdo: Eckpunktindex " + std::to_string(vi) + " außerhalb, " + at};
    }
    return Ok{};
}

// Erstes Kind wie 0x5340e0: kleinster Index, dessen Elternknoten dieser ist; nur bei child_count > 0.
void link_first_children(PdoLevel& l, uint32_t n) {
    for (uint32_t j = 0; j < n; ++j) {
        if (!l.nodes[j].child_count) continue;
        for (uint32_t i = 0; i < n; ++i) {
            if (l.nodes[i].parent == static_cast<int>(j)) {
                l.nodes[j].first_child = static_cast<int>(i);
                break;
            }
        }
    }
}

// Knotensätze des Abschnitts k und je Knoten Eckpunkte und Dreiecke (n Knoten).
Status read_level_nodes(BinaryReader& r, PdoLevel& l, uint32_t k, uint32_t n) {
    const std::string where = "Abschnitt " + std::to_string(k);
    l.nodes.resize(n);
    std::vector<uint32_t> parents(n);
    for (uint32_t j = 0; j < n; ++j) l.nodes[j] = read_node(r, parents[j]);
    for (uint32_t j = 0; j < n; ++j) {
        PdoNode& node = l.nodes[j];
        const std::string at = where + ", Knoten " + std::to_string(j);
        // ABWEICHUNG: Das Original setzt den Elternzeiger ungeprüft (blk + index * 0x7c); außerhalb ist hier ein
        // Fehler.
        if (parents[j] >= n) return Error{"pdo: Elternindex " + std::to_string(parents[j]) + " außerhalb, " + at};
        node.parent = parents[j] == j ? -1 : static_cast<int>(parents[j]);
        if (Status st = read_geometry(r, node, at); !st) return st;
    }
    link_first_children(l, n);
    return Ok{};
}

// Abschnitte (0x10), danach je Abschnitt die Knotensätze und je Knoten Eckpunkte und Dreiecke.
Status read_levels(BinaryReader& r, PdoModel& m, uint32_t level_count) {
    const uint32_t n = m.node_count;
    if (!fits(r, level_count, kPdoLevelBytes))
        return Error{"pdo: " + std::to_string(level_count) + " Abschnitte passen nicht"};
    m.levels.resize(level_count);
    std::vector<uint32_t> node_offsets(level_count);
    for (uint32_t k = 0; k < level_count; ++k) {
        PdoLevel& l = m.levels[k];
        l.node_count = r.u32();
        l.unknown_04 = r.u32();
        l.unknown_08 = r.u32();
        node_offsets[k] = r.u32();
    }
    for (uint32_t k = 0; k < level_count; ++k) {
        const std::string where = "Abschnitt " + std::to_string(k);
        if (!offset_ok(r, node_offsets[k]))
            return Error{"pdo: Knoten von " + where + " bei " + hex(node_offsets[k]) + " statt " + hex(r.pos())};
        if (!fits(r, n, kPdoNodeBytes)) return Error{"pdo: Knoten von " + where + " passen nicht"};
        if (Status st = read_level_nodes(r, m.levels[k], k, n); !st) return st;
    }
    return Ok{};
}

}  // namespace

Result<PdoModel> parse_pdo(std::span<const uint8_t> file) {
    auto payload = data::sized_payload(file);
    if (!payload) return Error{"pdo: " + payload.error()};
    // Der Block beginnt im Original mit dem Längenwort (mem[0] = size in 0x5344a0), Offsets zählen ab Dateianfang.
    const size_t word = payload->size() + data::kSizeWordBytes;
    BinaryReader r(file.first(word));

    PdoModel m;
    if (!r.has(kPdoHeaderBytes)) return Error{"pdo: Kopf unvollständig"};
    r.u32();  // Längenwort
    m.name = r.fixed_string(kPdoNameBytes);
    const uint32_t anim_count = r.u32();
    const uint32_t level_count = r.u32();
    m.node_count = r.u32();
    m.unknown_24 = r.u32();
    m.flags_28 = r.u32();
    m.unknown_2c = r.u32();
    m.unknown_30 = r.u32();
    m.radius = r.f32();
    m.extent = {r.f32(), r.f32(), r.f32()};

    // The original reads it, but every user takes the first level for granted.
    if (level_count == 0) return Error{"pdo: model without a level"};
    if (const Status st = read_animations(r, m, anim_count); !st) return Error{st.error()};
    if (const Status st = read_levels(r, m, level_count); !st) return Error{st.error()};

    if (!r.ok()) return Error{"pdo: Lesefehler"};
    // ABWEICHUNG: Das Original übergeht Bytes zwischen dem Ende des Modells und dem Längenwort; hier ist das ein
    // Fehler, weil es auf einen falschen Aufbau hindeutet (Daten: 322/322 Dateien enden genau dort).
    if (r.pos() != word) return Error{"pdo: Modell endet bei " + hex(r.pos()) + ", Längenwort sagt " + hex(word)};
    return m;
}

void apply_scale(PdoModel& m, float s) {
    m.radius = s * m.radius;
    m.extent = s * m.extent;
    m.scale = s * m.scale;
    for (PdoLevel& l : m.levels)
        for (PdoNode& node : l.nodes)
            for (PdoVertex& v : node.vertices) v.pos = s * v.pos;
}

Status check_references(const PdoModel& m, size_t pos_keys, size_t rot_keys, size_t materials) {
    for (const PdoAnimation& a : m.animations) {
        for (const PdoTrack& t : a.tracks) {
            for (const uint32_t k : t.keys) {
                if (pos_index(k) >= pos_keys)
                    return Error{"Positionsschlüssel " + std::to_string(pos_index(k)) + " außerhalb, Animation " +
                                 a.name};
                if (rot_index(k) >= rot_keys)
                    return Error{"Drehschlüssel " + std::to_string(rot_index(k)) + " außerhalb, Animation " + a.name};
            }
        }
    }
    for (const PdoLevel& l : m.levels)
        for (const PdoNode& node : l.nodes)
            for (const PdoTriangle& t : node.triangles)
                if (t.material >= materials)
                    return Error{"Materialindex " + std::to_string(t.material) + " außerhalb, Knoten " + node.name};
    return Ok{};
}

}  // namespace restta::assets

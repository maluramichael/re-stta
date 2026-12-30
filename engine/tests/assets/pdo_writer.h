// Kleiner Schreiber für selbst gebaute Modelle (.pdo) der Tests: Werte anhängen, Offsets nachträglich eintragen.
#pragma once

#include "../test.h"

#include "assets/anim_keys.h"
#include "assets/pdo.h"
#include "core/binary.h"

#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <vector>

namespace test::pdo {

struct Writer {
    std::vector<uint8_t> b;

    size_t here() const { return b.size(); }
    void u32(uint32_t v) {
        b.resize(b.size() + 4);
        restta::store_le32(b.data() + b.size() - 4, v);
    }
    void f32(float v) { u32(std::bit_cast<uint32_t>(v)); }
    void f32s(std::initializer_list<float> values) {
        for (const float v : values) f32(v);
    }
    // Name in einem Feld von n Byte, mit Nullbytes aufgefüllt.
    void name(const char* s, size_t n) {
        const size_t at = b.size();
        b.resize(at + n, 0);
        std::memcpy(b.data() + at, s, std::strlen(s));
    }
    void set(size_t at, uint32_t v) { restta::store_le32(b.data() + at, v); }
};

using restta::assets::kPdoAnimationNameBytes;
using restta::assets::kPdoHeaderBytes;
using restta::assets::kPdoNameBytes;
using restta::assets::kPdoNodeBytes;
using restta::assets::kPdoNodeNameBytes;
using restta::assets::kTriDoubleSided;
using restta::assets::pack_key;

// Feldlagen im selbst gebauten Minimalmodell, damit die Fehlertests gezielt Werte verbiegen können.
struct Layout {
    size_t anim_track_offset = 0;  // Animation 0, Feld +0x20
    size_t track0_offset = 0;      // Spurtabelle, Paar 0, Offset
    size_t level_node_offset = 0;  // Abschnitt 0, Feld +0x0c
    size_t node1 = 0;              // Knotensatz 1
    size_t triangle = 0;           // Dreieck von Knoten 1
};

inline void write_header(Writer& w) {
    w.u32(0);  // Längenwort, am Ende gesetzt
    w.name("probe", kPdoNameBytes);
    w.u32(1);  // Animationen
    w.u32(1);  // Abschnitte
    w.u32(2);  // Knoten
    w.f32(1.0f);
    w.u32(1);
    w.u32(0);
    w.u32(0);
    w.f32(2.0f);                                        // Radius
    for (const float v : {1.0f, 2.0f, 3.0f}) w.f32(v);  // Ausdehnung
    REQUIRE(w.here() == kPdoHeaderBytes);
}

inline void write_animation(Writer& w, Layout& l) {
    w.name("idle", kPdoAnimationNameBytes);
    w.u32(30);
    w.u32(9600);
    l.anim_track_offset = w.here();
    w.u32(0);

    w.set(l.anim_track_offset, static_cast<uint32_t>(w.here()));
    w.u32(2);  // Spur Knoten 0: zwei Schlüssel
    l.track0_offset = w.here();
    w.u32(0);
    w.u32(0);  // Spur Knoten 1: keine Schlüssel
    w.u32(0);
    w.set(l.track0_offset, static_cast<uint32_t>(w.here()));
    w.u32(pack_key(3, 7));
    w.u32(pack_key(4, 8));
}

inline void write_level(Writer& w, Layout& l) {
    w.u32(2);  // Abschnitt: Knotenzahl
    w.u32(5);
    w.u32(0);
    l.level_node_offset = w.here();
    w.u32(0);
    w.set(l.level_node_offset, static_cast<uint32_t>(w.here()));
}

inline void write_nodes(Writer& w, Layout& l) {
    const size_t nodes = w.here();
    for (int j = 0; j < 2; ++j) {
        w.u32(j == 0 ? 1 : 0);            // Kinder
        w.u32(static_cast<uint32_t>(j));  // Knochen
        w.u32(0);
        w.name(j == 0 ? "Scene Root" : "Box01", kPdoNodeNameBytes);
        w.u32(0);               // erstes Kind (Laufzeit)
        w.u32(0);               // Eltern: beide 0, Knoten 0 zeigt auf sich selbst
        w.u32(j == 0 ? 0 : 2);  // Art
        w.u32(0);
        w.u32(j == 0 ? 0xffffffffu : 0);
        w.u32(j == 0 ? 0 : 3);                                                 // Eckpunkte
        w.u32(j == 0 ? 0 : 1);                                                 // Dreiecke
        for (int k = 0; k < 10; ++k) w.u32(0x100 + static_cast<uint32_t>(k));  // +0x3c..+0x60 offen
        w.u32(0);                                                              // +0x64 Offset Eckpunkte
        w.u32(0);                                                              // +0x68 Offset Dreiecke
        for (const float v : {0.5f, 0.5f, 0.0f, 4.0f}) w.f32(v);
    }
    l.node1 = nodes + kPdoNodeBytes;
    REQUIRE(w.here() == nodes + 2 * kPdoNodeBytes);
}

inline void write_geometry(Writer& w, Layout& l) {
    w.set(l.node1 + 0x64, static_cast<uint32_t>(w.here()));
    const float verts[3][2] = {{0, 0}, {1, 0}, {0, 1}};
    for (const auto& v : verts) {
        for (const float p : {v[0], v[1], 0.5f}) w.f32(p);
        for (const float p : {0.0f, 0.0f, 1.0f}) w.f32(p);
        w.u32(0x00ffffff);
        w.f32(v[0]);
        w.f32(v[1]);
    }
    w.set(l.node1 + 0x68, static_cast<uint32_t>(w.here()));
    l.triangle = w.here();
    w.u32(17);  // Material
    for (const float p : {0.0f, 0.0f, 1.0f}) w.f32(p);
    w.u32(kTriDoubleSided);
    w.u32(0);
    w.u32(1);
    w.u32(2);
    w.u32(0);
}

// Aufbau wie box.pdo (eigene Werte): eine Animation, zwei Knoten (Wurzel und ein Kind mit Geometrie), ein Abschnitt.
inline std::vector<uint8_t> minimal_model(Layout* layout = nullptr) {
    Layout l;
    Writer w;
    write_header(w);
    write_animation(w, l);
    write_level(w, l);
    write_nodes(w, l);
    write_geometry(w, l);
    w.set(0, static_cast<uint32_t>(w.here()));
    if (layout) *layout = l;
    return w.b;
}

}  // namespace test::pdo

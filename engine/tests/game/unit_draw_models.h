// Erfundene PDO-Modelle für die Tests zu UnitDrawer: ein Abschnitt, Knoten mit höchstens einem Dreieck, Animationen
// mit einer Drehung um z als Spur.
#pragma once

#include "../render/pdo_writer.h"
#include "assets/anim_keys.h"
#include "assets/pdo.h"
#include "core/math.h"

#include <cstdint>
#include <string>
#include <vector>

namespace restta::game::units::draw_test {

using test_pdo::PdoWriter;

struct NodeSpec {
    const char* name;
    int parent;             // Index, -1 = Wurzel
    uint32_t kind = 0;      // 2 = Anhängepunkt
    vec3 rest;              // Ruhelage (Verschiebung)
    bool triangle = false;  // ein Dreieck (0,0,0), (1,0,0), (0,1,0), beidseitig
    bool keyed = false;     // Spur: Drehung um z von 0 auf 90 Grad über die Länge
};

constexpr uint32_t kAnimLength = 4800;

// Kopf der PDO-Datei: Name, Zahl der Animationen und Knoten, Hüllkugel Mitte (0, 0, 0.5), Radius 1.5.
inline void write_pdo_header(PdoWriter& w, const char* model_name, size_t animations, size_t nodes) {
    w.u32(0);
    w.name(model_name, assets::kPdoNameBytes);
    w.u32(static_cast<uint32_t>(animations));
    w.u32(1);
    w.u32(static_cast<uint32_t>(nodes));
    w.f32(1.0f);
    w.u32(1);
    w.u32(0);
    w.u32(0);
    w.f32(1.5f);
    w.f32(0.0f);
    w.f32(0.0f);
    w.f32(0.5f);
}

// Je Name in anims eine Animation der Länge kAnimLength mit ihren Spuren (keyed_anims: siehe build_pdo).
inline void write_pdo_animations(PdoWriter& w, const std::vector<std::string>& anims,
                                 const std::vector<NodeSpec>& specs, const std::vector<bool>& keyed_anims) {
    const uint32_t n = static_cast<uint32_t>(specs.size());
    const std::vector<uint32_t> keys = {assets::pack_key(0, 0), assets::pack_key(0, 1)};
    std::vector<size_t> track_at;
    for (const std::string& a : anims) {
        w.name(a, assets::kPdoAnimationNameBytes);
        w.u32(30);
        w.u32(kAnimLength);
        track_at.push_back(w.here());
        w.u32(0);
    }
    for (size_t i = 0; i < anims.size(); ++i) {
        w.set(track_at[i], static_cast<uint32_t>(w.here()));
        const bool anim_keyed = keyed_anims.empty() || keyed_anims[i];
        std::vector<size_t> key_at(n, 0);
        for (uint32_t j = 0; j < n; ++j) {
            w.u32(specs[j].keyed && anim_keyed ? static_cast<uint32_t>(keys.size()) : 0);
            key_at[j] = w.here();
            w.u32(0);
        }
        for (uint32_t j = 0; j < n; ++j) {
            if (!specs[j].keyed || !anim_keyed) continue;
            w.set(key_at[j], static_cast<uint32_t>(w.here()));
            for (const uint32_t k : keys) w.u32(k);
        }
    }
}

// Die Knotensätze des Abschnitts; Rückgabe: Lage jedes Satzes in der Datei.
inline std::vector<size_t> write_pdo_nodes(PdoWriter& w, const std::vector<NodeSpec>& specs) {
    const uint32_t n = static_cast<uint32_t>(specs.size());
    w.u32(n);
    w.u32(1);
    w.u32(0);
    const size_t level_at = w.here();
    w.u32(0);
    w.set(level_at, static_cast<uint32_t>(w.here()));
    std::vector<size_t> rec(n);
    for (uint32_t j = 0; j < n; ++j) {
        const NodeSpec& s = specs[j];
        uint32_t children = 0;
        for (const NodeSpec& c : specs)
            if (c.parent == static_cast<int>(j)) ++children;
        rec[j] = w.here();
        w.u32(children);
        w.u32(j);
        w.u32(j);
        w.name(s.name, assets::kPdoNodeNameBytes);
        w.u32(0);                                                   // +0x20
        w.u32(s.parent < 0 ? j : static_cast<uint32_t>(s.parent));  // +0x24
        w.u32(s.kind);                                              // +0x28
        w.u32(s.triangle ? assets::kNodeFlagNoFade : 0);            // +0x2c
        w.u32(0);                                                   // +0x30
        w.u32(s.triangle ? 3 : 0);                                  // +0x34
        w.u32(s.triangle ? 1 : 0);                                  // +0x38
        w.u32(0);                                                   // +0x3c
        w.u32(0);                                                   // +0x40
        w.f32(s.rest.x);                                            // +0x44
        w.f32(s.rest.y);
        w.f32(s.rest.z);
        w.f32(0.0f);  // +0x50 Drehung
        w.f32(0.0f);
        w.f32(0.0f);
        w.f32(1.0f);
        w.f32(1.0f);                           // +0x60
        w.u32(0);                              // +0x64 Eckpunkte
        w.u32(0);                              // +0x68 Dreiecke
        for (int k = 0; k < 4; ++k) w.u32(0);  // +0x6c..+0x78
    }
    return rec;
}

// Eckpunkte und Dreieck der Knoten mit triangle; rec: Lage der Knotensätze.
inline void write_pdo_triangles(PdoWriter& w, const std::vector<NodeSpec>& specs, const std::vector<size_t>& rec) {
    const uint32_t n = static_cast<uint32_t>(specs.size());
    for (uint32_t j = 0; j < n; ++j) {
        if (!specs[j].triangle) continue;
        w.set(rec[j] + 0x64, static_cast<uint32_t>(w.here()));
        const float verts[3][2] = {{0, 0}, {1, 0}, {0, 1}};
        for (const auto& v : verts) {
            w.f32(v[0]);
            w.f32(v[1]);
            w.f32(0.0f);
            w.f32(0.0f);
            w.f32(0.0f);
            w.f32(1.0f);
            w.u32(0x00ffffff);
            w.f32(v[0]);
            w.f32(v[1]);
        }
        w.set(rec[j] + 0x68, static_cast<uint32_t>(w.here()));
        w.u32(0);
        w.f32(0.0f);
        w.f32(0.0f);
        w.f32(1.0f);
        w.u32(assets::kTriDoubleSided);
        w.u32(0);
        w.u32(1);
        w.u32(2);
        w.u32(0);
    }
}

// PDO mit einem Abschnitt: Knoten nach specs, je Name in anims eine Animation der Länge kAnimLength. Hüllkugel Mitte
// (0, 0, 0.5), Radius 1.5.
// keyed_anims: je Animation, ob ihre Spuren Schlüssel haben (leer: alle).
inline std::vector<uint8_t> build_pdo(const char* model_name, const std::vector<std::string>& anims,
                                      const std::vector<NodeSpec>& specs, const std::vector<bool>& keyed_anims = {}) {
    PdoWriter w;
    write_pdo_header(w, model_name, anims.size(), specs.size());
    write_pdo_animations(w, anims, specs, keyed_anims);
    const std::vector<size_t> rec = write_pdo_nodes(w, specs);
    write_pdo_triangles(w, specs, rec);
    w.set(0, static_cast<uint32_t>(w.here()));
    return w.b;
}

}  // namespace restta::game::units::draw_test

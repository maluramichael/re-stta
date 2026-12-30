// Writer for made-up terrain.ter files (POW blocks TERR, MATF, FOBF, data/pow.h and world/terrain_file.h), for the
// terrain tests and the broken-file tests.
#pragma once

#include "core/binary.h"
#include "data/pow.h"
#include "world/sphere_tree.h"
#include "world/terrain_file.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <deque>
#include <string>
#include <string_view>
#include <vector>

namespace test::terrain {

using namespace restta;
using namespace restta::world;

// Schreiber

struct W {
    std::vector<uint8_t> b;
    W& u32(uint32_t v) {
        for (int i = 0; i < 4; ++i) b.push_back(static_cast<uint8_t>(v >> (8 * i)));
        return *this;
    }
    W& i32(int32_t v) { return u32(static_cast<uint32_t>(v)); }
    W& f32(float v) { return u32(std::bit_cast<uint32_t>(v)); }
    W& chars(std::string_view s, size_t n) {
        for (size_t i = 0; i < n; ++i) b.push_back(i < s.size() ? static_cast<uint8_t>(s[i]) : 0);
        return *this;
    }
    W& zeros(size_t n) {
        b.insert(b.end(), n, 0);
        return *this;
    }
};

struct SynEntry {
    std::string tag;
    std::vector<uint8_t> data;
};
struct SynBlock {
    std::string tag;
    std::vector<SynEntry> entries;
};

inline void put32(std::vector<uint8_t>& b, size_t at, uint32_t v) {
    store_le32(b.data() + at, v);
}

// POW-Datei wie der Exporter (Aufbau in data/pow.h).
inline std::vector<uint8_t> build_pow(const std::vector<SynBlock>& blocks) {
    std::vector<uint8_t> b(data::kPowHeaderSize, 0);
    const std::string_view name = "terrain.ter";
    std::copy(name.begin(), name.end(), b.begin());
    put32(b, 0x128, 0x130);
    uint32_t total = 0;
    for (const SynBlock& blk : blocks) {
        const size_t bp = b.size();
        b.resize(bp + data::kPowBlockHeaderSize, 0);
        std::copy(blk.tag.begin(), blk.tag.begin() + 4, b.begin() + static_cast<std::ptrdiff_t>(bp + 8));
        uint32_t len = 0;
        for (const SynEntry& e : blk.entries) {
            const size_t ep = b.size();
            b.resize(ep + data::kPowEntryHeaderSize, 0);
            std::copy(e.tag.begin(), e.tag.begin() + 4, b.begin() + static_cast<std::ptrdiff_t>(ep + 4));
            put32(b, ep + 8, static_cast<uint32_t>(e.data.size()));
            put32(b, ep + 0xc, static_cast<uint32_t>(ep + data::kPowEntryHeaderSize));
            b.insert(b.end(), e.data.begin(), e.data.end());
            len += static_cast<uint32_t>(data::kPowEntryHeaderSize + e.data.size());
            ++total;
        }
        put32(b, bp + 0xc, len);
        put32(b, bp + 0x10, static_cast<uint32_t>(blk.entries.size()));
        put32(b, bp + 0x14, static_cast<uint32_t>(bp + data::kPowBlockHeaderSize));
    }
    put32(b, 0x100, static_cast<uint32_t>(b.size() - data::kPowHeaderSize));
    put32(b, 0x104, static_cast<uint32_t>(blocks.size()));
    put32(b, 0x108, total);
    return b;
}

// Einträge

constexpr uint32_t kCellsX = 2, kCellsY = 1, kPointsX = 9, kPointsY = 5;

inline std::vector<uint8_t> teri(uint32_t cx = kCellsX, uint32_t cy = kCellsY, uint32_t mats = 2, int32_t off_x = 0) {
    W w;
    w.chars("z:/projects/star", 16).u32(2).u32(cx).u32(cy).u32(500).i32(off_x).i32(0).i32(-100).u32(mats);
    return w.b;
}
inline std::vector<uint8_t> tzfd(uint32_t count = kPointsX * kPointsY) {
    W w;
    w.u32(count);
    for (uint32_t k = 0; k < count; ++k) w.f32(static_cast<float>(k) * 10.0f);  // cm
    return w.b;
}
inline std::vector<uint8_t> tsur(const std::vector<uint32_t>& cells = {0u | (1u << 29), 1u}) {
    W w;
    w.zeros(0x14).u32(static_cast<uint32_t>(cells.size()));
    for (const uint32_t c : cells) w.u32(c);
    return w.b;
}
inline std::vector<uint8_t> mats(uint32_t id, std::string_view name, std::string_view tex, uint32_t refs = 1) {
    W w;
    w.u32(id).chars(name, 64);
    for (const uint32_t v : {0x7f7f7fu, 0x070707u, 0xffffffu, 1u, 2u, 3u}) w.u32(v);
    w.u32(refs);
    // Verweis in der Datei: i32 Art, char[256] Pfad (0x104 Byte).
    for (uint32_t i = 0; i < refs; ++i) w.i32(i == 0 ? 1 : 0).chars(i == 0 ? tex : "tsource/zweit.ppm", 256);
    return w.b;
}

struct Geo {
    std::vector<vec3> pos;  // cm
    std::vector<std::array<uint32_t, 3>> faces;
};

// Name und Klasse eines Modells bzw. einer Instanz (je char[20] in FOBJ und FOBI).
struct Names {
    std::string_view name;
    std::string_view cls;
};

constexpr float kModelRadiusCm = 5000.0f;  // Modellkugel jedes erfundenen FOBJ

// FOBJ mit Kugelbaum: je Fläche ein Blatt, dann paarweise von vorn zusammengefasst, Wurzel zuletzt.
inline std::vector<uint8_t> fobj(const Names& model, uint32_t parts, uint32_t index, const Geo& g) {
    struct N {
        int32_t face;
        Sphere s;
        int32_t parent = -1, c0 = -1, c1 = -1;
    };
    std::vector<N> nodes;
    std::deque<int32_t> q;
    // Ein Fall setzt absichtlich einen Eckpunktindex außerhalb; die Hilfskugel nimmt dann den letzten Punkt.
    const auto point = [&g](uint32_t i) { return g.pos[std::min<size_t>(i, g.pos.size() - 1)]; };
    for (uint32_t f = 0; f < g.faces.size(); ++f) {
        const vec3 a = point(g.faces[f][0]), b = point(g.faces[f][1]), c = point(g.faces[f][2]);
        const vec3 m = (a + b + c) / 3.0f;
        const float r = std::max(distance(m, a), std::max(distance(m, b), distance(m, c))) + 1.0f;
        nodes.push_back({static_cast<int32_t>(f), {m, r}});
        q.push_back(static_cast<int32_t>(f));
    }
    while (q.size() > 1) {
        const int32_t a = q.front();
        q.pop_front();
        const int32_t b = q.front();
        q.pop_front();
        const int32_t id = static_cast<int32_t>(nodes.size());
        Sphere s = merge_spheres(nodes[static_cast<size_t>(a)].s, nodes[static_cast<size_t>(b)].s);
        s.radius += 1.0f;
        nodes.push_back({-1, s, -1, a, b});
        nodes[static_cast<size_t>(a)].parent = id;
        nodes[static_cast<size_t>(b)].parent = id;
        q.push_back(id);
    }
    W w;
    w.chars(model.name, 20).chars(model.cls, 20).u32(7).u32(parts).u32(index).u32(0).u32(0).zeros(16);
    w.u32(static_cast<uint32_t>(g.pos.size())).u32(static_cast<uint32_t>(g.faces.size())).u32(3).u32(1);
    w.u32(static_cast<uint32_t>(nodes.size()));
    w.f32(100).f32(200).f32(300).f32(400);          // Teilkugel (cm)
    w.f32(10).f32(20).f32(30).f32(kModelRadiusCm);  // Modellkugel (cm)
    for (const vec3& p : g.pos) w.f32(p.x).f32(p.y).f32(p.z).f32(0.25f).f32(0.75f);
    for (size_t i = 0; i < g.pos.size(); ++i) w.f32(0).f32(0).f32(1);
    for (const auto& f : g.faces) w.i32(-1).f32(0).f32(0).f32(1).u32(0x80000001u).u32(f[0]).u32(f[1]).u32(f[2]);
    for (size_t i = 0; i < nodes.size(); ++i) {
        const N& n = nodes[i];
        w.i32(static_cast<int32_t>(i)).i32(n.face).f32(n.s.center.x).f32(n.s.center.y).f32(n.s.center.z);
        w.f32(n.s.radius).i32(n.parent).i32(n.c0).i32(n.c1);
    }
    return w.b;
}

// Kehrmatrix in der FOBI: aus der Matrix gerechnet oder die Einheitsmatrix.
enum class StoredInverse { Computed, Identity };

struct FobiSpec {
    std::string_view name;
    std::string_view cls;
    uint32_t id = 0;
    mat4 to_world;
    std::vector<uint32_t> colours;
    uint32_t parts = 1;
    StoredInverse inverse_kind = StoredInverse::Computed;
};

// FOBI mit Matrix (Engine-Form, Verschiebung in m) und Farben je Teil.
inline std::vector<uint8_t> fobi(const FobiSpec& f) {
    const mat4 inv = f.inverse_kind == StoredInverse::Computed ? inverse(f.to_world) : mat4{};
    W w;
    w.chars(f.name, 20).chars(f.cls, 20).u32(7).u32(f.parts).u32(f.id);
    // Datei: dieselben 16 Werte, Verschiebung in cm (matrix_from_file stellt nur die Einheit um).
    for (int i = 0; i < 16; ++i) w.f32(i >= 12 && i <= 14 ? f.to_world.m[i] * 100.0f : f.to_world.m[i]);
    for (int i = 0; i < 16; ++i) w.f32(i >= 12 && i <= 14 ? inv.m[i] * 100.0f : inv.m[i]);
    for (const uint32_t c : f.colours) w.u32(c);
    return w.b;
}

inline const Geo quad_geo{{{0, 0, 0}, {1000, 0, 0}, {1000, 1000, 0}, {0, 1000, 0}}, {{0, 1, 2}, {0, 2, 3}}};
inline const Geo tri_geo{{{0, 0, 0}, {500, 0, 0}, {0, 500, 0}}, {{0, 1, 2}}};

inline std::vector<SynBlock> sample_blocks() {
    const mat4 box1 = mat4::translate({50.0f, 10.0f, 2.0f});
    const mat4 box2 = mat4::translate({20.0f, 15.0f, 1.0f}) * mat4::rotate_z(deg_to_rad(30.0f));
    const mat4 tower = mat4::translate({5.0f, 5.0f, 0.0f});
    return {
        {"TERR", {{"TERI", teri()}, {"TZFD", tzfd()}, {"TSUR", tsur()}}},
        {"FOBF",
         {{"FOBJ", fobj({"Box01", "Building"}, 1, 0, quad_geo)},
          {"FOBI", fobi({"Box01", "Building", 1, box1, {1, 2, 3, 4}})},
          {"FOBI", fobi({"Box02", "Building", 2, box2, {5, 6, 7, 8}})}}},
        {"FOBF",
         {{"FOBJ", fobj({"Sky01", "sky"}, 1, 0, tri_geo)}, {"FOBI", fobi({"Sky01", "sky", 3, mat4{}, {9, 9, 9}})}}},
        {"FOBF",
         {{"FOBJ", fobj({"Tower", "Tree"}, 2, 1, tri_geo)},
          {"FOBJ", fobj({"Tower", "Tree"}, 2, 0, quad_geo)},
          {"FOBI", fobi({"Tower01", "Tree", 4, tower, {11, 12, 13, 14, 21, 22, 23}, 2})}}},
        {"MATF",
         {{"MATS", mats(0, "_0.bmp", "tsource/_0.ppm")},
          {"MATS", mats(20, "_1.bmp", "tsource/_1.ppm", 2)},
          {"MATS", mats(5, "lightbox", "", 0)}}},
    };
}

}  // namespace test::terrain

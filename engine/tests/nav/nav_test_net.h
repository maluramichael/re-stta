// Handnetze für die nav-Tests: Knoten mit L-Zeilen unter beiden Enden, wie der Schreiber 0x48c5d0.
#pragma once

#include "test.h"

#include "core/math.h"
#include "nav/nav_file.h"

#include <cstdint>
#include <initializer_list>
#include <vector>

namespace restta::nav::test_net {

// Feld 3 bis 5 einer L-Zeile; Vorgabe wie eine Zeile ohne Flags mit Gewicht 1 und Klasse 1.
struct LinkSpec {
    uint32_t flags = 0;
    float weight = 1.0f;
    int32_t cost_class = 1;
};

constexpr uint32_t kRingFlags = 256;  // Eckkante (Bit 0x100)

struct NetBuilder {
    NavFile file;
    int line = 1;
    float default_radius;

    explicit NetBuilder(float radius) : default_radius(radius) {}

    void node(int32_t id, uint32_t flags, vec3 pos, float radius) {
        FileNode n;
        n.id = id;
        n.flags = flags;
        n.pos = pos;
        n.radius = radius;
        n.line = line++;
        file.nodes.push_back(n);
    }
    void node(int32_t id, uint32_t flags, vec3 pos) { node(id, flags, pos, default_radius); }
    FileNode& get(int32_t id) {
        for (FileNode& n : file.nodes) {
            if (n.id == id) return n;
        }
        REQUIRE(false);
        return file.nodes.front();
    }
    void link(int32_t a, int32_t b, LinkSpec spec = {}) {
        get(a).links.push_back(FileLink{a, b, spec.flags, spec.weight, spec.cost_class});
        get(b).links.push_back(FileLink{b, a, spec.flags, spec.weight, spec.cost_class});
    }
    // Eckpunkte als geschlossener Zug.
    void ring(std::initializer_list<int32_t> ids) {
        const std::vector<int32_t> v(ids);
        for (size_t i = 0; i < v.size(); ++i) link(v[i], v[(i + 1) % v.size()], {kRingFlags});
    }
};

}  // namespace restta::nav::test_net

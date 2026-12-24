#include "nav/nav_mesh.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <unordered_map>
#include <unordered_set>

namespace restta::nav {

namespace {

void add(Diagnostics* diag, int line, const char* code, std::string text) {
    if (diag) diag->push_back(Diagnostic{line, code, std::move(text)});
}

char lower_ascii(char c) {
    return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c;
}

// _strcmpi der CRT im Gebietsschema "C": nur A..Z werden klein.
bool equals_ci(std::string_view a, std::string_view b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) {
        if (lower_ascii(a[i]) != lower_ascii(b[i])) return false;
    }
    return true;
}

// _strnicmp(a, b, len): höchstens len Zeichen, Ende der Zeichenkette zählt als 0.
bool equals_ci_n(std::string_view a, std::string_view b, size_t len) {
    for (size_t k = 0; k < len; ++k) {
        const char x = k < a.size() ? a[k] : '\0';
        const char y = k < b.size() ? b[k] : '\0';
        if (lower_ascii(x) != lower_ascii(y)) return false;
        if (x == '\0') return true;
    }
    return true;
}

// Fehlerzeile "N%x,L(%6.0f,%6.0f,%6.0f)" (0x56a8f8) bzw. mit Vorsatz "GEx%d:" (0x56a8d8).
std::string error_line(const NavNode& n, int portal_matches = 0) {
    char buf[128];
    if (portal_matches > 0) {
        std::snprintf(buf, sizeof buf, "GEx%d:N%x,L(%6.0f,%6.0f,%6.0f)", portal_matches, static_cast<unsigned>(n.id),
                      static_cast<double>(n.pos.x), static_cast<double>(n.pos.y), static_cast<double>(n.pos.z));
    } else {
        std::snprintf(buf, sizeof buf, "N%x,L(%6.0f,%6.0f,%6.0f)", static_cast<unsigned>(n.id),
                      static_cast<double>(n.pos.x), static_cast<double>(n.pos.y), static_cast<double>(n.pos.z));
    }
    return buf;
}

// vec3_normalize_53ca50 STTA 0x53ca50 für (x, y, 0): Quadratsumme als float; ist sie 0 oder NaN, bleibt der Vektor.
void normalize_2d(float& x, float& y) {
    const float s = x * x + y * y;
    if (s == 0.0f || s != s) return;
    const float inv = 1.0f / std::sqrt(s);
    x *= inv;
    y *= inv;
}

// Graph wie fn_48c240 und graph_node_find_or_add_48bc80. Ohne Halde: Knoten und Kanten in Feldern, Listen als
// Indexfolgen in derselben Reihenfolge wie die Listen des Originals.
class GraphBuilder {
public:
    GraphBuilder(std::vector<NavNode>& nodes, std::vector<NavLink>& links) : nodes_(nodes), links_(links) {}

    NodeIndex find(int32_t id) const {
        const auto it = by_id_.find(id);
        return it == by_id_.end() ? kNoIndex : it->second;
    }

    // Knoten suchen oder anlegen (0x48bc80, erster Teil). Ein Platzhalter (Bit 1) wird von einer Vorlage ohne Bit 1
    // ganz überschrieben; eine zweite N-Zeile derselben Kennung ändert den Knoten nicht.
    NodeIndex find_or_add(const NavNode& tmpl) {
        const NodeIndex n = find(tmpl.id);
        if (n != kNoIndex) {
            NavNode& old = nodes_[n];
            if ((old.flags & kNodePlaceholder) && !(tmpl.flags & kNodePlaceholder)) {
                old.flags = tmpl.flags;
                old.pos = tmpl.pos;
                old.radius = tmpl.radius;
                old.binding = tmpl.binding;
                old.note = tmpl.note;
                old.line = tmpl.line;
            }
            return n;
        }
        const NodeIndex idx = static_cast<NodeIndex>(nodes_.size());
        nodes_.push_back(tmpl);
        by_id_.emplace(tmpl.id, idx);
        return idx;
    }

    // find_edge_by_end_48b840: erste Kante in der Liste von n, deren eines Ende die Kennung id hat.
    LinkIndex find_edge(NodeIndex n, int32_t id) const {
        for (const LinkIndex l : nodes_[n].links) {
            if (nodes_[links_[l].a].id == id || nodes_[links_[l].b].id == id) return l;
        }
        return kNoIndex;
    }

    // Gewicht nachtragen, wenn es für die Richtung noch fehlt (edge_fix_flags im Nachbau von 0x48bc80). Vergleicht
    // wie das Original die Kennungen.
    void fix_weights(LinkIndex l, NodeIndex n, float value) {
        NavLink& e = links_[l];
        if (nodes_[e.a].id == nodes_[n].id && (e.flags & kLinkNoWeightAB)) {
            e.flags &= ~kLinkNoWeightAB;
            e.weight_ab = value;
        }
        if (nodes_[e.b].id == nodes_[n].id && (e.flags & kLinkNoWeightBA)) {
            e.flags &= ~kLinkNoWeightBA;
            e.weight_ba = value;
        }
    }

    // Eine L-Zeile unter Knoten n (0x48bc80, Schleife über die gesammelten Kanten). Ein Ziel ohne bisherige N-Zeile
    // wird Platzhalter (Vorlage buf[1] = 2, sonst 0); seine spätere N-Zeile überschreibt ihn in find_or_add.
    void add_link(NodeIndex n, const FileLink& fl) {
        const uint32_t flags = loaded_link_flags(fl.flags);
        LinkIndex l = find_edge(n, fl.to);
        if (l != kNoIndex) {
            fix_weights(l, n, fl.weight);
            return;
        }
        NodeIndex other = find(fl.to);
        if (other == kNoIndex) {
            NavNode ph;
            ph.id = fl.to;
            ph.flags = kNodePlaceholder;
            other = find_or_add(ph);
        }
        l = find_edge(other, nodes_[n].id);
        if (l == kNoIndex) {
            NavLink e;
            e.a = n;
            e.b = other;
            e.flags = flags;
            // ORIGINAL: Fehlen die Bits 0 und 1 (in allen Dateien, Feld 3 ist dort 0, 4 oder 256), bekommen beide
            // Richtungen das Gewicht der ersten L-Zeile; das Gewicht der Gegenzeile wird nie gelesen.
            if (!(flags & kLinkNoWeightBA)) e.weight_ba = fl.weight;
            if (!(flags & kLinkNoWeightAB)) e.weight_ab = fl.weight;
            e.cost_class = fl.cost_class;
            l = static_cast<LinkIndex>(links_.size());
            links_.push_back(e);
            nodes_[other].links.push_back(l);
        } else {
            fix_weights(l, n, fl.weight);
        }
        nodes_[n].links.push_back(l);
    }

private:
    std::vector<NavNode>& nodes_;
    std::vector<NavLink>& links_;
    std::unordered_map<int32_t, NodeIndex> by_id_;
};

// edge_matches_48a7e0 STTA 0x48a7e0: Endkennungen der Kante gleich dem Paar (v >> 16, v & 0xffff), Reihenfolge egal.
bool link_matches_binding(const std::vector<NavNode>& nodes, const NavLink& e, uint32_t v) {
    const uint32_t hi = binding_hi(v);
    const uint32_t lo = binding_lo(v);
    const uint32_t a = static_cast<uint32_t>(nodes[e.a].id);
    const uint32_t b = static_cast<uint32_t>(nodes[e.b].id);
    if (a == hi) return b == lo;
    return b == hi && a == lo;
}

// Abstand in x von p zum Schnittpunkt der Kante v0-v1 mit der Waagerechten durch p; leer, wenn ein Ende nicht echt
// im Höhenfenster z +- 9.5 liegt oder die Kante die Waagerechte nicht kreuzt.
std::optional<float> crossing_offset(vec3 v0, vec3 v1, vec3 p) {
    const float hi = p.z + NavMesh::kTraceZWindow;
    const float lo = p.z - NavMesh::kTraceZWindow;
    if (!(v0.z > lo) || v0.z >= hi) return std::nullopt;
    if (!(v1.z > lo) || v1.z >= hi) return std::nullopt;
    const float py = p.y;
    // ORIGINAL: Vergleiche wie im Maschinencode (NaN fällt je nach Zweig verschieden aus).
    const bool cross = (py > v0.y) ? !(py >= v1.y) : (py > v1.y);
    if (!cross) return std::nullopt;
    float x = (py - v0.y) / (v1.y - v0.y) * (v1.x - v0.x) + v0.x - p.x;
    if (!(x >= 0.0f)) x = -x;
    return x;
}

// Startkante der Randverfolgung (Schritt 1 unten).
LinkIndex find_start_link(const std::vector<NavNode>& nodes, const std::vector<NavLink>& links, vec3 p, uint32_t key) {
    float nearest = 1000000.0f;  // 0x49742400
    LinkIndex start_link = kNoIndex;
    for (const NavNode& c : nodes) {
        if (c.removed || c.type() != kTypeCorner) continue;
        for (const LinkIndex li : c.links) {
            const NavLink& e = links[li];
            if (link_matches_binding(nodes, e, key)) return li;
            const std::optional<float> x = crossing_offset(nodes[e.a].pos, nodes[e.b].pos, p);
            if (x && nearest > *x) {
                nearest = *x;
                start_link = li;
            }
        }
    }
    return start_link;
}

// Stand der Randverfolgung: aktueller Eckpunkt, die Kante dorthin und die normierte Richtung.
struct RingWalk {
    NodeIndex cur = kNoIndex;
    LinkIndex link = kNoIndex;
    float dir_x = 0.0f;
    float dir_y = 0.0f;
};

// Nächster Eckpunkt (Schritt 3 unten); cur == kNoIndex ohne weitere Kante.
RingWalk next_corner(const std::vector<NavNode>& nodes, const std::vector<NavLink>& links, const RingWalk& w) {
    float best = -3.14159274f;  // 0xc0490fdb
    RingWalk next;
    for (const LinkIndex li : nodes[w.cur].links) {
        if (li == w.link) continue;
        const NavLink& e = links[li];
        const NodeIndex v = w.cur == e.a ? e.b : e.a;
        float dx = nodes[v].pos.x - nodes[w.cur].pos.x;
        float dy = nodes[v].pos.y - nodes[w.cur].pos.y;
        normalize_2d(dx, dy);
        const float y = dx * w.dir_y - dy * w.dir_x;
        const float x = dy * w.dir_y + dx * w.dir_x;
        // FPATAN rechnet erweitert und vergleicht mit dem float-Bestwert (FCOM, NaN zählt nicht als größer).
        const double angle = std::atan2(static_cast<double>(y), static_cast<double>(x));
        if (angle > static_cast<double>(best)) {
            best = static_cast<float>(angle);
            next = RingWalk{v, li, dx, dy};
        }
    }
    return next;
}

// Randverfolgung wie edge_loop_trace_48a830 STTA 0x48a830 um den Saatknoten seed. Leer, wenn kein Ring entsteht.
//
// 1. Startkante: unter den Kanten aller Typ-1-Knoten (Listenreihenfolge) die erste, deren Enden die Bindung des
//    Saatknotens nennen; sonst die Kante mit beiden Enden echt im Höhenfenster z +- 9.5, die die Waagerechte durch den
//    Saatpunkt p kreuzt und deren Schnittpunkt am wenigsten in x von p entfernt ist (Startwert 1e6, bei Gleichstand
//    die erste).
// 2. Richtung: Vorzeichen des Kreuzprodukts (v0 - p) x (v1 - p); ist es positiv, beginnt der Ring bei v1.
// 3. Schritt: am aktuellen Eckpunkt unter allen Kanten außer der gerade gegangenen die mit dem größten Winkel
//    atan2((d x dir), d . dir) (FPATAN, nur echt größer, Startwert -3.14159274); zurück am ersten Eckpunkt: fertig.
//    Ohne weitere Kante oder nach max Ecken: kein Ring.
std::vector<NodeIndex> trace_ring(const std::vector<NavNode>& nodes, const std::vector<NavLink>& links,
                                  const NavNode& seed, uint32_t max) {
    std::vector<NodeIndex> out;
    if (max < 3) return out;
    const vec3 p = seed.pos;
    const LinkIndex start_link = find_start_link(nodes, links, p, seed.binding);
    if (start_link == kNoIndex) return out;

    const NavLink& se = links[start_link];
    const vec3 v0 = nodes[se.a].pos;
    const vec3 v1 = nodes[se.b].pos;
    const float a0 = v0.x - p.x;
    const float b0 = v0.y - p.y;
    const float a1 = v1.x - p.x;
    const float b1 = v1.y - p.y;
    const float cr = b1 * a0 - a1 * b0;
    const NodeIndex first = cr > 0.0f ? se.b : se.a;
    RingWalk w;
    w.cur = cr > 0.0f ? se.a : se.b;
    w.link = start_link;
    out.push_back(first);
    out.push_back(w.cur);
    w.dir_x = nodes[w.cur].pos.x - nodes[first].pos.x;
    w.dir_y = nodes[w.cur].pos.y - nodes[first].pos.y;
    normalize_2d(w.dir_x, w.dir_y);
    for (uint32_t count = 2;; ++count) {
        const RingWalk next = next_corner(nodes, links, w);
        if (next.cur == out[0]) return out;
        if (next.cur == kNoIndex || count == max) {
            out.clear();
            return out;
        }
        out.push_back(next.cur);
        w = next;
    }
}

// poly_centroid_radius_489ac0 STTA 0x489ac0: Mittel der Ecken (Summe in float), größter Abstand in 3D.
world::Sphere ring_bounds(const std::vector<NavNode>& nodes, const std::vector<NodeIndex>& ring) {
    float c[3] = {0.0f, 0.0f, 0.0f};
    for (const NodeIndex v : ring) {
        c[0] += nodes[v].pos.x;
        c[1] += nodes[v].pos.y;
        c[2] += nodes[v].pos.z;
    }
    const double inv = 1.0 / static_cast<double>(ring.size());
    const vec3 center{static_cast<float>(inv * c[0]), static_cast<float>(inv * c[1]), static_cast<float>(inv * c[2])};
    float maxd = 0.0f;
    for (const NodeIndex v : ring) {
        const double d0 = static_cast<double>(center.x) - nodes[v].pos.x;
        const double d1 = static_cast<double>(center.y) - nodes[v].pos.y;
        const double d2 = static_cast<double>(center.z) - nodes[v].pos.z;
        const double s = d2 * d2 + d1 * d1 + d0 * d0;
        if (s > maxd) maxd = static_cast<float>(s);
    }
    return world::Sphere{center, std::sqrt(maxd)};
}

// Höhen und Kasten der Region aus den Ecken.
// ORIGINAL: Startwerte z_max -1000, z_min 1000, Kasten 10000 / -10000 (0x48a240); eine Region ganz über z = 1000
// behält z_min = 1000. Vergleiche wie im Maschinencode (FCOMP mit TEST AH,0x41 bzw. TEST AH,1).
void region_extent(NavRegion& r, const std::vector<NavNode>& nodes) {
    r.z_max = -1000.0f;
    r.z_min = 1000.0f;
    r.min = {10000.0f, 10000.0f};
    r.max = {-10000.0f, -10000.0f};
    for (const NodeIndex v : r.corners) {
        const vec3 q = nodes[v].pos;
        if (q.z > r.z_max) r.z_max = q.z;
        if (!(q.z >= r.z_min)) r.z_min = q.z;
        if (!(q.x >= r.min.x)) r.min.x = q.x;
        if (q.x > r.max.x) r.max.x = q.x;
        if (!(q.y >= r.min.y)) r.min.y = q.y;
        if (q.y > r.max.y) r.max.y = q.y;
    }
}

}  // namespace

Result<NavMesh> NavMesh::build(const NavFile& file, Diagnostics* diag) {
    if (file.nodes.empty()) return Error{"Wegnetz ohne Knoten"};
    NavMesh mesh;
    mesh.build_graph(file, diag);
    mesh.build_regions(diag);
    mesh.build_portals(diag);
    mesh.build_trees();
    mesh.count_report();
    return mesh;
}

void NavMesh::build_graph(const NavFile& file, Diagnostics* diag) {
    GraphBuilder graph(nodes_, links_);
    // 1. Graph (fn_48c240: je N-Zeile mit ihren L-Zeilen ein Aufruf von 0x48bc80, danach die F-Objekte).
    std::unordered_map<int32_t, int> first_ref;  // Kennung -> Zeile der ersten L-Zeile, die sie nennt
    std::unordered_set<int32_t> has_n;           // Kennungen mit N-Zeile
    for (const FileNode& fn : file.nodes) {
        NavNode tmpl;
        tmpl.id = fn.id;
        tmpl.flags = loaded_node_flags(fn.flags);
        tmpl.pos = fn.pos;
        tmpl.radius = fn.radius;
        tmpl.binding = fn.binding;
        tmpl.note = fn.note;
        tmpl.line = fn.line;
        has_n.insert(fn.id);
        const NodeIndex n = graph.find_or_add(tmpl);
        for (const FileLink& fl : fn.links) {
            first_ref.emplace(fl.to, fn.line);
            graph.add_link(n, fl);
        }
        for (const std::string& o : fn.objects) nodes_[n].objects.push_back(o);
    }
    int32_t max_id = nodes_.front().id;
    for (const NavNode& n : nodes_) {
        max_id = std::max(max_id, n.id);
        if (has_n.contains(n.id)) continue;
        ++report_.placeholders;
        add(diag, first_ref[n.id], "nav.placeholder",
            "Kante zu Knoten " + std::to_string(n.id) + " ohne N-Zeile (Platzhalter an (0,0,0), Typ 0)");
    }
    // ABWEICHUNG: Die Kennung des nächsten dynamischen Objekts zählt das Original in g_5b312c nur über die Kennungen
    // der N-Zeilen (fn_48c240); net_construct_48da00 setzt den Zähler nicht zurück, er läuft also vermutlich über alle
    // geladenen Netze hinweg (eine andere Rücksetzstelle ist nicht geprüft). Hier je Netz und über alle Knoten, damit
    // keine Kennung doppelt vergeben wird (ein Platzhalter mit höherer Kennung würde sonst übernommen, 0x48bc80).
    next_id_ = static_cast<int32_t>(static_cast<uint32_t>(max_id) + 1u);
}

void NavMesh::build_regions(Diagnostics* diag) {
    // 2. Regionen (0x48a240, erste Hälfte).
    for (NodeIndex i = 0; i < nodes_.size(); ++i) {
        NavNode& n = nodes_[i];
        if (n.type() != kTypeRegion) continue;
        ++report_.region_seeds;
        std::vector<NodeIndex> ring = trace_ring(nodes_, links_, n, kTraceLimit);
        if (ring.empty() || ring.size() >= kMaxRegionCorners) {
            // ABWEICHUNG: keine Grenze von 60 Fehlerzeilen (Netz +0x3c2c, 0x3c Zeilen zu 0x100 Byte).
            ++report_.region_errors;
            add(diag, n.line, "nav.region", error_line(n));
            continue;
        }
        NavRegion r;
        r.node = i;
        r.corners = std::move(ring);
        r.edges.resize(r.corners.size());
        region_extent(r, nodes_);
        r.bounds = ring_bounds(nodes_, r.corners);
        // ABWEICHUNG: Das Original legt das Kastenfeld +0x4c..+0x58 über die Bytes 8 bis 23 der Notiz (+0x44); eine
        // Notiz einer Region mit mehr als 7 Zeichen wird dort überschrieben. Hier bleibt die Notiz ganz.
        n.region = static_cast<RegionIndex>(regions_.size());
        regions_.push_back(std::move(r));
    }
    report_.regions = static_cast<int>(regions_.size());
}

void NavMesh::build_portals(Diagnostics* diag) {
    // 3. Portale (0x48a240, zweite Hälfte): je Kante zwischen zwei Saatknoten einmal (Bit 0x40 als Besuchsmarke)
    // die Ringkante (a[i-1], a[i]) der einen Region gegen die umgekehrte Ringkante (b[j], b[j-1]) der anderen.
    std::vector<uint8_t> visited(links_.size(), 0);
    for (NodeIndex i = 0; i < nodes_.size(); ++i) {
        if (nodes_[i].type() != kTypeRegion) continue;
        for (const LinkIndex li : nodes_[i].links) {
            if (visited[li]) continue;
            visited[li] = 1;
            join_regions(i, li, diag);
        }
    }
}

void NavMesh::join_regions(NodeIndex i, LinkIndex li, Diagnostics* diag) {
    const NavNode& o = nodes_[i];
    const NavLink& e = links_[li];
    const NodeIndex other = e.a == i ? e.b : e.a;
    const RegionIndex ra = o.region;
    const RegionIndex rb = nodes_[other].region;
    if (ra == kNoIndex || rb == kNoIndex) return;
    int matches = 0;
    const size_t na = regions_[ra].corners.size();
    const size_t nb = regions_[rb].corners.size();
    for (size_t ia = 0, pa = na - 1; ia < na; pa = ia, ++ia) {
        for (size_t jb = 0, pb = nb - 1; jb < nb; pb = jb, ++jb) {
            const NavRegion& region_a = regions_[ra];
            const NavRegion& region_b = regions_[rb];
            if (region_a.corners[pa] != region_b.corners[jb] || region_a.corners[ia] != region_b.corners[pb]) continue;
            set_portal_edge({ra, ia, other, li}, diag);
            set_portal_edge({rb, jb, i, li}, diag);
            mark_portal_links(region_a.corners[pa], region_a.corners[ia]);
            ++matches;
        }
    }
    if (matches > 1) {
        ++report_.portal_errors;
        add(diag, o.line, "nav.portal", error_line(o, matches));
    }
}

void NavMesh::set_portal_edge(const PortalSide& side, Diagnostics* diag) {
    RegionEdge& slot = regions_[side.region].edges[side.edge];
    if (slot.neighbor != kNoIndex && slot.neighbor != side.neighbor) {
        // ABWEICHUNG: Das Original ODERt die Kennung des zweiten Nachbarn in dasselbe Flagwort (Bits 2..21) und macht
        // sie unbrauchbar; hier bleibt der erste.
        ++report_.portal_conflicts;
        const NavNode& seed = nodes_[regions_[side.region].node];
        add(diag, seed.line, "nav.portal_conflict",
            "Ringkante " + std::to_string(side.edge) + " von Knoten " + std::to_string(seed.id) + " hat zwei Nachbarn");
        return;
    }
    slot.neighbor = side.neighbor;
    slot.link = side.link;
}

void NavMesh::mark_portal_links(NodeIndex c0, NodeIndex c1) {
    // link_mark_pair_488420 STTA 0x488420: jede Kante zwischen den beiden Eckpunkten wird Portal.
    for (const LinkIndex cl : nodes_[c0].links) {
        NavLink& ce = links_[cl];
        if ((ce.a == c0 && ce.b == c1) || (ce.a == c1 && ce.b == c0)) ce.flags |= kLinkPortal;
    }
}

void NavMesh::build_trees() {
    // 4. Kugelbäume (0x48a080, 0x489ed0).
    std::vector<world::Sphere> spheres;
    spheres.reserve(regions_.size());
    // ABWEICHUNG: 0x48a080 nimmt auch Saatknoten ohne Ring in den Baum; 0x489ac0 teilt dort durch 0 (Mitte NaN),
    // und jede Hülle über diesem Blatt wird NaN, sodass 0x488dc0 im ganzen Teilbaum nichts mehr findet (vermutet aus
    // dem Code, in den 25 Netzen der Installation gibt es keinen solchen Knoten). Hier nur Regionen mit Ring.
    for (const NavRegion& r : regions_) spheres.push_back(r.bounds);
    region_tree_.build(spheres);
    spheres.clear();
    for (NodeIndex i = 0; i < nodes_.size(); ++i) {
        const NavNode& n = nodes_[i];
        if (n.type() != kTypeSphere) continue;
        sphere_nodes_.push_back(i);
        spheres.push_back(world::Sphere{n.pos, n.radius});
    }
    sphere_tree_.build(spheres);
}

void NavMesh::count_report() {
    report_.nodes = static_cast<int>(nodes_.size());
    report_.links = static_cast<int>(links_.size());
    for (const NavRegion& r : regions_) {
        for (const RegionEdge& e : r.edges) report_.portal_edges += e.portal() ? 1 : 0;
    }
    for (const NavLink& l : links_) report_.portal_links += l.portal() ? 1 : 0;
}

NodeIndex NavMesh::find_id(int32_t id) const {
    for (NodeIndex i = 0; i < nodes_.size(); ++i) {
        if (!nodes_[i].removed && nodes_[i].id == id) return i;
    }
    return kNoIndex;
}

LinkIndex NavMesh::find_link(NodeIndex n, int32_t id) const {
    for (const LinkIndex l : nodes_[n].links) {
        if (nodes_[links_[l].a].id == id || nodes_[links_[l].b].id == id) return l;
    }
    return kNoIndex;
}

LinkIndex NavMesh::link_between(NodeIndex a, NodeIndex b) const {
    for (const LinkIndex l : nodes_[a].links) {
        const NavLink& e = links_[l];
        if ((e.a == a && e.b == b) || (e.a == b && e.b == a)) return l;
    }
    return kNoIndex;
}

NodeIndex NavMesh::find_by_note(std::string_view note) const {
    NodeIndex hit = kNoIndex;
    for_each_by_note(note, [&](NodeIndex n) {
        hit = n;
        return false;
    });
    return hit;
}

void NavMesh::for_each_by_note(std::string_view note, const std::function<bool(NodeIndex)>& fn) const {
    for (NodeIndex i = 0; i < nodes_.size(); ++i) {
        if (nodes_[i].removed || !equals_ci(note, nodes_[i].note)) continue;
        if (!fn(i)) return;
    }
}

void NavMesh::for_each_by_note_prefix(std::string_view prefix, size_t len,
                                      const std::function<bool(NodeIndex)>& fn) const {
    for (NodeIndex i = 0; i < nodes_.size(); ++i) {
        if (nodes_[i].removed || !equals_ci_n(prefix, nodes_[i].note, len)) continue;
        if (!fn(i)) return;
    }
}

void NavMesh::for_each_of_type(uint8_t type, const std::function<bool(NodeIndex)>& fn) const {
    for (NodeIndex i = 0; i < nodes_.size(); ++i) {
        if (nodes_[i].removed || nodes_[i].type() != type) continue;
        if (!fn(i)) return;
    }
}

bool NavMesh::region_contains(RegionIndex ri, vec3 pt) const {
    const NavRegion& r = regions_[ri];
    // Kasten, dann Kreuzungen; Produkte erweitert (x87), hier in double.
    if (!(r.max.y >= pt.y)) return false;
    if (r.min.y > pt.y) return false;
    if (r.min.x > pt.x) return false;
    if (!(r.max.x >= pt.x)) return false;
    const size_t count = r.corners.size();
    if (count == 0) return false;
    vec3 prev = nodes_[r.corners[count - 1]].pos;
    bool prev_ge = prev.y >= pt.y;
    bool inside = false;
    for (size_t i = 0; i < count; ++i) {
        const vec3 cur = nodes_[r.corners[i]].pos;
        const bool cur_ge = cur.y >= pt.y;
        if (cur_ge != prev_ge) {
            const double a = (static_cast<double>(prev.x) - cur.x) * (static_cast<double>(cur.y) - pt.y);
            const double b = (static_cast<double>(prev.y) - cur.y) * (static_cast<double>(cur.x) - pt.x);
            const bool le = !(b > a);
            if (le == cur_ge) inside = !inside;
        }
        prev = cur;
        prev_ge = cur_ge;
    }
    return inside;
}

float NavMesh::region_z_distance(RegionIndex ri, float z) const {
    const NavRegion& r = regions_[ri];
    float x = z - r.z_min;
    double y = static_cast<double>(z) - static_cast<double>(r.z_max);
    if (x >= 0.0f) {
        if (!(y >= 0.0)) return 0.0f;
    } else {
        x = -x;
        if (!(y >= 0.0)) y = -y;
    }
    // Der Vergleich 0x4893c0 speichert das Ergebnis als float.
    return !(static_cast<double>(x) >= y) ? x : static_cast<float>(y);
}

std::optional<RegionIndex> NavMesh::region_at(vec3 p) const {
    if (region_tree_.empty()) return std::nullopt;
    // collect_entries_in_range_489a30 STTA 0x489a30 mit Radius 0: Blätter, deren Kugel p echt enthält
    // (collect_in_range_489170 STTA 0x489170, (R + r)² > d²), höchstens 500, Reihenfolge des Baumlaufs.
    std::vector<RegionIndex> cand;
    region_tree_.visit_sphere(world::Sphere{p, 0.0f}, 0xffffffffu, [&](uint32_t leaf) {
        cand.push_back(leaf);
        return cand.size() < kMaxRegionCandidates;
    });
    if (cand.empty()) return std::nullopt;
    // Sortiert nach Höhenabstand (qsort mit cmp_clamp_dist_4893c0 STTA 0x4893c0).
    // ABWEICHUNG: qsort der CRT ist nicht stabil; bei gleichem Abstand behält diese Sortierung die Reihenfolge des
    // Baumlaufs. Unterschiede gibt es nur, wenn ein Punkt in zwei Regionen mit gleichem Höhenabstand liegt.
    std::vector<std::pair<float, RegionIndex>> keyed;
    keyed.reserve(cand.size());
    for (const RegionIndex r : cand) keyed.emplace_back(region_z_distance(r, p.z), r);
    std::stable_sort(keyed.begin(), keyed.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    for (const auto& [dist, r] : keyed) {
        (void)dist;
        if (region_contains(r, p)) return r;
    }
    return std::nullopt;
}

bool NavMesh::set_link_blocked(LinkIndex l, bool blocked) {
    NavLink& e = links_[l];
    // 0x488240 schaltet Bit 2 nur um, wenn der Zustand nicht schon stimmt, und zieht Bit 1 in den Flagwörtern beider
    // Regionen nach (slots_update_bits_4882c0); hier lesen die Ringkanten die Sperre über RegionEdge::link.
    if (e.blocked() == blocked) return false;
    e.flags ^= kLinkBlocked;
    return true;
}

int32_t NavMesh::set_link_class(LinkIndex l, int32_t cost_class) {
    NavLink& e = links_[l];
    const int32_t old = e.cost_class;
    e.cost_class = cost_class;
    return old;
}

void NavMesh::set_node_flag31(NodeIndex n, bool on) {
    uint32_t& f = nodes_[n].flags;
    f = on ? (f | kNodeFlag31) : (f & ~kNodeFlag31);
}

NodeIndex NavMesh::add_dynamic_object(vec3 pos, float radius, std::string_view name) {
    NavNode n;
    n.id = next_id_;
    next_id_ = static_cast<int32_t>(static_cast<uint32_t>(next_id_) + 1u);
    n.flags = static_cast<uint32_t>(kTypeSphere) << 16;  // 0x20000
    n.pos = pos;
    n.radius = radius;
    // ORIGINAL: strncpy(note, name, 7) und Abschluss an Stelle 7 (0x489930).
    n.note = std::string(name.substr(0, std::min(name.size(), kDynamicNoteLength)));
    n.dynamic = true;
    const NodeIndex idx = static_cast<NodeIndex>(nodes_.size());
    nodes_.push_back(std::move(n));
    dynamic_objects_.push_back(idx);
    dynamic_dirty_ = true;
    return idx;
}

bool NavMesh::remove_dynamic_object(NodeIndex n) {
    if (n >= nodes_.size() || !nodes_[n].dynamic || nodes_[n].removed) return false;
    nodes_[n].removed = true;
    dynamic_objects_.erase(std::find(dynamic_objects_.begin(), dynamic_objects_.end(), n));
    dynamic_dirty_ = true;
    return true;
}

void NavMesh::rebuild_dynamic() const {
    if (!dynamic_dirty_) return;
    // tree_rebuild_4897a0 STTA 0x4897a0 baut nur die dynamischen Objekte neu zusammen.
    // ABWEICHUNG: Das Original hängt die Blätter beim Abbau rückwärts vorn ein (tree_release_489740); hier gilt die
    // Anlegereihenfolge. Das ändert nur die Form des Baums, nicht die Treffer.
    std::vector<world::Sphere> spheres;
    spheres.reserve(dynamic_objects_.size());
    dynamic_leaves_ = dynamic_objects_;
    for (const NodeIndex n : dynamic_leaves_) spheres.push_back(world::Sphere{nodes_[n].pos, nodes_[n].radius});
    dynamic_tree_.build(spheres);
    dynamic_dirty_ = false;
}

const world::SphereTree& NavMesh::dynamic_tree() const {
    rebuild_dynamic();
    return dynamic_tree_;
}

const std::vector<NodeIndex>& NavMesh::dynamic_nodes() const {
    rebuild_dynamic();
    return dynamic_leaves_;
}

std::optional<DynamicHit> NavMesh::raycast_dynamic(vec3 origin, vec3 dir, float max_t) const {
    rebuild_dynamic();
    if (dynamic_tree_.empty()) return std::nullopt;
    // Treffer wie ray_sphere_collect_4894b0 STTA 0x4894b0: kleinere Wurzel von |o + t d - c| = r, nur t > 0, und
    // nicht weiter als der bisher beste Treffer (bei Gleichstand gewinnt der spätere).
    // ABWEICHUNG: 0x4894b0 steigt in die Kinder über collect_in_range_489170 ab (Aufrufe bei 0x489620 und 0x489630,
    // belegt an den Bytes der Exe), also über die Punktsuche statt über sich selbst. Vermutet (aus dem Code, nicht
    // beobachtet): Strahltests treffen dort nur die oberste Kugel der Liste, und die Punktsuche füllt mit veralteten
    // Werten das Kandidatenfeld von 0x488dc0. Hier wird der ganze Baum geprüft.
    std::optional<DynamicHit> hit;
    const world::Ray ray{origin, dir};
    dynamic_tree_.visit_ray(ray, max_t, 0xffffffffu, [&](uint32_t leaf, float best) {
        const NodeIndex n = dynamic_leaves_[leaf];
        const vec3 c = nodes_[n].pos;
        const double r = nodes_[n].radius;
        const double ax = static_cast<double>(origin.x) - c.x;
        const double ay = static_cast<double>(origin.y) - c.y;
        const double az = static_cast<double>(origin.z) - c.z;
        const double t2 = (az * dir.z + ay * dir.y + ax * dir.x) * 2.0;
        const double disc = t2 * t2 - ((ax * ax + ay * ay + az * az) - r * r) * 4.0;
        if (!(disc >= 0.0)) return best;
        const double s = std::sqrt(disc);
        const double t = (-t2 - s) * 0.5;
        if (!(t > 0.0) || t > static_cast<double>(best)) return best;
        DynamicHit h;
        h.node = n;
        h.t = static_cast<float>(t);
        h.point = origin + dir * h.t;
        hit = h;
        return h.t;
    });
    return hit;
}

void NavMesh::link_objects(const NavWorld& world, Diagnostics* diag) {
    for (NavNode& n : nodes_) {
        n.object_handles.clear();
        for (const std::string& name : n.objects) {
            const uint32_t h = world.find_object(name);
            if (h == kNoObject) {
                add(diag, n.line, "nav.object", "Weltobjekt fehlt: " + name);
                continue;
            }
            // obj_link_pair_48ad00 verknüpft dasselbe Paar nur einmal.
            if (std::find(n.object_handles.begin(), n.object_handles.end(), h) == n.object_handles.end()) {
                n.object_handles.push_back(h);
            }
        }
    }
}

}  // namespace restta::nav

// Kartendatei terrain.ter und dobjsample.dat (Schnittstelle und Belege in world/terrain_file.h).
//
// Lesen feldweise über BinaryReader in Rohsätze, deren Größe per static_assert an der Dateigröße hängt; danach
// Umrechnung in Meter und Engine-Matrizen. Reihenfolge der Blöcke und Einträge wie im Original: Die POW-Ketten
// (pow_read_chunk_header_54c960 STTA 0x54c960, chain_find_link in chain_find_by_key_54cc50 STTA 0x54cc50) verbinden
// Blöcke und Einträge gleicher Kennung in Dateireihenfolge.
//
// ABWEICHUNG (allgemein): Das Original prüft keine Länge und keinen Index der Datei; Höhen, Zellwerte, Eckpunktfarben,
// Teilindizes und Knoten werden ungeprüft gelesen bzw. geschrieben. Hier ist alles gegen die Längen der Einträge
// geprüft. Was das Ergebnis unbrauchbar macht, ist ein Fehler, alles andere eine Diagnose (Kopf von terrain_file.h).
#include "world/terrain_file.h"

#include "core/binary.h"
#include "data/pow.h"
#include "data/scan.h"
#include "world/object_class_table.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <map>
#include <utility>

namespace restta::world {
namespace {

// ---------------------------------------------------------------- Rohsätze

struct RawTeri {
    char exporter_path[16];       // +0x00, ohne Bedeutung
    uint32_t level;               // +0x10
    uint32_t cells_x;             // +0x14
    uint32_t cells_y;             // +0x18
    uint32_t step_cm;             // +0x1c
    int32_t offset_cm[3];         // +0x20
    uint32_t terrain_materials;   // +0x2c
};
static_assert(sizeof(RawTeri) == kTeriSize);

struct RawMatsHeader {
    uint32_t id;                  // +0x00
    char name[64];                // +0x04
    uint32_t values[6];           // +0x44
    uint32_t texture_count;       // +0x5c
};
static_assert(sizeof(RawMatsHeader) == kMatsHeaderSize);

struct RawTextureRef {
    int32_t kind;                 // +0x00
    char path[256];               // +0x04
};
static_assert(sizeof(RawTextureRef) == kMatsTextureRefSize);

struct RawFobjHeader {
    char model[20];               // +0x00
    char class_name[20];          // +0x14
    uint32_t key;                 // +0x28
    uint32_t part_count;          // +0x2c
    uint32_t part_index;          // +0x30
    uint32_t unknown_34;          // +0x34
    uint32_t unknown_38;          // +0x38
    uint8_t unknown_3c[16];       // +0x3c, nicht initialisiert im Exporter
    uint32_t vertex_count;        // +0x4c
    uint32_t face_count;          // +0x50
    uint32_t indices_per_face;    // +0x54
    uint32_t uv_sets;             // +0x58
    uint32_t node_count;          // +0x5c
    float part_sphere[4];         // +0x60
    float model_sphere[4];        // +0x70
};
static_assert(sizeof(RawFobjHeader) == kFobjHeaderSize);

struct RawVertex {
    float pos[3];
    float uv[2];                  // ein UV-Satz
};
static_assert(sizeof(RawVertex) == 20);

struct RawFace {
    int32_t material;
    float normal[3];
    uint32_t flags;
    uint32_t index[3];            // drei Indizes je Fläche
};
static_assert(sizeof(RawFace) == kFobjFaceBaseSize + 3 * 4);

struct RawNode {
    int32_t self;
    int32_t face;
    float center[3];
    float radius;
    int32_t parent;
    int32_t child[2];
};
static_assert(sizeof(RawNode) == kFobjNodeSize);

struct RawFobiHeader {
    char name[20];                // +0x00
    char class_name[20];          // +0x14
    uint32_t key;                 // +0x28
    uint32_t part_count;          // +0x2c
    uint32_t id;                  // +0x30
    float to_world[16];           // +0x34
    float to_local[16];           // +0x74
};
static_assert(sizeof(RawFobiHeader) == kFobiHeaderSize);

// ---------------------------------------------------------------- Lesen der Rohsätze (feldweise)

void read_chars(BinaryReader& r, char* dst, size_t n) {
    for (size_t i = 0; i < n; ++i) dst[i] = static_cast<char>(r.u8());
}
void read_floats(BinaryReader& r, float* dst, size_t n) {
    for (size_t i = 0; i < n; ++i) dst[i] = r.f32();
}

RawTeri read_teri(BinaryReader& r) {
    RawTeri t{};
    read_chars(r, t.exporter_path, sizeof t.exporter_path);
    t.level = r.u32();
    t.cells_x = r.u32();
    t.cells_y = r.u32();
    t.step_cm = r.u32();
    for (int32_t& o : t.offset_cm) o = r.i32();
    t.terrain_materials = r.u32();
    return t;
}

RawMatsHeader read_mats(BinaryReader& r) {
    RawMatsHeader m{};
    m.id = r.u32();
    read_chars(r, m.name, sizeof m.name);
    for (uint32_t& v : m.values) v = r.u32();
    m.texture_count = r.u32();
    return m;
}

RawTextureRef read_texture_ref(BinaryReader& r) {
    RawTextureRef t{};
    t.kind = r.i32();
    read_chars(r, t.path, sizeof t.path);
    return t;
}

RawFobjHeader read_fobj(BinaryReader& r) {
    RawFobjHeader h{};
    read_chars(r, h.model, sizeof h.model);
    read_chars(r, h.class_name, sizeof h.class_name);
    h.key = r.u32();
    h.part_count = r.u32();
    h.part_index = r.u32();
    h.unknown_34 = r.u32();
    h.unknown_38 = r.u32();
    for (uint8_t& b : h.unknown_3c) b = r.u8();
    h.vertex_count = r.u32();
    h.face_count = r.u32();
    h.indices_per_face = r.u32();
    h.uv_sets = r.u32();
    h.node_count = r.u32();
    read_floats(r, h.part_sphere, 4);
    read_floats(r, h.model_sphere, 4);
    return h;
}

RawVertex read_vertex(BinaryReader& r) {
    RawVertex v{};
    read_floats(r, v.pos, 3);
    read_floats(r, v.uv, 2);
    return v;
}

RawFace read_face(BinaryReader& r) {
    RawFace f{};
    f.material = r.i32();
    read_floats(r, f.normal, 3);
    f.flags = r.u32();
    for (uint32_t& i : f.index) i = r.u32();
    return f;
}

RawNode read_node(BinaryReader& r) {
    RawNode n{};
    n.self = r.i32();
    n.face = r.i32();
    read_floats(r, n.center, 3);
    n.radius = r.f32();
    n.parent = r.i32();
    n.child[0] = r.i32();
    n.child[1] = r.i32();
    return n;
}

RawFobiHeader read_fobi(BinaryReader& r) {
    RawFobiHeader h{};
    read_chars(r, h.name, sizeof h.name);
    read_chars(r, h.class_name, sizeof h.class_name);
    h.key = r.u32();
    h.part_count = r.u32();
    h.id = r.u32();
    read_floats(r, h.to_world, 16);
    read_floats(r, h.to_local, 16);
    return h;
}

// ---------------------------------------------------------------- Hilfen

// char[n] bis zum ersten Nullbyte (wie strncpy_nullsafe_545400 mit Länge n).
template <size_t N>
std::string field_text(const char (&s)[N]) {
    size_t len = 0;
    while (len < N && s[len] != '\0') ++len;
    return std::string(s, len);
}

vec3 sphere_center_m(const float (&s)[4]) { return {cm_to_m(s[0]), cm_to_m(s[1]), cm_to_m(s[2])}; }
Sphere sphere_m(const float (&s)[4]) { return {sphere_center_m(s), cm_to_m(s[3])}; }

void note(Diagnostics* diag, std::string code, std::string text) {
    if (diag) diag->push_back({0, std::move(code), std::move(text)});
}

const char* const kFormat = "terrain.ter";

// Noch n Byte im Leser (n 64 Bit, damit Zahlen aus der Datei unter Win32 nicht überlaufen).
bool has_bytes(const BinaryReader& r, uint64_t n) { return n <= r.remaining(); }

const data::PowEntry* first_entry(const data::PowBlock& b, std::string_view tag) {
    for (const data::PowEntry& e : b.entries)
        if (fourcc_is(e.tag, tag)) return &e;
    return nullptr;
}

// Grenzen der Orthonormalprüfung basis_orthonormal_check_53d470 STTA 0x53d470 und der Achsprüfung in fn_546480.
constexpr float kBasisMax = 1.0001f;           // 0x55ca08
constexpr float kBasisMin = -1.0001f;          // 0x55ca04
constexpr float kDotMax = 0.0001f;             // 0x55c474
constexpr float kDotMin = -0.0001f;            // 0x55ca00
constexpr float kTripleMin = 0.9999f;          // 0x55c9fc
constexpr float kTripleNegMax = -0.9999f;      // 0x55c9f8
constexpr float kAxisSpread = 0.1f;            // 0x55c33c
static_assert(std::bit_cast<uint32_t>(kBasisMax) == 0x3f800347u);
static_assert(std::bit_cast<uint32_t>(kBasisMin) == 0xbf800347u);
static_assert(std::bit_cast<uint32_t>(kDotMax) == 0x38d1b717u);
static_assert(std::bit_cast<uint32_t>(kDotMin) == 0xb8d1b717u);
static_assert(std::bit_cast<uint32_t>(kTripleMin) == 0x3f7ff972u);
static_assert(std::bit_cast<uint32_t>(kTripleNegMax) == 0xbf7ff972u);
static_assert(std::bit_cast<uint32_t>(kAxisSpread) == 0x3dcccccdu);

// Zeile i der Dateimatrix (Zeilenvektor-Form) = Spalte i der Engine-Matrix, im Speicher dieselben drei Werte.
vec3 file_row(const mat4& m, int i) { return {m.m[i * 4 + 0], m.m[i * 4 + 1], m.m[i * 4 + 2]}; }
float dot3(vec3 a, vec3 b) { return (a.x * b.x + a.y * b.y) + a.z * b.z; }

// basis_orthonormal_check_53d470: alle neun Werte in [-1.0001, 1.0001], paarweise Skalarprodukte der Zeilen in
// [-0.0001, 0.0001], Spatprodukte (positiv) in [0.9999, 1.0001] bzw. (sonst) in [-1.0001, -0.9999].
bool basis_orthonormal(const mat4& m) {
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            const float v = m.m[i * 4 + j];
            if (v > kBasisMax || !(v >= kBasisMin)) return false;
        }
    }
    const vec3 r0 = file_row(m, 0), r1 = file_row(m, 1), r2 = file_row(m, 2);
    auto dot_ok = [](float d) { return !(d > kDotMax) && d >= kDotMin; };
    auto triple_ok = [](float d) {
        if (!(d > 0.0f)) return !(d > kTripleNegMax) && d >= kBasisMin;
        return !(d > kBasisMax) && d >= kTripleMin;
    };
    if (!dot_ok(dot3(r0, r1)) || !dot_ok(dot3(r1, r2)) || !dot_ok(dot3(r2, r0))) return false;
    return triple_ok(dot3(cross(r0, r1), r2)) && triple_ok(dot3(cross(r1, r2), r0)) &&
           triple_ok(dot3(cross(r2, r0), r1));
}

struct AxisLengths {
    float max = 0.0f;
    float min = 0.0f;
};

// Achslängen wie fn_546480 (x87_axis_minmax_w194 im Nachbau): max nur bei echt größer, min beim ersten Wert
// (min == 0 oder NaN) und danach bei kleiner oder NaN.
AxisLengths axis_lengths(const mat4& m) {
    AxisLengths a;
    for (int i = 0; i < 3; ++i) {
        const vec3 r = file_row(m, i);
        const float len = std::sqrt((r.x * r.x + r.y * r.y) + r.z * r.z);
        if (len > a.max) a.max = len;
        if (a.min == 0.0f || std::isnan(a.min)) {
            a.min = len;
        } else if (len < a.min || std::isnan(len)) {
            a.min = len;
        }
    }
    return a;
}

// ---------------------------------------------------------------- Blöcke

Status read_terrain(const data::PowFile& pow, TerrainFile& t, Diagnostics* diag) {
    // fn_545d60: erster TERR-Block mit TERI, darin TZFD und TSUR.
    const data::PowBlock* terr = nullptr;
    const data::PowEntry* teri = nullptr;
    for (const data::PowBlock* b : pow.find("TERR")) {
        teri = first_entry(*b, "TERI");
        if (teri) {
            terr = b;
            break;
        }
    }
    if (!teri) return Error{"terrain.ter: kein TERR-Block mit TERI (Fail to find the terrain, 0x5ad530)"};

    BinaryReader ri(pow.data(*teri));
    const RawTeri raw = read_teri(ri);
    if (!ri.ok()) return Error{"terrain.ter: TERI kürzer als 0x30 Byte"};
    t.level = raw.level;
    t.cells_x = raw.cells_x;
    t.cells_y = raw.cells_y;
    t.step = cm_to_m(static_cast<float>(raw.step_cm));  // fn_544720: desc+0xc mal 0.01
    t.offset = {cm_to_m(static_cast<float>(raw.offset_cm[0])), cm_to_m(static_cast<float>(raw.offset_cm[1])),
                cm_to_m(static_cast<float>(raw.offset_cm[2]))};
    t.terrain_materials = raw.terrain_materials;
    if (raw.level != 2)
        note(diag, kFormat,
             "TERI+0x10: Unterteilungsstufe " + std::to_string(raw.level) +
                 " statt 2; das Gitter nimmt wie fn_544720 immer 4 Schritte je Zelle");

    const uint64_t points = (uint64_t{raw.cells_x} * kStepsPerCell + 1) * (uint64_t{raw.cells_y} * kStepsPerCell + 1);
    const uint64_t cells = uint64_t{raw.cells_x} * raw.cells_y;

    // TZFD: u32 Anzahl, dann Höhen in cm, x innen.
    const data::PowEntry* tzfd = first_entry(*terr, "TZFD");
    if (!tzfd) return Error{"terrain.ter: TERR ohne TZFD"};
    BinaryReader rz(pow.data(*tzfd));
    const uint32_t nz = rz.u32();
    if (!rz.ok() || nz != points)
        return Error{"terrain.ter: TZFD hat " + std::to_string(nz) + " Höhen statt " + std::to_string(points)};
    if (!has_bytes(rz, uint64_t{nz} * 4)) return Error{"terrain.ter: TZFD kürzer als seine Anzahl"};
    t.heights.resize(nz);
    for (float& h : t.heights) h = cm_to_m(rz.f32());  // fn_544720: TZFD[k] mal 0.01

    // TSUR: Kopf 0x18 (Anzahl bei +0x14), dann je Zelle ein u32.
    const data::PowEntry* tsur = first_entry(*terr, "TSUR");
    if (!tsur) return Error{"terrain.ter: TERR ohne TSUR"};
    BinaryReader rs(pow.data(*tsur));
    rs.skip(0x14);
    const uint32_t ns = rs.u32();
    if (!rs.ok() || ns != cells)
        return Error{"terrain.ter: TSUR hat " + std::to_string(ns) + " Zellen statt " + std::to_string(cells)};
    if (!has_bytes(rs, uint64_t{ns} * 4)) return Error{"terrain.ter: TSUR kürzer als seine Anzahl"};
    t.surface.resize(ns);
    for (uint32_t& s : t.surface) s = rs.u32();
    return Ok{};
}

void read_materials(const data::PowFile& pow, std::vector<Material>& out, Diagnostics* diag) {
    // fn_545d60 und fn_546480 lesen die MATS des ersten MATF-Blocks.
    const auto blocks = pow.find("MATF");
    if (blocks.empty()) {
        note(diag, kFormat, "kein MATF-Block");
        return;
    }
    if (blocks.size() > 1) note(diag, kFormat, "mehr als ein MATF-Block, gelesen wird nur der erste");
    for (const data::PowEntry& e : blocks.front()->entries) {
        if (!fourcc_is(e.tag, "MATS")) continue;
        Material m;
        BinaryReader r(pow.data(e));
        const RawMatsHeader h = read_mats(r);
        if (!r.ok()) {
            // ABWEICHUNG: Das Original kopiert ungeprüft; hier bleibt der Platz leer, damit Indizes stimmen.
            note(diag, kFormat, "MATS " + std::to_string(out.size()) + " kürzer als 0x60 Byte");
            out.push_back(std::move(m));
            continue;
        }
        m.id = h.id;
        m.name = field_text(h.name);
        for (size_t i = 0; i < 6; ++i) m.values[i] = h.values[i];
        m.texture_count = h.texture_count;
        if (!has_bytes(r, uint64_t{h.texture_count} * kMatsTextureRefSize))
            note(diag, kFormat,
                 "MATS " + std::to_string(out.size()) + " (" + m.name + ") kürzer als ihre " +
                     std::to_string(h.texture_count) + " Texturverweise");
        else if (r.remaining() != uint64_t{h.texture_count} * kMatsTextureRefSize)
            note(diag, kFormat, "MATS " + std::to_string(out.size()) + " (" + m.name + ") länger als 0x60 + k · 0x104");
        if (h.texture_count > 0) {
            // ORIGINAL: nur der erste Verweis (im Original 0x108 Byte ab +0x60), siehe terrain_file.h.
            const RawTextureRef ref = read_texture_ref(r);
            if (r.ok()) {
                m.texture_kind = ref.kind;
                m.texture = field_text(ref.path);
            } else {
                m.texture_count = 0;
            }
        }
        out.push_back(std::move(m));
    }
}

void check_surface(const TerrainFile& t, const std::vector<Material>& mats, Diagnostics* diag) {
    if (t.terrain_materials > mats.size())
        note(diag, kFormat,
             "TERI+0x2c nennt " + std::to_string(t.terrain_materials) + " Terrainmaterialien, MATF hat " +
                 std::to_string(mats.size()));
    std::map<uint32_t, uint32_t> bad;  // Index -> Zahl der Zellen
    for (const uint32_t v : t.surface) {
        const uint32_t idx = surface_material(v);
        if (idx >= t.terrain_materials || idx >= mats.size() || !mats[idx].has_texture()) ++bad[idx];
    }
    for (const auto& [idx, n] : bad) {
        // fn_545d60: ohne Textur "POW ERROR: The terrain pow file [%s] has a missing texture!!!" (0x5ad4d0) und das
        // zuletzt geladene Handle. ABWEICHUNG: Ein Index außerhalb der Tabelle (n Einträge) liest im Original
        // außerhalb; hier ist er dieselbe Diagnose.
        note(diag, "0x5ad4d0",
             "Terrainmaterial " + std::to_string(idx) + " ohne Textur oder außerhalb der Tabelle (" +
                 std::to_string(n) + " Zellen)");
    }
}

// Daten eines FOBJ ab +0x80 in den Teil; false (mit Diagnose), wenn der Teil unbrauchbar ist.
bool read_part_data(BinaryReader& r, const RawFobjHeader& h, size_t entry_size, ModelPart& p, const std::string& who,
                    Diagnostics* diag) {
    if (h.indices_per_face != 3 || h.uv_sets != 1) {
        // ABWEICHUNG: model_data_load_546210 liest Fächer beliebiger Länge und schreibt bei mehr als einem UV-Satz
        // über den 0x14-Byte-Eckpunkt hinaus. In allen Dateien sind es 3 Indizes und ein UV-Satz.
        note(diag, kFormat,
             who + ": " + std::to_string(h.indices_per_face) + " Indizes je Fläche, " + std::to_string(h.uv_sets) +
                 " UV-Sätze (erwartet 3 und 1), Teil übergangen");
        return false;
    }
    const uint64_t need = kFobjHeaderSize + uint64_t{h.vertex_count} * (sizeof(RawVertex) + 12) +
                          uint64_t{h.face_count} * sizeof(RawFace) + uint64_t{h.node_count} * kFobjNodeSize;
    if (need != entry_size)
        note(diag, kFormat,
             who + ": Länge " + std::to_string(entry_size) + " statt " + std::to_string(need) + " nach der Formel");
    if (need > entry_size) return false;

    p.vertices.resize(h.vertex_count);
    for (ModelVertex& v : p.vertices) {
        const RawVertex rv = read_vertex(r);
        v.pos = {cm_to_m(rv.pos[0]), cm_to_m(rv.pos[1]), cm_to_m(rv.pos[2])};
        v.uv = {rv.uv[0], rv.uv[1]};
    }
    p.normals.resize(h.vertex_count);
    for (vec3& n : p.normals) {
        float f[3];
        read_floats(r, f, 3);
        n = {f[0], f[1], f[2]};
    }
    p.faces.resize(h.face_count);
    bool faces_ok = true;
    for (ModelFace& f : p.faces) {
        const RawFace rf = read_face(r);
        f.material = rf.material;
        f.normal = {rf.normal[0], rf.normal[1], rf.normal[2]};
        f.flags = rf.flags;
        for (size_t i = 0; i < 3; ++i) {
            f.index[i] = rf.index[i];
            if (rf.index[i] >= h.vertex_count) faces_ok = false;
        }
    }
    if (!faces_ok) {
        // ABWEICHUNG: Das Original liest mit solchen Indizes außerhalb der Eckpunkte.
        note(diag, kFormat, who + ": Eckpunktindex außerhalb, Teil übergangen");
        return false;
    }
    p.nodes.resize(h.node_count);
    bool nodes_ok = true;
    for (size_t i = 0; i < p.nodes.size(); ++i) {
        const RawNode rn = read_node(r);
        ModelNode& n = p.nodes[i];
        n.self = rn.self;
        n.face = rn.face;
        n.sphere = {{cm_to_m(rn.center[0]), cm_to_m(rn.center[1]), cm_to_m(rn.center[2])}, cm_to_m(rn.radius)};
        n.parent = rn.parent;
        n.child[0] = rn.child[0];
        n.child[1] = rn.child[1];
        // Strahllauf (bsp_ray_walk_548dc0) braucht: Fläche -1 oder gültig, Kinder -1 oder vor dem Knoten
        // (garantiert, dass der Lauf endet; Wurzel ist der letzte Knoten).
        if (n.face < -1 || n.face >= static_cast<int64_t>(h.face_count)) nodes_ok = false;
        for (const int32_t c : n.child)
            if (c < -1 || c >= static_cast<int64_t>(i)) nodes_ok = false;
    }
    if (!nodes_ok) {
        // ABWEICHUNG: Das Original folgt den Indizes ungeprüft (Absturz oder endloser Lauf). Ohne Knoten gibt es
        // für diesen Teil keinen Strahltreffer.
        note(diag, kFormat, who + ": Kugelbaum mit ungültigem Index, Strahltest für diesen Teil aus");
        p.nodes.clear();
    }
    return r.ok();
}

// Instanzfarben: je Teil nv u32 ab +0xb4 (fn_546480 nach Instanz +0xc4).
void read_instance_colours(BinaryReader& r, const RawFobiHeader& h, const Model& m, Instance& inst,
                           const std::string& who, Diagnostics* diag) {
    uint32_t parts = h.part_count;
    if (parts > m.parts.size()) {
        // ABWEICHUNG: Das Original liest die Eckpunktzahl hinter dem Feld der Modellteile.
        note(diag, kFormat,
             who + ": " + std::to_string(h.part_count) + " Teile, das Modell hat " + std::to_string(m.parts.size()));
        parts = static_cast<uint32_t>(m.parts.size());
    }
    uint64_t need = 0;
    for (uint32_t k = 0; k < parts; ++k) need += m.parts[k].vertices.size();
    if (!has_bytes(r, need * 4)) {
        // ABWEICHUNG: Das Original kopiert ungeprüft weiter; fehlende Farben sind hier 0.
        note(diag, kFormat, who + ": FOBI kürzer als 0xb4 + 4 · Summe der Eckpunkte");
    } else if (r.remaining() != need * 4) {
        note(diag, kFormat, who + ": FOBI länger als 0xb4 + 4 · Summe der Eckpunkte");
    }
    inst.colours.resize(parts);
    for (uint32_t k = 0; k < parts; ++k) {
        auto& c = inst.colours[k];
        c.resize(m.parts[k].vertices.size());
        for (uint32_t& v : c) v = r.has(4) ? r.u32() : 0u;
    }
}

void read_features(const data::PowFile& pow, MapFile& map, Diagnostics* diag) {
    // fn_546480: je FOBF-Block erst alle FOBJ (Modell suchen oder anlegen, Teil laden), dann alle FOBI; eine FOBI
    // gehört zum Modell des zuletzt gelesenen FOBJ.
    int64_t current = -1;
    for (const data::PowBlock* block : pow.find("FOBF")) {
        for (const data::PowEntry& e : block->entries) {
            if (!fourcc_is(e.tag, "FOBJ")) continue;
            const std::span<const uint8_t> d = pow.data(e);
            BinaryReader r(d);
            const RawFobjHeader h = read_fobj(r);
            if (!r.ok()) {
                note(diag, kFormat, "FOBJ kürzer als 0x80 Byte");
                continue;
            }
            const std::string name = field_text(h.model);
            const std::string cls = field_text(h.class_name);
            const std::string who = "FOBJ " + name + " (" + cls + ") Teil " + std::to_string(h.part_index);
            // list_e4_find_slot_546140: Modell mit gleichem Paar aus Namen und Klasse (strncmp, 20 Zeichen).
            int64_t idx = -1;
            for (size_t i = 0; i < map.models.size(); ++i) {
                if (map.models[i].name == name && map.models[i].class_name == cls) {
                    idx = static_cast<int64_t>(i);
                    break;
                }
            }
            if (idx < 0) {
                if (map.models.size() >= kMaxModels) {
                    // fn_546480 bricht bei voller Tabelle das ganze Lesen der Kartenobjekte ab.
                    note(diag, kFormat, "mehr als 500 Modelle, Rest der Kartenobjekte übergangen (" + who + ")");
                    return;
                }
                Model m;
                m.name = name;
                m.class_name = cls;
                m.key = h.key;
                m.bounds = sphere_m(h.model_sphere);
                m.parts.resize(h.part_count);
                for (uint32_t k = 0; k < h.part_count; ++k) m.parts[k].index = k;
                map.models.push_back(std::move(m));
                idx = static_cast<int64_t>(map.models.size()) - 1;
            }
            current = idx;
            Model& model = map.models[static_cast<size_t>(idx)];
            if (h.part_index >= model.parts.size()) {
                // ABWEICHUNG: Das Original schreibt hinter das Feld der Teile.
                note(diag, kFormat, who + ": Teilindex außerhalb von " + std::to_string(model.parts.size()));
                continue;
            }
            ModelPart& p = model.parts[h.part_index];
            if (p.loaded) note(diag, kFormat, who + ": Teil doppelt, der letzte gilt");
            p = ModelPart{};
            p.index = h.part_index;
            p.unknown_34 = h.unknown_34;
            p.bounds = sphere_m(h.part_sphere);
            p.loaded = read_part_data(r, h, d.size(), p, who, diag);
            if (!p.loaded) {
                p = ModelPart{};
                p.index = h.part_index;
            }
        }
        for (const data::PowEntry& e : block->entries) {
            if (!fourcc_is(e.tag, "FOBI")) continue;
            BinaryReader r(pow.data(e));
            const RawFobiHeader h = read_fobi(r);
            if (!r.ok()) {
                note(diag, kFormat, "FOBI kürzer als 0xb4 Byte");
                continue;
            }
            Instance inst;
            inst.name = field_text(h.name);
            inst.class_name = field_text(h.class_name);
            inst.key = h.key;
            inst.id = h.id;
            const std::string who = "FOBI " + inst.name + " (Instance ID = " + std::to_string(h.id) + ")";
            if (current < 0) {
                // ABWEICHUNG: Ohne vorheriges FOBJ nimmt das Original den leeren Eintrag 0 der Modelltabelle.
                note(diag, kFormat, who + ": kein FOBJ davor, Instanz übergangen");
                continue;
            }
            inst.model = static_cast<uint32_t>(current);
            inst.to_world = matrix_from_file(h.to_world);
            inst.to_local = matrix_from_file(h.to_local);
            const Model& model = map.models[inst.model];
            // fn_546480: größte Achslänge als Skalierung (+0xac), 1 bei 0; Achsen um mehr als 0.1 verschieden und
            // nicht orthonormale Basis werden nur gemeldet.
            const AxisLengths ax = axis_lengths(inst.to_world);
            if (std::fabs(ax.min - ax.max) > kAxisSpread)
                note(diag, "0x5ad5e0",
                     "Feature instance has independent axis scaling [" + model.name + "], class [" + model.class_name +
                         "]");
            inst.scale = (ax.max < 0.0f || ax.max > 0.0f) ? ax.max : 1.0f;
            if (!basis_orthonormal(inst.to_world))
                note(diag, "0x5ad57c", "Feature object matrix not normalise (X-form!!): " + who);
            read_instance_colours(r, h, model, inst, who, diag);
            map.instances.push_back(std::move(inst));
        }
    }
}

}  // namespace

// ---------------------------------------------------------------- dobjsample.dat

Result<PointSamples> parse_point_samples(std::span<const uint8_t> bytes, Diagnostics* diag) {
    // fscanf(f, " %d %d ", &w, &h) mit "rb" (0x5853cc, 0x560a74 in terrain_load_4efc80); w und h sind vorher 0.
    const std::string_view text(reinterpret_cast<const char*>(bytes.data()), bytes.size());
    data::Scanner sc(text);
    int32_t w = 0, h = 0;
    sc.space().i32(w).space().i32(h).space();
    if (sc.fields() < 2)
        note(diag, "dobjsample.dat", "Kopf \" %d %d \" nicht lesbar (" + std::to_string(sc.fields()) + " Werte)");
    PointSamples s;
    s.width = static_cast<uint32_t>(w);
    s.height = static_cast<uint32_t>(h);
    const size_t start = text.size() - sc.rest().size();
    s.rgb.assign(bytes.begin() + static_cast<std::ptrdiff_t>(start), bytes.end());
    return s;
}

std::vector<uint32_t> point_colours(const PointSamples& s, uint32_t points_x, uint32_t points_y) {
    // terrain_load_4efc80: Puffer mit Nullen für alle Gitterpunkte, gelesen werden min(Punkte, Breite·Höhe) Pixel
    // (fread liest bei kurzer Datei, was da ist). fn_544720: Pixel (min(x, w-1), min(y, h-1)), alles in uint32.
    const uint32_t points = points_x * points_y;
    uint32_t n = points;
    const uint32_t wh = s.height * s.width;
    if (!(n < wh)) n = wh;
    std::vector<uint8_t> buf(static_cast<size_t>(points) * 3, 0);
    const size_t copy = std::min(static_cast<size_t>(n) * 3, s.rgb.size());
    std::copy(s.rgb.begin(), s.rgb.begin() + static_cast<std::ptrdiff_t>(copy), buf.begin());

    std::vector<uint32_t> out(points);
    size_t k = 0;
    for (uint32_t y = 0; y < points_y; ++y) {
        for (uint32_t x = 0; x < points_x; ++x, ++k) {
            const uint32_t cx = x < s.width - 1 ? x : s.width - 1;
            const uint32_t cy = y < s.height - 1 ? y : s.height - 1;
            const uint32_t ci = (cy * s.width + cx) * 3;
            // ABWEICHUNG: Ist das Bild breiter als das Gitter, liest das Original hinter dem Puffer; hier schwarz.
            if (static_cast<size_t>(ci) + 2 >= buf.size()) {
                out[k] = kMissingPointColour;
                continue;
            }
            out[k] = 0xff000000u | (static_cast<uint32_t>(buf[ci]) << 16) | (static_cast<uint32_t>(buf[ci + 1]) << 8) |
                     buf[ci + 2];
        }
    }
    return out;
}

// ---------------------------------------------------------------- Karte

std::string map_path(std::string_view map, std::string_view file) {
    std::string p = "Export/Terrain/";
    p += map;
    p += '/';
    p += file;
    return p;
}

Result<MapFile> parse_terrain_ter(std::span<const uint8_t> bytes, Diagnostics* diag) {
    auto pow = data::PowFile::parse(std::vector<uint8_t>(bytes.begin(), bytes.end()));
    if (!pow) return Error{"terrain.ter: " + pow.error()};
    MapFile map;
    const Status st = read_terrain(*pow, map.terrain, diag);
    if (!st) return Error{st.error()};
    read_materials(*pow, map.materials, diag);
    check_surface(map.terrain, map.materials, diag);
    read_features(*pow, map, diag);
    bool tree = false;
    for (const Instance& i : map.instances)
        if (!files::iequals(map.models[i.model].class_name, "Sky")) tree = true;
    // terrain_load_4efc80: ohne Blatt scheitert sphere_tree_build_and_store_54a970, Abbruch 0x585394.
    if (!tree) return Error{"terrain.ter: keine Kartenobjekte (Fail to initialise the terrain feature tree, 0x585394)"};
    return map;
}

Result<MapFile> load_map_file(const files::FileSystem& fs, std::string_view map, Diagnostics* diag) {
    const std::string ter = map_path(map, "terrain.ter");
    const auto bytes = fs.read_all(ter);
    if (!bytes) return Error{"Fail to open terrain POW file [" + ter + "]! (0x5853fc)"};
    auto parsed = parse_terrain_ter(*bytes, diag);
    if (!parsed) return Error{ter + ": " + parsed.error()};
    MapFile out = parsed.take();
    out.map = std::string(map);
    const std::string dobj = map_path(map, "dobjsample.dat");
    const auto samples = fs.read_all(dobj);
    if (!samples) {
        note(diag, "dobjsample.dat", dobj + " fehlt, Gitterpunkte bekommen die Vorgabefarbe");
        return out;
    }
    const auto s = parse_point_samples(*samples, diag);
    out.terrain.sample_width = s->width;
    out.terrain.sample_height = s->height;
    out.terrain.colours = point_colours(*s, out.terrain.points_x(), out.terrain.points_y());
    return out;
}

// ---------------------------------------------------------------- Umwandlung

HeightfieldDesc heightfield_desc(const TerrainFile& t) {
    HeightfieldDesc d;
    d.cells_x = t.cells_x;
    d.cells_y = t.cells_y;
    d.step = t.step;
    d.offset = t.offset;
    d.heights = t.heights;
    d.colours = t.colours;
    d.surface = t.surface;
    return d;
}

float max_axis_length(const mat4& m) { return axis_lengths(m).max; }

Sphere instance_sphere(const Model& model, const Instance& inst) {
    // bounding_sphere_tree_build_54a750: vec3_transform(Instanz +0x2c, Modell +0x54), Radius +0xac mal Modell +0x60.
    const mat4& w = inst.to_world;
    const vec3 c = model.bounds.center;
    return {{c.x * w.at(0, 0) + c.y * w.at(0, 1) + c.z * w.at(0, 2) + w.at(0, 3),
             c.x * w.at(1, 0) + c.y * w.at(1, 1) + c.z * w.at(1, 2) + w.at(1, 3),
             c.x * w.at(2, 0) + c.y * w.at(2, 1) + c.z * w.at(2, 2) + w.at(2, 3)},
            inst.scale * model.bounds.radius};
}

InstanceLeaves instance_leaves(const MapFile& map, Diagnostics* diag) {
    InstanceLeaves out;
    std::vector<std::vector<uint32_t>> by_model(map.models.size());
    for (uint32_t i = 0; i < map.instances.size(); ++i) by_model[map.instances[i].model].push_back(i);
    for (size_t m = 0; m < map.models.size(); ++m) {
        const Model& model = map.models[m];
        const auto cls = find_object_class(model.class_name);
        // feature_class_lookup_4f2070 meldet zweimal, hier einmal je Modell.
        if (!cls) note(diag, "0x585790", "Feature object class [" + model.class_name + "] has no attributes set");
        const uint32_t mask = object_class_flags(model.class_name);
        for (const uint32_t i : by_model[m]) {
            // Himmel per strcmpi gegen "Sky" (0x5ad724), Klasse des Modells (+0x1c).
            if (files::iequals(model.class_name, "Sky")) {
                out.sky = static_cast<int32_t>(i);
                continue;
            }
            out.spheres.push_back(instance_sphere(model, map.instances[i]));
            out.masks.push_back(mask);
            out.instances.push_back(i);
        }
    }
    return out;
}

}  // namespace restta::world

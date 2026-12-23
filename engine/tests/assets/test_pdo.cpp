#include "pdo_writer.h"
#include "test.h"

#include "assets/anim_keys.h"
#include "assets/materials.h"
#include "assets/pdo.h"
#include "core/binary.h"
#include "core/files.h"

#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

using namespace restta;
using namespace restta::assets;

namespace {

using test::pdo::Writer;

// Feldlagen im selbst gebauten Minimalmodell, damit die Fehlertests gezielt Werte verbiegen können.
struct Layout {
    size_t anim_track_offset = 0;  // Animation 0, Feld +0x20
    size_t track0_offset = 0;      // Spurtabelle, Paar 0, Offset
    size_t level_node_offset = 0;  // Abschnitt 0, Feld +0x0c
    size_t node1 = 0;              // Knotensatz 1
    size_t triangle = 0;           // Dreieck von Knoten 1
};

void write_header(Writer& w) {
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

void write_animation(Writer& w, Layout& l) {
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

void write_level(Writer& w, Layout& l) {
    w.u32(2);  // Abschnitt: Knotenzahl
    w.u32(5);
    w.u32(0);
    l.level_node_offset = w.here();
    w.u32(0);
    w.set(l.level_node_offset, static_cast<uint32_t>(w.here()));
}

void write_nodes(Writer& w, Layout& l) {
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

void write_geometry(Writer& w, Layout& l) {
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
std::vector<uint8_t> minimal_model(Layout* layout = nullptr) {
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

bool ends_with_ci(const std::string& s, const char* suffix) {
    const std::string_view x(suffix);
    return s.size() >= x.size() && files::iequals(std::string_view(s).substr(s.size() - x.size()), x);
}

}  // namespace

TEST("assets: pdo Minimalmodell") {
    const auto file = minimal_model();
    auto r = parse_pdo(file);
    if (!r.ok()) test::fail(__FILE__, __LINE__, r.error());
    REQUIRE(r.ok());
    const PdoModel& m = *r;
    CHECK_EQ(m.name, std::string("probe"));
    CHECK_EQ(m.node_count, 2u);
    CHECK_EQ(m.unknown_24, 0x3f800000u);
    CHECK_EQ(m.flags_28, 1u);
    CHECK_EQ(m.radius, 2.0f);
    CHECK_EQ(m.extent.z, 3.0f);
    REQUIRE(m.animations.size() == 1);
    const PdoAnimation& a = m.animations[0];
    CHECK_EQ(a.name, std::string("idle"));
    CHECK_EQ(a.unknown_18, 30u);
    CHECK_EQ(a.length_ticks, 9600u);
    REQUIRE(a.tracks.size() == 2);
    REQUIRE(a.tracks[0].keys.size() == 2);
    CHECK_EQ(pos_index(a.tracks[0].keys[1]), 4u);
    CHECK_EQ(rot_index(a.tracks[0].keys[1]), 8u);
    CHECK(a.tracks[1].keys.empty());
    REQUIRE(m.levels.size() == 1);
    const PdoLevel& l = m.levels[0];
    CHECK_EQ(l.node_count, 2u);
    CHECK_EQ(l.unknown_04, 5u);
    REQUIRE(l.nodes.size() == 2);
    CHECK_EQ(l.nodes[0].name, std::string("Scene Root"));
    CHECK_EQ(l.nodes[0].parent, -1);
    CHECK_EQ(l.nodes[0].first_child, 1);
    CHECK_EQ(l.nodes[0].unknown_30, 0xffffffffu);
    CHECK_EQ(l.nodes[1].parent, 0);
    CHECK_EQ(l.nodes[1].first_child, -1);
    CHECK_EQ(l.nodes[1].kind, kNodeKindAttach);
    CHECK_EQ(l.nodes[1].bone, 1u);
    CHECK_EQ(l.nodes[1].raw[0x3c / 4], 0x100u);  // offenes Feld roh erhalten
    CHECK_EQ(std::bit_cast<float>(l.nodes[1].raw[0x78 / 4]), 4.0f);
    REQUIRE(l.nodes[1].vertices.size() == 3);
    CHECK_EQ(l.nodes[1].vertices[1].pos.x, 1.0f);
    CHECK_EQ(l.nodes[1].vertices[2].v, 1.0f);
    CHECK_EQ(l.nodes[1].vertices[0].unknown_18, 0x00ffffffu);
    CHECK_EQ(l.nodes[1].vertices[0].normal.z, 1.0f);
    REQUIRE(l.nodes[1].triangles.size() == 1);
    const PdoTriangle& t = l.nodes[1].triangles[0];
    CHECK_EQ(t.material, 17u);
    CHECK_EQ(t.flags, kTriDoubleSided);
    CHECK_EQ(t.v[2], 2u);

    CHECK(check_references(m, 5, 9, 18).ok());
    CHECK(!check_references(m, 4, 9, 18).ok());  // Position 4 außerhalb
    CHECK(!check_references(m, 5, 8, 18).ok());  // Drehung 8 außerhalb
    CHECK(!check_references(m, 5, 9, 17).ok());  // Material 17 außerhalb
}

TEST("assets: pdo apply_scale wie 0x5340e0") {
    auto r = parse_pdo(minimal_model());
    REQUIRE(r.ok());
    PdoModel m = r.take();
    apply_scale(m, 2.0f);
    CHECK_EQ(m.radius, 4.0f);
    CHECK_EQ(m.extent.y, 4.0f);
    CHECK_EQ(m.scale, 2.0f);
    const PdoVertex& v = m.levels[0].nodes[1].vertices[1];
    CHECK_EQ(v.pos.x, 2.0f);
    CHECK_EQ(v.pos.z, 1.0f);
    CHECK_EQ(v.normal.z, 1.0f);  // Normalen und UV bleiben
    CHECK_EQ(v.u, 1.0f);
}

TEST("assets: pdo Fehlerdateien") {
    Layout l;
    const auto good = minimal_model(&l);
    auto broken = [&](size_t at, uint32_t v) {
        auto f = good;
        store_le32(f.data() + at, v);
        return parse_pdo(f);
    };
    CHECK(!broken(l.anim_track_offset, 0x99).ok());                  // Spurtabelle an falscher Stelle
    CHECK(!broken(l.track0_offset, 0x10).ok());                      // Schlüssel an falscher Stelle
    CHECK(!broken(l.level_node_offset, 0).ok());                     // Knoten an falscher Stelle
    CHECK(!broken(l.node1 + 0x24, 2).ok());                          // Elternindex außerhalb
    CHECK(!broken(l.node1 + 0x64, 0).ok());                          // Eckpunkt-Offset falsch
    CHECK(!broken(l.triangle + 0x1c, 3).ok());                       // Eckpunktindex außerhalb
    CHECK(!broken(l.node1 + 0x34, 0x7fffffff).ok());                 // riesige Eckpunktzahl
    CHECK(!broken(0x18, 0xffffffffu).ok());                          // riesige Animationszahl
    CHECK(!broken(0x20, 0x10000000u).ok());                          // riesige Knotenzahl
    CHECK(!broken(0x1c, 2).ok());                                    // Abschnitt fehlt
    CHECK(!broken(0, static_cast<uint32_t>(good.size() + 4)).ok());  // Wort größer als die Datei
    CHECK(!broken(0, 0x30).ok());                                    // Kopf passt nicht ins Wort

    // Bytes zwischen Modellende und Längenwort: hier Fehler.
    auto padded = good;
    padded.resize(good.size() + 8, 0);
    store_le32(padded.data(), static_cast<uint32_t>(padded.size()));
    CHECK(!parse_pdo(padded).ok());
    // Bytes hinter dem Längenwort: unbeachtet wie im Original.
    auto trailing = good;
    trailing.push_back(0xcc);
    CHECK(parse_pdo(trailing).ok());
    // Abgeschnitten an jeder Stelle: nie ein Erfolg, nie ein Absturz.
    int ok_count = 0;
    for (size_t n = 0; n < good.size(); ++n) {
        std::vector<uint8_t> cut(good.begin(), good.begin() + static_cast<std::ptrdiff_t>(n));
        if (cut.size() >= 4) store_le32(cut.data(), static_cast<uint32_t>(cut.size()));
        if (parse_pdo(cut).ok()) ++ok_count;
    }
    CHECK_EQ(ok_count, 0);
}

namespace {

// Zählungen über alle Modelle der Installation.
struct PdoCounts {
    int files_total = 0, parsed = 0, bad_times = 0, bad_inv = 0, bad_level = 0;
    uint32_t max_pos = 0, max_rot = 0, max_mat = 0;
    size_t keys = 0;
};

// Schlüssel einer Spur: größte Indizes, Zeiten streng steigend, Kehrwert der Dauer.
void check_track(const PdoTrack& tr, const KeyPools& pools, PdoCounts& n) {
    n.keys += tr.keys.size();
    for (size_t i = 0; i < tr.keys.size(); ++i) {
        const uint32_t k = tr.keys[i];
        n.max_pos = pos_index(k) > n.max_pos ? pos_index(k) : n.max_pos;
        n.max_rot = rot_index(k) > n.max_rot ? rot_index(k) : n.max_rot;
        if (pos_index(k) >= pools.pos.size() || rot_index(k) >= pools.rot.size()) continue;
        const RotKey& cur = pools.rot[rot_index(k)];
        if (i + 1 >= tr.keys.size()) {
            if (cur.inv_duration != 0.0f) ++n.bad_inv;  // letzter Schlüssel: Kehrwert 0
            continue;
        }
        if (rot_index(tr.keys[i + 1]) >= pools.rot.size()) continue;
        const RotKey& next = pools.rot[rot_index(tr.keys[i + 1])];
        if (!(next.time > cur.time)) ++n.bad_times;  // Zeiten je Spur steigen streng
        const double expect = 1.0 / (static_cast<double>(next.time) - cur.time);
        if (std::fabs(cur.inv_duration - expect) > 1e-5 * std::fabs(expect)) ++n.bad_inv;
    }
}

// Gemeinsame Daten der Installation.
struct PdoShared {
    const files::FileSystem& fs;
    const KeyPools& pools;
    const MaterialNames& mats;
};

void check_installed_pdo(const PdoShared& shared, const std::string& name, PdoCounts& n) {
    const files::FileSystem& fs = shared.fs;
    const KeyPools& pools = shared.pools;
    const MaterialNames& mats = shared.mats;
    ++n.files_total;
    const auto file = fs.read_all("export/pows/" + name);
    REQUIRE(file.has_value());
    auto r = parse_pdo(*file);
    if (!r.ok()) {
        test::fail(__FILE__, __LINE__, name + ": " + r.error());
        return;
    }
    // Ende = Dateigröße = Längenwort (parse_pdo verlangt Ende = Wort).
    if (load_le32(file->data()) != file->size()) test::fail(__FILE__, __LINE__, name + ": Wort ungleich Dateigröße");
    const PdoModel& m = *r;
    auto refs = check_references(m, pools.pos.size(), pools.rot.size(), mats.paths.size());
    if (!refs.ok()) test::fail(__FILE__, __LINE__, name + ": " + refs.error());
    for (const PdoLevel& l : m.levels) {
        if (l.node_count != m.node_count) ++n.bad_level;
        for (const PdoNode& node : l.nodes)
            for (const PdoTriangle& t : node.triangles) n.max_mat = t.material > n.max_mat ? t.material : n.max_mat;
    }
    for (const PdoAnimation& a : m.animations) {
        for (const PdoTrack& tr : a.tracks) check_track(tr, pools, n);
    }
    ++n.parsed;
}

}  // namespace

TEST("assets: alle pdo der Installation") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    auto pools = load_key_pools(fs);
    REQUIRE(pools.ok());
    auto mats = load_materials(fs);
    REQUIRE(mats.ok());
    REQUIRE(pools->pos.size() == 6913);
    REQUIRE(pools->rot.size() == 44768);
    REQUIRE(mats->paths.size() == 407);

    const PdoShared shared{fs, *pools, *mats};
    PdoCounts n;
    for (const std::string& name : fs.list("export/pows")) {
        if (ends_with_ci(name, ".pdo")) check_installed_pdo(shared, name, n);
    }
    CHECK_EQ(n.files_total, 322);
    CHECK_EQ(n.parsed, 322);
    CHECK_EQ(n.bad_times, 0);
    CHECK_EQ(n.bad_inv, 0);
    CHECK_EQ(n.bad_level, 0);
    CHECK_EQ(n.max_pos, 6912u);  // jeder Pool passt genau
    CHECK_EQ(n.max_rot, 44767u);
    CHECK_EQ(n.max_mat, 406u);
    CHECK_EQ(n.keys, size_t{297995});
}

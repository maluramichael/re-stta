// Tests für gfx::ModelLibrary: erfundene Modelle im Temp-Ordner (aus Bytes gebaut), Attrappen für Textursuche und
// Low-Res-Schalter; mit RESTTA_DATA alle Modelle der Installation. Paket w5-modellbib.
#include "../assets/pdo_writer.h"
#include "test.h"

#include "assets/anim_keys.h"
#include "assets/materials.h"
#include "assets/pdo.h"
#include "core/binary.h"
#include "core/files.h"
#include "gfx/model_library.h"

#include <algorithm>
#include <bit>
#include <cstring>
#include <map>
#include <string>
#include <vector>

using namespace restta;
using namespace restta::gfx;

namespace {

using test::pdo::Writer;

void write_pdo_header(Writer& w, const char* name) {
    w.u32(0);
    w.name(name, assets::kPdoNameBytes);
    w.u32(1);
    w.u32(1);
    w.u32(2);
    w.f32(1.0f);
    w.u32(1);
    w.u32(0);
    w.u32(0);
    w.f32(1.5f);
    for (int i = 0; i < 3; ++i) w.f32(0.5f);
}

// Animation "idle" mit den Schlüsseln keys an Knoten 1.
void write_pdo_animation(Writer& w, const std::vector<uint32_t>& keys) {
    w.name("idle", assets::kPdoAnimationNameBytes);
    w.u32(30);
    w.u32(4800);
    const size_t track_at = w.here();
    w.u32(0);
    w.set(track_at, static_cast<uint32_t>(w.here()));
    w.u32(0);
    w.u32(0);
    w.u32(static_cast<uint32_t>(keys.size()));
    const size_t keys_at = w.here();
    w.u32(0);
    if (!keys.empty()) w.set(keys_at, static_cast<uint32_t>(w.here()));
    for (const uint32_t k : keys) w.u32(k);
}

// Abschnitt mit Wurzel und Knoten "Body"; Rückgabe: Lage des Knotensatzes 1.
size_t write_pdo_level(Writer& w, size_t triangles) {
    w.u32(2);
    w.u32(1);
    w.u32(0);
    const size_t level_at = w.here();
    w.u32(0);
    w.set(level_at, static_cast<uint32_t>(w.here()));
    size_t body = 0;
    for (int j = 0; j < 2; ++j) {
        body = w.here();
        w.u32(j == 0 ? 1 : 0);
        w.u32(static_cast<uint32_t>(j));
        w.u32(0);
        w.name(j == 0 ? "Scene Root" : "Body", assets::kPdoNodeNameBytes);
        for (int k = 0; k < 5; ++k) w.u32(0);
        w.u32(j == 0 ? 0 : 3);
        w.u32(j == 0 ? 0 : static_cast<uint32_t>(triangles));
        for (int k = 0; k < 16; ++k) w.u32(0);  // +0x3c..+0x78
    }
    return body;
}

// Ecken (0,0,0), (1,0,0), (0,1,0) und ein Dreieck je Material am Knotensatz body.
void write_pdo_geometry(Writer& w, size_t body, const std::vector<uint32_t>& materials) {
    w.set(body + 0x64, static_cast<uint32_t>(w.here()));
    const float corners[3][2] = {{0, 0}, {1, 0}, {0, 1}};
    for (const auto& c : corners) {
        w.f32s({c[0], c[1], 0.0f});  // Lage
        w.f32s({0.0f, 0.0f, 1.0f});  // Normale
        w.u32(0x00ffffff);
        w.f32s({c[0], c[1]});  // UV
    }
    if (!materials.empty()) w.set(body + 0x68, static_cast<uint32_t>(w.here()));
    for (const uint32_t m : materials) {
        w.u32(m);
        w.f32s({0.0f, 0.0f, 1.0f});
        w.u32(0);
        w.u32(0);
        w.u32(1);
        w.u32(2);
        w.u32(0);
    }
}

// Modell "name": Wurzel und ein Knoten mit einem Dreieck je Eintrag in materials (Ecken (0,0,0), (1,0,0), (0,1,0)),
// eine Animation mit den gepackten Schlüsseln keys an Knoten 1.
std::vector<uint8_t> build_pdo(const char* name, const std::vector<uint32_t>& materials,
                               const std::vector<uint32_t>& keys = {}) {
    Writer w;
    write_pdo_header(w, name);
    write_pdo_animation(w, keys);
    const size_t body = write_pdo_level(w, materials.size());
    write_pdo_geometry(w, body, materials);
    w.set(0, static_cast<uint32_t>(w.here()));
    return w.b;
}

// Datei mit Längenwort und count Sätzen zu record Byte (Inhalt 0).
std::vector<uint8_t> sized_file(size_t count, size_t record) {
    std::vector<uint8_t> b(4 + count * record, 0);
    store_le32(b.data(), static_cast<uint32_t>(b.size()));
    return b;
}

assets::MaterialNames fake_materials(size_t n) {
    assets::MaterialNames m;
    for (size_t i = 0; i < n; ++i) m.paths.push_back("EXPORT/Pows/tsource\\mat" + std::to_string(i) + ".ppm");
    return m;
}

assets::KeyPools fake_pools(size_t pos, size_t rot) {
    assets::KeyPools p;
    p.pos.resize(pos);
    p.rot.resize(rot);
    return p;
}

// Attrappe der Textursuche: merkt sich jede Anfrage, Kennungen ab 1 je neuem Namen. Mit files nur für Pfade, die es
// dort gibt (sonst kNoTexture).
struct FakeTextures {
    const files::FileSystem* files = nullptr;
    std::vector<std::string> calls;
    std::map<std::string, render::TextureId> ids;
    MaterialTextureLookup fn() {
        return [this](std::string_view path) {
            calls.emplace_back(path);
            if (files && !files->exists(path)) return render::kNoTexture;
            auto [it, fresh] = ids.emplace(std::string(path), static_cast<render::TextureId>(ids.size() + 1));
            return it->second;
        };
    }
};

files::FileSystem probe_dir(const char* name, const std::vector<std::pair<std::string, std::vector<uint8_t>>>& files) {
    files::FileSystem fs(test::temp_dir(name));
    for (const auto& [path, bytes] : files) REQUIRE(fs.write_all(path, bytes));
    return fs;
}

}  // namespace

TEST("gfx: Modellname wie _strnicmp über 0x14 Zeichen") {
    CHECK(model_name_equal("Box", "box"));
    CHECK(model_name_equal("plasmaxpldngabdmn_po", "PLASMAXPLDNGABDMN_PO"));
    CHECK(model_name_equal("abcdefghijklmnopqrstX", "abcdefghijklmnopqrstY"));  // nur 20 Zeichen zählen
    CHECK(!model_name_equal("abc", "abcd"));
    CHECK(!model_name_equal("box", "box_alpha"));
    CHECK(model_name_equal("", ""));
}

TEST("gfx: Modell laden mit Pfad .pow, Maßstab und Materialtexturen") {
    const files::FileSystem fs =
        probe_dir("modellbib_laden", {{"export/pows/probe.pdo", build_pdo("probe", {3, 1, 3, 4})}});
    FakeTextures tex;
    ModelLibrary lib(fs, tex.fn());
    lib.set_shared(fake_pools(4, 4), fake_materials(5));
    Diagnostics diag;
    auto id = lib.load("Export/Pows/probe.pow", 2.0f, &diag);
    if (!id) test::fail(__FILE__, __LINE__, id.error());
    REQUIRE(id.ok());
    CHECK(diag.empty());
    const LoadedModel* m = lib.get(*id);
    REQUIRE(m != nullptr);
    CHECK_EQ(m->name, std::string("probe"));
    CHECK_EQ(m->file, std::string("Export/Pows/probe.pdo"));
    CHECK_EQ(m->scale, 2.0f);
    CHECK_EQ(m->model.radius, 3.0f);
    CHECK_EQ(m->model.levels[0].nodes[1].vertices[1].pos.x, 2.0f);
    // Je benutztem Material eine Anfrage, in der Reihenfolge der Dreiecke.
    REQUIRE(tex.calls.size() == 3);
    CHECK_EQ(tex.calls[0], std::string("EXPORT/Pows/tsource\\mat3.ppm"));
    CHECK_EQ(tex.calls[1], std::string("EXPORT/Pows/tsource\\mat1.ppm"));
    CHECK_EQ(tex.calls[2], std::string("EXPORT/Pows/tsource\\mat4.ppm"));
    REQUIRE(m->material_textures.size() == 5);
    CHECK_EQ(m->texture(3), 1u);
    CHECK_EQ(m->texture(1), 2u);
    CHECK_EQ(m->texture(4), 3u);
    CHECK_EQ(m->texture(0), render::kNoTexture);
    CHECK_EQ(m->texture(99), render::kNoTexture);
    // Materialindizes bleiben wie in der Datei.
    CHECK_EQ(m->model.levels[0].nodes[1].triangles[0].material, 3u);
}

TEST("gfx: Modell Zwischenspeicher liefert dieselbe Instanz") {
    const files::FileSystem fs = probe_dir("modellbib_cache", {{"export/pows/probe.pdo", build_pdo("probe", {0})}});
    FakeTextures tex;
    ModelLibrary lib(fs, tex.fn());
    lib.set_shared(fake_pools(1, 1), fake_materials(1));
    auto a = lib.load("Export/Pows/probe.pow");
    REQUIRE(a.ok());
    const LoadedModel* first = lib.get(*a);
    // ORIGINAL: zweites Laden mit anderem Maßstab und anderer Schreibweise liefert dasselbe Modell unverändert.
    auto b = lib.load("EXPORT\\POWS\\Probe.PDO", 3.0f);
    REQUIRE(b.ok());
    CHECK_EQ(*a, *b);
    CHECK(lib.get(*b) == first);
    CHECK_EQ(first->scale, 1.0f);
    CHECK_EQ(tex.calls.size(), 1u);
    CHECK_EQ(lib.find("PROBE"), *a);
    CHECK_EQ(lib.find("other/dir/probe.pow"), *a);
    CHECK_EQ(lib.find("probe2"), kNoModel);
    CHECK_EQ(lib.size(), 1u);
}

TEST("gfx: Modell Freigabe einzeln und je Einsatz") {
    const files::FileSystem fs = probe_dir("modellbib_frei", {{"export/pows/one.pdo", build_pdo("one", {0})},
                                                              {"export/pows/two.pdo", build_pdo("two", {0})}});
    FakeTextures tex;
    ModelLibrary lib(fs, tex.fn());
    lib.set_shared(fake_pools(1, 1), fake_materials(1));
    auto one = lib.load("export/pows/one.pow");
    auto two = lib.load("export/pows/two.pow");
    REQUIRE(one.ok() && two.ok());
    CHECK(*one != *two);
    CHECK(lib.release(*one));
    CHECK(lib.get(*one) == nullptr);
    CHECK(!lib.release(*one));
    CHECK_EQ(lib.find("one"), kNoModel);
    CHECK_EQ(lib.size(), 1u);
    auto again = lib.load("export/pows/one.pow");
    REQUIRE(again.ok());
    CHECK(*again != *one);  // Kennungen werden nicht wieder vergeben
    CHECK_EQ(lib.release_all(), 2u);
    CHECK_EQ(lib.size(), 0u);
    CHECK(lib.get(*two) == nullptr);
    CHECK(lib.has_shared());  // gemeinsame Daten bleiben
    CHECK(!lib.release(kNoModel));
}

TEST("gfx: Modell fehlt oder verweist außerhalb") {
    const files::FileSystem fs =
        probe_dir("modellbib_fehler",
                  {{"export/pows/mat.pdo", build_pdo("mat", {0, 7})},
                   {"export/pows/key.pdo", build_pdo("key", {0}, {assets::pack_key(0, 0), assets::pack_key(2, 0)})},
                   {"export/pows/bad.pdo", {1, 2, 3}}});
    FakeTextures tex;
    ModelLibrary lib(fs, tex.fn());
    lib.set_shared(fake_pools(2, 2), fake_materials(4));
    auto missing = lib.load("export/pows/nothere.pow");
    CHECK(!missing.ok());
    CHECK(missing.error().find("Fail to open file export/pows/nothere.pdo") != std::string::npos);
    CHECK(!lib.load("export/pows/mat.pow").ok());  // Material 7 bei 4 Einträgen
    CHECK(!lib.load("export/pows/key.pow").ok());  // Position 2 bei 2 Schlüsseln
    CHECK(!lib.load("export/pows/bad.pow").ok());
    CHECK_EQ(lib.size(), 0u);
    CHECK(tex.calls.empty());
}

TEST("gfx: Modelltexturen in geringer Auflösung") {
    const files::FileSystem fs = probe_dir(
        "modellbib_lowres", {{"export/pows/a.pdo", build_pdo("a", {0})}, {"export/pows/b.pdo", build_pdo("b", {1})}});
    // Ohne Schalter: Name mit "_l" vor der Endung.
    FakeTextures tex;
    ModelLibrary lib(fs, tex.fn());
    lib.set_shared(fake_pools(1, 1), fake_materials(2));
    CHECK(!lib.set_models_low_res(true));
    REQUIRE(lib.load("export/pows/a.pow").ok());
    REQUIRE(tex.calls.size() == 1);
    CHECK_EQ(tex.calls[0], std::string("EXPORT/Pows/tsource\\mat0_l.ppm"));

    // Mit Schalter: davor 1, danach der alte Wert (0x5344a0), der Name bleibt.
    FakeTextures tex2;
    std::vector<bool> switched;
    bool state = false;
    ModelLibrary lib2(fs, tex2.fn(), [&](bool on) {
        switched.push_back(on);
        const bool old = state;
        state = on;
        return old;
    });
    lib2.set_shared(fake_pools(1, 1), fake_materials(2));
    REQUIRE(lib2.load("export/pows/a.pow").ok());
    CHECK(switched.empty());  // aus: Schalter unberührt
    lib2.set_models_low_res(true);
    REQUIRE(lib2.load("export/pows/b.pow").ok());
    REQUIRE(switched.size() == 2);
    CHECK(switched[0]);
    CHECK(!switched[1]);
    CHECK(!state);
    CHECK_EQ(tex2.calls.back(), std::string("EXPORT/Pows/tsource\\mat1.ppm"));
}

TEST("gfx: Modell gemeinsame Daten einmal laden") {
    const files::FileSystem fs =
        probe_dir("modellbib_shared", {{"export/pows/probe.pdo", build_pdo("probe", {2})},
                                       {"EXPORT/Pows/tset.dat", sized_file(3, assets::kPosKeyBytes)},
                                       {"EXPORT/Pows/qtset.dat", sized_file(5, assets::kRotKeyBytes)},
                                       {"EXPORT/Pows/materials.dat", sized_file(4, assets::kMaterialPathBytes)}});
    FakeTextures tex;
    ModelLibrary lib(fs, tex.fn());
    CHECK(!lib.has_shared());
    REQUIRE(lib.load("export/pows/probe.pow").ok());  // lädt die gemeinsamen Daten selbst
    CHECK(lib.has_shared());
    CHECK_EQ(lib.key_pools().pos.size(), 3u);
    CHECK_EQ(lib.key_pools().rot.size(), 5u);
    CHECK_EQ(lib.materials().paths.size(), 4u);
    CHECK(lib.load_shared().ok());

    const files::FileSystem empty(test::temp_dir("modellbib_ohne"));
    ModelLibrary none(empty, tex.fn());
    CHECK(!none.load_shared().ok());
    CHECK(!none.load("export/pows/probe.pow").ok());
}

namespace {

// Zählungen über alle Modelle der Installation.
struct ModelCounts {
    int loaded = 0, failed = 0;
    size_t used_materials = 0, expected_calls = 0, max_pos = 0, max_rot = 0;
    std::vector<bool> material_used;
};

// Jeder Materialindex eines Dreiecks hat eine Textur aus der Suche; zählt die erwarteten Anfragen der Attrappe.
void count_model_materials(const LoadedModel& m, const std::string& name, size_t material_count, ModelCounts& n) {
    std::vector<bool> in_model(material_count);  // alle false
    for (const assets::PdoLevel& level : m.model.levels) {
        for (const assets::PdoNode& node : level.nodes) {
            for (const assets::PdoTriangle& t : node.triangles) {
                if (m.texture(t.material) == render::kNoTexture)
                    test::fail(__FILE__, __LINE__, name + ": Material ohne Textur " + std::to_string(t.material));
                if (!in_model[t.material]) ++n.expected_calls;
                in_model[t.material] = true;
                if (!n.material_used[t.material]) ++n.used_materials;
                n.material_used[t.material] = true;
            }
        }
    }
}

// Alle Schlüsselindizes in den Pools.
void count_model_keys(const LoadedModel& m, ModelCounts& n) {
    for (const assets::PdoAnimation& a : m.model.animations) {
        for (const assets::PdoTrack& tr : a.tracks) {
            for (const uint32_t k : tr.keys) {
                n.max_pos = std::max<size_t>(n.max_pos, assets::pos_index(k));
                n.max_rot = std::max<size_t>(n.max_rot, assets::rot_index(k));
            }
        }
    }
}

void load_installed_model(ModelLibrary& lib, const std::string& name, Diagnostics& diag, ModelCounts& n) {
    auto id = lib.load("Export/Pows/" + name.substr(0, name.size() - 4) + ".pow", 1.0f, &diag);
    if (!id) {
        ++n.failed;
        test::fail(__FILE__, __LINE__, name + ": " + id.error());
        return;
    }
    ++n.loaded;
    const LoadedModel* m = lib.get(*id);
    REQUIRE(m != nullptr);
    count_model_materials(*m, name, lib.materials().paths.size(), n);
    count_model_keys(*m, n);
}

}  // namespace

TEST("gfx: alle Modelle der Installation") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    FakeTextures tex;
    tex.files = &fs;  // eine Textur nur, wenn die Datei des Materials da ist
    ModelLibrary lib(fs, tex.fn());
    Diagnostics diag;
    REQUIRE(lib.load_shared(&diag).ok());
    CHECK_EQ(lib.key_pools().pos.size(), 6913u);
    CHECK_EQ(lib.key_pools().rot.size(), 44768u);
    CHECK_EQ(lib.materials().paths.size(), 407u);

    ModelCounts n;
    n.material_used.assign(lib.materials().paths.size(), false);
    for (const std::string& name : fs.list("export/pows")) {
        if (name.size() < 4 || !files::iequals(std::string_view(name).substr(name.size() - 4), ".pdo")) continue;
        load_installed_model(lib, name, diag, n);
    }
    CHECK_EQ(n.loaded, 322);
    CHECK_EQ(n.failed, 0);
    CHECK_EQ(lib.size(), 322u);
    CHECK(n.max_pos < lib.key_pools().pos.size());
    CHECK(n.max_rot < lib.key_pools().rot.size());
    // Diagnosen: keine (Name im Kopf gleich Dateiname, jede Textur gefunden).
    for (const Diagnostic& d : diag) test::fail(__FILE__, __LINE__, d.code + ": " + d.text);
    // Die Suche lief genau einmal je benutztem Material und Modell (Zählung der Attrappe).
    CHECK_EQ(tex.calls.size(), n.expected_calls);
    CHECK(n.used_materials > 0 && n.used_materials <= lib.materials().paths.size());
    CHECK_EQ(lib.release_all(), 322u);
}

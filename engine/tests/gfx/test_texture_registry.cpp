// Tests zu gfx/texture_registry.h (grafik-assets.md 5.1): Low-Res-Regel, Entdoppeln verschiedener Schreibweisen,
// Kennungen ab 1, Alpha ohne Laden, Fallback auf die volle Datei, Vorladen, Schalter mit altem Wert, Ersatzregel,
// Entladen und Verwerfen, detail_flags wie Tabelle 3.4. Bilder werden im Temp-Ordner gebaut, das Backend ist eine
// Attrappe. Mit RESTTA_DATA zusätzlich gegen die Installation.
#include "test.h"

#include "assets/image.h"
#include "core/files.h"
#include "gfx/texture_registry.h"

#include <cstdint>
#include <set>
#include <string>
#include <string_view>
#include <vector>

using namespace restta;
using namespace restta::gfx;

namespace {

// Attrappe: zählt Anlegen und Freigeben, merkt sich Größe, Format und Stufenzahl.
class MockBackend final : public TextureBackend {
public:
    struct Created {
        int width = 0;
        int height = 0;
        assets::PixelFormat format = assets::PixelFormat::Rgb8;
        size_t mips = 0;
        BackendHandle handle = 0;
    };

    BackendHandle create(const assets::Image& base, std::span<const assets::Image> mips) override {
        if (fail) return 0;
        const BackendHandle h = next++;
        created.push_back({base.width, base.height, base.format, mips.size(), h});
        live.insert(h);
        return h;
    }
    void destroy(BackendHandle handle) override {
        destroyed.push_back(handle);
        live.erase(handle);
    }
    StreamingTexture create_streaming(int width, int height) override {
        StreamingTexture s;
        s.handle = next++;
        s.width = width;
        s.height = height;
        live.insert(s.handle);
        return s;
    }
    bool update_rgba(BackendHandle handle, std::span<const uint8_t> rgba) override {
        return live.contains(handle) && !rgba.empty();
    }

    std::vector<Created> created;
    std::vector<BackendHandle> destroyed;
    std::set<BackendHandle> live;
    BackendHandle next = 100;
    bool fail = false;
};

// PPM wie die Installation: Kopf "P6"/"P7", Breite, Höhe, 255, Pixel mit fester Farbe.
std::vector<uint8_t> ppm(bool alpha, int size, uint8_t value = 0x80) {
    const std::string head = std::string(alpha ? "P7" : "P6") + "\n# Kommentar\n" + std::to_string(size) + " " +
                             std::to_string(size) + "\n255\n";
    std::vector<uint8_t> v(head.begin(), head.end());
    v.resize(v.size() + static_cast<size_t>(size) * static_cast<size_t>(size) * (alpha ? 4u : 3u), value);
    return v;
}

// Art des PPM: P6 ohne oder P7 mit Alpha.
enum class Ppm { Rgb, Alpha };

// Spielordner im Temp-Ordner mit den angegebenen Dateien (Schreibweise auf der Platte wie übergeben).
struct Dir {
    explicit Dir(const char* name) : fs(test::temp_dir(name)) {}
    void add(std::string_view path, Ppm kind = Ppm::Rgb, int size = 8) {
        REQUIRE(fs.write_all(path, ppm(kind == Ppm::Alpha, size)));
    }
    files::FileSystem fs;
};

TextureSettings lazy() {
    TextureSettings s;
    s.preload = false;
    return s;
}

}  // namespace

TEST("gfx: Kennungen ab 1 fortlaufend") {
    Dir d("gfx_ids");
    d.add("a.ppm");
    d.add("b.ppm");
    MockBackend be;
    TextureRegistry reg(d.fs, &be, lazy());
    CHECK_EQ(reg.size(), size_t(0));
    CHECK_EQ(reg.get_id("a.ppm"), TextureId(1));
    CHECK_EQ(reg.get_id("b.ppm"), TextureId(2));
    CHECK_EQ(reg.get_id("fehlt.ppm"), TextureId(3));  // fehlende Datei bekommt trotzdem eine Kennung
    CHECK_EQ(reg.get_id("a.ppm"), TextureId(1));
    CHECK_EQ(reg.size(), size_t(3));
    CHECK_EQ(reg.find("b.ppm"), TextureId(2));
    CHECK_EQ(reg.find("c.ppm"), kNoTexture);  // find legt nichts an
    CHECK_EQ(reg.size(), size_t(3));
    CHECK_EQ(reg.get_id(""), kNoTexture);
    CHECK(!reg.valid(0));
    CHECK(!reg.valid(4));
    CHECK(reg.info(4) == nullptr);
    CHECK_EQ(reg.state(99), TextureState::Failed);
    CHECK(be.created.empty());
}

TEST("gfx: Entdoppeln verschiedener Schreibweisen eines Pfads") {
    Dir d("gfx_dedup");
    d.add("Interface/Textures/Bild.ppm", Ppm::Alpha);
    MockBackend be;
    TextureRegistry reg(d.fs, &be, lazy());
    const TextureId id = reg.get_id("interface/textures/bild.ppm");
    CHECK_EQ(id, TextureId(1));
    CHECK_EQ(reg.get_id("INTERFACE\\Textures\\BILD.PPM"), id);
    CHECK_EQ(reg.get_id("./interface//textures/Bild.ppm"), id);
    CHECK_EQ(reg.get_id("interface/x/../textures/bild.ppm"), id);
    CHECK_EQ(reg.size(), size_t(1));
    CHECK_EQ(reg.resolved_path(id), std::string("interface/textures/bild.ppm"));  // Schreibweise des ersten Aufrufs
    // Die Datei wird auch unter anderer Schreibweise gefunden (Suche ohne Groß-/Kleinschreibung der Dateischicht).
    CHECK(reg.info(id)->file_found);
    CHECK(reg.is_alpha(id));
    CHECK_EQ(texture_key("A/B.ppm"), texture_key("a\\b.PPM"));
    CHECK_EQ(texture_key("A/B.ppm"), std::string("a/b.ppm"));
}

TEST("gfx: Low-Res-Regel nur mit 'effects' in der Schreibweise des Aufrufs") {
    Dir d("gfx_lowres");
    d.add("sprites/effects/x.ppm", Ppm::Rgb, 16);
    d.add("sprites/effects/x_l.ppm", Ppm::Rgb, 8);
    d.add("interface/a.ppm");
    MockBackend be;
    TextureRegistry reg(d.fs, &be, lazy());  // Vorgabe wie SPPD_Create: alle aus, Effekte an
    CHECK(!reg.settings().low_res_all);
    CHECK(reg.settings().low_res_effects);
    const TextureId lo = reg.get_id("sprites/effects/x.ppm");
    CHECK_EQ(reg.resolved_path(lo), std::string("sprites/effects/x_l.ppm"));
    CHECK_EQ(reg.info(lo)->source, std::string("sprites/effects/x_l.ppm"));
    CHECK_EQ(reg.info(lo)->width, 8);
    // strstr mit Groß-/Kleinschreibung: "Effects" trifft nicht, die volle Datei ist ein eigener Eintrag.
    const TextureId hi = reg.get_id("Sprites/Effects/x.ppm");
    CHECK_EQ(reg.resolved_path(hi), std::string("Sprites/Effects/x.ppm"));
    CHECK(hi != lo);
    CHECK_EQ(reg.info(hi)->width, 16);
    // Direkt nach dem _l-Namen gefragt: derselbe Eintrag wie lo (ohne effects-Regel wäre es dieselbe Datei).
    reg.set_low_res_effects(false);
    CHECK_EQ(reg.get_id("sprites/effects/x_l.ppm"), lo);
    CHECK_EQ(reg.get_id("sprites/effects/x.ppm"), hi);
    // "alle" gilt für jeden Namen.
    reg.set_low_res_all(true);
    CHECK_EQ(reg.resolve_name("interface/a.ppm"), std::string("interface/a_l.ppm"));
    CHECK_EQ(reg.find("sprites/effects/x.ppm"), lo);

    CHECK_EQ(low_res_name("dir/name.ppm"), std::string("dir/name_l.ppm"));
    CHECK_EQ(low_res_name("dir/name"), std::string("dir/name_l"));
    CHECK_EQ(low_res_name("dir.v2/name"), std::string("dir.v2/name_l"));
    CHECK_EQ(low_res_name("a.b.ppm"), std::string("a.b_l.ppm"));
    CHECK_EQ(low_res_name("EXPORT\\Pows\\tsource\\x.PPM"), std::string("EXPORT\\Pows\\tsource\\x_l.PPM"));
}

TEST("gfx: Alpha-Flag aus dem Kopf ohne Laden") {
    Dir d("gfx_alpha");
    d.add("p7.ppm", Ppm::Alpha, 32);
    d.add("p6.ppm", Ppm::Rgb, 32);
    MockBackend be;
    TextureRegistry reg(d.fs, &be, lazy());
    const TextureId a = reg.get_id("p7.ppm");
    const TextureId b = reg.get_id("p6.ppm");
    const TextureId c = reg.get_id("fehlt.ppm");
    CHECK(reg.is_alpha(a));
    CHECK(!reg.is_alpha(b));
    CHECK(!reg.is_alpha(c));
    CHECK(!reg.is_alpha(kNoTexture));
    CHECK_EQ(reg.info(a)->width, 32);
    CHECK(!reg.info(c)->file_found);
    CHECK_EQ(reg.state(a), TextureState::Registered);
    CHECK(be.created.empty());  // nichts geladen
}

TEST("gfx: Fallback auf die volle Datei, wenn _l fehlt") {
    Dir d("gfx_fallback");
    d.add("sprites/effects/terrain.ppm", Ppm::Alpha, 16);  // ohne Zwilling wie terrain_c3m4.ppm
    d.add("sprites/effects/other.ppm", Ppm::Rgb, 16);
    MockBackend be;
    TextureRegistry reg(d.fs, &be, lazy());
    const TextureId id = reg.get_id("sprites/effects/terrain.ppm");
    const TextureInfo* e = reg.info(id);
    REQUIRE(e != nullptr);
    CHECK_EQ(e->name, std::string("sprites/effects/terrain_l.ppm"));  // Name und Kennung wie im Original
    CHECK_EQ(e->source, std::string("sprites/effects/terrain.ppm"));
    CHECK(e->file_found);
    CHECK(e->alpha);  // aus dem Kopf der vollen Datei
    CHECK(reg.ensure_loaded(id));
    REQUIRE(be.created.size() == 1);
    CHECK_EQ(be.created[0].width, 16);
    CHECK_EQ(be.created[0].format, assets::PixelFormat::Rgba8);

    // Ohne Fallback wie das Original: Kennung da, Laden schlägt fehl.
    CHECK(reg.set_fallback_to_full(false));
    const TextureId o = reg.get_id("sprites/effects/other.ppm");
    CHECK(reg.valid(o));
    CHECK(!reg.info(o)->file_found);
    CHECK(!reg.ensure_loaded(o));
    CHECK_EQ(reg.state(o), TextureState::Failed);
    CHECK_EQ(be.created.size(), size_t(1));
}

TEST("gfx: Vorladen beim Anmelden, sonst beim ersten Zeichnen") {
    Dir d("gfx_preload");
    d.add("a.ppm");
    d.add("b.ppm");
    MockBackend be;
    TextureRegistry reg(d.fs, &be);  // Vorgabe: Vorladen an (0x100284a8 = 1)
    CHECK(reg.settings().preload);
    const TextureId a = reg.get_id("a.ppm");
    CHECK_EQ(be.created.size(), size_t(1));
    CHECK_EQ(reg.state(a), TextureState::Ready);
    CHECK(reg.backend_handle(a) != 0);
    CHECK_EQ(reg.get_id("A.PPM"), a);
    CHECK(reg.ensure_loaded(a));
    CHECK_EQ(be.created.size(), size_t(1));  // kein zweites Hochladen

    CHECK(reg.set_preload(false));  // alter Wert an
    const TextureId b = reg.get_id("b.ppm");
    CHECK_EQ(be.created.size(), size_t(1));
    CHECK_EQ(reg.state(b), TextureState::Registered);
    CHECK_EQ(reg.backend_handle(b), BackendHandle(0));
    CHECK(reg.ensure_loaded(b));
    CHECK_EQ(be.created.size(), size_t(2));
    CHECK_EQ(reg.state(b), TextureState::Ready);
}

TEST("gfx: Schalter geben den alten Wert zurück") {
    const Dir d("gfx_switches");
    TextureRegistry reg(d.fs, nullptr);
    CHECK(!reg.set_low_res_all(true));
    CHECK(reg.set_low_res_all(false));
    CHECK(reg.set_low_res_effects(false));  // Vorgabe 1 (display_create_10003110)
    CHECK(!reg.set_low_res_effects(true));
    CHECK(reg.set_preload(false));
    CHECK(!reg.set_preload(true));
    CHECK(reg.set_mipmaps(false));
    CHECK(!reg.set_mipmaps(true));
    CHECK(reg.set_fallback_to_full(false));
    CHECK(!reg.set_fallback_to_full(true));
}

TEST("gfx: Mip-Stufen beim Laden wie 0x100105c0") {
    Dir d("gfx_mips");
    d.add("a.ppm", Ppm::Rgb, 64);
    d.add("b.ppm", Ppm::Rgb, 64);
    d.add("c.ppm", Ppm::Rgb, 4);
    MockBackend be;
    TextureRegistry reg(d.fs, &be, lazy());
    const TextureId a = reg.get_id("a.ppm");
    CHECK(reg.ensure_loaded(a));
    REQUIRE(be.created.size() == 1);
    CHECK_EQ(be.created[0].mips, size_t(assets::original_mip_count(64)));  // 4 Stufen: 32 bis 4
    CHECK_EQ(be.created[0].mips, size_t(4));
    CHECK(reg.has_mipmaps(a));
    CHECK_EQ(reg.info(a)->mip_levels, 4);
    const TextureId c = reg.get_id("c.ppm");
    CHECK(reg.ensure_loaded(c));
    CHECK_EQ(be.created.back().mips, size_t(0));  // 4x4: keine Stufe
    CHECK(!reg.has_mipmaps(c));
    reg.set_mipmaps(false);
    const TextureId b = reg.get_id("b.ppm");
    CHECK(reg.ensure_loaded(b));
    CHECK_EQ(be.created.back().mips, size_t(0));
}

TEST("gfx: Vergleichs- und Ersatzzeichenkette wie texture_get_id_10011450") {
    const Dir d("gfx_replace");
    TextureRegistry reg(d.fs, nullptr, lazy());
    // Ohne Ersatzzeichenkette nichts.
    reg.set_comparison_extension("abc");
    CHECK_EQ(reg.resolve_name("Dir/TestABC.PPM"), std::string("Dir/TestABC.PPM"));
    // Im klein geschriebenen Namen ohne Endung gesucht und überschrieben; Ordner und Endung bleiben.
    reg.set_replace_extension("xyz");
    CHECK_EQ(reg.resolve_name("Dir/TestABC.PPM"), std::string("Dir/testxyz.PPM"));
    CHECK_EQ(reg.resolve_name("abc/name.abc"), std::string("abc/name.abc"));  // kein Treffer im Namen
    // Die Vergleichszeichenkette selbst wird nicht klein geschrieben.
    reg.set_comparison_extension("ABC");
    CHECK_EQ(reg.resolve_name("Dir/TestABC.PPM"), std::string("Dir/TestABC.PPM"));
    // Länger als der Rest: verlängert (ABWEICHUNG, das Original schriebe über das Nullbyte).
    reg.set_comparison_extension("c");
    reg.set_replace_extension("XYZW");
    CHECK_EQ(reg.resolve_name("abc.ppm"), std::string("abXYZW.ppm"));
    // Leere Vergleichszeichenkette trifft wie strstr den Anfang.
    reg.set_comparison_extension("");
    reg.set_replace_extension("zz");
    CHECK_EQ(reg.resolve_name("d/abc.ppm"), std::string("d/zzc.ppm"));
    // Reihenfolge: erst Low-Res, dann Ersetzen ("_l" steht dann im Namen).
    reg.set_comparison_extension("_l");
    reg.set_replace_extension("_m");
    CHECK_EQ(reg.resolve_name("sprites/effects/Fx.ppm"), std::string("sprites/effects/fx_m.ppm"));
}

TEST("gfx: Fehlende Datei hat eine Kennung, Laden schlägt einmal fehl") {
    const Dir d("gfx_missing");
    MockBackend be;
    TextureRegistry reg(d.fs, &be);  // mit Vorladen
    const TextureId id = reg.get_id("fehlt/bild.ppm");
    CHECK_EQ(id, TextureId(1));
    CHECK_EQ(reg.state(id), TextureState::Failed);
    CHECK(!reg.ensure_loaded(id));
    CHECK_EQ(reg.backend_handle(id), BackendHandle(0));
    reg.unload_all();  // neuer Versuch erlaubt
    CHECK_EQ(reg.state(id), TextureState::Registered);
    CHECK(!reg.force_load(id));
    CHECK_EQ(reg.state(id), TextureState::Failed);
    CHECK(be.created.empty());
}

TEST("gfx: Entladen behält Kennungen, purge beginnt wieder bei 1") {
    Dir d("gfx_purge");
    d.add("a.ppm");
    d.add("b.ppm");
    MockBackend be;
    TextureRegistry reg(d.fs, &be);
    const TextureId a = reg.get_id("a.ppm");
    const TextureId b = reg.get_id("b.ppm");
    CHECK_EQ(be.live.size(), size_t(2));
    reg.unload(a);
    CHECK_EQ(be.live.size(), size_t(1));
    CHECK_EQ(reg.state(a), TextureState::Registered);
    reg.unload_all();
    CHECK(be.live.empty());
    CHECK_EQ(be.destroyed.size(), size_t(2));
    CHECK(reg.valid(a));
    CHECK(reg.valid(b));
    CHECK_EQ(reg.get_id("b.ppm"), b);  // lädt neu (Vorladen)
    CHECK_EQ(be.live.size(), size_t(1));
    reg.purge();
    CHECK(be.live.empty());
    CHECK_EQ(reg.size(), size_t(0));
    CHECK(!reg.valid(a));
    CHECK_EQ(reg.get_id("b.ppm"), TextureId(1));  // texture_table_create_10011240: Zähler wieder 1
    reg.unload_all();
}

TEST("gfx: force_load wie SPPD_ForceTextureL2") {
    Dir d("gfx_force");
    d.add("a.ppm");
    MockBackend be;
    TextureRegistry reg(d.fs, &be, lazy());
    const TextureId a = reg.get_id("a.ppm");
    CHECK(reg.force_load(a));
    CHECK_EQ(reg.state(a), TextureState::Ready);
    CHECK(!reg.force_load(a));  // schon geladen: -1 im Original
    CHECK(!reg.force_load(kNoTexture));
    CHECK(!reg.force_load(77));
    CHECK_EQ(be.created.size(), size_t(1));
}

TEST("gfx: Backend lehnt ab, ohne Backend nur Namen") {
    Dir d("gfx_backend");
    d.add("a.ppm", Ppm::Alpha);
    MockBackend be;
    be.fail = true;
    TextureRegistry reg(d.fs, &be, lazy());
    const TextureId a = reg.get_id("a.ppm");
    CHECK(!reg.ensure_loaded(a));
    CHECK_EQ(reg.state(a), TextureState::Failed);

    TextureRegistry names(d.fs, nullptr);  // Vorladen an, aber ohne Backend
    const TextureId n = names.get_id("A.ppm");
    CHECK_EQ(n, TextureId(1));
    CHECK(names.is_alpha(n));
    CHECK_EQ(names.state(n), TextureState::Registered);
    CHECK(!names.ensure_loaded(n));
}

TEST("gfx: preload_registered lädt nur Angemeldetes im Ordner") {
    Dir d("gfx_dir");
    d.add("Export/Terrain/c1m1/tsource/a.ppm");
    d.add("export/terrain/c1m1/tsource/b.ppm");
    d.add("export/terrain/c1m2/tsource/c.ppm");
    MockBackend be;
    TextureRegistry reg(d.fs, &be, lazy());
    reg.get_id("export/terrain/c1m1/tsource/a.ppm");
    reg.get_id("EXPORT\\Terrain\\c1m1\\tsource\\b.ppm");
    reg.get_id("export/terrain/c1m2/tsource/c.ppm");
    CHECK_EQ(reg.preload_registered("Export/Terrain/C1M1"), 2);
    CHECK_EQ(be.created.size(), size_t(2));
    CHECK_EQ(reg.state(3), TextureState::Registered);
    CHECK_EQ(reg.size(), size_t(3));  // keine neuen Kennungen
}

TEST("gfx: detail_flags wie Tabelle 3.4 (fn_4edb00)") {
    const DetailFlags f0 = detail_flags(0);
    CHECK(f0.applies);
    CHECK(f0.effects_low_res);
    CHECK(f0.models_low_res);
    CHECK(f0.flag_5b86bc);
    const DetailFlags f1 = detail_flags(1);
    CHECK(f1.applies);
    CHECK(!f1.effects_low_res);
    CHECK(f1.models_low_res);
    CHECK(f1.flag_5b86bc);
    const DetailFlags f2 = detail_flags(2);  // Vorgabe (options_defaults 0x402f10)
    CHECK(f2.applies);
    CHECK(!f2.effects_low_res);
    CHECK(!f2.models_low_res);
    CHECK(!f2.flag_5b86bc);
    // ORIGINAL: andere Werte ändern nichts.
    CHECK(!detail_flags(3).applies);
    CHECK(!detail_flags(-1).applies);
}

// Installation

TEST("gfx: Installation, Effekte mit _l, nur terrain_c3m4 fällt auf die volle Datei") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    MockBackend be;
    TextureRegistry reg(fs, &be, lazy());
    int full = 0, low = 0;
    std::vector<std::string> fallbacks;
    for (const std::string& n : fs.list("sprites/effects")) {
        if (n.size() < 4 || !files::iequals(std::string_view(n).substr(n.size() - 4), ".ppm")) continue;
        if (n.size() >= 6 && files::iequals(std::string_view(n).substr(n.size() - 6), "_l.ppm")) continue;
        ++full;
        const TextureId id = reg.get_id("sprites/effects/" + n);
        const TextureInfo* e = reg.info(id);
        REQUIRE(e != nullptr);
        CHECK(e->file_found);
        CHECK(texture_key(e->name) == texture_key(low_res_name("sprites/effects/" + n)));
        if (texture_key(e->source) == texture_key(e->name))
            ++low;
        else
            fallbacks.push_back(n);
    }
    CHECK_EQ(full, 120);  // grafik-assets.md 2.3: 119 von 120 mit Zwilling
    CHECK_EQ(low, 119);
    REQUIRE(fallbacks.size() == 1);
    CHECK(files::iequals(fallbacks[0], "terrain_c3m4.ppm"));
    const TextureId t = reg.get_id("sprites/effects/terrain_c3m4.ppm");
    CHECK(reg.ensure_loaded(t));
    CHECK_EQ(reg.state(t), TextureState::Ready);
}

namespace {

struct AlphaCount {
    int count = 0;
    int alpha = 0;
};

// Jede PPM des Ordners anmelden: Alpha-Flag und Breite gleich dem Dateikopf.
void check_folder_alpha(const files::FileSystem& fs, TextureRegistry& reg, const char* folder, AlphaCount& n) {
    for (const std::string& name : fs.list(folder)) {
        if (name.size() < 4 || !files::iequals(std::string_view(name).substr(name.size() - 4), ".ppm")) continue;
        const std::string path = std::string(folder) + "/" + name;
        const auto data = fs.read_all(path);
        REQUIRE(data.has_value());
        const auto h = assets::read_ppm_header(*data);
        REQUIRE(h.ok());
        const TextureId id = reg.get_id(path);
        CHECK_EQ(reg.is_alpha(id), h->alpha);
        CHECK_EQ(reg.info(id)->width, h->width);
        ++n.count;
        if (h->alpha) ++n.alpha;
    }
}

}  // namespace

TEST("gfx: Installation, Alpha-Flag gleich dem Dateikopf, Hauptmenü-Hintergrund lädt") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    MockBackend be;
    TextureRegistry reg(fs, &be, lazy());
    AlphaCount n;
    for (const char* folder : {"interface/textures", "hud/textures", "fonts/textures"})
        check_folder_alpha(fs, reg, folder, n);
    CHECK(n.count > 0);
    CHECK(n.alpha > 0);
    CHECK_EQ(reg.size(), size_t(n.count));
    CHECK(be.created.empty());

    // Größtes Stück des Rahmens StarshipTroopersBackground (interface.b2d, B4 nb106, UId 29): 256x256, 6 Stufen.
    const TextureId bg = reg.get_id("Interface/Textures/frontend_a16.ppm");
    CHECK(reg.ensure_loaded(bg));
    REQUIRE(!be.created.empty());
    CHECK_EQ(be.created.back().width, 256);
    CHECK_EQ(be.created.back().mips, size_t(6));
}

TEST("gfx: Streaming-Textur als Eintrag (Filmspieler, Vorbereitung Welle 7)") {
    Dir d("restta_tex_streaming");
    MockBackend b;
    TextureRegistry reg(d.fs, &b, lazy());
    // Ohne Backend keine Kennung.
    TextureRegistry none(d.fs, nullptr, lazy());
    CHECK_EQ(none.create_streaming("movie:test", 4, 2), kNoTexture);

    const TextureId id = reg.create_streaming("movie:FMV/Hasbro Logo.avi", 4, 2);
    REQUIRE(id != kNoTexture);
    CHECK(reg.state(id) == TextureState::Ready);
    CHECK(reg.backend_handle(id) != 0);
    CHECK(reg.info(id)->streaming);
    CHECK_EQ(reg.info(id)->width, 4);
    CHECK_EQ(reg.find("movie:fmv/hasbro logo.avi"), id);
    // Name schon vergeben, leere Größe: abgelehnt.
    CHECK_EQ(reg.create_streaming("movie:FMV/Hasbro Logo.avi", 4, 2), kNoTexture);
    CHECK_EQ(reg.create_streaming("movie:x", 0, 2), kNoTexture);

    std::vector<uint8_t> rgba(4 * 2 * 4, 0x7f);
    CHECK(reg.update_streaming(id, rgba));
    rgba.pop_back();
    CHECK(!reg.update_streaming(id, rgba));  // falsche Größe
    // Gewöhnliche Einträge sind keine Streaming-Texturen.
    d.add("a.ppm");
    const TextureId plain = reg.get_id("a.ppm");
    CHECK(!reg.update_streaming(plain, std::vector<uint8_t>(8 * 8 * 4)));

    // Nach unload nicht wieder ladbar, das GPU-Objekt ist frei.
    const BackendHandle h = reg.backend_handle(id);
    reg.unload(id);
    CHECK(reg.state(id) == TextureState::Failed);
    CHECK(!reg.ensure_loaded(id));
    CHECK_EQ(b.live.count(h), size_t{0});
    CHECK(!reg.update_streaming(id, std::vector<uint8_t>(4 * 2 * 4)));
    reg.purge();
    CHECK_EQ(reg.size(), size_t{0});
}

// Tests zu assets/b2d.h: Folgen, Feldzahlen, Anführungszeichen, Groß-/Kleinschreibung, UId, Listenreihenfolge,
// Pfadauflösung, Fehlerbedingung. Die Beispieltexte sind erfunden (keine Zeilen aus Spieldateien). Mit RESTTA_DATA
// alle 14 .b2d der Installation gegen die Zahlen aus docs/engine/grafik-assets.md 2.5 und oberflaeche.md 5.2.
#include "test.h"

#include "assets/b2d.h"
#include "assets/image.h"
#include "core/files.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <vector>

using namespace restta;
using namespace restta::assets;

namespace {

bool has_code(const Diagnostics& d, std::string_view code) {
    for (const Diagnostic& x : d)
        if (x.code == code) return true;
    return false;
}

// Ein kleines Dokument: zwei Texturen (UId ungleich Index), ein Rahmen mit Bildern und Knöpfen.
constexpr std::string_view kSample =
    "; Blue Tongue 2D file\r\n"
    "[Document]\r\n"
    "User=Test\r\n"
    "[T0]\r\n"
    "F=\".\\Bilder\\eins.ppm\"\r\n"
    "UId=7\r\n"
    "[T1]\r\n"
    "F=\"..\\Anderswo\\zwei.ppm\"\r\n"
    "UId=3\r\n"
    "[F0]\r\n"
    "D=\"Mein Rahmen\" 100 50\r\n"
    "B0=\"links oben\" 7 0 1 2 30 40 64 32 0.250000 0.125000 0.500000 0.250000\r\n"
    "B1=\"leer\" -1 1000 5 6 7 8 0 0 0.000000 0.000000 0.000000 0.000000\r\n"
    "PB0=\"Weiter\" \"knopf\" 0 10 20 30 40\r\n"
    "PB1=\"Versteckt\" \" \" 0 1 2 3 4\r\n"
    "[F1]\r\n"
    "D=\"knopf\" 16 48\r\n"
    "B0=\"a\" 3 100 0 0 16 16 0 0 0.0 0.0 0.0625 0.0625\r\n"
    "B1=\"b\" 3 101 0 16 16 16 0 16 0.0 0.0625 0.0625 0.0625\r\n"
    "B2=\"c\" 3 102 0 32 16 16 0 32 0.0 0.125 0.0625 0.0625\r\n";

}  // namespace

TEST("assets: B2D Grundform, UId ungleich Index, Name mit Leerzeichen") {
    Diagnostics d;
    auto r = parse_b2d(kSample, &d);
    REQUIRE(r.ok());
    const B2dDocument& doc = *r;
    CHECK(d.empty());
    REQUIRE(doc.textures.size() == 2u);
    CHECK_EQ(doc.textures[0].index, 0);
    CHECK_EQ(doc.textures[0].uid, 7);
    // F= verliert die umschließenden Anführungszeichen (data::Ini), Backslashes bleiben.
    CHECK_EQ(doc.textures[0].path, std::string(".\\Bilder\\eins.ppm"));
    CHECK_EQ(doc.textures[1].uid, 3);
    CHECK(doc.find_texture(7) == &doc.textures[0]);
    CHECK(doc.find_texture(3) == &doc.textures[1]);
    CHECK(doc.find_texture(0) == nullptr);
    CHECK(doc.find_texture(-1) == nullptr);

    REQUIRE(doc.frames.size() == 2u);
    const B2dFrame& f = doc.frames[0];
    CHECK_EQ(f.name, std::string("Mein Rahmen"));
    CHECK_EQ(f.width, 100);
    CHECK_EQ(f.height, 50);
    REQUIRE(f.bitmaps.size() == 2u);
    const B2dBitmap& b = f.bitmaps[0];
    CHECK_EQ(b.name, std::string("links oben"));
    CHECK_EQ(b.texture_uid, 7);
    CHECK_EQ(b.id, 0);
    CHECK_EQ(b.x, 1);
    CHECK_EQ(b.y, 2);
    CHECK_EQ(b.w, 30);
    CHECK_EQ(b.h, 40);
    CHECK_EQ(b.src_x, 64);
    CHECK_EQ(b.src_y, 32);
    CHECK_EQ(b.u, 0.25f);
    CHECK_EQ(b.v, 0.125f);
    CHECK_EQ(b.du, 0.5f);
    CHECK_EQ(b.dv, 0.25f);
    CHECK_EQ(f.bitmaps[1].texture_uid, -1);
    CHECK_EQ(f.bitmaps[1].id, 1000);

    REQUIRE(f.buttons.size() == 2u);
    CHECK_EQ(f.buttons[0].control, std::string("Weiter"));
    CHECK_EQ(f.buttons[0].frame, std::string("knopf"));
    CHECK_EQ(f.buttons[0].x, 10);
    CHECK_EQ(f.buttons[0].h, 40);
    CHECK(!f.buttons[0].invisible());
    CHECK(f.buttons[1].invisible());

    const B2dFrame* k = doc.find_frame(f.buttons[0].frame);
    REQUIRE(k != nullptr);
    CHECK(k->find_id(100) != nullptr);
    CHECK(k->find_id(101) != nullptr);
    CHECK(k->find_id(102) != nullptr);
    CHECK(k->find_id(103) == nullptr);
}

TEST("assets: B2D ohne Groß-/Kleinschreibung") {
    // Abschnitte, Schlüssel und Rahmensuche ohne Groß-/Kleinschreibung; erster Abschnitt gilt.
    const std::string_view text =
        "[t0]\nf=a.ppm\nuid=1\n"
        "[f0]\nd=\"TacMap_A1\" 4 4\nb0=\"x\" 1 0 0 0 4 4 0 0 0 0 1 1\npb0=\"Q\" \"r\" 0 0 0 1 1\n"
        "[F0]\nD=\"zweiter\" 1 1\n";
    auto r = parse_b2d(text);
    REQUIRE(r.ok());
    REQUIRE(r->textures.size() == 1u);
    CHECK_EQ(r->textures[0].uid, 1);
    REQUIRE(r->frames.size() == 1u);
    CHECK_EQ(r->frames[0].name, std::string("TacMap_A1"));
    CHECK_EQ(r->frames[0].bitmaps.size(), size_t{1});
    CHECK_EQ(r->frames[0].buttons.size(), size_t{1});
    CHECK(r->find_frame("tacmap_a1") == &r->frames[0]);
    CHECK(r->find_frame("TACMAP_A1") == &r->frames[0]);
    CHECK(r->find_frame("tacmap_a") == nullptr);
}

TEST("assets: B2D Anführungszeichen") {
    // D= beginnt mit '"', endet aber mit einer Ziffer: bleibt wie es ist, "%[^"]" findet den Namen.
    // D= ganz in Anführungszeichen verliert sie (GetPrivateProfileStringA): dann passt "%[^"]" nicht mehr.
    const std::string_view text =
        "[T0]\nF='b.ppm'\nUId=0\n"
        "[F0]\nD=\"gut\" 2 3\n"
        "[F1]\nD=\"ganz gequotet\"\n";
    Diagnostics d;
    auto r = parse_b2d(text, &d);
    REQUIRE(r.ok());
    // data::Ini entfernt auch ' als Anführungszeichen (architektur.md 16).
    CHECK_EQ(r->textures[0].path, std::string("b.ppm"));
    REQUIRE(r->frames.size() == 1u);
    CHECK_EQ(r->frames[0].name, std::string("gut"));
    CHECK(has_code(d, "b2d.rahmen"));
}

TEST("assets: B2D Lücke beendet die Aufzählung") {
    const std::string_view text =
        "[T0]\nF=a.ppm\nUId=0\n"
        "[T2]\nF=c.ppm\nUId=2\n"
        "[F0]\nD=\"r\" 1 1\n"
        "B0=\"a\" 0 0 0 0 1 1 0 0 0 0 1 1\n"
        "B2=\"c\" 0 0 0 0 1 1 0 0 0 0 1 1\n"
        "PB0=\"x\" \"y\" 0 0 0 1 1\n"
        "PB1=\n"
        "PB2=\"z\" \"y\" 0 0 0 1 1\n"
        "[F2]\nD=\"danach\" 1 1\n";
    Diagnostics d;
    auto r = parse_b2d(text, &d);
    REQUIRE(r.ok());
    CHECK_EQ(r->textures.size(), size_t{1});
    REQUIRE(r->frames.size() == 1u);
    CHECK_EQ(r->frames[0].bitmaps.size(), size_t{1});
    // Leerer Wert zählt wie ein fehlender Schlüssel (GetPrivateProfileStringA liefert 0).
    CHECK_EQ(r->frames[0].buttons.size(), size_t{1});
    // Übergangen: T2, F2, B2, PB2.
    int skipped = 0;
    for (const Diagnostic& x : d) {
        if (x.code == "b2d.folge") {
            ++skipped;
            CHECK(x.line > 0);
        }
    }
    CHECK_EQ(skipped, 4);

    // T-Folge hängt an F=, nicht am Abschnitt: [T1] nur mit UId beendet sie.
    auto t = parse_b2d("[T0]\nF=a\n[T1]\nUId=4\n[T2]\nF=c\n");
    REQUIRE(t.ok());
    CHECK_EQ(t->textures.size(), size_t{1});
    CHECK_EQ(t->textures[0].uid, -1);  // Vorgabe von GetPrivateProfileIntA in fn_53a030
}

TEST("assets: B2D falsche Feldzahl") {
    const std::string_view text =
        "[F0]\nD=\"eins\" 10 10\n"
        "B0=\"a\" 0 0 0 0 1 1 0 0 0 0 1 1\n"
        "B1=\"b\" 0 0 0 0 1 1 0 0 0 0 1\n"  // 12 Felder: Bildfolge endet
        "B2=\"c\" 0 0 0 0 1 1 0 0 0 0 1 1\n"
        "PB0=\"k\" \"eins\" 0 1 2 3 4\n"  // Knöpfe eigener Durchlauf (0x404e50)
        "PB1=\"k\" \"eins\" 0 1 2 3\n"    // 6 Felder: Knopffolge endet
        "[F1]\nD=\"zwei\" 5 5\n"
        "B0=\"d\" 0 0 0 0 1 1 0 0 0 0 1 1 99\n"  // 14 Felder: passt (ORIGINAL, sscanf liest nur 13)
        "[F2]\nD=\"drei\" 5\n"                   // 2 Felder: Rahmenfolge endet
        "[F3]\nD=\"vier\" 5 5\n";
    Diagnostics d;
    auto r = parse_b2d(text, &d);
    REQUIRE(r.ok());
    REQUIRE(r->frames.size() == 2u);
    CHECK_EQ(r->frames[0].bitmaps.size(), size_t{1});
    CHECK_EQ(r->frames[0].buttons.size(), size_t{1});
    CHECK_EQ(r->frames[1].bitmaps.size(), size_t{1});
    CHECK(has_code(d, "b2d.bild"));
    CHECK(has_code(d, "b2d.knopf"));
    CHECK(has_code(d, "b2d.rahmen"));
    for (const Diagnostic& x : d) CHECK(x.line > 0);

    // Name ohne Zeichen: "%[^"]" braucht mindestens eins.
    auto e = parse_b2d("[T0]\nF=a\n[F0]\nD=\"\" 1 1\n");
    REQUIRE(e.ok());
    CHECK(e->frames.empty());
}

TEST("assets: B2D UId ungleich Index und unbekannte UId") {
    const std::string_view text =
        "[T0]\nF=a.ppm\nUId=9\n"
        "[T1]\nF=b.ppm\n"         // ohne UId: -1, kein Verweisziel
        "[T2]\nF=c.ppm\nUId=9\n"  // doppelt: erste gilt (list_c_find_c_539d40)
        "[F0]\nD=\"r\" 1 1\n"
        "B0=\"a\" 9 0 0 0 1 1 0 0 0 0 1 1\n"
        "B1=\"b\" 0 0 0 0 1 1 0 0 0 0 1 1\n"  // UId 0 gibt es nicht
        "B2=\"c\" -1 0 0 0 1 1 0 0 0 0 1 1\n";
    Diagnostics d;
    auto r = parse_b2d(text, &d);
    REQUIRE(r.ok());
    REQUIRE(r->textures.size() == 3u);
    CHECK_EQ(r->textures[1].uid, -1);
    CHECK(r->find_texture(9) == &r->textures[0]);
    CHECK(r->find_texture(0) == nullptr);
    int unknown = 0;
    for (const Diagnostic& x : d) unknown += x.code == "b2d.uid";
    CHECK_EQ(unknown, 1);
}

TEST("assets: B2D find_id nimmt das letzte Bild der Datei (ORIGINAL)") {
    // list_58_new_node_539e90 hängt vorn an, list_58_find_next_by_key_539f20 sucht ab Listenanfang.
    const std::string_view text =
        "[F0]\nD=\"k\" 1 1\n"
        "B0=\"erstes\" -1 100 0 0 1 1 0 0 0 0 0 0\n"
        "B1=\"zweites\" -1 100 0 0 1 1 0 0 0 0 0 0\n";
    auto r = parse_b2d(text);
    REQUIRE(r.ok());
    const B2dBitmap* b = r->frames[0].find_id(100);
    REQUIRE(b != nullptr);
    CHECK_EQ(b->name, std::string("zweites"));
}

TEST("assets: B2D Wertpuffer") {
    // F wird auf 0x103 Zeichen gekürzt (Puffer 0x104 in fn_53a030).
    const std::string longpath(0x150, 'p');
    Diagnostics d;
    auto r = parse_b2d("[T0]\nF=" + longpath + "\nUId=0\n", &d);
    REQUIRE(r.ok());
    CHECK_EQ(r->textures[0].path.size(), size_t{0x103});
    CHECK(has_code(d, "b2d.lang"));
}

TEST("assets: B2D Fehlerbedingung") {
    CHECK(!parse_b2d("").ok());
    CHECK(!parse_b2d("; Blue Tongue 2D file\n[Document]\nUser=x\n").ok());
    CHECK(!parse_b2d("[F0]\nD=kein Name 1 1\n").ok());
    CHECK(parse_b2d("[T0]\nF=a\n").ok());
    CHECK(parse_b2d("[F0]\nD=\"a\" 1 1\n").ok());

    files::FileSystem fs(test::temp_dir("b2d"));
    CHECK(!load_b2d(fs, "fehlt/nichts.b2d").ok());
    REQUIRE(fs.write_text("Ordner/Datei.b2d", "[T0]\nF=\".\\Tex\\a.ppm\"\nUId=1\n"));
    auto r = load_b2d(fs, "ordner\\datei.b2d");
    REQUIRE(r.ok());
    CHECK_EQ(r->path, std::string("ordner/datei.b2d"));
    CHECK_EQ(r->texture_path(r->textures[0]), std::string("ordner/Tex/a.ppm"));
}

TEST("assets: B2D Pfad relativ zum Ordner der Datei") {
    CHECK_EQ(b2d_resolve_path("fonts/Fonts_eng.b2d", ".\\Textures\\font.ppm"), std::string("fonts/Textures/font.ppm"));
    CHECK_EQ(b2d_resolve_path("game\\game.b2d", "..\\INTERFACE\\textures\\x.ppm"),
             std::string("INTERFACE/textures/x.ppm"));
    CHECK_EQ(b2d_resolve_path("a/b/c.b2d", "d.ppm"), std::string("a/b/d.ppm"));
    CHECK_EQ(b2d_resolve_path("c.b2d", ".\\d.ppm"), std::string("d.ppm"));
    CHECK_EQ(b2d_resolve_path("a/c.b2d", "\\x\\y.ppm"), std::string("x/y.ppm"));
}

// Installation

namespace {

struct Expect {
    const char* path;
    size_t t, f, b, pb;
};
// docs/engine/grafik-assets.md 2.5 (Tabelle), oberflaeche.md 2.1.
constexpr Expect kFiles[] = {
    {"interface/interface.b2d", 99, 87, 583, 206},
    {"interface/frontendtacmaps.b2d", 27, 27, 106, 0},
    {"interface/planets.b2d", 34, 11, 172, 0},
    {"fonts/font.b2d", 2, 13, 498, 0},
    {"fonts/fonts.b2d", 1, 6, 245, 0},
    {"fonts/Fonts_eng.b2d", 3, 4, 336, 0},
    {"fonts/Fonts_ger.b2d", 3, 4, 364, 0},
    {"game/game.b2d", 8, 8, 45, 12},
    {"hud/hud.b2d", 43, 40, 138, 59},
    {"hud/big_tactmap.b2d", 5, 8, 39, 3},
    {"hud/small_tactmap.b2d", 4, 11, 29, 5},
    {"hud/uniticon.b2d", 2, 6, 22, 0},
    {"common/common.b2d", 109, 7, 270, 0},
    {"common/talkinghead.b2d", 1, 1, 9, 0},
};

// Breite aus dem PPM-Kopf (nur die ersten Bytes), 0 wenn nicht lesbar.
int ppm_width(const files::FileSystem& fs, const std::string& path) {
    files::Stream s = fs.open(path);
    if (!s.is_open()) return 0;
    std::vector<uint8_t> head(512);
    head.resize(s.read(head.data(), head.size()));
    auto h = read_ppm_header(head);
    return h.ok() ? h->width : 0;
}

// Zählungen über alle B2D der Installation.
struct B2dCounts {
    size_t sum_t = 0, sum_f = 0, sum_b = 0, sum_pb = 0;
    size_t paths = 0, missing_paths = 0, uv_checked = 0, uv_bad = 0;
    size_t invisible = 0, visible = 0, bad_refs = 0, max_name = 0, unknown_uid = 0;
    std::map<std::string, int> widths;  // Texturbreite je Pfad
};

// Befund: interface.b2d, Rahmen MissionResults ([F70]), verweist mit 8 Bildern auf UId 261, die es nicht gibt; das
// Original zeichnet sie nicht (+0x30 bleibt 0, fn_53a030). Sonst keine Diagnostic.
void check_b2d_diagnostics(const Expect& e, const Diagnostics& d, B2dCounts& n) {
    for (const Diagnostic& x : d) {
        if (x.code == "b2d.uid" && std::string_view(e.path) == "interface/interface.b2d") {
            ++n.unknown_uid;
            continue;
        }
        test::fail(__FILE__, __LINE__, std::string(e.path) + ": " + x.code + " " + x.text);
    }
}

void check_b2d_textures(const files::FileSystem& fs, const Expect& e, const B2dDocument& doc, B2dCounts& n) {
    for (const B2dTexture& t : doc.textures) {
        ++n.paths;
        if (!fs.exists(doc.texture_path(t))) {
            ++n.missing_paths;
            test::fail(__FILE__, __LINE__, std::string(e.path) + ": Textur fehlt: " + doc.texture_path(t));
        }
    }
}

// Eine geladene Datei der Installation.
struct B2dFile {
    const files::FileSystem& fs;
    const Expect& e;
    const B2dDocument& doc;
};

// UV-Prüfung (oberflaeche.md 2.2): bei Bildern mit Textur und u > 0 gilt sx / Texturbreite == u.
void check_b2d_bitmap_uv(const B2dFile& file, const B2dFrame& f, B2dCounts& n) {
    const files::FileSystem& fs = file.fs;
    const Expect& e = file.e;
    const B2dDocument& doc = file.doc;
    for (const B2dBitmap& bm : f.bitmaps) {
        n.max_name = std::max(n.max_name, bm.name.size());
        const B2dTexture* t = doc.find_texture(bm.texture_uid);
        if (!t || !(bm.u > 0.0f)) continue;
        const std::string p = doc.texture_path(*t);
        auto it = n.widths.find(p);
        if (it == n.widths.end()) it = n.widths.emplace(p, ppm_width(fs, p)).first;
        ++n.uv_checked;
        if (it->second <= 0 || std::fabs(static_cast<double>(bm.src_x) / it->second - bm.u) >= 0.0005) {
            ++n.uv_bad;
            test::fail(__FILE__, __LINE__, std::string(e.path) + ": UV passt nicht: " + f.name + "/" + bm.name);
        }
    }
}

// Jeder sichtbare Knopf verweist auf einen Rahmen derselben Datei mit den Bildern 100 und 101.
void check_b2d_buttons(const Expect& e, const B2dDocument& doc, const B2dFrame& f, B2dCounts& n) {
    for (const B2dButton& k : f.buttons) {
        n.max_name = std::max({n.max_name, k.control.size(), k.frame.size()});
        if (k.invisible()) {
            ++n.invisible;
            continue;
        }
        ++n.visible;
        const B2dFrame* s = doc.find_frame(k.frame);
        if (!s || !s->find_id(100) || !s->find_id(101)) {
            ++n.bad_refs;
            test::fail(__FILE__, __LINE__, std::string(e.path) + ": Knopf ohne Zustandsrahmen: " + k.frame);
        }
    }
}

void check_b2d_file(const files::FileSystem& fs, const Expect& e, B2dCounts& n) {
    Diagnostics d;
    auto r = load_b2d(fs, e.path, &d);
    REQUIRE(r.ok());
    const B2dDocument& doc = *r;
    check_b2d_diagnostics(e, d, n);
    size_t b = 0, pb = 0;
    for (const B2dFrame& f : doc.frames) {
        b += f.bitmaps.size();
        pb += f.buttons.size();
        n.max_name = std::max(n.max_name, f.name.size());
    }
    CHECK_EQ(doc.textures.size(), e.t);
    CHECK_EQ(doc.frames.size(), e.f);
    CHECK_EQ(b, e.b);
    CHECK_EQ(pb, e.pb);
    n.sum_t += doc.textures.size();
    n.sum_f += doc.frames.size();
    n.sum_b += b;
    n.sum_pb += pb;

    check_b2d_textures(fs, e, doc, n);
    for (const B2dFrame& f : doc.frames) {
        check_b2d_bitmap_uv({fs, e, doc}, f, n);
        check_b2d_buttons(e, doc, f, n);
    }
}

}  // namespace

TEST("assets: B2D alle 14 Dateien der Installation") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    B2dCounts n;
    for (const Expect& e : kFiles) check_b2d_file(fs, e, n);
    CHECK_EQ(n.sum_t, size_t{341});
    CHECK_EQ(n.sum_f, size_t{233});
    CHECK_EQ(n.sum_b, size_t{2856});
    CHECK_EQ(n.sum_pb, size_t{285});
    CHECK_EQ(n.paths, size_t{341});
    CHECK_EQ(n.missing_paths, size_t{0});
    CHECK_EQ(n.uv_checked, size_t{2008});
    CHECK_EQ(n.uv_bad, size_t{0});
    CHECK_EQ(n.invisible, size_t{23});
    CHECK_EQ(n.visible, size_t{262});
    CHECK_EQ(n.bad_refs, size_t{0});
    CHECK_EQ(n.unknown_uid, size_t{8});
    // Kein Name erreicht die 0x40-Byte-Puffer des Originals (ABWEICHUNG in b2d.cpp greift in den Daten nicht).
    CHECK(n.max_name < 0x40);
}

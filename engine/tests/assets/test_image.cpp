// Tests zu assets/image.h: PPM-Kopf und -Dekoder (P6, P7 in der Form von pnm_load_1000ee60), Stufenzahl wie
// 0x100105c0, Mip-Kette. Bilder werden im Test gebaut; mit RESTTA_DATA zusätzlich alle .ppm der Installation.
#include "test.h"

#include "assets/image.h"
#include "core/files.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <string_view>
#include <vector>

using namespace restta;
using namespace restta::assets;

namespace {

// Kopf als Text plus Pixelbytes.
std::vector<uint8_t> ppm(std::string_view head, std::vector<uint8_t> pixels = {}) {
    std::vector<uint8_t> v(head.begin(), head.end());
    v.insert(v.end(), pixels.begin(), pixels.end());
    return v;
}

std::vector<uint8_t> ramp(size_t n, uint8_t start = 0) {
    std::vector<uint8_t> v(n);
    for (size_t i = 0; i < n; ++i) v[i] = static_cast<uint8_t>(start + i);
    return v;
}

Image make(int w, int h, PixelFormat f, std::vector<uint8_t> pixels) {
    Image img;
    img.width = w;
    img.height = h;
    img.format = f;
    img.pixels = std::move(pixels);
    return img;
}

}  // namespace

// ---------------------------------------------------------------- Kopf

TEST("assets: PPM-Kopf P6 und P7") {
    const auto a = ppm("P6\n4 2\n255\n");
    auto h = read_ppm_header(a);
    REQUIRE(h.ok());
    CHECK(!h->alpha);
    CHECK_EQ(h->width, 4);
    CHECK_EQ(h->height, 2);
    CHECK_EQ(h->maxval, 255);
    CHECK_EQ(h->data_offset, a.size());

    // P7 ist der P6-Kopf mit Alpha, kein Netpbm-PAM (wie export/pows/tsource/targetgreen_alpha.ppm).
    const auto b = ppm("P7\n128 128\n255\n");
    auto h7 = read_ppm_header(b);
    REQUIRE(h7.ok());
    CHECK(h7->alpha);
    CHECK_EQ(h7->width, 128);
    CHECK_EQ(h7->data_offset, b.size());

    // Ein echter PAM-Kopf scheitert (WIDTH ist keine Zahl), wie im Original.
    CHECK(!read_ppm_header(ppm("P7\nWIDTH 4\nHEIGHT 4\nDEPTH 4\nMAXVAL 255\nTUPLTYPE RGB_ALPHA\nENDHDR\n")).ok());
}

TEST("assets: PPM-Kopf mit Kommentaren und Leerraum") {
    // Kommentar nach der Magie (wie die Dateien aus dem Photoshop-Plugin) und zwischen den Zahlen.
    const auto a = ppm("P6\n# File created by a plugin.\n8 # Breite\n#ganze Zeile\n4\n255\n");
    auto h = read_ppm_header(a);
    REQUIRE(h.ok());
    CHECK_EQ(h->width, 8);
    CHECK_EQ(h->height, 4);
    CHECK_EQ(h->maxval, 255);
    CHECK_EQ(h->data_offset, a.size());

    // \r\n, Tabulator, Vorschub; Kommentar endet auch an '\r'.
    const auto b = ppm("P6\r\n#x\r\n\t16\v\f 16 \r255\r");
    auto hb = read_ppm_header(b);
    REQUIRE(hb.ok());
    CHECK_EQ(hb->width, 16);
    CHECK_EQ(hb->height, 16);
    CHECK_EQ(hb->data_offset, b.size());

    // Genau ein Zeichen nach Maxval gehört zum Kopf: ein zweites Leerzeichen ist schon das erste Pixelbyte.
    const auto c = ppm("P6\n1 1\n255\n\n");
    auto hc = read_ppm_header(c);
    REQUIRE(hc.ok());
    CHECK_EQ(hc->data_offset, c.size() - 1);

    // Ein Kommentar direkt nach Maxval verschluckt die Zeile bis zum Umbruch (pnm_read_char_1000ec50).
    const auto d = ppm("P6\n1 1\n255#x\nabc");
    auto hd = read_ppm_header(d);
    REQUIRE(hd.ok());
    CHECK_EQ(hd->data_offset, d.size() - 3);

    // Jedes Nicht-Ziffernzeichen beendet eine Zahl (hier ein Buchstabe nach der Breite).
    auto he = read_ppm_header(ppm("P6\n4x4 255\n"));
    REQUIRE(he.ok());
    CHECK_EQ(he->width, 4);
    CHECK_EQ(he->height, 4);
}

TEST("assets: PPM-Kopf drittes Byte ungeprüft (ORIGINAL)") {
    // 0x1000ed80/0x1000edf0 lesen Magie plus ein Byte per fread und prüfen dieses Byte nicht.
    auto a = read_ppm_header(ppm("P6x4 4 255\n"));
    REQUIRE(a.ok());
    CHECK_EQ(a->width, 4);
    CHECK_EQ(a->height, 4);
    // Ein '#' an dieser Stelle leitet darum keinen Kommentar ein, der Kommentartext ist keine Zahl.
    CHECK(!read_ppm_header(ppm("P6#Kommentar\n4 4 255\n")).ok());
    // Ohne Trenner gehört die erste Ziffer zum verschluckten Byte.
    auto b = read_ppm_header(ppm("P64 4 255 1\n"));
    REQUIRE(b.ok());
    CHECK_EQ(b->width, 4);
    CHECK_EQ(b->height, 255);
    CHECK_EQ(b->maxval, 1);
}

TEST("assets: PPM-Kopf Fehlerfälle") {
    CHECK(!read_ppm_header(ppm("")).ok());
    CHECK(!read_ppm_header(ppm("P6")).ok());
    CHECK(!read_ppm_header(ppm("P5\n4 4\n255\n")).ok());
    CHECK(!read_ppm_header(ppm("P3\n4 4\n255\n")).ok());
    CHECK(!read_ppm_header(ppm("Q6\n4 4\n255\n")).ok());
    CHECK(!read_ppm_header(ppm("p6\n4 4\n255\n")).ok());
    CHECK(!read_ppm_header(ppm("P6\n4 4\n")).ok());                 // Maxval fehlt
    CHECK(!read_ppm_header(ppm("P6\n4 4\n255")).ok());              // Dateiende direkt nach der letzten Ziffer
    CHECK(!read_ppm_header(ppm("P6\n-4 4\n255\n")).ok());           // kein Vorzeichen
    CHECK(!read_ppm_header(ppm("P6\n4 4\n255#offen")).ok());        // Kommentar nach Maxval bis Dateiende
    CHECK(!read_ppm_header(ppm("P6\n99999999999 4\n255\n")).ok());  // zu groß für int
    auto e = read_ppm_header(ppm("P5\n"));
    CHECK(!e.error().empty());
}

// ---------------------------------------------------------------- Dekoder

TEST("assets: PPM P6 dekodieren, Zeilen in Dateireihenfolge") {
    const auto px = ramp(2 * 2 * 3, 1);
    auto img = decode_ppm(ppm("P6\n2 2\n255\n", px));
    REQUIRE(img.ok());
    CHECK_EQ(img->width, 2);
    CHECK_EQ(img->height, 2);
    CHECK(img->format == PixelFormat::Rgb8);
    CHECK_EQ(img->channels(), 3);
    REQUIRE(img->pixels.size() == px.size());
    // Erstes Pixel der Datei landet bei pixels[0] (oberste Zeile = UV v 0), keine Spiegelung.
    CHECK(img->pixels == px);
    CHECK_EQ(static_cast<int>(img->pixels[0]), 1);
    CHECK_EQ(static_cast<int>(img->pixels[6]), 7);  // erstes Pixel der zweiten Zeile
}

TEST("assets: PPM P7 dekodieren (RGBA)") {
    const auto px = ramp(4 * 2 * 4, 100);
    auto img = decode_ppm(ppm("P7\n# Alpha\n4 2\n255\n", px));
    REQUIRE(img.ok());
    CHECK(img->format == PixelFormat::Rgba8);
    CHECK_EQ(img->channels(), 4);
    CHECK(img->pixels == px);
    CHECK_EQ(static_cast<int>(img->pixels[3]), 103);  // viertes Byte ist Alpha des ersten Pixels
}

TEST("assets: PPM dekodieren Fehlerfälle") {
    CHECK(!decode_ppm(ppm("P6\n2 2\n15\n", ramp(12))).ok());           // Maxval 15
    CHECK(!decode_ppm(ppm("P6\n2 2\n65535\n", ramp(24))).ok());        // Maxval 16 Bit
    CHECK(!decode_ppm(ppm("P6\n3 4\n255\n", ramp(36))).ok());          // Breite 3
    CHECK(!decode_ppm(ppm("P6\n4 6\n255\n", ramp(72))).ok());          // Höhe 6
    CHECK(!decode_ppm(ppm("P6\n0 4\n255\n")).ok());                    // Breite 0
    CHECK(!decode_ppm(ppm("P6\n2 2\n255\n", ramp(11))).ok());          // ein Byte zu wenig
    CHECK(!decode_ppm(ppm("P7\n2 2\n255\n", ramp(12))).ok());          // P7 braucht 4 Byte je Pixel
    CHECK(!decode_ppm(ppm("P6\n65536 65536\n255\n", ramp(16))).ok());  // riesig, ohne Daten
    auto bad = decode_ppm(ppm("P6\n2 2\n15\n", ramp(12)));
    CHECK(!bad.error().empty());
    // Bytes nach dem Bild stören nicht (das Original liest nur w x h x Kanäle).
    auto extra = decode_ppm(ppm("P6\n1 1\n255\n", ramp(5)));
    REQUIRE(extra.ok());
    CHECK_EQ(extra->pixels.size(), size_t{3});
    // Nicht quadratisch ist erlaubt, solange beide Kanten Zweierpotenzen sind.
    CHECK(decode_ppm(ppm("P6\n8 2\n255\n", ramp(48))).ok());
}

TEST("assets: to_rgba") {
    const Image rgb = make(2, 1, PixelFormat::Rgb8, {1, 2, 3, 4, 5, 6});
    const Image a = to_rgba(rgb);
    CHECK(a.format == PixelFormat::Rgba8);
    CHECK_EQ(a.width, 2);
    CHECK_EQ(a.height, 1);
    CHECK(a.pixels == std::vector<uint8_t>({1, 2, 3, 255, 4, 5, 6, 255}));
    const Image rgba = make(1, 1, PixelFormat::Rgba8, {9, 8, 7, 6});
    const Image b = to_rgba(rgba);
    CHECK(b.format == PixelFormat::Rgba8);
    CHECK(b.pixels == rgba.pixels);
}

// ---------------------------------------------------------------- Mips

TEST("assets: original_mip_count wie 0x100105c0") {
    CHECK_EQ(original_mip_count(256), 6);
    CHECK_EQ(original_mip_count(128), 5);
    CHECK_EQ(original_mip_count(64), 4);
    CHECK_EQ(original_mip_count(32), 3);
    CHECK_EQ(original_mip_count(16), 2);
    CHECK_EQ(original_mip_count(8), 1);
    CHECK_EQ(original_mip_count(4), 0);
    CHECK_EQ(original_mip_count(2), 0);
    CHECK_EQ(original_mip_count(1), 0);
    CHECK_EQ(original_mip_count(0), 0);
    CHECK_EQ(original_mip_count(-8), 0);
    // Keine Zweierpotenz: abgeschnittener Zweierlogarithmus.
    CHECK_EQ(original_mip_count(255), 5);
    CHECK_EQ(original_mip_count(300), 6);
    // Alle Zweierpotenzen: genau log2 - 2 (die Konstante 1.442695041 liegt über 1/ln 2, kein Abrutschen).
    for (int k = 3; k <= 30; ++k) CHECK_EQ(original_mip_count(1 << k), k - 2);
    for (int k = 3; k <= 29; ++k) CHECK_EQ(original_mip_count((1 << k) - 1), k - 3);
    // Die Konstante ist um etwa 7.7e-11 relativ zu groß: Erst bei 2^30 - 1 hebt das den Logarithmus über die
    // nächste ganze Zahl (gleiches Ergebnis mit der x87-Rechnung des Originals, Spanne 1e-9 gegen 1e-16 Rundung).
    CHECK_EQ(original_mip_count((1 << 30) - 1), 28);
}

TEST("assets: build_mips Kastenfilter an 4x4 (von Hand gerechnet)") {
    // R steigt um 10, G prüft das Runden, B bleibt 7.
    const uint8_t r[16] = {0, 10, 20, 30, 40, 50, 60, 70, 80, 90, 100, 110, 120, 130, 140, 150};
    const uint8_t g[16] = {1, 0, 1, 1, 0, 0, 1, 0, 3, 3, 255, 255, 3, 2, 255, 254};
    std::vector<uint8_t> px;
    for (int i = 0; i < 16; ++i) px.insert(px.end(), {r[i], g[i], 7});
    const Image base = make(4, 4, PixelFormat::Rgb8, px);

    const auto mips = build_mips(base, 2);
    REQUIRE(mips.size() == 2);
    CHECK_EQ(mips[0].width, 2);
    CHECK_EQ(mips[0].height, 2);
    CHECK(mips[0].format == PixelFormat::Rgb8);
    // R: (0+10+40+50)/4 = 25, (20+30+60+70)/4 = 45, (80+90+120+130)/4 = 105, (100+110+140+150)/4 = 125.
    // G: (1+0+0+0+2)/4 = 0, (1+1+1+0+2)/4 = 1, (3+3+3+2+2)/4 = 3, (255+255+255+254+2)/4 = 255.
    CHECK(mips[0].pixels == std::vector<uint8_t>({25, 0, 7, 45, 1, 7, 105, 3, 7, 125, 255, 7}));
    CHECK_EQ(mips[1].width, 1);
    CHECK_EQ(mips[1].height, 1);
    // R: (25+45+105+125)/4 = 75; G: (0+1+3+255+2)/4 = 65.
    CHECK(mips[1].pixels == std::vector<uint8_t>({75, 65, 7}));

    // Weitere Stufen über 1x1 hinaus gibt es nicht.
    CHECK_EQ(build_mips(base, 5).size(), size_t{2});
    CHECK(build_mips(base, 0).empty());
    CHECK(build_mips(base, -1).empty());
    CHECK(build_mips(Image{}, 3).empty());
}

TEST("assets: build_mips mittelt Alpha mit") {
    // 2x2 RGBA: Alpha 0, 255, 255, 255 -> (765 + 2) / 4 = 191; R 200, 0, 0, 0 -> 50.
    const Image base = make(2, 2, PixelFormat::Rgba8, {200, 0, 0, 0, 0, 0, 0, 255, 0, 0, 0, 255, 0, 0, 0, 255});
    const auto mips = build_mips(base, 1);
    REQUIRE(mips.size() == 1);
    CHECK(mips[0].format == PixelFormat::Rgba8);
    CHECK(mips[0].pixels == std::vector<uint8_t>({50, 0, 0, 191}));
}

TEST("assets: build_mips nicht quadratisch") {
    // 4x2 -> 2x1 -> 1x1; bei Höhe 1 zählt die Zeile doppelt.
    const Image base =
        make(4, 2, PixelFormat::Rgb8, {10, 0, 0, 20, 0, 0, 30, 0, 0, 40, 0, 0, 50, 0, 0, 60, 0, 0, 70, 0, 0, 80, 0, 0});
    const auto mips = build_mips(base, 3);
    REQUIRE(mips.size() == 2);
    CHECK_EQ(mips[0].width, 2);
    CHECK_EQ(mips[0].height, 1);
    CHECK(mips[0].pixels == std::vector<uint8_t>({35, 0, 0, 55, 0, 0}));  // (10+20+50+60+2)/4, (30+40+70+80+2)/4
    CHECK_EQ(mips[1].width, 1);
    CHECK_EQ(mips[1].height, 1);
    CHECK(mips[1].pixels == std::vector<uint8_t>({45, 0, 0}));  // (35+55+35+55+2)/4
}

TEST("assets: build_mips mit original_mip_count an 256x256") {
    const Image base = make(256, 256, PixelFormat::Rgba8, std::vector<uint8_t>(256 * 256 * 4, 77));
    const auto mips = build_mips(base, original_mip_count(base.width));
    REQUIRE(mips.size() == 6);
    CHECK_EQ(mips.back().width, 4);  // 128, 64, 32, 16, 8, 4
    CHECK_EQ(mips.back().height, 4);
    CHECK_EQ(mips.back().pixels.size(), size_t{4 * 4 * 4});
    for (const auto& m : mips) {
        bool same = true;
        for (uint8_t v : m.pixels) same = same && v == 77;
        CHECK(same);
    }
}

// ---------------------------------------------------------------- Installation

namespace {

bool ends_with_ppm(const std::string& name) {
    return name.size() > 4 && files::iequals(std::string_view(name).substr(name.size() - 4), ".ppm");
}

void collect_ppm(const files::FileSystem& fs, const std::string& dir, std::vector<std::string>& out) {
    for (const auto& name : fs.list(dir)) {
        const std::string path = dir.empty() ? name : dir + "/" + name;
        if (fs.is_dir(path))
            collect_ppm(fs, path, out);
        else if (ends_with_ppm(name))
            out.push_back(path);
    }
}

}  // namespace

TEST("assets: alle PPM der Installation") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    std::vector<std::string> paths;
    collect_ppm(fs, "", paths);

    int total = 0, rgb = 0, rgba = 0, comment = 0, exact = 0, square = 0, errors = 0, mip_ok = 0;
    std::map<int, int> sizes;  // Kantenlänge -> Anzahl (nur quadratische)
    for (const auto& path : paths) {
        ++total;
        const auto data = fs.read_all(path);
        if (!data) {
            ++errors;
            test::fail(__FILE__, __LINE__, "nicht lesbar: " + path);
            continue;
        }
        const auto header = read_ppm_header(*data);
        auto img = decode_ppm(*data);
        if (!header || !img) {
            ++errors;
            test::fail(__FILE__, __LINE__, path + ": " + (header ? img.error() : header.error()));
            continue;
        }
        const bool alpha = img->format == PixelFormat::Rgba8;
        CHECK(alpha == header->alpha);
        if (alpha)
            ++rgba;
        else
            ++rgb;
        if (std::memchr(data->data(), '#', header->data_offset)) ++comment;
        if (data->size() == header->data_offset + img->pixels.size()) ++exact;
        if (img->width == img->height) {
            ++square;
            ++sizes[img->width];
        }
        const int count = original_mip_count(img->width);
        const auto mips = build_mips(*img, count);
        if (static_cast<int>(mips.size()) == count &&
            (count == 0 || (mips.back().width == img->width >> count && mips.back().height == img->height >> count)))
            ++mip_ok;
    }

    std::printf(
        "    PPM: %d Dateien, %d RGB (P6), %d RGBA (P7), %d mit Kommentar, %d mit Größe exakt, %d quadratisch, "
        "%d Fehler, %d Mip-Ketten ok\n",
        total, rgb, rgba, comment, exact, square, errors, mip_ok);
    std::printf("    Größen:");
    for (auto it = sizes.rbegin(); it != sizes.rend(); ++it) std::printf(" %d²=%d", it->first, it->second);
    std::printf("\n");

    // Zahlen aus docs/engine/grafik-assets.md 2.1 und docs/engine/renderer.md 2.1.
    CHECK_EQ(total, 5558);
    CHECK_EQ(rgb, 4864);
    CHECK_EQ(rgba, 694);
    CHECK_EQ(comment, 859);
    CHECK_EQ(errors, 0);
    CHECK_EQ(exact, total);
    CHECK_EQ(square, total);
    CHECK_EQ(mip_ok, total);
    CHECK_EQ(sizes[128], 3001);
    CHECK_EQ(sizes[64], 1199);
    CHECK_EQ(sizes[32], 767);
    CHECK_EQ(sizes[256], 520);
    CHECK_EQ(sizes[16], 48);
    CHECK_EQ(sizes[8], 13);
    CHECK_EQ(sizes[4], 10);
    CHECK_EQ(sizes.size(), size_t{7});
}

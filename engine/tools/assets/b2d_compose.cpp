// restta_b2d_compose: setzt einen Rahmen eines B2D-Dokuments ohne OpenGL zu einem Bild zusammen (Software-Blit der
// Bilder mit ihren UV-Ausschnitten über assets/image.h) und schreibt es als PNG neben die Exe. Zweck: Lage, Ausschnitt
// und Spiegelung der B2D-Daten gegen Screenshots des Originals prüfen, ohne Spiel und ohne Renderer
// (docs/engine/grafik-assets.md 5.3, Arbeitspaket b2d_compose). Log: exe_dir() + restta_b2d_compose.log.
//
// Aufruf: restta_b2d_compose --data ORDNER [Optionen] B2D RAHMEN [TEXT [SCHRIFTDATEI]]
//   B2D            Spielpfad der .b2d, z.B. interface/interface.b2d
//   RAHMEN         Rahmenname (ohne Groß-/Kleinschreibung); "-" = kein Rahmen, nur Text
//   TEXT           optional: Text in einer Schrift (Bytes wie übergeben, cp1252)
//   SCHRIFTDATEI   optional: Schrift-B2D, Vorgabe Fonts/Fonts_eng.b2d
// Optionen:
//   --out NAME         Dateiname der PNG (relativ zum Ordner der Exe), Vorgabe b2d_<rahmen>.png
//   --canvas BxH       Bildgröße, Vorgabe: Größe des Rahmens (bzw. des Texts)
//   --at X,Y           Ursprung des Rahmens im Bild, Vorgabe 0,0
//   --add NAME@X,Y     weiteren Rahmen desselben Dokuments dazulegen (mehrfach)
//   --buttons ID       je Knopf (PB) des Rahmens das Zustandsbild mit dieser Kennung (100, 101, 102) zeichnen
//   --boxes            Rechtecke ohne Textur grau und Knopfflächen grün umranden
//   --file-order       Bilder in Dateireihenfolge statt in der des Originals zeichnen (nur zur Gegenprobe)
//   --font-frame NAME  Schriftrahmen, Vorgabe FrontEnd
//   --text-at X,Y      Lage des Texts, Vorgabe 8,8
//
// Zeichnen wie das Original, soweit belegt:
// - Ein Bild wird nur mit Textur gezeichnet (Knotenfeld +0x30, list58_call_53a780_53b030 0x53b030): UId >= 0 und
//   vorhanden. Lage = Rahmenursprung + (x, y), Größe (w, h), Ausschnitt (u, v, du, dv); v = 0 ist die erste Zeile
//   der Datei (grafik-assets.md 2.2), es wird nirgends gespiegelt.
// - Reihenfolge: 0x53b030 läuft die Liste des Rahmens ab, die umgekehrt zur Datei steht (list_58_new_node_539e90
//   hängt vorn an). Das letzte Bild der Datei kommt also zuerst, das erste liegt oben. Am Bild belegt: Hauptmenü
//   (StarshipTroopersBackground, FederalNetwork, SelectOption bei 187,389) gegen den Screenshot
//   gegenprobe-off-all-12s.png (640x480 auf 656x539 gestreckt): auf den 2183 Pixeln, in denen sich beide
//   Reihenfolgen unterscheiden, mittlere Abweichung 0,00 in dieser Reihenfolge, 4,46 in Dateireihenfolge.
// - Schrift: je Byte die Glyphe am Stift, Vorschub = Breite (glyphs_draw_538550 0x538550); die Lage der Glyphe im
//   Schriftrahmen bleibt ungenutzt (0x53a900).
// - Abtastung: nächster Texel an der Pixelmitte, Alpha gemischt über schwarzem Grund. Im selben Vergleich ganzes
//   Bild 0,28 Abweichung je Kanal (gespiegelt rund 67): die Oberfläche erscheint 1:1 ohne sichtbare Filterung.
//
// PNG: Farbtyp 2 (RGB, 8 Bit), IDAT als zlib mit unkomprimierten Deflate-Blöcken, eigene CRC32 und Adler32.
#include "assets/b2d.h"
#include "assets/font.h"
#include "assets/image.h"
#include "core/files.h"
#include "core/log.h"
#include "platform/platform.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace {

namespace pf = restta::platform;
namespace rlog = restta::log;
namespace files = restta::files;
using namespace restta::assets;

// ---------------------------------------------------------------- PNG

uint32_t crc32_update(uint32_t crc, const uint8_t* p, size_t n) {
    static const std::array<uint32_t, 256> table = [] {
        std::array<uint32_t, 256> t{};
        for (uint32_t i = 0; i < 256; ++i) {
            uint32_t c = i;
            for (int k = 0; k < 8; ++k) c = (c & 1) ? 0xedb88320u ^ (c >> 1) : c >> 1;
            t[i] = c;
        }
        return t;
    }();
    crc = ~crc;
    for (size_t i = 0; i < n; ++i) crc = table[(crc ^ p[i]) & 0xff] ^ (crc >> 8);
    return ~crc;
}

uint32_t adler32(const uint8_t* p, size_t n) {
    uint32_t a = 1, b = 0;
    for (size_t i = 0; i < n; ++i) {
        a = (a + p[i]) % 65521u;
        b = (b + a) % 65521u;
    }
    return (b << 16) | a;
}

void put_be32(std::vector<uint8_t>& out, uint32_t v) {
    for (int s = 24; s >= 0; s -= 8) out.push_back(static_cast<uint8_t>(v >> s));
}

void put_chunk(std::vector<uint8_t>& out, const char* type, const std::vector<uint8_t>& data) {
    put_be32(out, static_cast<uint32_t>(data.size()));
    const size_t start = out.size();
    out.insert(out.end(), type, type + 4);
    out.insert(out.end(), data.begin(), data.end());
    put_be32(out, crc32_update(0, out.data() + start, out.size() - start));
}

// zlib-Strom aus unkomprimierten Deflate-Blöcken (BTYPE 00, je höchstens 65535 Byte).
std::vector<uint8_t> zlib_stored(const std::vector<uint8_t>& raw) {
    std::vector<uint8_t> z{0x78, 0x01};
    size_t pos = 0;
    do {
        const size_t n = std::min<size_t>(raw.size() - pos, 65535);
        const bool last = pos + n == raw.size();
        z.push_back(last ? 1 : 0);
        z.push_back(static_cast<uint8_t>(n));
        z.push_back(static_cast<uint8_t>(n >> 8));
        z.push_back(static_cast<uint8_t>(~n));
        z.push_back(static_cast<uint8_t>(~n >> 8));
        z.insert(z.end(), raw.begin() + static_cast<std::ptrdiff_t>(pos), raw.begin() + static_cast<std::ptrdiff_t>(pos + n));
        pos += n;
    } while (pos < raw.size());
    put_be32(z, adler32(raw.data(), raw.size()));
    return z;
}

std::vector<uint8_t> encode_png(int w, int h, const std::vector<uint8_t>& rgb) {
    std::vector<uint8_t> out{0x89, 'P', 'N', 'G', 0x0d, 0x0a, 0x1a, 0x0a};
    std::vector<uint8_t> ihdr;
    put_be32(ihdr, static_cast<uint32_t>(w));
    put_be32(ihdr, static_cast<uint32_t>(h));
    ihdr.insert(ihdr.end(), {8, 2, 0, 0, 0});  // 8 Bit, RGB, Deflate, Filter 0, ohne Zeilensprung
    put_chunk(out, "IHDR", ihdr);
    std::vector<uint8_t> raw;
    const size_t row = static_cast<size_t>(w) * 3;
    raw.reserve((row + 1) * static_cast<size_t>(h));
    for (int y = 0; y < h; ++y) {
        raw.push_back(0);  // Filter None
        const auto* p = rgb.data() + row * static_cast<size_t>(y);
        raw.insert(raw.end(), p, p + row);
    }
    put_chunk(out, "IDAT", zlib_stored(raw));
    put_chunk(out, "IEND", {});
    return out;
}

bool self_check() {
    const char* iend = "IEND";
    const char* wiki = "Wikipedia";
    return crc32_update(0, reinterpret_cast<const uint8_t*>(iend), 4) == 0xae426082u &&
           adler32(reinterpret_cast<const uint8_t*>(wiki), 9) == 0x11e60398u;
}

// ---------------------------------------------------------------- Bild

struct Canvas {
    int w = 0, h = 0;
    std::vector<uint8_t> rgb;
    Canvas(int width, int height) : w(width), h(height), rgb(static_cast<size_t>(width) * height * 3, 0) {}

    void blend(int x, int y, const uint8_t* rgba) {
        if (x < 0 || y < 0 || x >= w || y >= h) return;
        uint8_t* d = &rgb[(static_cast<size_t>(y) * w + x) * 3];
        const int a = rgba[3];
        for (int k = 0; k < 3; ++k) d[k] = static_cast<uint8_t>((rgba[k] * a + d[k] * (255 - a) + 127) / 255);
    }
    void outline(int x, int y, int bw, int bh, uint8_t r, uint8_t g, uint8_t b) {
        const uint8_t c[4] = {r, g, b, 255};
        for (int i = 0; i < bw; ++i) {
            blend(x + i, y, c);
            blend(x + i, y + bh - 1, c);
        }
        for (int j = 0; j < bh; ++j) {
            blend(x, y + j, c);
            blend(x + bw - 1, y + j, c);
        }
    }
};

// Ausschnitt (u, v, du, dv) des Bildes img (RGBA) auf das Rechteck (x, y, w, h), nächster Texel an der Pixelmitte.
void blit(Canvas& c, const Image& img, int x, int y, int w, int h, float u, float v, float du, float dv) {
    if (w <= 0 || h <= 0 || img.width <= 0 || img.height <= 0) return;
    for (int j = 0; j < h; ++j) {
        const float t = v + (static_cast<float>(j) + 0.5f) / static_cast<float>(h) * dv;
        const int ty = std::clamp(static_cast<int>(std::floor(t * static_cast<float>(img.height))), 0, img.height - 1);
        for (int i = 0; i < w; ++i) {
            const float s = u + (static_cast<float>(i) + 0.5f) / static_cast<float>(w) * du;
            const int tx = std::clamp(static_cast<int>(std::floor(s * static_cast<float>(img.width))), 0, img.width - 1);
            c.blend(x + i, y + j, &img.pixels[(static_cast<size_t>(ty) * img.width + tx) * 4]);
        }
    }
}

class Textures {
public:
    explicit Textures(const files::FileSystem& fs) : fs_(fs) {}
    // RGBA-Bild der Textur eines Dokuments oder nullptr (einmal je Pfad geladen, Fehler einmal geloggt).
    const Image* get(const B2dDocument& doc, const B2dTexture& t) {
        const std::string path = doc.texture_path(t);
        auto it = cache_.find(path);
        if (it != cache_.end()) return it->second.width > 0 ? &it->second : nullptr;
        Image img;
        if (auto bytes = fs_.read_all(path)) {
            auto r = decode_ppm(*bytes);
            if (r) img = to_rgba(*r);
            else rlog::error("Textur %s: %s", path.c_str(), r.error().c_str());
        } else {
            rlog::error("Textur fehlt: %s", path.c_str());
        }
        it = cache_.emplace(path, std::move(img)).first;
        return it->second.width > 0 ? &it->second : nullptr;
    }

private:
    const files::FileSystem& fs_;
    std::map<std::string, Image> cache_;
};

struct Placed {
    std::string frame;
    int x = 0, y = 0;
};

struct Options {
    std::string data, out, font_frame = "FrontEnd";
    std::vector<std::string> positional;
    std::vector<Placed> frames;  // Hauptrahmen zuerst (--at), dann --add
    int canvas_w = 0, canvas_h = 0;
    int text_x = 8, text_y = 8;
    int button_id = -1;
    bool boxes = false;
    bool file_order = false;
};

bool parse_pair(const char* s, char sep, int& a, int& b) {
    char* end = nullptr;
    a = static_cast<int>(std::strtol(s, &end, 10));
    if (!end || *end != sep) return false;
    b = static_cast<int>(std::strtol(end + 1, &end, 10));
    return end && *end == '\0';
}

bool parse_args(int argc, char** argv, Options& o) {
    int at_x = 0, at_y = 0;
    for (int i = 1; i < argc; ++i) {
        const std::string_view a = argv[i];
        const bool has = i + 1 < argc;
        if (a == "--data" && has) o.data = argv[++i];
        else if (a == "--out" && has) o.out = argv[++i];
        else if (a == "--font-frame" && has) o.font_frame = argv[++i];
        else if (a == "--boxes") o.boxes = true;
        else if (a == "--file-order") o.file_order = true;
        else if (a == "--buttons" && has) o.button_id = std::atoi(argv[++i]);
        else if (a == "--canvas" && has) {
            if (!parse_pair(argv[++i], 'x', o.canvas_w, o.canvas_h)) return false;
        } else if (a == "--at" && has) {
            if (!parse_pair(argv[++i], ',', at_x, at_y)) return false;
        } else if (a == "--text-at" && has) {
            if (!parse_pair(argv[++i], ',', o.text_x, o.text_y)) return false;
        } else if (a == "--add" && has) {
            const std::string v = argv[++i];
            const size_t sep = v.rfind('@');
            Placed p;
            if (sep == std::string::npos || !parse_pair(v.c_str() + sep + 1, ',', p.x, p.y)) return false;
            p.frame = v.substr(0, sep);
            o.frames.push_back(p);
        } else if (a.size() > 2 && a.substr(0, 2) == "--") {
            rlog::error("Unbekannte Option: %s", argv[i]);
            return false;
        } else {
            o.positional.emplace_back(a);
        }
    }
    if (o.data.empty() || o.positional.size() < 2 || o.positional.size() > 4) return false;
    if (o.positional[1] != "-") o.frames.insert(o.frames.begin(), Placed{o.positional[1], at_x, at_y});
    return true;
}

std::string default_name(const std::string& frame) {
    std::string n = "b2d_";
    for (char c : frame) n += (std::isalnum(static_cast<unsigned char>(c)) ? c : '_');
    return n + ".png";
}

void log_diagnostics(const char* what, const restta::Diagnostics& d) {
    for (const auto& x : d) rlog::warn("%s Zeile %d [%s] %s", what, x.line, x.code.c_str(), x.text.c_str());
}

// Bilder eines Rahmens in der Reihenfolge des Originals (umgekehrt zur Datei, siehe Kopf).
int draw_frame(Canvas& c, Textures& tex, const B2dDocument& doc, const B2dFrame& f, int ox, int oy,
               const Options& o) {
    int drawn = 0;
    const size_t n = f.bitmaps.size();
    for (size_t i = 0; i < n; ++i) {
        const B2dBitmap& b = f.bitmaps[o.file_order ? i : n - 1 - i];
        const B2dTexture* t = doc.find_texture(b.texture_uid);
        if (!t) {
            if (o.boxes) c.outline(ox + b.x, oy + b.y, b.w, b.h, 128, 128, 128);
            continue;
        }
        if (const Image* img = tex.get(doc, *t)) {
            blit(c, *img, ox + b.x, oy + b.y, b.w, b.h, b.u, b.v, b.du, b.dv);
            ++drawn;
        }
    }
    for (const B2dButton& k : f.buttons) {
        if (o.button_id >= 0 && !k.invisible()) {
            // Zustandsbild wie 0x404e50: Rahmen k.frame, Bild mit der Kennung (0x539f20), auf die Knopffläche.
            const B2dFrame* s = doc.find_frame(k.frame);
            const B2dBitmap* b = s ? s->find_id(o.button_id) : nullptr;
            const B2dTexture* t = b ? doc.find_texture(b->texture_uid) : nullptr;
            const Image* img = t ? tex.get(doc, *t) : nullptr;
            if (img) blit(c, *img, ox + k.x, oy + k.y, b->w, b->h, b->u, b->v, b->du, b->dv);
            else rlog::warn("Knopf %s: kein Zustandsbild %d in [%s]", k.control.c_str(), o.button_id, k.frame.c_str());
        }
        if (o.boxes) c.outline(ox + k.x, oy + k.y, k.w, k.h, 0, 220, 0);
    }
    return drawn;
}

int run(int argc, char** argv) {
    if (!self_check()) {
        rlog::error("Selbsttest CRC32/Adler32 fehlgeschlagen");
        return 1;
    }
    Options o;
    if (!parse_args(argc, argv, o)) {
        rlog::error("Aufruf: restta_b2d_compose --data ORDNER [--out NAME] [--canvas BxH] [--at X,Y] "
                    "[--add RAHMEN@X,Y] [--buttons ID] [--boxes] [--font-frame NAME] [--text-at X,Y] "
                    "B2D RAHMEN|- [TEXT [SCHRIFTDATEI]]");
        return 2;
    }
    const files::FileSystem fs(o.data);
    Textures tex(fs);

    restta::Diagnostics d;
    auto doc = load_b2d(fs, o.positional[0], &d);
    log_diagnostics(o.positional[0].c_str(), d);
    if (!doc) {
        rlog::error("%s", doc.error().c_str());
        return 1;
    }
    rlog::info("%s: %zu Texturen, %zu Rahmen", doc->path.c_str(), doc->textures.size(), doc->frames.size());

    const bool with_text = o.positional.size() >= 3;
    restta::Result<B2dDocument> font_doc = restta::Error{"keine Schrift"};
    restta::Result<Font> font = restta::Error{"keine Schrift"};
    if (with_text) {
        const std::string font_path = o.positional.size() >= 4 ? o.positional[3] : font_file_path("eng");
        restta::Diagnostics fd;
        font_doc = load_b2d(fs, font_path, &fd);
        log_diagnostics(font_path.c_str(), fd);
        if (!font_doc) {
            rlog::error("%s", font_doc.error().c_str());
            return 1;
        }
        font = build_font(*font_doc, o.font_frame);
        if (!font) {
            rlog::error("%s", font.error().c_str());
            return 1;
        }
        rlog::info("Schrift %s [%s]: max_w %d, max_h %d, Textbreite %d", font_path.c_str(), o.font_frame.c_str(),
                   font->max_w, font->max_h, font->text_width(o.positional[2]));
    }

    // Bildgröße: --canvas, sonst Hauptrahmen, sonst Text.
    int cw = o.canvas_w, ch = o.canvas_h;
    std::vector<const B2dFrame*> frames;
    for (const Placed& p : o.frames) {
        const B2dFrame* f = doc->find_frame(p.frame);
        if (!f) {
            rlog::error("Rahmen [%s] fehlt in %s", p.frame.c_str(), doc->path.c_str());
            return 1;
        }
        frames.push_back(f);
    }
    if (cw <= 0 || ch <= 0) {
        if (!frames.empty()) {
            cw = o.frames[0].x + frames[0]->width;
            ch = o.frames[0].y + frames[0]->height;
        } else if (with_text) {
            cw = o.text_x * 2 + font->text_width(o.positional[2]);
            ch = o.text_y * 2 + font->max_h;
        }
    }
    if (cw <= 0 || ch <= 0 || cw > 8192 || ch > 8192) {
        rlog::error("Bildgröße %dx%d unbrauchbar", cw, ch);
        return 1;
    }

    Canvas canvas(cw, ch);
    for (size_t i = 0; i < frames.size(); ++i) {
        const Placed& p = o.frames[i];
        const int n = draw_frame(canvas, tex, *doc, *frames[i], p.x, p.y, o);
        rlog::info("Rahmen [%s] %dx%d bei %d,%d: %zu Bilder, %d gezeichnet, %zu Knöpfe", frames[i]->name.c_str(),
                   frames[i]->width, frames[i]->height, p.x, p.y, frames[i]->bitmaps.size(), n,
                   frames[i]->buttons.size());
    }
    if (with_text) {
        int pen = o.text_x;
        for (char ch8 : o.positional[2]) {
            const Glyph& g = font->glyphs[static_cast<uint8_t>(ch8)];
            if (g.present) {
                const B2dTexture* t = font_doc->find_texture(g.texture_uid);
                if (const Image* img = t ? tex.get(*font_doc, *t) : nullptr)
                    blit(canvas, *img, pen, o.text_y, g.w, g.h, g.u, g.v, g.du, g.dv);
            }
            pen += g.w;
        }
    }

    const std::string name = o.out.empty() ? default_name(o.positional[1] == "-" ? "text" : o.positional[1]) : o.out;
    files::FileSystem out(pf::exe_dir());
    if (!out.write_all(name, encode_png(cw, ch, canvas.rgb))) {
        rlog::error("Schreiben fehlgeschlagen: %s%s", pf::exe_dir().c_str(), name.c_str());
        return 1;
    }
    rlog::info("geschrieben: %s%s (%dx%d)", pf::exe_dir().c_str(), name.c_str(), cw, ch);
    return 0;
}

}  // namespace

int restta_main(int argc, char** argv) {
    rlog::open(pf::exe_dir() + "restta_b2d_compose.log");
    rlog::set_echo(true);
    const int rc = run(argc, argv);
    rlog::close();
    return rc;
}

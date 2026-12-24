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
// PNG: Farbtyp 2 (RGB, 8 Bit) über assets/png.h.
#include "assets/b2d.h"
#include "assets/font.h"
#include "assets/image.h"
#include "assets/png.h"
#include "core/files.h"
#include "core/log.h"
#include "platform/platform.h"
#include "tools/tool_args.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace {

namespace pf = restta::platform;
namespace rlog = restta::log;
namespace files = restta::files;
namespace tools = restta::tools;
using namespace restta::assets;

// PNG schreibt assets/png.h (seit Vorbereitung Welle 4 dort statt hier).

bool self_check() {
    const char* iend = "IEND";
    const char* wiki = "Wikipedia";
    return png_crc32({reinterpret_cast<const uint8_t*>(iend), 4}) == 0xae426082u &&
           png_adler32({reinterpret_cast<const uint8_t*>(wiki), 9}) == 0x11e60398u;
}

// Bild

// Rechteck in Pixeln.
struct PixelRect {
    int x = 0, y = 0, w = 0, h = 0;
};

// Ausschnitt einer Textur.
struct UvRect {
    float u = 0, v = 0, du = 0, dv = 0;
};

struct Rgb {
    uint8_t r = 0, g = 0, b = 0;
};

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
    void outline(const PixelRect& box, Rgb colour) {
        const uint8_t c[4] = {colour.r, colour.g, colour.b, 255};
        for (int i = 0; i < box.w; ++i) {
            blend(box.x + i, box.y, c);
            blend(box.x + i, box.y + box.h - 1, c);
        }
        for (int j = 0; j < box.h; ++j) {
            blend(box.x, box.y + j, c);
            blend(box.x + box.w - 1, box.y + j, c);
        }
    }
};

// Ausschnitt src des Bildes img (RGBA) auf das Rechteck dst, nächster Texel an der Pixelmitte.
void blit(Canvas& c, const Image& img, const PixelRect& dst, const UvRect& src) {
    if (dst.w <= 0 || dst.h <= 0 || img.width <= 0 || img.height <= 0) return;
    for (int j = 0; j < dst.h; ++j) {
        const float t = src.v + (static_cast<float>(j) + 0.5f) / static_cast<float>(dst.h) * src.dv;
        const int ty = std::clamp(static_cast<int>(std::floor(t * static_cast<float>(img.height))), 0, img.height - 1);
        for (int i = 0; i < dst.w; ++i) {
            const float s = src.u + (static_cast<float>(i) + 0.5f) / static_cast<float>(dst.w) * src.du;
            const int tx =
                std::clamp(static_cast<int>(std::floor(s * static_cast<float>(img.width))), 0, img.width - 1);
            c.blend(dst.x + i, dst.y + j, &img.pixels[(static_cast<size_t>(ty) * img.width + tx) * 4]);
        }
    }
}

UvRect uv_of(const B2dBitmap& b) {
    return {b.u, b.v, b.du, b.dv};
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
            if (r)
                img = to_rgba(*r);
            else
                rlog::error("Textur %s: %s", path.c_str(), r.error().c_str());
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

// Zwei Zahlen einer Option (X,Y oder BxH).
struct IntPair {
    int a = 0, b = 0;
};

struct Placed {
    std::string frame;
    int x = 0, y = 0;
};

struct Options {
    std::string data, out, font_frame = "FrontEnd";
    std::vector<std::string> positional;
    std::vector<Placed> frames;  // Hauptrahmen zuerst (--at), dann --add
    IntPair canvas;              // Breite, Höhe
    IntPair text_at{8, 8};
    int button_id = -1;
    bool boxes = false;
    bool file_order = false;
};

bool parse_pair(const char* s, char sep, IntPair& out) {
    char* end = nullptr;
    out.a = static_cast<int>(std::strtol(s, &end, 10));
    if (!end || *end != sep) return false;
    out.b = static_cast<int>(std::strtol(end + 1, &end, 10));
    return end && *end == '\0';
}

enum class Parsed { No, Ok, Bad };

Parsed pair_option(tools::ArgReader& a, const char* name, char sep, IntPair& out) {
    if (!a.is(name) || !a.has_value()) return Parsed::No;
    return parse_pair(a.take_value(), sep, out) ? Parsed::Ok : Parsed::Bad;
}

// --add NAME@X,Y
bool add_frame(const std::string& v, std::vector<Placed>& frames) {
    const size_t sep = v.rfind('@');
    IntPair at;
    if (sep == std::string::npos || !parse_pair(v.c_str() + sep + 1, ',', at)) return false;
    frames.push_back(Placed{v.substr(0, sep), at.a, at.b});
    return true;
}

// Eine Option des Programms; No: keine (Lage oder unbekannt).
Parsed parse_option(tools::ArgReader& a, Options& o, IntPair& at) {
    if (a.value("--data", o.data) || a.value("--out", o.out) || a.value("--font-frame", o.font_frame) ||
        a.flag("--boxes", o.boxes) || a.flag("--file-order", o.file_order) || a.value("--buttons", o.button_id))
        return Parsed::Ok;
    if (const Parsed p = pair_option(a, "--canvas", 'x', o.canvas); p != Parsed::No) return p;
    if (const Parsed p = pair_option(a, "--at", ',', at); p != Parsed::No) return p;
    if (const Parsed p = pair_option(a, "--text-at", ',', o.text_at); p != Parsed::No) return p;
    if (!a.is("--add") || !a.has_value()) return Parsed::No;
    return add_frame(a.take_value(), o.frames) ? Parsed::Ok : Parsed::Bad;
}

bool parse_args(int argc, char** argv, Options& o) {
    IntPair at;
    for (tools::ArgReader a(argc, argv); a.next();) {
        const Parsed p = parse_option(a, o, at);
        if (p == Parsed::Bad) return false;
        if (p == Parsed::Ok) continue;
        const std::string_view arg = a.current();
        if (arg.size() > 2 && arg.substr(0, 2) == "--") {
            rlog::error("Unbekannte Option: %s", a.current());
            return false;
        }
        o.positional.emplace_back(arg);
    }
    if (o.data.empty() || o.positional.size() < 2 || o.positional.size() > 4) return false;
    if (o.positional[1] != "-") o.frames.insert(o.frames.begin(), Placed{o.positional[1], at.a, at.b});
    return true;
}

std::string default_name(const std::string& frame) {
    std::string n = "b2d_";
    for (const char c : frame) n += (std::isalnum(static_cast<unsigned char>(c)) ? c : '_');
    return n + ".png";
}

void log_diagnostics(const char* what, const restta::Diagnostics& d) {
    for (const auto& x : d) rlog::warn("%s Zeile %d [%s] %s", what, x.line, x.code.c_str(), x.text.c_str());
}

// Bild, Texturen und Optionen beim Zeichnen der Rahmen.
struct Composer {
    Canvas& canvas;
    Textures& tex;
    const Options& o;
    const B2dDocument& doc;

    // Bilder eines Rahmens in der Reihenfolge des Originals (umgekehrt zur Datei, siehe Kopf).
    int bitmaps(const B2dFrame& f, const Placed& at) {
        int drawn = 0;
        const size_t n = f.bitmaps.size();
        for (size_t i = 0; i < n; ++i) {
            const B2dBitmap& b = f.bitmaps[o.file_order ? i : n - 1 - i];
            const PixelRect box{at.x + b.x, at.y + b.y, b.w, b.h};
            const B2dTexture* t = doc.find_texture(b.texture_uid);
            if (!t) {
                if (o.boxes) canvas.outline(box, Rgb{128, 128, 128});
                continue;
            }
            if (const Image* img = tex.get(doc, *t)) {
                blit(canvas, *img, box, uv_of(b));
                ++drawn;
            }
        }
        return drawn;
    }
    // Zustandsbild wie 0x404e50: Rahmen k.frame, Bild mit der Kennung (0x539f20), auf die Knopffläche.
    void button_state(const B2dButton& k, const Placed& at) {
        const B2dFrame* s = doc.find_frame(k.frame);
        const B2dBitmap* b = s ? s->find_id(o.button_id) : nullptr;
        const B2dTexture* t = b ? doc.find_texture(b->texture_uid) : nullptr;
        const Image* img = t ? tex.get(doc, *t) : nullptr;
        if (img)
            blit(canvas, *img, PixelRect{at.x + k.x, at.y + k.y, b->w, b->h}, uv_of(*b));
        else
            rlog::warn("Knopf %s: kein Zustandsbild %d in [%s]", k.control.c_str(), o.button_id, k.frame.c_str());
    }
    // Ein Rahmen bei at: Bilder, dann Knöpfe; liefert die Zahl der gezeichneten Bilder.
    int frame(const B2dFrame& f, const Placed& at) {
        const int drawn = bitmaps(f, at);
        for (const B2dButton& k : f.buttons) {
            if (o.button_id >= 0 && !k.invisible()) button_state(k, at);
            if (o.boxes) canvas.outline(PixelRect{at.x + k.x, at.y + k.y, k.w, k.h}, Rgb{0, 220, 0});
        }
        return drawn;
    }
};

// Schrift für TEXT: Dokument und Glyphen.
struct TextFont {
    restta::Result<B2dDocument> doc = restta::Error{"keine Schrift"};
    restta::Result<Font> font = restta::Error{"keine Schrift"};
};

bool load_font(const files::FileSystem& fs, const Options& o, TextFont& tf) {
    const std::string font_path = o.positional.size() >= 4 ? o.positional[3] : font_file_path("eng");
    restta::Diagnostics fd;
    tf.doc = load_b2d(fs, font_path, &fd);
    log_diagnostics(font_path.c_str(), fd);
    if (!tf.doc) {
        rlog::error("%s", tf.doc.error().c_str());
        return false;
    }
    tf.font = build_font(*tf.doc, o.font_frame);
    if (!tf.font) {
        rlog::error("%s", tf.font.error().c_str());
        return false;
    }
    rlog::info("Schrift %s [%s]: max_w %d, max_h %d, Textbreite %d", font_path.c_str(), o.font_frame.c_str(),
               tf.font->max_w, tf.font->max_h, tf.font->text_width(o.positional[2]));
    return true;
}

// Rahmen der Optionen im Dokument; false mit Logzeile, wenn einer fehlt.
bool find_frames(const B2dDocument& doc, const Options& o, std::vector<const B2dFrame*>& frames) {
    for (const Placed& p : o.frames) {
        const B2dFrame* f = doc.find_frame(p.frame);
        if (!f) {
            rlog::error("Rahmen [%s] fehlt in %s", p.frame.c_str(), doc.path.c_str());
            return false;
        }
        frames.push_back(f);
    }
    return true;
}

// Bildgröße: --canvas, sonst Hauptrahmen, sonst Text (font leer: kein Text).
IntPair canvas_size(const Options& o, const std::vector<const B2dFrame*>& frames, const Font* font) {
    IntPair size = o.canvas;
    if (size.a > 0 && size.b > 0) return size;
    if (!frames.empty()) {
        size.a = o.frames[0].x + frames[0]->width;
        size.b = o.frames[0].y + frames[0]->height;
    } else if (font) {
        size.a = o.text_at.a * 2 + font->text_width(o.positional[2]);
        size.b = o.text_at.b * 2 + font->max_h;
    }
    return size;
}

// TEXT ab --text-at: je Byte die Glyphe am Stift.
void draw_text(Canvas& canvas, Textures& tex, const TextFont& tf, const Options& o) {
    int pen = o.text_at.a;
    for (const char ch8 : o.positional[2]) {
        const Glyph& g = tf.font->glyphs[static_cast<uint8_t>(ch8)];
        if (g.present) {
            const B2dTexture* t = tf.doc->find_texture(g.texture_uid);
            if (const Image* img = t ? tex.get(*tf.doc, *t) : nullptr)
                blit(canvas, *img, PixelRect{pen, o.text_at.b, g.w, g.h}, UvRect{g.u, g.v, g.du, g.dv});
        }
        pen += g.w;
    }
}

// Rahmen und Text zeichnen und als PNG schreiben; liefert den Exit-Code.
int compose(Textures& tex, const B2dDocument& doc, const TextFont* text, const Options& o) {
    std::vector<const B2dFrame*> frames;
    if (!find_frames(doc, o, frames)) return 1;
    const IntPair size = canvas_size(o, frames, text ? &*text->font : nullptr);
    const int cw = size.a, ch = size.b;
    if (cw <= 0 || ch <= 0 || cw > 8192 || ch > 8192) {
        rlog::error("Bildgröße %dx%d unbrauchbar", cw, ch);
        return 1;
    }

    Canvas canvas(cw, ch);
    Composer composer{canvas, tex, o, doc};
    for (size_t i = 0; i < frames.size(); ++i) {
        const Placed& p = o.frames[i];
        const int n = composer.frame(*frames[i], p);
        rlog::info("Rahmen [%s] %dx%d bei %d,%d: %zu Bilder, %d gezeichnet, %zu Knöpfe", frames[i]->name.c_str(),
                   frames[i]->width, frames[i]->height, p.x, p.y, frames[i]->bitmaps.size(), n,
                   frames[i]->buttons.size());
    }
    if (text) draw_text(canvas, tex, *text, o);

    const std::string name = o.out.empty() ? default_name(o.positional[1] == "-" ? "text" : o.positional[1]) : o.out;
    files::FileSystem out(pf::exe_dir());
    if (!out.write_all(name, encode_png_rgb(cw, ch, canvas.rgb))) {
        rlog::error("Schreiben fehlgeschlagen: %s%s", pf::exe_dir().c_str(), name.c_str());
        return 1;
    }
    rlog::info("geschrieben: %s%s (%dx%d)", pf::exe_dir().c_str(), name.c_str(), cw, ch);
    return 0;
}

int run(int argc, char** argv) {
    if (!self_check()) {
        rlog::error("Selbsttest CRC32/Adler32 fehlgeschlagen");
        return 1;
    }
    Options o;
    if (!parse_args(argc, argv, o)) {
        rlog::error(
            "Aufruf: restta_b2d_compose --data ORDNER [--out NAME] [--canvas BxH] [--at X,Y] "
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
    TextFont text;
    if (with_text && !load_font(fs, o, text)) return 1;
    return compose(tex, *doc, with_text ? &text : nullptr, o);
}

}  // namespace

int restta_main(int argc, char** argv) {
    rlog::open(pf::exe_dir() + "restta_b2d_compose.log");
    rlog::set_echo(true);
    const int rc = run(argc, argv);
    rlog::close();
    return rc;
}

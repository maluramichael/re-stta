// restta_texview: zeigt eine Textur der Installation über gfx::TextureRegistry und render::GlTextureBackend und prüft
// den Weg Datei -> Register -> GL-Textur -> Bildschirm per glReadPixels (über GlBackend::read_pixel). Paket w3-tex.
//
// Je Bild läuft ein Prüffall, reihum:
//   1. Vollbild: die Textur als Quad über die ganze logische Fläche 640x480 (Mischart 8: Punktfilter, ohne Mipmaps).
//      Proben auf einem Raster, je Probe das Texel, das die Pixelmitte trifft (Proben nahe einer Texelkante werden
//      verschoben); Farbe gleich der Bilddatei (mit Alpha über Schwarz gemischt), mindestens ein Zehntel nicht schwarz.
//   2. Mip-Stufen: die Textur auf ein Achtel verkleinert (Mischart 1: linear mit Mipmaps). Trifft genau Stufe 3; ohne
//      GL_TEXTURE_MAX_LEVEL oder bei falsch hochgeladenen Stufen wäre die Textur unvollständig (schwarz) oder falsch.
//   3. Streaming-Textur 80x60 (wird auf 128x64 angelegt): je Lauf neuer Inhalt per update_rgba (vier Viertel, Farben
//      je Lauf gedreht), 1:1 gezeichnet bis u_max/v_max, Viertel und die letzte Spalte/Zeile geprüft.
// Halber Pixel: Der Shader von GlBackend rechnet +0,5 (architektur.md 16), Quad-Kanten liegen darum auf -0,5.
//
// Aufruf: restta_texview [--data ORDNER] [--file SPIELPFAD] [--frames N] [--background]
//   --data      Spielordner (sonst RESTTA_DATA)
//   --file      .ppm relativ zum Spielordner. Vorgabe: interface/textures/frontend_a16.ppm, das größte Stück des
//               Hauptmenü-Hintergrunds (Rahmen StarshipTroopersBackground in interface/interface.b2d, Bild B4 "nb106",
//               UId 29, 256x256 bei (0, 94), volle UV; Rahmen 6 der Liste 0x58b948 in oberflaeche.md)
//   --frames N  nach N Bildern beenden (ab 3 laufen alle Fälle); Exit 0 nur, wenn alle Prüfungen passen
//   --background  Fenster ohne Fokus öffnen
// Log: restta_texview.log neben der Exe.
#include "assets/image.h"
#include "core/files.h"
#include "core/log.h"
#include "gfx/texture_registry.h"
#include "platform/platform.h"
#include "render/blend_state.h"
#include "render/gl_api.h"
#include "render/gl_backend.h"
#include "render/gl_texture_backend.h"
#include "render/types.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace {

namespace pf = restta::platform;
namespace rlog = restta::log;
namespace gfx = restta::gfx;
namespace assets = restta::assets;
using namespace restta::render;

constexpr int kWidth = 640;
constexpr int kHeight = 480;
constexpr Argb kBlack = 0xff000000;
constexpr int kTolerance = 3;     // je Kanal: Rundung beim Mischen
constexpr int kMipTolerance = 6;  // je Kanal: Stufenwahl des Treibers
constexpr int kStreamW = 80;
constexpr int kStreamH = 60;
constexpr const char* kDefaultFile = "interface/textures/frontend_a16.ppm";

struct Options {
    int max_frames = 0;
    bool background = false;
    std::string data;
    std::string file = kDefaultFile;
};

Options parse_args(int argc, char** argv) {
    Options o;
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "--frames") && i + 1 < argc)
            o.max_frames = std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "--background"))
            o.background = true;
        else if (!std::strcmp(argv[i], "--data") && i + 1 < argc)
            o.data = argv[++i];
        else if (!std::strcmp(argv[i], "--file") && i + 1 < argc)
            o.file = argv[++i];
        else
            rlog::warn("Unbekanntes Argument: %s", argv[i]);
    }
    if (o.data.empty()) {
        if (const char* env = std::getenv("RESTTA_DATA"); env && *env) o.data = env;
    }
    return o;
}

// ---------------------------------------------------------------- Prüfungen

struct Checker {
    int ok = 0;
    int failed = 0;
    bool verbose = true;  // erster Lauf eines Falls: jede Prüfung ins Log

    void colour(const char* what, int x, int y, Argb got, Argb want, int tolerance = kTolerance) {
        const int dr = std::abs(int(argb_r(got)) - int(argb_r(want)));
        const int dg = std::abs(int(argb_g(got)) - int(argb_g(want)));
        const int db = std::abs(int(argb_b(got)) - int(argb_b(want)));
        const bool pass = dr <= tolerance && dg <= tolerance && db <= tolerance;
        if (pass)
            ++ok;
        else
            ++failed;
        if (verbose || !pass) {
            rlog::write(pass ? rlog::Level::Info : rlog::Level::Error, "%s %s bei (%d,%d): %u,%u,%u erwartet %u,%u,%u",
                        pass ? "ok    " : "Fehler", what, x, y, unsigned(argb_r(got)), unsigned(argb_g(got)),
                        unsigned(argb_b(got)), unsigned(argb_r(want)), unsigned(argb_g(want)), unsigned(argb_b(want)));
        }
    }
    void plain(bool pass, const char* what) {
        if (pass)
            ++ok;
        else
            ++failed;
        if (verbose || !pass) {
            rlog::write(pass ? rlog::Level::Info : rlog::Level::Error, "%s %s", pass ? "ok    " : "Fehler", what);
        }
    }
};

// Farbe eines Bildpixels als Argb, mit Alpha (P6: 255).
Argb texel(const assets::Image& img, int x, int y) {
    const int ch = img.channels();
    const uint8_t* p =
        img.pixels.data() +
        (static_cast<size_t>(y) * static_cast<size_t>(img.width) + static_cast<size_t>(x)) * static_cast<size_t>(ch);
    return argb(ch == 4 ? p[3] : 255, p[0], p[1], p[2]);
}

// Mischart 8 (SRCALPHA/INVSRCALPHA) über Schwarz.
Argb over_black(Argb c) {
    const auto mul = [&](uint8_t v) {
        return static_cast<uint8_t>(std::lround(static_cast<double>(v) * argb_a(c) / 255.0));
    };
    return argb(255, mul(argb_r(c)), mul(argb_g(c)), mul(argb_b(c)));
}

bool is_black(Argb c) {
    return argb_r(c) + argb_g(c) + argb_b(c) < 24;
}

// Rechteck in Pixeln der logischen Fläche: deckt genau die Pixel x0..x0+w-1, y0..y0+h-1 (Kanten auf -0,5).
void draw_quad(GlBackend& gl, int x0, int y0, int w, int h, float u1, float v1) {
    const auto vert = [](float x, float y, float u, float v) {
        ScreenVertex s;
        s.x = x;
        s.y = y;
        s.depth = 0.5f;
        s.rhw = 1.0f;
        s.colour = 0xffffffff;
        s.fog = 255;
        s.u = u;
        s.v = v;
        return s;
    };
    const float l = static_cast<float>(x0) - 0.5f, t = static_cast<float>(y0) - 0.5f;
    const float r = l + static_cast<float>(w), b = t + static_cast<float>(h);
    const ScreenVertex v[4] = {vert(l, t, 0, 0), vert(r, t, u1, 0), vert(r, b, u1, v1), vert(l, b, 0, v1)};
    const uint16_t idx[6] = {0, 1, 2, 0, 2, 3};
    gl.draw_triangles(v, idx);
}

struct Context {
    pf::Window* window = nullptr;
    GlBackend* gl = nullptr;
    GlTextureBackend* textures = nullptr;
    gfx::TextureRegistry* registry = nullptr;
    Checker* check = nullptr;
    int win_w = kWidth, win_h = kHeight;

    gfx::TextureId id = gfx::kNoTexture;
    const assets::Image* image = nullptr;
    std::vector<assets::Image> mips;  // zum Vergleich, unabhängig vom Register gebaut
    gfx::StreamingTexture stream;
    int stream_runs = 0;

    void begin() {
        gl->begin_frame(win_w, win_h, kWidth, kHeight);
        gl->clear(true, true, kBlack);
        gl->set_fog_colour(kDefaultFogColour);
    }
    Argb at(int x, int y) const {
        const ViewportRect vp = gl->viewport();
        return gl->read_pixel(vp.x + x, (win_h - vp.y - vp.height) + y);
    }
    void bind_registry_texture() {
        gl->bind_texture(GlTextureBackend::gl_name(registry->backend_handle(id)), registry->has_mipmaps(id));
    }
};

// Pixelmitte px in Texelkoordinaten size/extent; liegt sie nahe einer Texelkante, ein paar Pixel weiter.
int safe_pixel(int px, int size, int extent) {
    for (int k = 0; k < 4; ++k) {
        const double u = (px + k + 0.5) * size / static_cast<double>(extent);
        const double frac = u - std::floor(u);
        if (frac >= 0.25 && frac <= 0.75 && px + k < extent) return px + k;
    }
    return -1;
}

void case_fullscreen(Context& c) {
    const assets::Image& img = *c.image;
    c.begin();
    c.gl->set_state(blend_state(BlendMode::Screen8, true), false);
    c.bind_registry_texture();
    draw_quad(*c.gl, 0, 0, kWidth, kHeight, 1.0f, 1.0f);

    int samples = 0, mismatched = 0, nonblack = 0;
    const bool verbose = c.check->verbose;
    for (int gy = 0; gy < 12; ++gy) {
        for (int gx = 0; gx < 16; ++gx) {
            const int px = safe_pixel(gx * 40 + 17, img.width, kWidth);
            const int py = safe_pixel(gy * 40 + 17, img.height, kHeight);
            if (px < 0 || py < 0) continue;
            const int tx = static_cast<int>((px + 0.5) * img.width / kWidth);
            const int ty = static_cast<int>((py + 0.5) * img.height / kHeight);  // v = 0 ist die erste Dateizeile
            const Argb want = over_black(texel(img, tx, ty));
            const Argb got = c.at(px, py);
            ++samples;
            if (!is_black(got)) ++nonblack;
            // Einzelne Proben nur bei Fehlern ins Log, sonst nur die Summe.
            c.check->verbose = false;
            const int before = c.check->failed;
            c.check->colour("Vollbild: Pixel gleich Bilddatei", px, py, got, want);
            if (c.check->failed != before) ++mismatched;
            c.check->verbose = verbose;
        }
    }
    if (verbose) {
        rlog::info("Vollbild: %d Proben, %d abweichend, %d nicht schwarz", samples, mismatched, nonblack);
    }
    c.check->plain(samples >= 100, "Vollbild: mindestens 100 Proben");
    c.check->plain(nonblack * 10 >= samples, "Vollbild: Bild ist nicht schwarz (mindestens ein Zehntel der Proben)");
}

void case_mips(Context& c) {
    if (c.mips.empty()) {
        c.check->plain(!c.registry->has_mipmaps(c.id), "Mip-Stufen: Bild ohne Stufen, Textur ebenso");
        return;
    }
    const int level = std::min(3, static_cast<int>(c.mips.size()));
    const assets::Image& m = c.mips[static_cast<size_t>(level - 1)];
    c.begin();
    c.gl->set_state(blend_state(BlendMode::Opaque1, true), false);  // linear mit Mipmaps, ONE/ZERO
    c.bind_registry_texture();
    const int x0 = 300, y0 = 200;
    draw_quad(*c.gl, x0, y0, m.width, m.height, 1.0f, 1.0f);
    const std::string what = "Mip-Stufe " + std::to_string(level) + " (" + std::to_string(m.width) + "x" +
                             std::to_string(m.height) + ") wie build_mips";
    for (int j = 0; j < 4; ++j) {
        for (int i = 0; i < 4; ++i) {
            const int tx = (2 * i + 1) * m.width / 8;
            const int ty = (2 * j + 1) * m.height / 8;
            const Argb t = texel(m, tx, ty);
            c.check->colour(what.c_str(), x0 + tx, y0 + ty, c.at(x0 + tx, y0 + ty),
                            argb(255, argb_r(t), argb_g(t), argb_b(t)), kMipTolerance);
        }
    }
    c.check->colour("Mip-Stufe: außerhalb schwarz", x0 - 2, y0 - 2, c.at(x0 - 2, y0 - 2), kBlack);
}

void case_streaming(Context& c) {
    // Vier Viertel; die Farben drehen sich je Lauf, damit jeder Lauf neuen Inhalt prüft.
    const Argb palette[4] = {0xffff0000, 0xff00ff00, 0xff0000ff, 0xffffffff};
    const int shift = c.stream_runs++ % 4;
    const auto quad_colour = [&](int qx, int qy) { return palette[(qy * 2 + qx + shift) % 4]; };
    std::vector<uint8_t> rgba(static_cast<size_t>(kStreamW) * kStreamH * 4);
    for (int y = 0; y < kStreamH; ++y) {
        for (int x = 0; x < kStreamW; ++x) {
            const Argb q = quad_colour(x * 2 / kStreamW, y * 2 / kStreamH);
            uint8_t* p = rgba.data() + (static_cast<size_t>(y) * kStreamW + static_cast<size_t>(x)) * 4;
            p[0] = argb_r(q);
            p[1] = argb_g(q);
            p[2] = argb_b(q);
            p[3] = argb_a(q);
        }
    }
    c.check->plain(c.textures->update_rgba(c.stream.handle, rgba), "Streaming: update_rgba angenommen");
    c.begin();
    c.gl->set_state(blend_state(BlendMode::Screen8, true), false);
    c.gl->bind_texture(GlTextureBackend::gl_name(c.stream.handle), false);
    const int x0 = 40, y0 = 40;
    draw_quad(*c.gl, x0, y0, kStreamW, kStreamH, c.stream.u_max, c.stream.v_max);
    struct P {
        int x, y, qx, qy;
        const char* what;
    };
    const P pts[] = {
        {20, 15, 0, 0, "Streaming: Viertel oben links"},  {60, 15, 1, 0, "Streaming: Viertel oben rechts"},
        {20, 45, 0, 1, "Streaming: Viertel unten links"}, {60, 45, 1, 1, "Streaming: Viertel unten rechts"},
        {0, 0, 0, 0, "Streaming: erstes Pixel"},          {79, 59, 1, 1, "Streaming: letztes Pixel (u_max, v_max)"}};
    for (const P& p : pts)
        c.check->colour(p.what, x0 + p.x, y0 + p.y, c.at(x0 + p.x, y0 + p.y), quad_colour(p.qx, p.qy));
    c.check->colour("Streaming: rechts daneben schwarz", x0 + kStreamW, y0 + 30, c.at(x0 + kStreamW, y0 + 30), kBlack);
    c.check->colour("Streaming: unten daneben schwarz", x0 + 40, y0 + kStreamH, c.at(x0 + 40, y0 + kStreamH), kBlack);
}

struct Case {
    const char* name;
    void (*run)(Context&);
};
const Case kCases[] = {
    {"Vollbild", case_fullscreen},
    {"Mip-Stufen", case_mips},
    {"Streaming-Textur", case_streaming},
};
constexpr int kCaseCount = static_cast<int>(sizeof(kCases) / sizeof(kCases[0]));

int finish(int code) {
    rlog::close();
    return code;
}

}  // namespace

int restta_main(int argc, char** argv) {
    rlog::open(pf::exe_dir() + "restta_texview.log");
    const Options opt = parse_args(argc, argv);
    rlog::info("restta_texview: --data %s --file %s --frames %d", opt.data.c_str(), opt.file.c_str(), opt.max_frames);
    if (opt.data.empty()) {
        rlog::error("Kein Spielordner: --data ORDNER oder RESTTA_DATA");
        return finish(2);
    }
    restta::files::FileSystem fs(opt.data);

    // Erwartung unabhängig vom Register: Datei direkt dekodieren.
    const auto bytes = fs.read_all(opt.file);
    if (!bytes) {
        rlog::error("Datei fehlt: %s", opt.file.c_str());
        return finish(2);
    }
    auto decoded = assets::decode_ppm(*bytes);
    if (!decoded) {
        rlog::error("%s: %s", opt.file.c_str(), decoded.error().c_str());
        return finish(2);
    }
    const assets::Image image = decoded.take();
    rlog::info("Bilddatei %s: %dx%d, %s", opt.file.c_str(), image.width, image.height,
               image.format == assets::PixelFormat::Rgba8 ? "P7 (RGBA)" : "P6 (RGB)");

    pf::WindowConfig wc;
    wc.width = kWidth;
    wc.height = kHeight;
    wc.title = "restta_texview";
    wc.activate = !opt.background;
    pf::Window window;
    if (!window.open(wc)) {
        rlog::error("Fenster oder OpenGL-Kontext nicht geöffnet");
        return finish(3);
    }
    GlApi api;
    if (const restta::Status st = load_gl_api(api); !st) {
        rlog::error("GL-API: %s", st.error().c_str());
        window.close();
        return finish(3);
    }
    GlBackend backend;
    if (const restta::Status st = backend.init(api); !st) {
        rlog::error("GL-Backend: %s", st.error().c_str());
        window.close();
        return finish(4);
    }

    Checker check;
    GlTextureBackend textures;
    gfx::TextureSettings settings;
    settings.preload = false;  // verzögert: erst ensure_loaded legt die GL-Textur an
    gfx::TextureRegistry registry(fs, &textures, settings);

    Context ctx;
    ctx.window = &window;
    ctx.gl = &backend;
    ctx.textures = &textures;
    ctx.registry = &registry;
    ctx.check = &check;
    ctx.image = &image;
    ctx.mips = assets::build_mips(image, assets::original_mip_count(image.width));

    // Register: Kennung 1, Alpha aus dem Kopf, nichts geladen; dann laden.
    ctx.id = registry.get_id(opt.file);
    check.plain(ctx.id == 1, "Register: erste Kennung ist 1");
    check.plain(registry.state(ctx.id) == gfx::TextureState::Registered, "Register: angemeldet, nicht geladen");
    check.plain(registry.is_alpha(ctx.id) == (image.format == assets::PixelFormat::Rgba8),
                "Register: Alpha-Flag aus dem Kopf");
    check.plain(textures.live_count() == 0, "Register: noch keine GL-Textur");
    check.plain(registry.ensure_loaded(ctx.id), "Register: ensure_loaded");
    check.plain(registry.backend_handle(ctx.id) != 0 && textures.live_count() == 1,
                "Register: eine GL-Textur angelegt");
    check.plain(registry.has_mipmaps(ctx.id) == !ctx.mips.empty() &&
                    textures.has_mipmaps(registry.backend_handle(ctx.id)) == !ctx.mips.empty(),
                "Register: Mip-Stufen wie original_mip_count");
    const gfx::TextureInfo* info = registry.info(ctx.id);
    if (info) {
        rlog::info("Textur %u: %s, %dx%d, %d Mip-Stufen, Alpha %s, GL-Name %u", unsigned(ctx.id), info->name.c_str(),
                   info->width, info->height, info->mip_levels, info->alpha ? "ja" : "nein",
                   GlTextureBackend::gl_name(info->handle));
    }

    // Streaming-Textur: Größe auf Zweierpotenzen, falsche Größe und fremder Griff abgelehnt.
    ctx.stream = textures.create_streaming(kStreamW, kStreamH);
    check.plain(ctx.stream.handle != 0, "Streaming: angelegt");
    check.plain(ctx.stream.u_max == 80.0f / 128.0f && ctx.stream.v_max == 60.0f / 64.0f,
                "Streaming: 80x60 in 128x64, u_max 0,625, v_max 0,9375");
    const std::vector<uint8_t> wrong(16, 0);
    check.plain(!textures.update_rgba(ctx.stream.handle, wrong), "Streaming: falsche Größe abgelehnt");
    const std::vector<uint8_t> full(static_cast<size_t>(kStreamW) * kStreamH * 4, 0);
    check.plain(!textures.update_rgba(registry.backend_handle(ctx.id), full),
                "Streaming: Bildtextur ist keine Streaming-Textur");
    check.plain(check_gl_errors("Vorbereitung"), "keine OpenGL-Fehler bei der Vorbereitung");

    std::vector<int> runs(kCaseCount, 0);
    int frames = 0;
    bool running = true;
    while (running && (opt.max_frames <= 0 || frames < opt.max_frames) && window.pump()) {
        pf::Event e;
        while (window.poll_event(e)) {
            if (e.type == pf::EventType::KeyDown && e.key == pf::Key::Escape) running = false;
        }
        window.size(ctx.win_w, ctx.win_h);
        const int k = frames % kCaseCount;
        check.verbose = runs[k] == 0;
        if (check.verbose) rlog::info("Fall %d: %s", k + 1, kCases[k].name);
        kCases[k].run(ctx);
        ++runs[k];
        check.plain(check_gl_errors(kCases[k].name), "keine OpenGL-Fehler");
        window.swap();
        ++frames;
    }

    int missing = 0;
    for (int k = 0; k < kCaseCount; ++k) {
        if (runs[k] == 0) {
            rlog::error("Fall %s nicht gelaufen (zu wenige Bilder)", kCases[k].name);
            ++missing;
        }
    }

    // Aufräumen: erst die Bindung in GlBackend lösen (der Name kann nach dem Freigeben neu vergeben werden).
    check.verbose = true;
    backend.bind_texture(0, false);
    registry.unload_all();
    check.plain(textures.live_count() == 1 && registry.state(ctx.id) == gfx::TextureState::Registered,
                "unload_all: Bildtextur frei, Kennung bleibt");
    textures.destroy(ctx.stream.handle);
    check.plain(textures.live_count() == 0, "Streaming-Textur frei");
    textures.shutdown();
    backend.shutdown();
    window.close();

    const bool pass = check.failed == 0 && missing == 0;
    rlog::write(pass ? rlog::Level::Info : rlog::Level::Error,
                "Ende nach %d Bildern: %d Prüfungen ok, %d Fehler, %d Fälle fehlen: %s", frames, check.ok, check.failed,
                missing, pass ? "alles ok" : "FEHLER");
    return finish(pass ? 0 : 1);
}

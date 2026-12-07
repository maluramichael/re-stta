// restta_gltest: Rauchtest des GL-Teils (docs/engine/renderer.md 5.2, Arbeitspaket R1, Paket w2-gl).
//
// Fenster 640x480. Je Bild läuft ein Prüffall: Fläche löschen, Dreiecke zeichnen, vor dem swap per read_pixel
// (glReadPixels im Backend) an festen Punkten die erwarteten Farben prüfen. Fälle: je Mischart Farbe nach dem Mischen
// und Tiefe schreiben (Probe dahinter), Nebel (auch quadriert bei Mischart 6), Rückseiten-Testdreieck A(320,50)
// B(500,400) C(140,400) aus renderer.md 4.2 mit und ohne Cull, halbes Pixel (Kanten wie x87_physical_vertex),
// Briefkasten 16:9 im 4:3-Fenster, ZBIAS über glPolygonOffset. Jede Prüfung beim ersten Lauf des Falls mit ok oder
// Fehler im Log, spätere Läufe nur Fehler.
//
// Aufruf: restta_gltest [--frames N] [--background]
//   --frames N     nach N Bildern beenden (ab 14 laufen alle Fälle); Exit 0 nur, wenn alle Prüfungen passen
//   --background   Fenster ohne Fokus öffnen
// Log: restta_gltest.log neben der Exe.
#include "core/log.h"
#include "platform/platform.h"
#include "render/blend_state.h"
#include "render/gl_api.h"
#include "render/gl_backend.h"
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
using namespace restta::render;

constexpr int kWidth = 640;
constexpr int kHeight = 480;
constexpr Argb kBackground = 0xff808080;   // Grau 128
constexpr Argb kTestColour = 0x804080c0;   // Alpha 128, R 64, G 128, B 192
constexpr Argb kProbeColour = 0xff00ff00;  // Grün, Mischart 1
constexpr Argb kRed = 0xffff0000;
constexpr Argb kBlue = 0xff0000ff;
constexpr int kTolerance = 3;  // je Kanal, Rundung beim Mischen

struct Options {
    int max_frames = 0;
    bool background = false;
};

Options parse_args(int argc, char** argv) {
    Options o;
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "--frames") && i + 1 < argc)
            o.max_frames = std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "--background"))
            o.background = true;
        else
            rlog::warn("Unbekanntes Argument: %s", argv[i]);
    }
    return o;
}

// ---------------------------------------------------------------- Geometrie

struct Mesh {
    std::vector<ScreenVertex> v;
    std::vector<uint16_t> i;
};

ScreenVertex vert(float x, float y, float depth, Argb c, uint8_t fog = 255) {
    ScreenVertex s;
    s.x = x;
    s.y = y;
    s.depth = depth;
    s.rhw = 1.0f;
    s.colour = c;
    s.fog = fog;
    return s;
}

// Rechteck x0..x1, y0..y1 in Direct3D-Bildschirmkoordinaten als zwei Dreiecke.
void add_rect(Mesh& m, float x0, float y0, float x1, float y1, float depth, Argb c, uint8_t fog = 255) {
    const auto base = static_cast<uint16_t>(m.v.size());
    m.v.push_back(vert(x0, y0, depth, c, fog));
    m.v.push_back(vert(x1, y0, depth, c, fog));
    m.v.push_back(vert(x1, y1, depth, c, fog));
    m.v.push_back(vert(x0, y1, depth, c, fog));
    const uint16_t idx[6] = {0, 1, 2, 0, 2, 3};
    for (uint16_t k : idx) m.i.push_back(static_cast<uint16_t>(base + k));
}

Mesh rect(float x0, float y0, float x1, float y1, float depth, Argb c, uint8_t fog = 255) {
    Mesh m;
    add_rect(m, x0, y0, x1, y1, depth, c, fog);
    return m;
}

// ---------------------------------------------------------------- Erwartete Farben

float factor(BlendFactor f, int ch, const float s[4], const float d[4]) {
    switch (f) {
        case BlendFactor::Zero:
            return 0.0f;
        case BlendFactor::One:
            return 1.0f;
        case BlendFactor::SrcColor:
            return s[ch];
        case BlendFactor::OneMinusSrcColor:
            return 1.0f - s[ch];
        case BlendFactor::SrcAlpha:
            return s[3];
        case BlendFactor::OneMinusSrcAlpha:
            return 1.0f - s[3];
        case BlendFactor::DstAlpha:
            return d[3];
        case BlendFactor::OneMinusDstAlpha:
            return 1.0f - d[3];
        case BlendFactor::DstColor:
            return d[ch];
        case BlendFactor::OneMinusDstColor:
            return 1.0f - d[ch];
    }
    return 0.0f;
}

// Ergebnis des Mischens von src über dst nach BlendState (nur RGB zählt beim Vergleich).
Argb blend(const BlendState& st, Argb src, Argb dst) {
    const float s[4] = {argb_r(src) / 255.0f, argb_g(src) / 255.0f, argb_b(src) / 255.0f, argb_a(src) / 255.0f};
    const float d[4] = {argb_r(dst) / 255.0f, argb_g(dst) / 255.0f, argb_b(dst) / 255.0f, argb_a(dst) / 255.0f};
    uint8_t out[4];
    for (int ch = 0; ch < 4; ++ch) {
        const float r = s[ch] * factor(st.src, ch, s, d) + d[ch] * factor(st.dst, ch, s, d);
        out[ch] = static_cast<uint8_t>(std::lround(std::clamp(r, 0.0f, 1.0f) * 255.0f));
    }
    return argb(out[3], out[0], out[1], out[2]);
}

// ---------------------------------------------------------------- Prüfungen

struct Checker {
    int ok = 0;
    int failed = 0;
    bool verbose = true;  // erster Lauf eines Falls: jede Prüfung ins Log

    void colour(const char* what, int x, int y, Argb got, Argb want) {
        const int dr = std::abs(int(argb_r(got)) - int(argb_r(want)));
        const int dg = std::abs(int(argb_g(got)) - int(argb_g(want)));
        const int db = std::abs(int(argb_b(got)) - int(argb_b(want)));
        const bool pass = dr <= kTolerance && dg <= kTolerance && db <= kTolerance;
        record(pass, what, x, y, got, want);
    }
    void record(bool pass, const char* what, int x, int y, Argb got, Argb want) {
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
        if (verbose || !pass)
            rlog::write(pass ? rlog::Level::Info : rlog::Level::Error, "%s %s", pass ? "ok    " : "Fehler", what);
    }
};

struct Context {
    pf::Window* window = nullptr;
    GlBackend* gl = nullptr;
    Checker* check = nullptr;
    int win_w = kWidth, win_h = kHeight;

    void begin(int logical_w = kWidth, int logical_h = kHeight) {
        gl->begin_frame(win_w, win_h, logical_w, logical_h);
        gl->clear(true, true, kBackground);
        gl->set_fog_colour(kDefaultFogColour);
        gl->bind_texture(0, false);
    }
    void draw(const Mesh& m, const BlendState& st, bool cull = false) {
        gl->set_state(st, cull);
        gl->draw_triangles(m.v, m.i);
    }
    // Punkt in Pixeln der logischen Fläche (bei 640x480 gleich dem Fenster).
    Argb at(int x, int y) const {
        const ViewportRect vp = gl->viewport();
        return gl->read_pixel(vp.x + x, (win_h - vp.y - vp.height) + y);
    }
    void expect(const char* what, int x, int y, Argb want) { check->colour(what, x, y, at(x, y), want); }
};

// Je Mischart: links das Testrechteck allein (Farbe nach dem Mischen), rechts dasselbe mit einer grünen Probe
// (Mischart 1) dahinter: mit Tiefe schreiben bleibt das Testrechteck, sonst gewinnt die Probe.
void case_blend(Context& c, const char* name, BlendMode mode, bool pass5) {
    const BlendState st = blend_state(mode, pass5);
    c.begin();
    c.draw(rect(60, 140, 260, 340, 0.3f, kTestColour), st);
    c.draw(rect(380, 140, 580, 340, 0.3f, kTestColour), st);
    c.draw(rect(380, 140, 580, 340, 0.6f, kProbeColour), blend_state(BlendMode::Opaque1, false));
    const Argb mixed = blend(st, kTestColour, kBackground);
    std::string what = std::string(name) + ": Farbe nach dem Mischen";
    c.expect(what.c_str(), 160, 240, mixed);
    what =
        std::string(name) + (st.depth_write ? ": Tiefe geschrieben, Probe verdeckt" : ": keine Tiefe, Probe sichtbar");
    c.expect(what.c_str(), 480, 240, st.depth_write ? mixed : kProbeColour);
    what = std::string(name) + ": Hintergrund";
    c.expect(what.c_str(), 320, 60, kBackground);
}

// Nebel je Vertex: Faktor 0 ergibt die Nebelfarbe, 255 die Vertexfarbe; Mischart 6 mit quadrierter Nebelfarbe.
void case_fog(Context& c) {
    c.begin();
    const BlendState opaque = blend_state(BlendMode::Opaque1, false);
    const BlendState alpha6 = blend_state(BlendMode::Alpha6, true);
    c.draw(rect(40, 140, 200, 340, 0.5f, kRed, 0), opaque);
    c.draw(rect(240, 140, 400, 340, 0.5f, kRed, 255), opaque);
    c.draw(rect(440, 140, 600, 340, 0.5f, kRed, 0), alpha6);  // Alpha 255: reine Nebelfarbe
    c.expect("Nebel: Faktor 0 ergibt Nebelfarbe 0xca6138", 120, 240, kDefaultFogColour);
    c.expect("Nebel: Faktor 255 ohne Nebel", 320, 240, kRed);
    c.expect("Nebel: Mischart 6 quadriert (160,37,12)", 520, 240, square_fog_colour(kDefaultFogColour));
}

// Rückseiten-Testdreieck aus renderer.md 4.2: im Uhrzeigersinn auf dem Bildschirm, mit Cull (Direct3D CULL_CW)
// weg, ohne sichtbar.
void case_backface(Context& c, bool cull) {
    c.begin();
    Mesh m;
    m.v = {vert(320, 50, 0.5f, kRed), vert(500, 400, 0.5f, kRed), vert(140, 400, 0.5f, kRed)};
    m.i = {0, 1, 2};
    c.check->plain(culled_cw(m.v[0], m.v[1], m.v[2]), "Rückseite: Dreieck A B C läuft im Uhrzeigersinn");
    c.draw(m, blend_state(BlendMode::Opaque1, false), cull);
    if (cull)
        c.expect("Rückseite mit Cull: Dreieck verschwindet", 320, 283, kBackground);
    else
        c.expect("Rückseite ohne Cull: Dreieck erscheint", 320, 283, kRed);
    c.expect("Rückseite: außerhalb", 60, 60, kBackground);
}

// Halbes Pixel: Kanten wie x87_physical_vertex (trunc(x) - 0.5) decken genau die Pixel 100..199.
void case_half_pixel(Context& c) {
    c.begin();
    c.draw(rect(99.5f, 99.5f, 199.5f, 199.5f, 0.5f, kRed), blend_state(BlendMode::Screen8, true));
    c.expect("Halbes Pixel: erstes Pixel (100,100) gedeckt", 100, 100, kRed);
    c.expect("Halbes Pixel: letztes Pixel (199,199) gedeckt", 199, 199, kRed);
    c.expect("Halbes Pixel: links daneben frei", 99, 150, kBackground);
    c.expect("Halbes Pixel: oben daneben frei", 150, 99, kBackground);
    c.expect("Halbes Pixel: rechts daneben frei", 200, 150, kBackground);
    c.expect("Halbes Pixel: unten daneben frei", 150, 200, kBackground);
}

// Briefkasten: logische Fläche 640x360 im Fenster 640x480, Ränder oben und unten je 60 Pixel schwarz.
void case_letterbox(Context& c) {
    c.begin(640, 360);
    c.draw(rect(-0.5f, -0.5f, 639.5f, 359.5f, 0.5f, kRed), blend_state(BlendMode::Opaque1, false));
    const ViewportRect vp = c.gl->viewport();
    c.check->plain(vp == (ViewportRect{0, 60, 640, 360}), "Briefkasten: Viewport (0,60,640,360)");
    const Argb black = 0xff000000;
    struct P {
        int y;
        Argb want;
        const char* what;
    };
    const P pts[] = {{0, black, "Briefkasten: Rand oben"},         {59, black, "Briefkasten: letzte Randzeile oben"},
                     {60, kRed, "Briefkasten: erste Zeile innen"}, {419, kRed, "Briefkasten: letzte Zeile innen"},
                     {420, black, "Briefkasten: Rand unten"},      {479, black, "Briefkasten: unterste Zeile"}};
    for (const P& p : pts) c.check->colour(p.what, 320, p.y, c.gl->read_pixel(320, p.y), p.want);
}

// ZBIAS: Rechteck 4 Tiefeneinheiten (24 Bit) hinter einer blauen Fläche. Ohne Versatz (Mischart 1) verdeckt, mit
// ZBIAS 16 (Mischart 3) bzw. 15 (Mischart 7) über glPolygonOffset nach vorn gezogen.
void case_zbias(Context& c) {
    c.begin();
    const float d = 0.5f;
    const float behind = d + 4.0f / 16777216.0f;
    const BlendState base = blend_state(BlendMode::Opaque1, false);
    const BlendState add3 = blend_state(BlendMode::Additive3, false);
    const BlendState alpha7 = blend_state(BlendMode::Alpha7, false);
    c.draw(rect(20, 140, 620, 340, d, kBlue), base);
    c.draw(rect(40, 160, 200, 320, behind, kRed), base);
    c.draw(rect(240, 160, 400, 320, behind, kRed), add3);
    c.draw(rect(440, 160, 600, 320, behind, kTestColour), alpha7);
    c.expect("ZBIAS 0: 4 Einheiten dahinter verdeckt", 120, 240, kBlue);
    c.expect("ZBIAS 16 (Mischart 3): nach vorn gezogen", 320, 240, blend(add3, kRed, kBlue));
    c.expect("ZBIAS 15 (Mischart 7): nach vorn gezogen", 520, 240, blend(alpha7, kTestColour, kBlue));
}

struct Case {
    const char* name;
    void (*run)(Context&);
};

// clang-format off
const Case kCases[] = {
    {"Mischart 0 ohne Durchgang 5", [](Context& c) { case_blend(c, "Mischart 0 (ONE/ZERO)", BlendMode::Opaque0, false); }},
    {"Mischart 0 mit Durchgang 5", [](Context& c) { case_blend(c, "Mischart 0 (DST_COLOR/ZERO)", BlendMode::Opaque0, true); }},
    {"Mischart 1", [](Context& c) { case_blend(c, "Mischart 1", BlendMode::Opaque1, true); }},
    {"Mischart 2", [](Context& c) { case_blend(c, "Mischart 2", BlendMode::Additive2, true); }},
    {"Mischart 3", [](Context& c) { case_blend(c, "Mischart 3", BlendMode::Additive3, true); }},
    {"Mischart 6", [](Context& c) { case_blend(c, "Mischart 6", BlendMode::Alpha6, true); }},
    {"Mischart 7", [](Context& c) { case_blend(c, "Mischart 7", BlendMode::Alpha7, true); }},
    {"Mischart 8", [](Context& c) { case_blend(c, "Mischart 8", BlendMode::Screen8, true); }},
    {"Nebel", case_fog},
    {"Rückseite mit Cull", [](Context& c) { case_backface(c, true); }},
    {"Rückseite ohne Cull", [](Context& c) { case_backface(c, false); }},
    {"Halbes Pixel", case_half_pixel},
    {"Briefkasten", case_letterbox},
    {"ZBIAS", case_zbias},
};
// clang-format on
constexpr int kCaseCount = static_cast<int>(sizeof(kCases) / sizeof(kCases[0]));

void check_version_parser(Checker& check) {
    struct V {
        const char* text;
        int major, minor;
    };
    const V vs[] = {{"2.1.2", 2, 1},
                    {"4.6.0 NVIDIA 566.36", 4, 6},
                    {"1.20 NVIDIA via Cg compiler", 1, 20},
                    {"2.0", 2, 0},
                    {"", 0, 0},
                    {"kaputt", 0, 0}};
    for (const V& v : vs) {
        const GlVersion g = parse_gl_version(v.text);
        const std::string what = std::string("Versionstext \"") + v.text + "\" ergibt " + std::to_string(v.major) +
                                 "." + std::to_string(v.minor);
        check.plain(g.major == v.major && g.minor == v.minor, what.c_str());
    }
}

}  // namespace

int restta_main(int argc, char** argv) {
    rlog::open(pf::exe_dir() + "restta_gltest.log");
    const Options opt = parse_args(argc, argv);
    rlog::info("restta_gltest: %d Prüffälle, --frames %d", kCaseCount, opt.max_frames);

    Checker check;
    check_version_parser(check);

    pf::WindowConfig wc;
    wc.width = kWidth;
    wc.height = kHeight;
    wc.title = "restta_gltest";
    wc.activate = !opt.background;
    pf::Window window;
    if (!window.open(wc)) {
        rlog::error("Fenster oder OpenGL-Kontext nicht geöffnet");
        rlog::close();
        return 2;
    }

    GlApi api;
    if (const restta::Status st = load_gl_api(api); !st) {
        rlog::error("GL-API: %s", st.error().c_str());
        window.close();
        rlog::close();
        return 3;
    }
    GlBackend backend;
    if (const restta::Status st = backend.init(api); !st) {
        rlog::error("GL-Backend: %s", st.error().c_str());
        window.close();
        rlog::close();
        return 4;
    }

    Context ctx;
    ctx.window = &window;
    ctx.gl = &backend;
    ctx.check = &check;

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
    backend.shutdown();
    window.close();
    const bool pass = check.failed == 0 && missing == 0;
    rlog::write(pass ? rlog::Level::Info : rlog::Level::Error,
                "Ende nach %d Bildern: %d Prüfungen ok, %d Fehler, %d Fälle fehlen: %s", frames, check.ok, check.failed,
                missing, pass ? "alles ok" : "FEHLER");
    rlog::close();
    return pass ? 0 : 1;
}

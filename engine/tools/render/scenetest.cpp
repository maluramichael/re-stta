// restta_scenetest: Testszene der Renderer-Fassade (docs/engine/renderer.md 5.2, Arbeitspaket R7, Paket w3-renderer).
//
// Fenster 640x480, logische Fläche 640x480. Jedes Bild zeichnet dieselbe Szene über render::Renderer wie view_draw
// STTA 0x5363c0 (je Ansicht Zeichenaufrufe, flush(false), flush_alpha, flush_hud; zuletzt end_frame) und prüft vor
// dem swap per glReadPixels (Renderer::read_logical_pixel) an festen Punkten:
//   Weltquad mit Nebel (Mischart 6, quadrierte Nebelfarbe) und ohne Nebel, additives Quad mit Fernausblendung und
//   ohne, zwei sortierte Alpha-Quads (Maler-Reihenfolge fern nach nah, nah zuerst eingereicht), Clipping an einer
//   Ebene, Layer mit Multiplikation (Mischart 0 bei eingeschaltetem Durchgang 5) und ausgeschalteter Durchgang,
//   NearBlend mit dem Bezugspunkt geschnitten und ungeschnitten (ORIGINAL in gl_renderer.cpp), Weltlinie (Kameramatrix,
//   ZBIAS 2, an der Ebene geschnitten, vor den Polygonen gezeichnet) und Sichtraumlinie, scharfes HUD-Quad mit
//   2x2-Textur und Punktfilter.
//   Kamerafahrt: Die Kamera ist ein restta::Interpolated<vec3> (core/interp.h), 3 Bilder je Tick wie bei 90 Hz
//   Bildrate und 30 Hz Logik; in Tick 7 ein Kameraschnitt per reset. Die Kanten eines Weltquads müssen in jedem Bild
//   an der unabhängig gerechneten Stelle liegen (Zwischenbilder ohne Sprung, Schnitt ohne Überblendung).
// Jede Prüfung beim ersten Bild mit ok oder Fehler im Log, danach nur Fehler; Kameraprüfungen in jedem Bild.
//
// Aufruf: restta_scenetest [--frames N] [--background]
//   --frames N     nach N Bildern beenden (ab 21 laufen alle Prüfungen); Exit 0 nur, wenn alle Prüfungen passen
//   --background   Fenster ohne Fokus öffnen
// Log: restta_scenetest.log neben der Exe.
#include "core/interp.h"
#include "core/log.h"
#include "platform/platform.h"
#include "render/projection.h"
#include "render/renderer.h"
#include "tools/tool_args.h"
#include "tools/tool_checks.h"
#include "tools/tool_window.h"

#include <cmath>
#include <cstdio>
#include <vector>

namespace {

namespace pf = restta::platform;
namespace rlog = restta::log;
namespace tools = restta::tools;
using restta::DrawTime;
using restta::Interpolated;
using restta::mat4;
using restta::vec3;
using namespace restta::render;
using tools::Box;
using tools::channel;
using tools::make_rgb;
using tools::PixelChecker;

constexpr int kWidth = 640;
constexpr int kHeight = 480;
constexpr int kFramesPerTick = 3;  // 90 Bilder je Sekunde bei 30 Ticks
constexpr int kMinFrames = 21;     // Schnitt in Tick 7 (Bild 18) und zwei Ticks danach
constexpr float kFocal = 320.0f;   // Maßstab x und -y der 3D-Ansicht

constexpr Argb kBackground = 0xff404040;
constexpr Argb kGreen = 0xff20c020;
constexpr Argb kOrange = 0xffe08020;
constexpr Argb kGrey200 = 0xffc8c8c8;
constexpr Argb kGrey96 = 0xff606060;
constexpr Argb kRedHalf = 0x80ff0000;
constexpr Argb kBlueHalf = 0x800000ff;
constexpr Argb kPurple = 0xff8030a0;
constexpr Argb kMarker = 0xffe0e040;
constexpr Argb kQuadBehindLine = 0xff2060e0;
constexpr Argb kYellow = 0xffffff00;
constexpr Argb kCyan = 0xff00ffff;
constexpr Argb kMultiplier = 0xff80ffff;
constexpr TextureId kHudTexture = 7;

using Options = tools::FrameOptions;

Options parse_args(int argc, char** argv) {
    return tools::parse_frame_options(argc, argv, 30);
}

// Farben

// src über dst mit SRCALPHA / INVSRCALPHA.
Argb over(Argb src, Argb dst) {
    const double a = argb_a(src) / 255.0;
    return make_rgb(channel(src, 0) * a + channel(dst, 0) * (1 - a), channel(src, 1) * a + channel(dst, 1) * (1 - a),
                    channel(src, 2) * a + channel(dst, 2) * (1 - a));
}

// ONE / ONE.
Argb add(Argb src, Argb dst) {
    return make_rgb(channel(src, 0) + channel(dst, 0), channel(src, 1) + channel(dst, 1),
                    channel(src, 2) + channel(dst, 2));
}

// Nebelfarbe quadriert je Kanal (Mischart 6), unabhängig gerechnet.
Argb squared(Argb fog) {
    const auto sq = [](int c) { return c / 255.0 * (c / 255.0) * 255.0; };
    return make_rgb(sq(channel(fog, 0)), sq(channel(fog, 1)), sq(channel(fog, 2)));
}

// Szene

// Quad im Sichtraum in der Entfernung d, das auf dem Bildschirm das Rechteck b deckt.
std::vector<PolyVertex> view_quad(const Box& b, float d, Argb c) {
    const auto at = [&](float sx, float sy, float u, float v) {
        PolyVertex p;
        p.pos = vec3{(sx - 320.0f) * d / kFocal, (240.0f - sy) * d / kFocal, -d};
        p.colour = c;
        p.u = u;
        p.v = v;
        return p;
    };
    return {at(b.x0, b.y0, 0, 0), at(b.x1, b.y0, 1, 0), at(b.x1, b.y1, 1, 1), at(b.x0, b.y1, 0, 1)};
}

ViewParams view_3d(vec3 camera) {
    ViewParams v;
    v.near_z = 1.0f;  // wie Tiefenebene 6 (3D-Ansicht), renderer.md 3.3
    v.far_z = 500.0f;
    v.depth_min = 0.2f;
    v.depth_max = 0.9999f;
    v.scale_x = kFocal;
    v.scale_y = -kFocal;  // y im Sichtraum nach oben, auf dem Bildschirm nach unten
    v.center_x = 320.0f;
    v.center_y = 240.0f;
    v.model = mat4::translate(vec3{0, 0, -10});  // nur für den Bezug von NearBlend ohne Clipping
    v.view = mat4::translate(-camera);
    v.clip_plane_count = 1;
    v.clip_planes[0] = ClipPlaneDef{vec3{-1, 0, 0}, vec3{0, 0, 0}};  // innen: x <= 0 (linke Bildhälfte)
    return v;
}

// Kamera am Ende von Tick n: bis Tick 6 Fahrt nach +x, in Tick 7 Schnitt nach x = 2, danach weiter.
constexpr double kSpeed = 1.5;  // Einheiten je Tick
constexpr int kCutTick = 7;
constexpr double kCutX = 2.0;
constexpr double kCamY = 2.0;
double camera_x_at_tick(int n) {
    return n < kCutTick ? kSpeed * n : kCutX + kSpeed * (n - kCutTick);
}
// Unabhängig von Interpolated gerechnet: Bild f gehört zu Tick f/3 + 1 mit alpha (f % 3) / 3; im Schnitt-Tick keine
// Überblendung.
double expected_camera_x(int frame) {
    const int n = frame / kFramesPerTick + 1;
    const double a = static_cast<double>(frame % kFramesPerTick) / kFramesPerTick;
    if (n == kCutTick) return camera_x_at_tick(n);
    return camera_x_at_tick(n - 1) + (camera_x_at_tick(n) - camera_x_at_tick(n - 1)) * a;
}

// Markierungsquad in Weltkoordinaten: x -4..4, Bildschirm-y 380..420 bei d = 50 und Kamera-y 2.
constexpr float kMarkerHalf = 4.0f;
constexpr float kMarkerDist = 50.0f;
float marker_world_y(float sy) {
    return (240.0f - sy) * kMarkerDist / kFocal + static_cast<float>(kCamY);
}

struct Scene {
    Renderer* r = nullptr;
    PixelChecker* check = nullptr;
    Argb fog_colour = 0x00ca6138;

    Argb at(int x, int y) const { return r->read_logical_pixel(x, y); }
    void expect(const char* what, int x, int y, Argb want) const { check->colour({what, x, y}, at(x, y), want); }
};

// G: Markierung der Kamerafahrt, Weltkoordinaten in den Sichtraum (macht der Aufrufer).
void submit_marker(Renderer& r, vec3 camera) {
    std::vector<PolyVertex> q = view_quad({0, 380, 0, 420}, kMarkerDist, kMarker);
    const float wy0 = marker_world_y(380.0f), wy1 = marker_world_y(420.0f);
    const vec3 world[4] = {{-kMarkerHalf, wy0, -kMarkerDist},
                           {kMarkerHalf, wy0, -kMarkerDist},
                           {kMarkerHalf, wy1, -kMarkerDist},
                           {-kMarkerHalf, wy1, -kMarkerDist}};
    for (int i = 0; i < 4; ++i) q[i].pos = world[i] - camera;
    r.submit_polygon(PolyKind::World, q, kNoTexture, 0);
}

// H, I: Weltlinie bei Bildschirm-y 300 (sofort gezeichnet), dahinter in 80 Einheiten ein Quad über die Linie; dazu
// die Sichtraumlinie senkrecht bei x 250, y 120..160, 20 Einheiten.
void submit_lines(Renderer& r) {
    const float line_world_y = (240.0f - 300.0f) * 50.0f / kFocal + static_cast<float>(kCamY);
    r.draw_line_world(vec3{-1000, line_world_y, -50}, vec3{1000, line_world_y, -50}, kYellow, kYellow);
    r.submit_polygon(PolyKind::WorldNoFog, view_quad({20, 290, 60, 310}, 80, kQuadBehindLine), kNoTexture, 0);
    r.draw_line_view(vec3{(250.0f - 320.0f) * 20.0f / kFocal, (240.0f - 120.0f) * 20.0f / kFocal, -20.0f},
                     vec3{(250.0f - 320.0f) * 20.0f / kFocal, (240.0f - 160.0f) * 20.0f / kFocal, -20.0f}, kCyan,
                     kCyan);
}

// J: Layer 7 (Mischart 0) multipliziert bei eingeschaltetem Durchgang 5; Layer 6 ist ausgeschaltet.
// K: NearBlend in 20 Einheiten (z = -20 >= near -30): geschnitten Bezug z 0, Faktor 0,4; ungeschnitten Bezug z
// der Modellmatrix (-10), Faktor 0,2; in 40 Einheiten (z < near) unverändert.
void submit_layers_and_near_blend(Renderer& r) {
    r.submit_polygon_layer(Pass::Layer7, view_quad({380, 130, 480, 170}, 50, kMultiplier), kNoTexture, 0);
    r.submit_polygon_layer(Pass::Layer6, view_quad({500, 130, 600, 170}, 50, kGrey96), kNoTexture, 0);
    const NearBlend nb{-30.0f, -0.02f, true};
    r.submit_polygon_near_blend(view_quad({20, 440, 100, 470}, 20, kWhite), kNoTexture, 1u, nb);
    r.submit_polygon_near_blend(view_quad({120, 440, 200, 470}, 20, kWhite), kNoTexture, 0u, nb);
    r.submit_polygon_near_blend(view_quad({220, 440, 300, 470}, 40, kPurple), kNoTexture, 0u, nb);
}

// Ansicht 1: 3D (Tiefenebene 6, eine Clip-Ebene, Kamera aus der Fahrt). Liefert, ob das Polygon ganz außerhalb
// der Ebene verworfen wurde.
bool draw_view_3d(Renderer& r, const ViewParams& v3, vec3 camera) {
    r.set_view(v3);
    // A, B: Welt mit und ohne Nebel in 300 Einheiten.
    r.submit_polygon(PolyKind::World, view_quad({20, 20, 120, 100}, 300, kGreen), kNoTexture, 0);
    r.submit_polygon(PolyKind::WorldNoFog, view_quad({140, 20, 240, 100}, 300, kGreen), kNoTexture, 0);
    // C, D: additiv in 400 (Fernausblendung) und 50 Einheiten.
    r.submit_polygon(PolyKind::Additive, view_quad({260, 20, 360, 100}, 400, kGrey200), kNoTexture, 0);
    r.submit_polygon(PolyKind::Additive, view_quad({380, 20, 480, 100}, 50, kGrey96), kNoTexture, 0);
    // E: sortiert, nah (blau, 60) zuerst eingereicht, fern (rot, 100) danach.
    r.submit_polygon(PolyKind::Alpha, view_quad({80, 170, 200, 270}, 60, kBlueHalf), kNoTexture, 0);
    r.submit_polygon(PolyKind::Alpha, view_quad({20, 130, 140, 230}, 100, kRedHalf), kNoTexture, 0);
    // F: an der Ebene x <= 0 geschnitten (nur links von Bildschirm-x 320).
    r.submit_polygon(PolyKind::WorldNoFog, view_quad({220, 330, 420, 360}, 50, kOrange), kNoTexture, kAllClipPlanes);
    // M: ganz außerhalb der Ebene, fällt weg.
    const bool culled_ok = !r.submit_polygon(PolyKind::WorldNoFog, view_quad({400, 200, 500, 260}, 50, kOrange),
                                             kNoTexture, kAllClipPlanes);
    submit_marker(r, camera);
    submit_lines(r);
    submit_layers_and_near_blend(r);
    r.flush(false);
    r.flush_alpha();
    r.flush_hud();
    return culled_ok;
}

// Ansicht 2: HUD in Tiefenebene 0, 2x2-Textur auf 64x64 Pixel.
void draw_view_hud(Renderer& r) {
    ViewParams hud;
    apply_update(hud, depth_layer_update(0, 320.0f, 240.0f));
    r.set_view(hud);
    r.submit_screen_polygon(tools::screen_quad({520, 300, 584, 364}, 1.0f, kWhite), kHudTexture);
    r.flush(false);
    r.flush_alpha();
    r.flush_hud();
}

void check_world(const Scene& s, const ProjectionTerms& terms) {
    PixelChecker& c = *s.check;
    const uint8_t f300 = fog_factor(depth_at_distance(terms, 300.0f));
    c.plain(f300 > 20 && f300 < 200, "Nebel in 300 Einheiten teilweise (Faktor zwischen 20 und 200)");
    s.expect("Welt mit Nebel (Mischart 6, Nebelfarbe quadriert)", 70, 60,
             tools::fogged(kGreen, squared(s.fog_colour), f300));
    s.expect("Welt ohne Nebel", 190, 60, kGreen);
    const Argb faded = additive_colour(kGrey200, depth_at_distance(terms, 400.0f));
    c.plain(argb_r(faded) < 100, "Additiv in 400 Einheiten ausgeblendet");
    s.expect("Additiv mit Fernausblendung", 310, 60, add(faded, kBackground));
    s.expect("Additiv nah ohne Ausblendung", 430, 60, add(kGrey96, kBackground));
    s.expect("Alpha sortiert: fern allein", 40, 150, over(kRedHalf, kBackground));
    s.expect("Alpha sortiert: nah allein", 180, 250, over(kBlueHalf, kBackground));
    s.expect("Alpha sortiert: nah über fern (Maler-Reihenfolge)", 110, 200,
             over(kBlueHalf, over(kRedHalf, kBackground)));
    s.expect("Clipping: innerhalb der Ebene", 300, 345, kOrange);
    s.expect("Clipping: außerhalb der Ebene weggeschnitten", 340, 345, kBackground);
    s.expect("Clipping: ganz außerhalb nichts", 450, 230, kBackground);
}

void check_lines_and_layers(const Scene& s) {
    s.expect("Weltlinie (Kameramatrix) links", 100, 300, kYellow);
    s.expect("Weltlinie dicht an der Ebene", 316, 300, kYellow);
    s.expect("Weltlinie eine Zeile tiefer frei", 100, 301, kBackground);
    s.expect("Weltlinie an der Ebene geschnitten", 340, 300, kBackground);
    s.expect("Weltlinie vor dem ferneren Quad", 40, 300, kYellow);
    s.expect("Quad hinter der Linie sichtbar", 40, 295, kQuadBehindLine);
    s.expect("Sichtraumlinie", 250, 140, kCyan);
    s.expect("Sichtraumlinie eine Spalte weiter frei", 251, 140, kBackground);
    s.expect("Layer 7 multipliziert (DESTCOLOR/ZERO)", 430, 150, tools::modulate(kMultiplier, kBackground));
    s.expect("Layer 6 ausgeschaltet: nichts", 550, 150, kBackground);
    s.expect("NearBlend geschnitten: Bezug z 0, Alpha 102", 60, 455,
             over((kWhite & 0x00ffffffu) | (102u << 24), kBackground));
    s.expect("NearBlend ungeschnitten: Bezug Modellmatrix, Alpha 51", 160, 455,
             over((kWhite & 0x00ffffffu) | (51u << 24), kBackground));
    s.expect("NearBlend vor near unverändert", 260, 455, kPurple);
}

void check_hud(const Scene& s) {
    s.expect("HUD: Rand links frei", 519, 315, kBackground);
    s.expect("HUD: erstes Pixel rot", 520, 315, 0xffff0000);
    s.expect("HUD: Punktfilter, letztes Pixel des roten Texels", 551, 315, 0xffff0000);
    s.expect("HUD: Punktfilter, erstes Pixel des grünen Texels", 552, 315, 0xff00ff00);
    s.expect("HUD: Punktfilter unten links blau", 551, 332, 0xff0000ff);
    s.expect("HUD: Punktfilter unten rechts weiß", 552, 332, kWhite);
    s.expect("HUD: letztes Pixel unten rechts", 583, 363, kWhite);
    s.expect("HUD: Rand unten frei", 583, 364, kBackground);
}

// Kamerafahrt: Kanten der Markierung an der unabhängig gerechneten Stelle (in jedem Bild ins Log).
void check_camera(const Scene& s, int frame) {
    PixelChecker& c = *s.check;
    const bool verbose = c.verbose;
    c.verbose = true;
    const double cx = expected_camera_x(frame);
    const double left = 320.0 + kFocal * (-kMarkerHalf - cx) / kMarkerDist;
    const double right = 320.0 + kFocal * (kMarkerHalf - cx) / kMarkerDist;
    char what[160];
    std::snprintf(what, sizeof what, "Bild %d Kamera x %.3f: links der Markierung frei", frame + 1, cx);
    s.expect(what, static_cast<int>(std::floor(left)) - 2, 400, kBackground);
    std::snprintf(what, sizeof what, "Bild %d Kamera x %.3f: linke Kante innen", frame + 1, cx);
    s.expect(what, static_cast<int>(std::floor(left)) + 2, 400, kMarker);
    std::snprintf(what, sizeof what, "Bild %d Kamera x %.3f: rechte Kante innen", frame + 1, cx);
    s.expect(what, static_cast<int>(std::floor(right)) - 2, 400, kMarker);
    std::snprintf(what, sizeof what, "Bild %d Kamera x %.3f: rechts der Markierung frei", frame + 1, cx);
    s.expect(what, static_cast<int>(std::floor(right)) + 2, 400, kBackground);
    c.verbose = verbose;
}

void draw_and_check(const Scene& s, int frame, vec3 camera) {
    Renderer& r = *s.r;
    PixelChecker& c = *s.check;
    r.begin_frame();
    c.plain(r.view().far_z == 2.0f && r.view().clip_plane_count == 0,
            "begin_frame setzt die Ansicht auf ViewParams{} zurück");
    tools::clear_colour_depth(r, kBackground);
    const ViewParams v3 = view_3d(camera);
    const ProjectionTerms terms = derive_terms(v3);
    const bool culled_ok = draw_view_3d(r, v3, camera);
    draw_view_hud(r);
    r.end_frame();

    const FrameStats& st = r.stats();
    c.plain(culled_ok && st.culled == 1, "Polygon ganz außerhalb der Ebene verworfen");
    c.plain(st.polygons == 15 && st.lines == 2 && st.rejected == 0, "Zähler: 15 Polygone, 2 Linien, nichts abgelehnt");
    check_world(s, terms);
    check_lines_and_layers(s);
    check_hud(s);
    check_camera(s, frame);
}

// Logik: alle 3 Bilder ein Tick, der den Zielwert der Kamera speichert (Schnitt per reset). Liefert die Zeit des
// Bildes.
DrawTime advance_camera(Interpolated<vec3>& camera, int frames) {
    const int tick = frames / kFramesPerTick + 1;
    if (frames % kFramesPerTick == 0) {
        const vec3 target{static_cast<float>(camera_x_at_tick(tick)), static_cast<float>(kCamY), 0.0f};
        if (tick == kCutTick) camera.reset(target);
        camera.store(static_cast<uint64_t>(tick), target);
    }
    DrawTime dt;
    dt.tick = static_cast<uint64_t>(tick);
    dt.alpha = static_cast<float>(frames % kFramesPerTick) / kFramesPerTick;
    dt.frame = static_cast<uint64_t>(frames) + 1;
    return dt;
}

// Bilder bis max_frames, Esc oder Fensterende; liefert die Zahl der Bilder.
int run_frames(pf::Window& window, const Scene& scene, int max_frames) {
    Interpolated<vec3> camera;
    camera.reset(vec3{0.0f, static_cast<float>(kCamY), 0.0f});
    int frames = 0;
    bool running = true;
    while (running && frames < max_frames && window.pump()) {
        pf::Event e;
        while (window.poll_event(e)) {
            if (e.type == pf::EventType::KeyDown && e.key == pf::Key::Escape) running = false;
        }
        const DrawTime dt = advance_camera(camera, frames);
        scene.check->verbose = frames == 0;
        draw_and_check(scene, frames, camera.at(dt));
        scene.check->plain(scene.r->read_pixel(0, 0) != 0, "Rückpuffer lesbar");
        window.swap();
        ++frames;
    }
    return frames;
}

}  // namespace

int restta_main(int argc, char** argv) {
    rlog::open(pf::exe_dir() + "restta_scenetest.log");
    const Options opt = parse_args(argc, argv);
    rlog::info("restta_scenetest: --frames %d", opt.max_frames);

    pf::Window window;
    Renderer renderer;
    if (const tools::Opened opened =
            tools::open_renderer(window, renderer, {"restta_scenetest", kWidth, kHeight, opt.background});
        opened != tools::Opened::Yes) {
        rlog::close();
        return opened == tools::Opened::NoWindow ? 2 : 3;
    }

    PixelChecker check;
    // Außerhalb eines Bildes wird nichts gesammelt.
    check.plain(!renderer.submit_polygon(PolyKind::World, view_quad({0, 0, 10, 10}, 10, kWhite), kNoTexture, 0),
                "submit_polygon vor begin_frame abgelehnt");

    // 2x2-Textur: oben rot, grün; unten blau, weiß.
    const uint8_t texels[16] = {255, 0, 0, 255, 0, 255, 0, 255, 0, 0, 255, 255, 255, 255, 255, 255};
    const GlTextureRef hud_tex = renderer.create_texture_rgba(2, 2, texels);
    check.plain(hud_tex.name != 0, "Hilfstextur 2x2 angelegt");
    renderer.set_texture_resolver([hud_tex](TextureId id) { return id == kHudTexture ? hud_tex : GlTextureRef{}; });
    tools::set_pass(renderer, Pass::Layer6, tools::PassState::Off);
    check.plain(renderer.pass_enabled(Pass::Layer5) && !renderer.pass_enabled(Pass::Layer6),
                "Durchgang 5 an (Multiplikation), Durchgang 6 aus");

    Scene scene;
    scene.r = &renderer;
    scene.check = &check;
    const int frames = run_frames(window, scene, opt.max_frames);
    check.plain(!renderer.submit_polygon(PolyKind::World, view_quad({0, 0, 10, 10}, 10, kWhite), kNoTexture, 0),
                "submit_polygon nach end_frame abgelehnt");

    const bool enough = frames >= kMinFrames;
    if (!enough) rlog::error("Nur %d Bilder, für Schnitt und Fahrt sind %d nötig", frames, kMinFrames);
    renderer.destroy_texture(hud_tex);
    renderer.shutdown();
    window.close();
    const bool pass = check.failed == 0 && enough;
    rlog::write(pass ? rlog::Level::Info : rlog::Level::Error, "Ende nach %d Bildern: %d Prüfungen ok, %d Fehler: %s",
                frames, check.ok, check.failed, pass ? "alles ok" : "FEHLER");
    rlog::close();
    return pass ? 0 : 1;
}

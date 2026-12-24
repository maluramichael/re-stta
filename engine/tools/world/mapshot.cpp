// restta_mapshot: lädt eine Karte über world::World und zeichnet Kartenobjekte und Himmel über eine
// render::SceneSink auf render::Renderer (ohne Terrain: draw_terrain zeichnet nichts), Texturen über
// gfx::TextureRegistry und render::GlTextureBackend. Schreibt den Rückpuffer des letzten Bildes als restta_mapshot.png
// neben die Exe (Paket w5-welt). Zweck: der Weg Kartendatei -> World -> SceneSink -> Renderer -> GL ohne Kamera- und
// Terrainpaket.
//
// Ansicht von Hand nach der Konvention aus world/camera.h (world::look_at_view aus world/map_objects.h, nicht
// world::make_camera_view): Ziel über World::objects_centre auf Bodenhöhe (Entscheidung 13.9), Augpunkt im Abstand
// --distance unter dem Nicken --pitch in Richtung --yaw (Winkel gegen +x in der Ebene) vom Ziel aus. Vorgabe 160 m,
// 0,45, -2,2: in c1m1a (Halle mit Wänden ringsum) der Blick von Südwesten auf einen Träger mit Alphatextur und die
// Wand dahinter. Mit den Vorgaben von
// input::CameraPose (32,5 m, Nicken 0,5) liegt in c1m1a kein Kartenobjekt im Bild: die Mitte der Objekte ist freier
// Hallenboden, und ohne Terrain bliebe das Bild schwarz.
//
// Aufruf: restta_mapshot [--data ORDNER] [--map NAME] [--frames N] [--background] [--out NAME]
//                        [--distance M] [--pitch RAD] [--yaw RAD]
//   --data       Spielordner (sonst RESTTA_DATA)
//   --map        Karte unter Export/Terrain (Vorgabe c1m1a)
//   --frames N   nach N Bildern beenden (Vorgabe 30); das PNG kommt aus dem letzten Bild
//   --background Fenster ohne Fokus
//   --out NAME   Dateiname des PNG neben der Exe (Vorgabe restta_mapshot.png)
//   --distance, --pitch, --yaw  Lage des Augpunkts zum Ziel (Vorgaben 160, 0.45, -2.2)
// Log: restta_mapshot.log neben der Exe. Exit 0 nur mit geladener Karte, mindestens einem Polygon und PNG.
#include "assets/png.h"
#include "core/files.h"
#include "core/log.h"
#include "gfx/texture_registry.h"
#include "platform/platform.h"
#include "render/gl_texture_backend.h"
#include "render/renderer.h"
#include "render/scene_sink.h"
#include "tools/tool_args.h"
#include "tools/tool_window.h"
#include "world/map_objects.h"
#include "world/world.h"

#include <cmath>
#include <string>
#include <vector>

namespace {

namespace pf = restta::platform;
namespace rlog = restta::log;
namespace files = restta::files;
namespace assets = restta::assets;
namespace gfx = restta::gfx;
namespace render = restta::render;
namespace world = restta::world;
namespace tools = restta::tools;
using restta::vec3;

constexpr int kWidth = 640;
constexpr int kHeight = 480;
struct Options {
    std::string data;
    std::string map = "c1m1a";
    std::string out = "restta_mapshot.png";
    int max_frames = 30;
    bool background = false;
    float distance = 160.0f;
    float pitch = 0.45f;
    float yaw = -2.2f;
};

Options parse_args(int argc, char** argv) {
    Options o;
    for (tools::ArgReader a(argc, argv); a.next();) {
        if (!a.value("--frames", o.max_frames) && !a.flag("--background", o.background) && !a.value("--data", o.data) &&
            !a.value("--map", o.map) && !a.value("--out", o.out) && !a.value("--distance", o.distance) &&
            !a.value("--pitch", o.pitch) && !a.value("--yaw", o.yaw))
            a.unknown();
    }
    tools::data_from_env(o.data);
    if (o.max_frames < 1) o.max_frames = 1;
    return o;
}

// Wie render::RendererSceneSink ohne TerrainRenderer. RendererSceneSink selbst lässt sich hier nicht linken: seine
// Tabelle verweist auf TerrainRenderer::draw aus render/gl_terrain.cpp (Paket w5-terrain-gl, nicht in diesem Build).
// Mit beiden Paketen (Integration) kann das Werkzeug RendererSceneSink(renderer) nehmen.
class RendererOnlySink final : public render::SceneSink {
public:
    explicit RendererOnlySink(render::Renderer& r) : r_(r) {}
    void set_view(const render::ViewParams& view) override { r_.set_view(view); }
    const render::ViewParams& view() const override { return r_.view(); }
    bool submit_polygon(render::PolyKind kind, std::span<const render::PolyVertex> vertices, render::TextureId texture,
                        uint32_t clip_mask = render::kAllClipPlanes) override {
        return r_.submit_polygon(kind, vertices, texture, clip_mask);
    }
    void draw_terrain(std::span<const uint32_t>) override {}
    void flush(bool include_hud) override { r_.flush(include_hud); }
    void flush_alpha() override { r_.flush_alpha(); }

private:
    render::Renderer& r_;
};

// Karte, Ansicht und Ergebnis der Bilder.
struct MapShot {
    world::World map;
    world::CameraView view;
    world::WorldDrawStats stats;
    std::vector<uint8_t> rgb;  // letztes Bild
    int frames = 0;
};

bool load_map(MapShot& shot, const files::FileSystem& fs, gfx::TextureRegistry& registry, const std::string& name) {
    restta::Diagnostics diag;
    const restta::Status loaded =
        shot.map.load(fs, name, [&registry](std::string_view path) { return registry.get_id(path); }, &diag);
    for (const auto& d : diag) rlog::warn("Karte %s: [%s] %s", name.c_str(), d.code.c_str(), d.text.c_str());
    if (!loaded) {
        rlog::error("Karte %s: %s", name.c_str(), loaded.error().c_str());
        return false;
    }
    return true;
}

// Ziel über objects_centre auf Bodenhöhe, Auge nach --distance, --pitch und --yaw.
void aim_view(MapShot& shot, const Options& opt) {
    const vec3 c = shot.map.objects_centre();
    const vec3 target{c.x, c.y, shot.map.ground_height(c.x, c.y).value_or(c.z)};
    const float h = opt.distance * std::cos(opt.pitch);
    const vec3 eye = target + vec3{h * std::cos(opt.yaw), h * std::sin(opt.yaw), opt.distance * std::sin(opt.pitch)};
    shot.view = world::look_at_view(eye, target, kWidth, kHeight);
    rlog::info("Ansicht: Ziel (%.2f, %.2f, %.2f) über objects_centre (%.2f, %.2f, %.2f), Auge (%.2f, %.2f, %.2f)",
               target.x, target.y, target.z, c.x, c.y, c.z, eye.x, eye.y, eye.z);
}

void log_stats(const world::WorldDrawStats& stats) {
    rlog::info("WorldDrawStats: %u Instanzen gezeichnet, %u verworfen, %u Polygone, Himmel %s", stats.instances_drawn,
               stats.instances_culled, stats.polygons, stats.sky ? "ja" : "nein");
}

void draw_frames(tools::ToolGl& gl, MapShot& shot, int max_frames) {
    RendererOnlySink sink(gl.renderer);
    while (shot.frames < max_frames && gl.window.pump()) {
        pf::Event e;
        while (gl.window.poll_event(e)) {
        }
        gl.renderer.begin_frame();
        // Ablauf einer Ansicht wie in render/scene_sink.h: set_view, Terrain (hier keins), Welt, flush, flush_alpha.
        sink.set_view(shot.view.view);
        sink.draw_terrain({});
        shot.map.draw(sink, shot.view, &shot.stats);
        sink.flush(false);
        sink.flush_alpha();
        gl.renderer.end_frame();
        ++shot.frames;
        if (shot.frames == 1) {
            const render::FrameStats& fs1 = gl.renderer.stats();
            rlog::info(
                "Bild 1: WorldDrawStats %u Instanzen gezeichnet, %u verworfen, %u Polygone, Himmel %s; "
                "Renderer %u Polygone, %u ganz weggeschnitten, %u abgelehnt, %u Batches",
                shot.stats.instances_drawn, shot.stats.instances_culled, shot.stats.polygons,
                shot.stats.sky ? "ja" : "nein", fs1.polygons, fs1.culled, fs1.rejected, fs1.batches);
        }
        if (shot.frames == max_frames) shot.rgb = gl.renderer.read_logical_rgb();
        gl.window.swap();
    }
}

// PNG des letzten Bildes neben die Exe; liefert den Exit-Code.
int write_png(const render::Renderer& renderer, const MapShot& shot, const Options& opt) {
    const int w = renderer.display().logical_width();
    const int h = renderer.display().logical_height();
    if (shot.rgb.empty() || shot.rgb.size() != static_cast<size_t>(w) * static_cast<size_t>(h) * 3) {
        rlog::error("Nur %d von %d Bildern gezeichnet oder Bild nicht gelesen, kein PNG", shot.frames, opt.max_frames);
        return 6;
    }
    const std::vector<uint8_t> png = assets::encode_png_rgb(w, h, shot.rgb);
    files::FileSystem out(pf::exe_dir());
    if (!out.write_all(opt.out, png)) {
        rlog::error("%s%s nicht geschrieben", pf::exe_dir().c_str(), opt.out.c_str());
        return 7;
    }
    rlog::info("%s%s geschrieben (%zu Byte, %dx%d) nach %d Bildern", pf::exe_dir().c_str(), opt.out.c_str(), png.size(),
               w, h, shot.frames);
    return 0;
}

// Karte laden, zeichnen, prüfen und schreiben; liefert den Exit-Code.
int run(tools::ToolGl& gl, const files::FileSystem& fs, const Options& opt) {
    MapShot shot;
    if (!load_map(shot, fs, *gl.registry, opt.map)) return 4;
    aim_view(shot, opt);
    draw_frames(gl, shot, opt.max_frames);
    log_stats(shot.stats);
    if (shot.stats.polygons == 0) {
        rlog::error("Keine Polygone gezeichnet");
        return 5;
    }
    return write_png(gl.renderer, shot, opt);
}

}  // namespace

int restta_main(int argc, char** argv) {
    rlog::open(pf::exe_dir() + "restta_mapshot.log");
    const Options opt = parse_args(argc, argv);
    rlog::info("restta_mapshot: --data %s --map %s --frames %d", opt.data.c_str(), opt.map.c_str(), opt.max_frames);
    if (opt.data.empty()) {
        rlog::error("Kein Spielordner: --data ORDNER oder RESTTA_DATA");
        return tools::finish(2);
    }
    const files::FileSystem fs(opt.data);
    tools::ToolGl gl;
    if (!gl.open(fs, {"restta_mapshot", kWidth, kHeight, opt.background})) return tools::finish(3);
    const int code = run(gl, fs, opt);
    gl.close();
    return tools::finish(code);
}

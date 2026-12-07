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
#include "world/map_objects.h"
#include "world/world.h"

#include <cmath>
#include <cstdlib>
#include <cstring>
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
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "--frames") && i + 1 < argc)
            o.max_frames = std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "--background"))
            o.background = true;
        else if (!std::strcmp(argv[i], "--data") && i + 1 < argc)
            o.data = argv[++i];
        else if (!std::strcmp(argv[i], "--map") && i + 1 < argc)
            o.map = argv[++i];
        else if (!std::strcmp(argv[i], "--out") && i + 1 < argc)
            o.out = argv[++i];
        else if (!std::strcmp(argv[i], "--distance") && i + 1 < argc)
            o.distance = static_cast<float>(std::atof(argv[++i]));
        else if (!std::strcmp(argv[i], "--pitch") && i + 1 < argc)
            o.pitch = static_cast<float>(std::atof(argv[++i]));
        else if (!std::strcmp(argv[i], "--yaw") && i + 1 < argc)
            o.yaw = static_cast<float>(std::atof(argv[++i]));
        else
            rlog::warn("Unbekanntes Argument: %s", argv[i]);
    }
    if (o.data.empty()) {
        if (const char* env = std::getenv("RESTTA_DATA"); env && *env) o.data = env;
    }
    if (o.max_frames < 1) o.max_frames = 1;
    return o;
}

int finish(int code) {
    rlog::info("Ende, Exit %d", code);
    rlog::close();
    return code;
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

}  // namespace

int restta_main(int argc, char** argv) {
    rlog::open(pf::exe_dir() + "restta_mapshot.log");
    const Options opt = parse_args(argc, argv);
    rlog::info("restta_mapshot: --data %s --map %s --frames %d", opt.data.c_str(), opt.map.c_str(), opt.max_frames);
    if (opt.data.empty()) {
        rlog::error("Kein Spielordner: --data ORDNER oder RESTTA_DATA");
        return finish(2);
    }
    const files::FileSystem fs(opt.data);

    pf::WindowConfig wc;
    wc.width = kWidth;
    wc.height = kHeight;
    wc.title = "restta_mapshot";
    wc.activate = !opt.background;
    pf::Window window;
    if (!window.open(wc)) {
        rlog::error("Fenster oder OpenGL-Kontext nicht geöffnet");
        return finish(3);
    }
    render::Renderer renderer;
    if (const restta::Status st = renderer.init(window); !st) {
        rlog::error("Renderer: %s", st.error().c_str());
        window.close();
        return finish(3);
    }
    render::GlTextureBackend gl_textures;
    gfx::TextureRegistry registry(fs, &gl_textures);
    renderer.set_texture_resolver([&registry](render::TextureId id) -> render::GlTextureRef {
        if (!registry.ensure_loaded(id)) return {};
        return {render::GlTextureBackend::gl_name(registry.backend_handle(id)), registry.has_mipmaps(id)};
    });
    renderer.set_texture_alpha_query([&registry](render::TextureId id) { return registry.is_alpha(id); });

    int code = 0;
    world::World map;
    restta::Diagnostics diag;
    const restta::Status loaded =
        map.load(fs, opt.map, [&registry](std::string_view path) { return registry.get_id(path); }, &diag);
    for (const auto& d : diag) rlog::warn("Karte %s: [%s] %s", opt.map.c_str(), d.code.c_str(), d.text.c_str());
    if (!loaded) {
        rlog::error("Karte %s: %s", opt.map.c_str(), loaded.error().c_str());
        code = 4;
    }

    world::CameraView view;
    if (code == 0) {
        const vec3 c = map.objects_centre();
        const vec3 target{c.x, c.y, map.ground_height(c.x, c.y).value_or(c.z)};
        const float h = opt.distance * std::cos(opt.pitch);
        const vec3 eye =
            target + vec3{h * std::cos(opt.yaw), h * std::sin(opt.yaw), opt.distance * std::sin(opt.pitch)};
        view = world::look_at_view(eye, target, kWidth, kHeight);
        rlog::info("Ansicht: Ziel (%.2f, %.2f, %.2f) über objects_centre (%.2f, %.2f, %.2f), Auge (%.2f, %.2f, %.2f)",
                   target.x, target.y, target.z, c.x, c.y, c.z, eye.x, eye.y, eye.z);
    }

    RendererOnlySink sink(renderer);
    world::WorldDrawStats stats;
    std::vector<uint8_t> rgb;
    int frame_count = 0;
    while (code == 0 && frame_count < opt.max_frames && window.pump()) {
        pf::Event e;
        while (window.poll_event(e)) {
        }
        renderer.begin_frame();
        // Ablauf einer Ansicht wie in render/scene_sink.h: set_view, Terrain (hier keins), Welt, flush, flush_alpha.
        sink.set_view(view.view);
        sink.draw_terrain({});
        map.draw(sink, view, &stats);
        sink.flush(false);
        sink.flush_alpha();
        renderer.end_frame();
        ++frame_count;
        if (frame_count == 1) {
            const render::FrameStats& fs1 = renderer.stats();
            rlog::info(
                "Bild 1: WorldDrawStats %u Instanzen gezeichnet, %u verworfen, %u Polygone, Himmel %s; "
                "Renderer %u Polygone, %u ganz weggeschnitten, %u abgelehnt, %u Batches",
                stats.instances_drawn, stats.instances_culled, stats.polygons, stats.sky ? "ja" : "nein", fs1.polygons,
                fs1.culled, fs1.rejected, fs1.batches);
        }
        if (frame_count == opt.max_frames) rgb = renderer.read_logical_rgb();
        window.swap();
    }
    if (code == 0) {
        rlog::info("WorldDrawStats: %u Instanzen gezeichnet, %u verworfen, %u Polygone, Himmel %s",
                   stats.instances_drawn, stats.instances_culled, stats.polygons, stats.sky ? "ja" : "nein");
        if (stats.polygons == 0) {
            rlog::error("Keine Polygone gezeichnet");
            code = 5;
        }
    }
    if (code == 0) {
        const int w = renderer.display().logical_width();
        const int h = renderer.display().logical_height();
        if (rgb.empty() || rgb.size() != static_cast<size_t>(w) * static_cast<size_t>(h) * 3) {
            rlog::error("Nur %d von %d Bildern gezeichnet oder Bild nicht gelesen, kein PNG", frame_count,
                        opt.max_frames);
            code = 6;
        } else {
            const std::vector<uint8_t> png = assets::encode_png_rgb(w, h, rgb);
            files::FileSystem out(pf::exe_dir());
            if (out.write_all(opt.out, png)) {
                rlog::info("%s%s geschrieben (%zu Byte, %dx%d) nach %d Bildern", pf::exe_dir().c_str(), opt.out.c_str(),
                           png.size(), w, h, frame_count);
            } else {
                rlog::error("%s%s nicht geschrieben", pf::exe_dir().c_str(), opt.out.c_str());
                code = 7;
            }
        }
    }
    registry.unload_all();
    gl_textures.shutdown();
    renderer.shutdown();
    window.close();
    return finish(code);
}

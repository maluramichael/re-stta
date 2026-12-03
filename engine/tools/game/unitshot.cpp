// restta_unitshot: zeichnet drei Laufzeiteinheiten (Soldat vom Typ des Leutnants ST_UNIT_TYPE_TERRAN_MI_0 mit seiner
// Vorgabewaffe, Warrior-Bug, Arbeiter-Bug) über game::units::UnitDrawer und render::RendererSceneSink mit laufender
// Animation über mehrere Bilder, prüft per Pixel, dass jede Einheit sichtbar ist und sich ihre Pose zwischen zwei
// Bildern ändert, und schreibt beide Bilder als PNG (Paket w6-einheit).
//
// Ablauf: je gezeichnetem Bild ein Logik-Tick (30 Hz, DrawTime alpha 1), alle drei Einheiten mit Animation Walk
// (Geschwindigkeit so, dass das Tempo 1 ist), Ansicht schräg von vorn oben nach der Konvention aus world/camera.h
// (selbst gebaut wie world::look_at_view, make_camera_view gehört zu world/camera.cpp). Licht wie restta_modelshot.
// Bild A nach der Hälfte der Bilder, Bild B nach dem letzten.
//
// Prüfungen (Exit 0 nur, wenn alle passen):
//   - jede Einheit lädt ihr Modell, die Waffe des Soldaten hängt am Punkt "p"
//   - je Bild: drei Einheiten gezeichnet, keine verworfen, Polygone angenommen
//   - je Einheit und Bild: im Rechteck um ihre projizierte Hüllkugel mindestens 300 Pixel nicht schwarz
//   - je Einheit: zwischen Bild A und B ändern sich mindestens 200 Pixel ihres Rechtecks deutlich (Pose)
//
// Aufruf: restta_unitshot [--data ORDNER] [--frames N] [--background] [--out ORDNER]
//   --data       Spielordner (sonst RESTTA_DATA)
//   --frames N   Bilder (Vorgabe 60, mindestens 4)
//   --background Fenster ohne Fokus
//   --out ORDNER Zielordner der PNG (Vorgabe <Benutzerordner>/.claude/screenshots/re-stta/3251), Namen
//                welle6-unitshot-a.png und welle6-unitshot-b.png
// Log: restta_unitshot.log neben der Exe.
#include "assets/png.h"
#include "core/debug_commands.h"
#include "core/files.h"
#include "core/frame_clock.h"
#include "core/interp.h"
#include "core/log.h"
#include "game/units/attr_table.h"
#include "game/units/type_catalog.h"
#include "game/units/unit.h"
#include "game/units/unit_draw.h"
#include "gfx/model_library.h"
#include "gfx/texture_registry.h"
#include "platform/platform.h"
#include "render/gl_texture_backend.h"
#include "render/lighting.h"
#include "render/renderer.h"
#include "render/scene_sink.h"
#include "render/scene_state.h"
#include "world/camera.h"
#include "world/frustum.h"
#include "world/units.h"

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace {

namespace pf = restta::platform;
namespace rlog = restta::log;
namespace files = restta::files;
namespace gfx = restta::gfx;
namespace render = restta::render;
namespace world = restta::world;
namespace units = restta::game::units;
using restta::mat4;
using restta::vec3;

constexpr int kWidth = 640;
constexpr int kHeight = 480;
constexpr int kUnits = 3;
constexpr uint32_t kBackground = 3;  // Helligkeit darüber gehört zu einem Modell (begin_frame löscht schwarz)

struct Options {
    std::string data;
    std::string out;
    int max_frames = 60;
    bool background = false;
};

Options parse_args(int argc, char** argv) {
    Options o;
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "--frames") && i + 1 < argc) o.max_frames = std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "--background")) o.background = true;
        else if (!std::strcmp(argv[i], "--data") && i + 1 < argc) o.data = argv[++i];
        else if (!std::strcmp(argv[i], "--out") && i + 1 < argc) o.out = argv[++i];
        else rlog::warn("Unbekanntes Argument: %s", argv[i]);
    }
    if (o.data.empty()) {
        if (const char* env = std::getenv("RESTTA_DATA"); env && *env) o.data = env;
    }
    if (o.out.empty()) {
        const char* home = std::getenv("USERPROFILE");
        if (!home || !*home) home = std::getenv("HOME");
        if (home && *home) o.out = std::string(home) + "/.claude/screenshots/re-stta/3251";
    }
    if (o.max_frames < 4) o.max_frames = 4;
    return o;
}

struct Checker {
    int ok = 0;
    int failed = 0;
    void check(bool pass, const char* fmt, ...) {
        char buf[512];
        va_list ap;
        va_start(ap, fmt);
        std::vsnprintf(buf, sizeof buf, fmt, ap);
        va_end(ap);
        if (pass) ++ok;
        else ++failed;
        rlog::write(pass ? rlog::Level::Info : rlog::Level::Error, "%s %s", pass ? "ok    " : "Fehler", buf);
    }
};

// Ansicht nach world/camera.h: Blick entlang -z im Sichtraum, Bildschirm y unten, Tiefe aus Eintrag 6.
world::CameraView make_view(vec3 eye, vec3 target) {
    world::CameraView cv;
    cv.width = kWidth;
    cv.height = kHeight;
    cv.eye = eye;
    cv.forward = restta::normalize(target - eye);
    cv.world_to_view = mat4::look_at(eye, eye + cv.forward, world::kUp);
    const render::DepthLayer& layer = render::depth_layer(world::kMissionDepthLayer);
    const float hfov = world::kMissionHfov;
    const float vfov = world::vertical_fov(hfov, static_cast<float>(kHeight) / static_cast<float>(kWidth));
    world::FrustumCamera fc;
    fc.eye = eye;
    fc.forward = cv.forward;
    fc.up = world::kUp;
    fc.hfov = hfov;
    fc.vfov = vfov;
    fc.near_m = layer.near_z;
    fc.far_m = 300.0f;
    cv.frustum = world::Frustum::from_camera(fc);
    render::ViewParams& p = cv.view;
    p.near_z = layer.near_z;
    p.far_z = 300.0f;
    p.depth_min = layer.depth_min;
    p.depth_max = layer.depth_max;
    p.scale_x = (static_cast<float>(kWidth) * 0.5f) / std::tan(hfov * 0.5f);
    p.scale_y = -(static_cast<float>(kHeight) * 0.5f) / std::tan(vfov * 0.5f);
    p.center_x = static_cast<float>(kWidth) * 0.5f;
    p.center_y = static_cast<float>(kHeight) * 0.5f;
    p.model = mat4::identity();
    p.view = cv.world_to_view;
    p.clip_plane_count = static_cast<uint32_t>(cv.frustum.plane_count());
    for (int k = 0; k < cv.frustum.plane_count(); ++k) {
        const world::Plane& pl = cv.frustum.plane(k);
        p.clip_planes[static_cast<size_t>(k)].normal = restta::transform_dir(cv.world_to_view, pl.normal);
        p.clip_planes[static_cast<size_t>(k)].point = restta::transform_point(cv.world_to_view, pl.normal * pl.d);
    }
    return cv;
}

struct Rect {
    int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
};

// Rechteck um die projizierte Hüllkugel (Mitte und Radius des Modells mit seinem Maßstab).
Rect sphere_rect(const world::CameraView& cv, vec3 centre, float radius) {
    const vec3 v = restta::transform_point(cv.world_to_view, centre);
    const float w = -1.0f / v.z;
    const float sx = cv.view.center_x + cv.view.scale_x * v.x * w;
    const float sy = cv.view.center_y + cv.view.scale_y * v.y * w;
    const float r = cv.view.scale_x * radius * w;
    Rect rc;
    rc.x0 = std::clamp(static_cast<int>(sx - r), 0, kWidth - 1);
    rc.x1 = std::clamp(static_cast<int>(sx + r), 0, kWidth - 1);
    rc.y0 = std::clamp(static_cast<int>(sy - r), 0, kHeight - 1);
    rc.y1 = std::clamp(static_cast<int>(sy + r), 0, kHeight - 1);
    return rc;
}

uint32_t luminance(const uint8_t* p) { return (p[0] * 299u + p[1] * 587u + p[2] * 114u) / 1000u; }

int lit_pixels(const std::vector<uint8_t>& rgb, const Rect& r) {
    int n = 0;
    for (int y = r.y0; y <= r.y1; ++y)
        for (int x = r.x0; x <= r.x1; ++x)
            if (luminance(&rgb[(static_cast<size_t>(y) * kWidth + static_cast<size_t>(x)) * 3]) > kBackground) ++n;
    return n;
}

int changed_pixels(const std::vector<uint8_t>& a, const std::vector<uint8_t>& b, const Rect& r) {
    int n = 0;
    for (int y = r.y0; y <= r.y1; ++y)
        for (int x = r.x0; x <= r.x1; ++x) {
            const size_t i = (static_cast<size_t>(y) * kWidth + static_cast<size_t>(x)) * 3;
            const int d = std::abs(static_cast<int>(luminance(&a[i])) - static_cast<int>(luminance(&b[i])));
            if (d > 24) ++n;
        }
    return n;
}

int finish(int code) {
    rlog::info("Ende, Exit %d", code);
    rlog::close();
    return code;
}

}  // namespace

int restta_main(int argc, char** argv) {
    rlog::open(pf::exe_dir() + "restta_unitshot.log");
    const Options opt = parse_args(argc, argv);
    rlog::info("restta_unitshot: --data %s --frames %d --out %s", opt.data.c_str(), opt.max_frames, opt.out.c_str());
    if (opt.data.empty()) {
        rlog::error("Kein Spielordner: --data ORDNER oder RESTTA_DATA");
        return finish(2);
    }
    const files::FileSystem fs(opt.data);

    pf::WindowConfig wc;
    wc.width = kWidth;
    wc.height = kHeight;
    wc.title = "restta_unitshot";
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

    Checker check;
    gfx::ModelLibrary library(fs, [&registry](std::string_view path) { return registry.get_id(path); },
                              [&registry](bool on) { return registry.set_low_res_all(on); });
    restta::Diagnostics diag;
    auto attrs = units::load_db_attr(fs, &diag);
    check.check(static_cast<bool>(attrs), "units/st_db_attr.txt gelesen");

    // Die drei Einheiten: Soldat (Typ 122 mit Vorgabewaffe aus dem Typkatalog), Warrior (26), Arbeiter (27).
    const auto types = units::type_table();
    units::UnitList list;
    struct Pick {
        const char* label;
        units::UnitKind kind;
        units::TypeId type;
        vec3 at;
        float yaw;
        float speed;  // m/s, Tempo der Gehanimation 1
    };
    const Pick picks[kUnits] = {
        {"Leutnant", units::UnitKind::Soldier, 122, {0.0f, -2.0f, 0.0f}, 0.0f, 1.0f / 0.167f},
        {"Warrior", units::UnitKind::Bug, 26, {7.0f, 4.0f, 0.0f}, restta::kPi, 1.0f / 0.1f},
        {"Arbeiter", units::UnitKind::Bug, 27, {-6.0f, 3.0f, 0.0f}, 0.0f, 1.0f / 0.3f},
    };
    units::UnitId ids[kUnits] = {};
    for (int i = 0; i < kUnits; ++i) {
        units::Unit u;
        u.label = picks[i].label;
        u.kind = picks[i].kind;
        u.type = picks[i].type;
        u.place(picks[i].at, picks[i].yaw);
        u.velocity = vec3{std::cos(picks[i].yaw), std::sin(picks[i].yaw), 0.0f} * picks[i].speed;
        u.set_anim(units::UnitAnim::Walk, 1);
        if (u.kind == units::UnitKind::Soldier) u.weapons[0].type = types[static_cast<size_t>(u.type)].default_weapon;
        ids[i] = list.add(std::move(u));
    }
    list.select(ids[0]);  // Auswahlmarkierung am Soldaten

    units::UnitDrawer drawer(library, types);
    if (attrs) drawer.set_attributes(&*attrs);
    drawer.set_texture_alpha([&registry](render::TextureId id) { return registry.is_alpha(id); });
    // Licht im Sichtraum wie restta_modelshot: Grundfarbe 60, ein Licht von vorn links oben.
    const render::Light light{restta::normalize(vec3{0.5f, -0.35f, -0.8f}), 1.0f, {195.0f, 195.0f, 195.0f}};
    render::MeshLighting lighting;
    lighting.ambient = {60.0f, 60.0f, 60.0f, 255.0f};
    lighting.lights = std::span<const render::Light>(&light, 1);
    drawer.set_lighting(lighting);
    restta::debug::Registry debug_registry;
    drawer.register_debug(debug_registry);

    drawer.prepare(list, &diag);
    for (const restta::Diagnostic& d : diag) rlog::warn("[%s] %s", d.code.c_str(), d.text.c_str());
    for (int i = 0; i < kUnits; ++i) {
        const auto info = drawer.info(ids[i]);
        const units::Unit& u = *list.find(ids[i]);
        check.check(info && info->loaded, "%s: Modell %s geladen (Maßstab %.2f), Waffen %zu", picks[i].label,
                    info ? info->model.c_str() : "-", static_cast<double>(drawer.model_scale(u)),
                    info ? info->weapons : size_t(0));
    }
    {
        const auto info = drawer.info(ids[0]);
        check.check(info && info->weapons == 1, "Leutnant: Waffe %s am Punkt p",
                    types[static_cast<size_t>(list.find(ids[0])->weapons[0].type)].name.data());
    }

    const world::CameraView view = make_view({0.0f, -24.0f, 9.0f}, {0.0f, 2.0f, 1.2f});
    render::RendererSceneSink sink(renderer);
    const int frame_a = opt.max_frames / 2;
    std::vector<uint8_t> rgb_a, rgb_b;
    units::UnitDrawStats stats_a, stats_b;
    int frame = 0;
    restta::FrameTime ft;
    while (frame < opt.max_frames && window.pump()) {
        pf::Event e;
        while (window.poll_event(e)) {
        }
        ++frame;
        const uint64_t tick = static_cast<uint64_t>(frame);
        ft.tick = static_cast<uint32_t>(tick);
        drawer.tick(list, ft, tick);
        renderer.begin_frame();
        sink.set_view(view.view);
        units::UnitDrawStats st;
        drawer.draw(list, sink, view, restta::DrawTime{tick, 1.0f, static_cast<uint64_t>(frame), 1.0 / 30.0}, &st);
        sink.flush(false);
        sink.flush_alpha();
        renderer.end_frame();
        if (frame == frame_a) {
            rgb_a = renderer.read_logical_rgb();
            stats_a = st;
        }
        if (frame == opt.max_frames) {
            rgb_b = renderer.read_logical_rgb();
            stats_b = st;
        }
        window.swap();
    }

    int code = 0;
    const size_t want = static_cast<size_t>(kWidth) * kHeight * 3;
    if (rgb_a.size() != want || rgb_b.size() != want) {
        rlog::error("Nur %d von %d Bildern gezeichnet", frame, opt.max_frames);
        code = 5;
    } else {
        for (const units::UnitDrawStats* s : {&stats_a, &stats_b}) {
            check.check(s->drawn == kUnits && s->culled == 0 && s->polygons > 0 && s->weapons == 1 && s->markers == 1,
                        "Bild %s: %u gezeichnet, %u verworfen, %u Polygone, %u abgelehnt, %u Waffen, %u Markierungen",
                        s == &stats_a ? "A" : "B", s->drawn, s->culled, s->polygons, s->rejected, s->weapons, s->markers);
        }
        for (int i = 0; i < kUnits; ++i) {
            const units::Unit& u = *list.find(ids[i]);
            const auto info = drawer.info(ids[i]);
            const gfx::LoadedModel* lm = library.get(library.find(info->model));
            if (!lm) {
                check.check(false, "%s: Modell fehlt", picks[i].label);
                continue;
            }
            const mat4 to_world = units::unit_model_to_world(u.position, u.yaw);
            const Rect r = sphere_rect(view, restta::transform_point(to_world, lm->model.extent), lm->model.radius);
            const int la = lit_pixels(rgb_a, r), lb = lit_pixels(rgb_b, r);
            check.check(la >= 300 && lb >= 300, "%s sichtbar: Rechteck %d,%d bis %d,%d, %d bzw. %d Pixel", picks[i].label,
                        r.x0, r.y0, r.x1, r.y1, la, lb);
            const int changed = changed_pixels(rgb_a, rgb_b, r);
            check.check(changed >= 200, "%s Pose ändert sich: %d Pixel verschieden zwischen Bild %d und %d (%s, Zeit "
                        "%.0f von %.0f)", picks[i].label, changed, frame_a, opt.max_frames, info->animation.c_str(),
                        static_cast<double>(info->time), static_cast<double>(info->length));
        }
        files::FileSystem out(opt.out);
        const char* names[2] = {"welle6-unitshot-a.png", "welle6-unitshot-b.png"};
        const std::vector<uint8_t>* images[2] = {&rgb_a, &rgb_b};
        for (int k = 0; k < 2; ++k) {
            const std::vector<uint8_t> png = restta::assets::encode_png_rgb(kWidth, kHeight, *images[k]);
            if (out.write_all(names[k], png)) {
                rlog::info("%s/%s geschrieben (%zu Byte)", opt.out.c_str(), names[k], png.size());
            } else {
                rlog::error("%s/%s nicht geschrieben", opt.out.c_str(), names[k]);
                code = 6;
            }
        }
        // Beispielausgabe des Debug-Befehls.
        if (const restta::debug::Handler* h = debug_registry.find("unitdraw")) {
            restta::debug::Output out_lines;
            (*h)(restta::debug::Args{}, out_lines);
            for (const std::string& l : out_lines.lines()) rlog::info("dbg| %s", l.c_str());
        }
        rlog::info("Prüfungen: %d ok, %d Fehler", check.ok, check.failed);
        if (code == 0 && check.failed) code = 5;
    }

    drawer.clear();
    library.release_all();
    registry.unload_all();
    gl_textures.shutdown();
    renderer.shutdown();
    window.close();
    return finish(code);
}

// restta_unitshot: zeichnet Laufzeiteinheiten über game::units::UnitDrawer und render::RendererSceneSink, prüft per
// Pixel und schreibt Bilder als PNG (Pakete w6-einheit, w7-strukturen). Zwei Szenen:
//
// --scene strukturen (Vorgabe, w7-strukturen): auf der Karte C1M1A mit Terrain und Kartenobjekten (world::World,
//   render::TerrainRenderer wie die Szene des Einsatzes) die drei Klappziele (rot, grün, blau, Typen 0x2c, 0x2b, 0x2a)
//   auf den Zielsockeln "Target Red/Green/Blue" der Karte, daneben ein Munitionslager, ein Twin80 (Kanzel und zwei
//   Rohre) und ein Soldat (Typ 122) als Maßstab; der Käfig aus C1M1A (c1m1_bugcage.pow über Unit::model wie
//   c1m1a_create_bugcage_4e84e0 an 0x57a870). Licht der Karte: Bodenfarbe aus dobjsample.dat (Heightfield::colour_at)
//   plus Versatz des Levels (level_light), wie object_sample_rgb_4970c0; keine gerichteten Lichter.
//   Ablauf in Ticks (30 Hz, je Tick ein Bild, Animationen bis zum Ende), zuerst je Ansicht ein Hintergrund ohne
//   Einheiten:
//     1. Klappziele ab (Special wie WeaponSystem::set_raised)     -> welle7-strukturen-klappziele-ab.png
//     2. Klappziele auf (Idle)                                     -> welle7-strukturen-klappziele-auf.png
//     3. Käfig zu, dann offen (Special wie die Marke cage_open)    -> welle7-strukturen-kaefig-zu.png,
//     -kaefig-offen.png
//     4. Klappziele zerstört (Die, Fassung mitarg*damaged)         -> welle7-strukturen-zerstoert.png
//   Prüfungen: jede Einheit lädt ihr Modell; aufgeklappte Klappziele, Lager, Twin80, Soldat und Käfig heben sich vom
//   Hintergrund ab (200 Pixel deutlich verschieden um die projizierte Hüllkugel); jedes Klappziel ändert zwischen ab
//   und auf mindestens 100 Pixel und zwischen auf und zerstört 50, der Käfig zwischen zu und offen 100; Twin80 zeichnet
//   zwei Teile; die Grundfarbe kommt aus dem Licht der Karte (unitdraw "licht: karte").
//
// --scene einheiten (w6-einheit): Soldat (Typ 122 mit Vorgabewaffe), Warrior, Arbeiter-Bug mit Animation Walk; jede
//   Einheit sichtbar, Pose ändert sich zwischen zwei Bildern -> welle7-unitshot-einheiten-a.png, -b.png (die Bilder der
//   Welle 6 bleiben unberührt). Licht im Sichtraum wie restta_modelshot.
//
// Aufruf: restta_unitshot [--data ORDNER] [--scene strukturen|einheiten] [--frames N] [--background] [--out ORDNER]
//   --data       Spielordner (sonst RESTTA_DATA)
//   --frames N   nur einheiten: Bilder (Vorgabe 60, mindestens 4)
//   --background Fenster ohne Fokus
//   --out ORDNER Zielordner der PNG (Vorgabe <Benutzerordner>/.claude/screenshots/re-stta/3251)
// Log: restta_unitshot.log neben der Exe (mit den Zeilen des Debug-Befehls "unitdraw" je Bild).
#include "assets/png.h"
#include "core/debug_commands.h"
#include "core/files.h"
#include "core/frame_clock.h"
#include "core/interp.h"
#include "core/log.h"
#include "game/units/attr_table.h"
#include "game/units/type_catalog.h"
#include "game/units/unit.h"
#include "game/units/unit_anim_table.h"
#include "game/units/unit_draw.h"
#include "gfx/model_library.h"
#include "gfx/texture_registry.h"
#include "platform/platform.h"
#include "render/gl_texture_backend.h"
#include "render/lighting.h"
#include "render/renderer.h"
#include "render/scene_sink.h"
#include "render/scene_state.h"
#include "render/terrain_batch.h"
#include "render/terrain_renderer.h"
#include "world/camera.h"
#include "world/frustum.h"
#include "world/heightfield.h"
#include "world/terrain_file.h"
#include "world/terrain_mesh.h"
#include "world/units.h"
#include "world/world.h"

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <optional>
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
constexpr uint32_t kBackground = 3;  // Helligkeit darüber gehört zu einem Modell (begin_frame löscht schwarz)

struct Options {
    std::string data;
    std::string out;
    std::string scene = "strukturen";
    int max_frames = 60;
    bool background = false;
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
        else if (!std::strcmp(argv[i], "--out") && i + 1 < argc)
            o.out = argv[++i];
        else if (!std::strcmp(argv[i], "--scene") && i + 1 < argc)
            o.scene = argv[++i];
        else
            rlog::warn("Unbekanntes Argument: %s", argv[i]);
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
        if (pass)
            ++ok;
        else
            ++failed;
        rlog::write(pass ? rlog::Level::Info : rlog::Level::Error, "%s %s", pass ? "ok    " : "Fehler", buf);
    }
};

// Ansicht nach world/camera.h: Blick entlang -z im Sichtraum, Bildschirm y unten, Tiefe aus Eintrag 6.
world::CameraView make_view(vec3 eye, vec3 target, float far_m = 300.0f) {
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
    fc.far_m = far_m;
    cv.frustum = world::Frustum::from_camera(fc);
    render::ViewParams& p = cv.view;
    p.near_z = layer.near_z;
    p.far_z = far_m;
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

uint32_t luminance(const uint8_t* p) {
    return (p[0] * 299u + p[1] * 587u + p[2] * 114u) / 1000u;
}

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

// Dienste, die beide Szenen brauchen.
struct Gl {
    pf::Window window;
    render::Renderer renderer;
    render::GlTextureBackend textures;
    std::optional<gfx::TextureRegistry> registry;
};

bool write_png(const std::string& dir, const char* name, const std::vector<uint8_t>& rgb) {
    files::FileSystem out(dir);
    const std::vector<uint8_t> png = restta::assets::encode_png_rgb(kWidth, kHeight, rgb);
    if (!out.write_all(name, png)) {
        rlog::error("%s/%s nicht geschrieben", dir.c_str(), name);
        return false;
    }
    rlog::info("%s/%s geschrieben (%zu Byte)", dir.c_str(), name, png.size());
    return true;
}

void log_debug(restta::debug::Registry& reg, const char* when) {
    if (const restta::debug::Handler* h = reg.find("unitdraw")) {
        restta::debug::Output lines;
        (*h)(restta::debug::Args{}, lines);
        rlog::info("unitdraw %s:", when);
        for (const std::string& l : lines.lines()) rlog::info("dbg| %s", l.c_str());
    }
}

// Ein Bild: Tick der Logik, dann Zeichnen; liefert die RGB-Daten.
std::vector<uint8_t> frame(Gl& gl, units::UnitDrawer& drawer, units::UnitList& list, const world::CameraView& view,
                           uint64_t tick, units::UnitDrawStats* st) {
    restta::FrameTime ft;
    ft.tick = static_cast<uint32_t>(tick);
    drawer.prepare(list);
    drawer.tick(list, ft, tick);
    render::RendererSceneSink sink(gl.renderer);
    gl.renderer.begin_frame();
    sink.set_view(view.view);
    drawer.draw(list, sink, view, restta::DrawTime{tick, 1.0f, tick, 1.0 / 30.0});
    if (st) *st = drawer.last_stats();
    sink.flush(false);
    sink.flush_alpha();
    gl.renderer.end_frame();
    std::vector<uint8_t> rgb = gl.renderer.read_logical_rgb();
    gl.window.swap();
    return rgb;
}

// Szene Strukturen

int scene_structures(const Options& opt, const files::FileSystem& fs, Gl& gl, Checker& check) {
    gfx::TextureRegistry& registry = *gl.registry;
    const world::TextureLookup lookup = [&registry](std::string_view path) { return registry.get_id(path); };
    gfx::ModelLibrary library(fs, lookup, [&registry](bool on) { return registry.set_low_res_all(on); });
    restta::Diagnostics diag;
    if (const restta::Status st = library.load_shared(&diag); !st)
        rlog::warn("Gemeinsame Modelldaten: %s", st.error().c_str());
    auto attrs = units::load_db_attr(fs, &diag);
    check.check(static_cast<bool>(attrs), "units/st_db_attr.txt gelesen");

    // Karte C1M1A mit Terrain und Kartenobjekten (Zielsockel), wie die Szene des Einsatzes.
    world::World map;
    const restta::Status loaded = map.load(fs, "c1m1a", lookup, &diag);
    check.check(static_cast<bool>(loaded), "Karte c1m1a geladen");
    if (!loaded) return 5;
    render::TerrainRenderer terrain(gl.renderer);
    terrain.set_texture_resolver([&registry](render::TextureId id) -> render::GlTextureRef {
        if (!registry.ensure_loaded(id)) return {};
        return {render::GlTextureBackend::gl_name(registry.backend_handle(id)), registry.has_mipmaps(id)};
    });
    auto batch = world::build_terrain_batch(map.map(), map.heightfield(), lookup, &diag);
    check.check(batch && terrain.upload(*batch), "Terrain c1m1a hochgeladen");
    if (!batch) return 5;
    const world::Heightfield& ground = map.heightfield();
    auto ground_z = [&map](float x, float y) { return map.ground_height(x, y).value_or(0.0f); };

    // Lagen: das rote Ziel auf dem ersten Zielsockel "Target Red" der Karte (mission_object_callbacks_register_4f0df0;
    // C1M1A hat je 6 rote und blaue Sockel, 20 bis 40 m voneinander), grün und blau je 4 m daneben ohne Sockel; Käfig
    // an 0x57a870 (c1m1a_create_bugcage_4e84e0).
    std::optional<vec3> socket;
    const world::MapFile& mf = map.map();
    for (const world::Instance& in : mf.instances) {
        std::string cls = in.model < mf.models.size() ? mf.models[in.model].class_name : std::string();
        if (cls.empty()) cls = in.class_name;
        if (cls == "Target Red") {
            socket = restta::transform_point(in.to_world, vec3{});
            break;
        }
    }
    check.check(socket.has_value(), "Zielsockel Target Red in c1m1a gefunden");
    if (!socket) return 5;
    std::optional<vec3> target_at[3] = {*socket, *socket + vec3{-4.0f, 0.0f, 0.0f}, *socket + vec3{4.0f, 0.0f, 0.0f}};
    const vec3 targets_centre = (*target_at[0] + *target_at[1] + *target_at[2]) * (1.0f / 3.0f);
    const vec3 cage_at{199.5f, 240.1f, 12.2f};  // 0x57a870..0x57a878

    const float facing = -restta::kPi * 0.5f;  // Modelle blicken in ihrem Raum nach -y; so zur Kamera bei -y
    units::UnitList list;
    struct Pick {
        const char* label{};
        units::UnitKind kind;
        units::TypeId type{};
        const char* model{};  // Unit::model, leer: aus der Tabelle
        vec3 at;
    };
    const Pick picks[] = {
        {"Käfig", units::UnitKind::Object, units::kNoType, "Export/Pows/c1m1_bugcage.pow", cage_at},
        {"Klappziel rot", units::UnitKind::Structure, 44, "", *target_at[0]},
        {"Klappziel grün", units::UnitKind::Structure, 43, "", *target_at[1]},
        {"Klappziel blau", units::UnitKind::Structure, 42, "", *target_at[2]},
        {"Munitionslager", units::UnitKind::Structure, 29, "", targets_centre + vec3{-10.0f, 7.0f, 0.0f}},
        {"Twin80", units::UnitKind::Vehicle, 199, "", targets_centre + vec3{10.0f, 7.0f, 0.0f}},
        {"Soldat", units::UnitKind::Soldier, 122, "", targets_centre + vec3{-2.0f, -3.5f, 0.0f}},
    };
    constexpr size_t kPicks = sizeof picks / sizeof picks[0];
    constexpr size_t kCage = 0;
    constexpr size_t kTargets[3] = {1, 2, 3};
    units::UnitId ids[kPicks] = {};
    for (size_t i = 0; i < kPicks; ++i) {
        units::Unit u;
        u.label = picks[i].label;
        u.kind = picks[i].kind;
        u.type = picks[i].type;
        u.model = picks[i].model;
        const vec3 at = picks[i].at;
        // Wie mission/units.cpp (grounded): Einheiten auf den Boden; der Käfig an seiner Lage aus der Exe.
        u.place(i == kCage ? at : vec3{at.x, at.y, ground_z(at.x, at.y)}, facing);
        u.flags |= units::UnitNoSelect;
        ids[i] = list.add(std::move(u));
    }

    units::UnitDrawer drawer(library, units::type_table());
    if (attrs) drawer.set_attributes(&*attrs);
    drawer.set_texture_alpha([&registry](render::TextureId id) { return registry.is_alpha(id); });
    // Licht der Karte wie die Integration es verbinden soll: Bodenfarbe, wenn der Punkt über dem Boden liegt, Versatz
    // des Levels; keine Lichter (set_lighting mit Vorgabe).
    units::MapLight light;
    light.ground = [&ground](vec3 p, float radius) -> std::optional<uint32_t> {
        const std::optional<float> h = ground.height_at(p.x, p.y);
        if (!h || !(*h + radius > p.z)) return std::nullopt;
        return ground.colour_at(p.x, p.y);
    };
    light.offset = units::level_light("C1M1A")->offset;
    drawer.set_map_light(light);
    restta::debug::Registry debug_registry;
    drawer.register_debug(debug_registry);
    drawer.prepare(list, &diag);
    for (const restta::Diagnostic& d : diag) rlog::warn("[%s] %s", d.code.c_str(), d.text.c_str());
    for (size_t i = 0; i < kPicks; ++i) {
        const auto info = drawer.info(ids[i]);
        const units::Unit& u = *list.find(ids[i]);
        check.check(info && info->loaded,
                    "%s: Modell %s geladen bei (%.1f, %.1f, %.1f) (Maßstab %.2f, Regel %s, Farbe %.0f,%.0f,%.0f)",
                    picks[i].label, info ? info->model.c_str() : "-", static_cast<double>(u.position.x),
                    static_cast<double>(u.position.y), static_cast<double>(u.position.z),
                    static_cast<double>(drawer.model_scale(u)),
                    info ? std::string(units::structure_anims_name(info->rule)).c_str() : "-",
                    info ? static_cast<double>(info->colour.x) : 0.0, info ? static_cast<double>(info->colour.y) : 0.0,
                    info ? static_cast<double>(info->colour.z) : 0.0);
    }

    // Ansicht A auf Klappziele, Lager, Geschütz und Soldat; Ansicht B auf den Käfig. Schräg von -y oben.
    const vec3 ca{targets_centre.x, targets_centre.y + 2.0f, ground_z(targets_centre.x, targets_centre.y) + 1.5f};
    const world::CameraView view_a = make_view(ca + vec3{0.0f, -24.0f, 11.0f}, ca);
    const vec3 cb{cage_at.x, cage_at.y, cage_at.z + 1.0f};
    const world::CameraView view_b = make_view(cb + vec3{0.0f, -16.0f, 10.0f}, cb);

    uint64_t tick = 1;
    std::vector<uint32_t> tiles;
    // Ein Bild: Tick, Terrain, Kartenobjekte, Einheiten (Ablauf der Szene: set_view, Terrain, Welt, Einheiten, flush).
    auto one = [&](const world::CameraView& view, units::UnitDrawStats* st) {
        restta::FrameTime ft;
        ft.tick = static_cast<uint32_t>(tick);
        drawer.prepare(list);
        drawer.tick(list, ft, tick);
        render::RendererSceneSink sink(gl.renderer, &terrain);
        gl.renderer.begin_frame();
        sink.set_view(view.view);
        world::visible_tiles(*batch, view.frustum, tiles);
        sink.draw_terrain(tiles);
        map.draw(sink, view);
        drawer.draw(list, sink, view, restta::DrawTime{tick, 1.0f, tick, 1.0 / 30.0});
        if (st) *st = drawer.last_stats();
        sink.flush(false);
        sink.flush_alpha();
        gl.renderer.end_frame();
        std::vector<uint8_t> rgb = gl.renderer.read_logical_rgb();
        gl.window.swap();
        ++tick;
        return rgb;
    };
    // Bis alle haltenden Animationen am Ende stehen (höchstens 10 s).
    auto run = [&](const world::CameraView& view, units::UnitDrawStats* st) {
        std::vector<uint8_t> rgb;
        for (int n = 0; n < 300 && gl.window.pump(); ++n) {
            pf::Event e;
            while (gl.window.poll_event(e)) {
            }
            rgb = one(view, st);
            bool done = n >= 2;
            for (size_t i = 0; i < kPicks && done; ++i) {
                const auto info = drawer.info(ids[i]);
                if (info && info->loaded && info->speed > 0.0f && info->mode == restta::game::anim::EndMode::Hold &&
                    info->time < info->length)
                    done = false;
            }
            if (done) break;
        }
        return rgb;
    };
    auto set_anim = [&](size_t i, units::UnitAnim a) { list.find(ids[i])->set_anim(a, tick); };
    auto hide_all = [&](bool on) {
        for (size_t i = 0; i < kPicks; ++i) {
            units::Unit& u = *list.find(ids[i]);
            if (on)
                u.flags |= units::UnitHidden;
            else
                u.flags &= ~static_cast<uint32_t>(units::UnitHidden);
        }
    };

    // 0. Hintergrund ohne Einheiten.
    hide_all(true);
    const std::vector<uint8_t> bg_a = run(view_a, nullptr);
    const std::vector<uint8_t> bg_b = run(view_b, nullptr);
    hide_all(false);
    units::UnitDrawStats st_down, st_up, st_closed, st_open, st_dead;
    // 1. Klappziele ab (Special wie WeaponSystem::set_raised).
    for (const size_t t : kTargets) set_anim(t, units::UnitAnim::Special);
    const std::vector<uint8_t> img_down = run(view_a, &st_down);
    log_debug(debug_registry, "Klappziele ab");
    // 2. Klappziele auf (Idle).
    for (const size_t t : kTargets) set_anim(t, units::UnitAnim::Idle);
    const std::vector<uint8_t> img_up = run(view_a, &st_up);
    log_debug(debug_registry, "Klappziele auf");
    // 3. Käfig zu, dann offen (Marke cage_open: Special).
    const std::vector<uint8_t> img_closed = run(view_b, &st_closed);
    set_anim(kCage, units::UnitAnim::Special);
    const std::vector<uint8_t> img_open = run(view_b, &st_open);
    log_debug(debug_registry, "Käfig offen");
    // 4. Klappziele zerstört (Die, Fassung mitarg*damaged).
    for (const size_t t : kTargets) {
        units::Unit& u = *list.find(ids[t]);
        u.flags |= units::UnitDead;
        u.health = 0.0f;
        set_anim(t, units::UnitAnim::Die);
    }
    const std::vector<uint8_t> img_dead = run(view_a, &st_dead);
    log_debug(debug_registry, "zerstört");

    const size_t want = static_cast<size_t>(kWidth) * kHeight * 3;
    for (const std::vector<uint8_t>* img : {&bg_a, &bg_b, &img_down, &img_up, &img_closed, &img_open, &img_dead}) {
        if (img->size() != want) {
            rlog::error("Bilder unvollständig");
            return 5;
        }
    }
    check.check(st_up.drawn >= 6 && st_up.no_model == 0 && st_up.parts == 2,
                "Ansicht A: %u gezeichnet, %u verworfen, %u ohne Modell, %u Polygone, %u Teile (Twin80)", st_up.drawn,
                st_up.culled, st_up.no_model, st_up.polygons, st_up.parts);
    check.check(st_open.drawn >= 1 && st_open.no_model == 0, "Ansicht B: %u gezeichnet, %u Polygone", st_open.drawn,
                st_open.polygons);
    auto rect_of = [&](size_t i, const world::CameraView& view, float factor) {
        const units::Unit& u = *list.find(ids[i]);
        const auto info = drawer.info(ids[i]);
        const gfx::LoadedModel* lm = library.get(library.find(info->model));
        const mat4 to_world = units::unit_model_to_world(u.position, u.yaw);
        return lm ? sphere_rect(view, restta::transform_point(to_world, lm->model.extent), lm->model.radius * factor)
                  : Rect{};
    };
    for (const size_t t : kTargets) {
        // Klappziele steigen beim Aufklappen aus dem Sockel: Rechteck mit doppeltem Radius.
        const Rect r = rect_of(t, view_a, 2.0f);
        const int seen = changed_pixels(bg_a, img_up, r), flips = changed_pixels(img_down, img_up, r),
                  dead = changed_pixels(img_up, img_dead, r);
        check.check(seen >= 200 && flips >= 100 && dead >= 50,
                    "%s: aufgeklappt sichtbar %d Pixel, ab/auf %d Pixel verschieden, auf/zerstört %d", picks[t].label,
                    seen, flips, dead);
    }
    for (const size_t i : {size_t(4), size_t(5), size_t(6)}) {
        const Rect r = rect_of(i, view_a, 1.0f);
        const int seen = changed_pixels(bg_a, img_up, r);
        check.check(seen >= 200, "%s sichtbar: %d Pixel gegen den Hintergrund", picks[i].label, seen);
    }
    {
        const Rect r = rect_of(kCage, view_b, 1.0f);
        const int seen = changed_pixels(bg_b, img_closed, r), opens = changed_pixels(img_closed, img_open, r);
        check.check(seen >= 200 && opens >= 100, "Käfig: zu sichtbar %d Pixel, zu/offen %d Pixel verschieden", seen,
                    opens);
    }
    const auto cage = drawer.info(ids[kCage]);
    check.check(drawer.has_map_light() && cage && cage->lit, "Licht der Karte an den Einheiten");

    int code = 0;
    struct Out {
        const char* name;
        const std::vector<uint8_t>* rgb;
    };
    const Out outs[] = {{"welle7-strukturen-klappziele-ab.png", &img_down},
                        {"welle7-strukturen-klappziele-auf.png", &img_up},
                        {"welle7-strukturen-zerstoert.png", &img_dead},
                        {"welle7-strukturen-kaefig-zu.png", &img_closed},
                        {"welle7-strukturen-kaefig-offen.png", &img_open}};
    for (const Out& o : outs)
        if (!write_png(opt.out, o.name, *o.rgb)) code = 6;
    drawer.clear();
    library.release_all();
    terrain.release();
    return code;
}

// Szene Einheiten (Welle 6)

int scene_units(const Options& opt, const files::FileSystem& fs, Gl& gl, Checker& check) {
    gfx::TextureRegistry& registry = *gl.registry;
    gfx::ModelLibrary library(
        fs, [&registry](std::string_view path) { return registry.get_id(path); },
        [&registry](bool on) { return registry.set_low_res_all(on); });
    restta::Diagnostics diag;
    auto attrs = units::load_db_attr(fs, &diag);
    check.check(static_cast<bool>(attrs), "units/st_db_attr.txt gelesen");

    // Die drei Einheiten: Soldat (Typ 122 mit Vorgabewaffe aus dem Typkatalog), Warrior (26), Arbeiter (27).
    const auto types = units::type_table();
    units::UnitList list;
    struct Pick {
        const char* label{};
        units::UnitKind kind;
        units::TypeId type{};
        vec3 at;
        float yaw{};
        float speed{};  // m/s, Tempo der Gehanimation 1
    };
    constexpr int kUnits = 3;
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
                    std::string(types[static_cast<size_t>(list.find(ids[0])->weapons[0].type)].name).c_str());
    }

    const world::CameraView view = make_view({0.0f, -24.0f, 9.0f}, {0.0f, 2.0f, 1.2f});
    const int frame_a = opt.max_frames / 2;
    std::vector<uint8_t> rgb_a, rgb_b;
    units::UnitDrawStats stats_a, stats_b;
    int n = 0;
    while (n < opt.max_frames && gl.window.pump()) {
        pf::Event e;
        while (gl.window.poll_event(e)) {
        }
        ++n;
        units::UnitDrawStats st;
        std::vector<uint8_t> rgb = frame(gl, drawer, list, view, static_cast<uint64_t>(n), &st);
        if (n == frame_a) {
            rgb_a = std::move(rgb);
            stats_a = st;
        } else if (n == opt.max_frames) {
            rgb_b = std::move(rgb);
            stats_b = st;
        }
    }

    const size_t want = static_cast<size_t>(kWidth) * kHeight * 3;
    if (rgb_a.size() != want || rgb_b.size() != want) {
        rlog::error("Nur %d von %d Bildern gezeichnet", n, opt.max_frames);
        return 5;
    }
    for (const units::UnitDrawStats* s : {&stats_a, &stats_b}) {
        check.check(s->drawn == kUnits && s->culled == 0 && s->polygons > 0 && s->weapons == 1 && s->markers == 1,
                    "Bild %s: %u gezeichnet, %u verworfen, %u Polygone, %u abgelehnt, %u Waffen, %u Markierungen",
                    s == &stats_a ? "A" : "B", s->drawn, s->culled, s->polygons, s->rejected, s->weapons, s->markers);
    }
    for (int i = 0; i < kUnits; ++i) {
        const units::Unit& u = *list.find(ids[i]);
        const auto info = drawer.info(ids[i]);
        if (!info) continue;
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
        check.check(changed >= 200,
                    "%s Pose ändert sich: %d Pixel verschieden zwischen Bild %d und %d (%s, Zeit "
                    "%.0f von %.0f)",
                    picks[i].label, changed, frame_a, opt.max_frames, info->animation.c_str(),
                    static_cast<double>(info->time), static_cast<double>(info->length));
    }
    int code = 0;
    if (!write_png(opt.out, "welle7-unitshot-einheiten-a.png", rgb_a)) code = 6;
    if (!write_png(opt.out, "welle7-unitshot-einheiten-b.png", rgb_b)) code = 6;
    log_debug(debug_registry, "Bild B");
    drawer.clear();
    library.release_all();
    return code;
}

}  // namespace

int restta_main(int argc, char** argv) {
    rlog::open(pf::exe_dir() + "restta_unitshot.log");
    const Options opt = parse_args(argc, argv);
    rlog::info("restta_unitshot: --data %s --scene %s --frames %d --out %s", opt.data.c_str(), opt.scene.c_str(),
               opt.max_frames, opt.out.c_str());
    if (opt.data.empty()) {
        rlog::error("Kein Spielordner: --data ORDNER oder RESTTA_DATA");
        return finish(2);
    }
    if (opt.scene != "strukturen" && opt.scene != "einheiten") {
        rlog::error("Unbekannte Szene %s (strukturen oder einheiten)", opt.scene.c_str());
        return finish(2);
    }
    const files::FileSystem fs(opt.data);

    Gl gl;
    pf::WindowConfig wc;
    wc.width = kWidth;
    wc.height = kHeight;
    wc.title = "restta_unitshot";
    wc.activate = !opt.background;
    if (!gl.window.open(wc)) {
        rlog::error("Fenster oder OpenGL-Kontext nicht geöffnet");
        return finish(3);
    }
    if (const restta::Status st = gl.renderer.init(gl.window); !st) {
        rlog::error("Renderer: %s", st.error().c_str());
        gl.window.close();
        return finish(3);
    }
    gl.registry.emplace(fs, &gl.textures);
    gfx::TextureRegistry& registry = *gl.registry;
    gl.renderer.set_texture_resolver([&registry](render::TextureId id) -> render::GlTextureRef {
        if (!registry.ensure_loaded(id)) return {};
        return {render::GlTextureBackend::gl_name(registry.backend_handle(id)), registry.has_mipmaps(id)};
    });
    gl.renderer.set_texture_alpha_query([&registry](render::TextureId id) { return registry.is_alpha(id); });

    Checker check;
    int code = opt.scene == "einheiten" ? scene_units(opt, fs, gl, check) : scene_structures(opt, fs, gl, check);
    rlog::info("Prüfungen: %d ok, %d Fehler", check.ok, check.failed);
    if (code == 0 && check.failed) code = 5;

    registry.unload_all();
    gl.textures.shutdown();
    gl.renderer.shutdown();
    gl.window.close();
    return finish(code);
}

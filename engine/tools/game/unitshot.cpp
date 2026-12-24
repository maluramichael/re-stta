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
#include "render/lighting.h"
#include "render/renderer.h"
#include "render/scene_sink.h"
#include "render/scene_state.h"
#include "render/terrain_batch.h"
#include "render/terrain_renderer.h"
#include "tools/game/unitshot_view.h"
#include "tools/tool_args.h"
#include "tools/tool_checks.h"
#include "tools/tool_window.h"
#include "world/camera.h"
#include "world/frustum.h"
#include "world/heightfield.h"
#include "world/terrain_file.h"
#include "world/terrain_mesh.h"
#include "world/units.h"
#include "world/world.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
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
namespace tools = restta::tools;
using restta::mat4;
using restta::vec3;
using tools::Checker;

using tools::unitshot::changed_pixels;
using tools::unitshot::Image;
using tools::unitshot::kHeight;
using tools::unitshot::kWidth;
using tools::unitshot::lit_pixels;
using tools::unitshot::make_view;
using tools::unitshot::Rect;
using tools::unitshot::sphere_rect;

struct Options {
    std::string data;
    std::string out;
    std::string scene = "strukturen";
    int max_frames = 60;
    bool background = false;
};

// Ohne --out der Ordner der Bilder unter dem Benutzerordner.
void out_from_home(std::string& out) {
    if (!out.empty()) return;
    const char* home = std::getenv("USERPROFILE");
    if (!home || !*home) home = std::getenv("HOME");
    if (home && *home) out = std::string(home) + "/.claude/screenshots/re-stta/3251";
}

Options parse_args(int argc, char** argv) {
    Options o;
    for (tools::ArgReader a(argc, argv); a.next();) {
        if (!a.value("--frames", o.max_frames) && !a.flag("--background", o.background) && !a.value("--data", o.data) &&
            !a.value("--out", o.out) && !a.value("--scene", o.scene))
            a.unknown();
    }
    tools::data_from_env(o.data);
    out_from_home(o.out);
    if (o.max_frames < 4) o.max_frames = 4;
    return o;
}

// Rechteck um das Modell lm der Einheit u, Radius mal factor.
Rect model_rect(const gfx::LoadedModel& lm, const units::Unit& u, const world::CameraView& view, float factor) {
    const mat4 to_world = units::unit_model_to_world(u.position, u.yaw);
    return sphere_rect(view, restta::transform_point(to_world, lm.model.extent), lm.model.radius * factor);
}

bool write_png(const std::string& dir, const char* name, const Image& rgb) {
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

restta::DrawTime draw_time(uint64_t tick) {
    return restta::DrawTime{tick, 1.0f, tick, 1.0 / 30.0};
}

// Tick der Logik vor dem Zeichnen.
void tick_units(units::UnitDrawer& drawer, units::UnitList& list, uint64_t tick) {
    restta::FrameTime ft;
    ft.tick = static_cast<uint32_t>(tick);
    drawer.prepare(list);
    drawer.tick(list, ft, tick);
}

// Ende eines Bildes: flush, Bild lesen, tauschen; liefert die RGB-Daten.
Image finish_frame(tools::ToolGl& gl, render::RendererSceneSink& sink) {
    sink.flush(false);
    sink.flush_alpha();
    gl.renderer.end_frame();
    Image rgb = gl.renderer.read_logical_rgb();
    gl.window.swap();
    return rgb;
}

// Szene Strukturen

struct StructurePick {
    const char* label{};
    units::UnitKind kind{};
    units::TypeId type{};
    const char* model{};  // Unit::model, leer: aus der Tabelle
    vec3 at;
};

constexpr size_t kStructurePicks = 7;
constexpr size_t kCage = 0;
constexpr size_t kTargets[3] = {1, 2, 3};
constexpr vec3 kCageAt{199.5f, 240.1f, 12.2f};  // 0x57a870..0x57a878

// Lagen: das rote Ziel auf dem ersten Zielsockel "Target Red" der Karte (mission_object_callbacks_register_4f0df0;
// C1M1A hat je 6 rote und blaue Sockel, 20 bis 40 m voneinander), grün und blau je 4 m daneben ohne Sockel; Käfig
// an 0x57a870 (c1m1a_create_bugcage_4e84e0).
std::optional<vec3> find_socket(const world::MapFile& mf) {
    for (const world::Instance& in : mf.instances) {
        std::string cls = in.model < mf.models.size() ? mf.models[in.model].class_name : std::string();
        if (cls.empty()) cls = in.class_name;
        if (cls == "Target Red") return restta::transform_point(in.to_world, vec3{});
    }
    return std::nullopt;
}

// Mitte der drei Klappziele.
vec3 targets_centre_of(vec3 socket) {
    const vec3 t0 = socket, t1 = socket + vec3{-4.0f, 0.0f, 0.0f}, t2 = socket + vec3{4.0f, 0.0f, 0.0f};
    return (t0 + t1 + t2) * (1.0f / 3.0f);
}

std::array<StructurePick, kStructurePicks> structure_picks(vec3 socket) {
    const vec3 centre = targets_centre_of(socket);
    return {{
        {"Käfig", units::UnitKind::Object, units::kNoType, "Export/Pows/c1m1_bugcage.pow", kCageAt},
        {"Klappziel rot", units::UnitKind::Structure, 44, "", socket},
        {"Klappziel grün", units::UnitKind::Structure, 43, "", socket + vec3{-4.0f, 0.0f, 0.0f}},
        {"Klappziel blau", units::UnitKind::Structure, 42, "", socket + vec3{4.0f, 0.0f, 0.0f}},
        {"Munitionslager", units::UnitKind::Structure, 29, "", centre + vec3{-10.0f, 7.0f, 0.0f}},
        {"Twin80", units::UnitKind::Vehicle, 199, "", centre + vec3{10.0f, 7.0f, 0.0f}},
        {"Soldat", units::UnitKind::Soldier, 122, "", centre + vec3{-2.0f, -3.5f, 0.0f}},
    }};
}

float ground_z(const world::World& map, float x, float y) {
    return map.ground_height(x, y).value_or(0.0f);
}

using StructureIds = std::array<units::UnitId, kStructurePicks>;

StructureIds add_structures(units::UnitList& list, const std::array<StructurePick, kStructurePicks>& picks,
                            const world::World& map) {
    const float facing = -restta::kPi * 0.5f;  // Modelle blicken in ihrem Raum nach -y; so zur Kamera bei -y
    StructureIds ids = {};
    for (size_t i = 0; i < kStructurePicks; ++i) {
        units::Unit u;
        u.label = picks[i].label;
        u.kind = picks[i].kind;
        u.type = picks[i].type;
        u.model = picks[i].model;
        const vec3 at = picks[i].at;
        // Wie mission/units.cpp (grounded): Einheiten auf den Boden; der Käfig an seiner Lage aus der Exe.
        u.place(i == kCage ? at : vec3{at.x, at.y, ground_z(map, at.x, at.y)}, facing);
        u.flags |= units::UnitNoSelect;
        ids[i] = list.add(std::move(u));
    }
    return ids;
}

// Licht der Karte wie die Integration es verbinden soll: Bodenfarbe, wenn der Punkt über dem Boden liegt, Versatz
// des Levels; keine Lichter (set_lighting mit Vorgabe).
units::MapLight map_light(const world::Heightfield& ground) {
    units::MapLight light;
    light.ground = [&ground](vec3 p, float radius) -> std::optional<uint32_t> {
        const std::optional<float> h = ground.height_at(p.x, p.y);
        if (!h || !(*h + radius > p.z)) return std::nullopt;
        return ground.colour_at(p.x, p.y);
    };
    light.offset = units::level_light("C1M1A")->offset;
    return light;
}

// Bilder der Szene, je Ansicht und Schritt.
struct StructureShots {
    Image bg_a, bg_b, down, up, closed, open, dead;
    units::UnitDrawStats st_down, st_up, st_closed, st_open, st_dead;
};

// Karte mit Terrain; terrain hat batch hochgeladen.
struct StructureGround {
    const world::World& map;
    render::TerrainRenderer& terrain;
    const render::TerrainBatch& batch;
};

// Bilder der Szene Strukturen; je Bild ein Tick.
struct StructureScene {
    tools::ToolGl& gl;
    const StructureGround& ground;
    const gfx::ModelLibrary& library;
    units::UnitList& list;
    units::UnitDrawer& drawer;
    const std::array<StructurePick, kStructurePicks>& picks;
    const StructureIds& ids;
    uint64_t tick = 1;
    std::vector<uint32_t> tiles;

    // Ein Bild: Tick, Terrain, Kartenobjekte, Einheiten (Ablauf der Szene: set_view, Terrain, Welt, Einheiten, flush).
    Image one(const world::CameraView& view, units::UnitDrawStats* st) {
        tick_units(drawer, list, tick);
        render::RendererSceneSink sink(gl.renderer, &ground.terrain);
        gl.renderer.begin_frame();
        sink.set_view(view.view);
        world::visible_tiles(ground.batch, view.frustum, tiles);
        sink.draw_terrain(tiles);
        ground.map.draw(sink, view);
        drawer.draw(list, sink, view, draw_time(tick));
        if (st) *st = drawer.last_stats();
        Image rgb = finish_frame(gl, sink);
        ++tick;
        return rgb;
    }
    // Eine haltende Animation ist noch nicht am Ende.
    bool holding() const {
        return std::any_of(ids.begin(), ids.end(), [this](units::UnitId id) {
            const auto info = drawer.info(id);
            return info && info->loaded && info->speed > 0.0f && info->mode == restta::game::anim::EndMode::Hold &&
                   info->time < info->length;
        });
    }
    // Bis alle haltenden Animationen am Ende stehen (höchstens 10 s).
    Image run(const world::CameraView& view, units::UnitDrawStats* st) {
        Image rgb;
        for (int n = 0; n < 300 && gl.window.pump(); ++n) {
            pf::Event e;
            while (gl.window.poll_event(e)) {
            }
            rgb = one(view, st);
            if (n >= 2 && !holding()) break;
        }
        return rgb;
    }
    void set_anim(size_t i, units::UnitAnim a) { list.find(ids[i])->set_anim(a, tick); }
    // Rechteck um die Hüllkugel der Einheit i mit Radius mal factor; leer ohne geladenes Modell.
    Rect rect_of(size_t i, const world::CameraView& view, float factor) const {
        const units::Unit& u = *list.find(ids[i]);
        const auto info = drawer.info(ids[i]);
        if (!info) return Rect{};  // kommt nicht vor: alle Einheiten stehen im Zeichner
        const gfx::LoadedModel* lm = library.get(library.find(info->model));
        return lm ? model_rect(*lm, u, view, factor) : Rect{};
    }
    void hide_all(bool on) {
        for (const units::UnitId id : ids) {
            units::Unit& u = *list.find(id);
            if (on)
                u.flags |= units::UnitHidden;
            else
                u.flags &= ~static_cast<uint32_t>(units::UnitHidden);
        }
    }
};

void check_structures_loaded(Checker& check, const StructureScene& sc) {
    const units::UnitDrawer& drawer = sc.drawer;
    for (size_t i = 0; i < kStructurePicks; ++i) {
        const auto info = drawer.info(sc.ids[i]);
        const units::Unit& u = *sc.list.find(sc.ids[i]);
        check.check(info && info->loaded,
                    "%s: Modell %s geladen bei (%.1f, %.1f, %.1f) (Maßstab %.2f, Regel %s, Farbe %.0f,%.0f,%.0f)",
                    sc.picks[i].label, info ? info->model.c_str() : "-", static_cast<double>(u.position.x),
                    static_cast<double>(u.position.y), static_cast<double>(u.position.z),
                    static_cast<double>(drawer.model_scale(u)),
                    info ? std::string(units::structure_anims_name(info->rule)).c_str() : "-",
                    info ? static_cast<double>(info->colour.x) : 0.0, info ? static_cast<double>(info->colour.y) : 0.0,
                    info ? static_cast<double>(info->colour.z) : 0.0);
    }
}

// Ablauf der Szene; view_a auf Klappziele, Lager, Geschütz und Soldat, view_b auf den Käfig.
StructureShots shoot_structures(StructureScene& sc, restta::debug::Registry& debug_registry,
                                const std::array<world::CameraView, 2>& views) {
    const world::CameraView& view_a = views[0];
    const world::CameraView& view_b = views[1];
    StructureShots s;
    // 0. Hintergrund ohne Einheiten.
    sc.hide_all(true);
    s.bg_a = sc.run(view_a, nullptr);
    s.bg_b = sc.run(view_b, nullptr);
    sc.hide_all(false);
    // 1. Klappziele ab (Special wie WeaponSystem::set_raised).
    for (const size_t t : kTargets) sc.set_anim(t, units::UnitAnim::Special);
    s.down = sc.run(view_a, &s.st_down);
    log_debug(debug_registry, "Klappziele ab");
    // 2. Klappziele auf (Idle).
    for (const size_t t : kTargets) sc.set_anim(t, units::UnitAnim::Idle);
    s.up = sc.run(view_a, &s.st_up);
    log_debug(debug_registry, "Klappziele auf");
    // 3. Käfig zu, dann offen (Marke cage_open: Special).
    s.closed = sc.run(view_b, &s.st_closed);
    sc.set_anim(kCage, units::UnitAnim::Special);
    s.open = sc.run(view_b, &s.st_open);
    log_debug(debug_registry, "Käfig offen");
    // 4. Klappziele zerstört (Die, Fassung mitarg*damaged).
    for (const size_t t : kTargets) {
        units::Unit& u = *sc.list.find(sc.ids[t]);
        u.flags |= units::UnitDead;
        u.health = 0.0f;
        sc.set_anim(t, units::UnitAnim::Die);
    }
    s.dead = sc.run(view_a, &s.st_dead);
    log_debug(debug_registry, "zerstört");
    return s;
}

bool shots_complete(const StructureShots& s) {
    const size_t want = static_cast<size_t>(kWidth) * kHeight * 3;
    for (const Image* img : {&s.bg_a, &s.bg_b, &s.down, &s.up, &s.closed, &s.open, &s.dead}) {
        if (img->size() != want) return false;
    }
    return true;
}

// Prüfungen der Bilder; views wie bei shoot_structures.
void check_structure_shots(Checker& check, const StructureScene& sc, const StructureShots& s,
                           const std::array<world::CameraView, 2>& views) {
    check.check(s.st_up.drawn >= 6 && s.st_up.no_model == 0 && s.st_up.parts == 2,
                "Ansicht A: %u gezeichnet, %u verworfen, %u ohne Modell, %u Polygone, %u Teile (Twin80)", s.st_up.drawn,
                s.st_up.culled, s.st_up.no_model, s.st_up.polygons, s.st_up.parts);
    check.check(s.st_open.drawn >= 1 && s.st_open.no_model == 0, "Ansicht B: %u gezeichnet, %u Polygone",
                s.st_open.drawn, s.st_open.polygons);
    for (const size_t t : kTargets) {
        // Klappziele steigen beim Aufklappen aus dem Sockel: Rechteck mit doppeltem Radius.
        const Rect r = sc.rect_of(t, views[0], 2.0f);
        const int seen = changed_pixels(s.bg_a, s.up, r), flips = changed_pixels(s.down, s.up, r),
                  dead = changed_pixels(s.up, s.dead, r);
        check.check(seen >= 200 && flips >= 100 && dead >= 50,
                    "%s: aufgeklappt sichtbar %d Pixel, ab/auf %d Pixel verschieden, auf/zerstört %d",
                    sc.picks[t].label, seen, flips, dead);
    }
    for (const size_t i : {size_t(4), size_t(5), size_t(6)}) {
        const Rect r = sc.rect_of(i, views[0], 1.0f);
        const int seen = changed_pixels(s.bg_a, s.up, r);
        check.check(seen >= 200, "%s sichtbar: %d Pixel gegen den Hintergrund", sc.picks[i].label, seen);
    }
    const Rect r = sc.rect_of(kCage, views[1], 1.0f);
    const int seen = changed_pixels(s.bg_b, s.closed, r), opens = changed_pixels(s.closed, s.open, r);
    check.check(seen >= 200 && opens >= 100, "Käfig: zu sichtbar %d Pixel, zu/offen %d Pixel verschieden", seen, opens);
    const auto cage = sc.drawer.info(sc.ids[kCage]);
    check.check(sc.drawer.has_map_light() && cage && cage->lit, "Licht der Karte an den Einheiten");
}

int write_structure_shots(const std::string& dir, const StructureShots& s) {
    struct Out {
        const char* name;
        const Image* rgb;
    };
    const Out outs[] = {{"welle7-strukturen-klappziele-ab.png", &s.down},
                        {"welle7-strukturen-klappziele-auf.png", &s.up},
                        {"welle7-strukturen-zerstoert.png", &s.dead},
                        {"welle7-strukturen-kaefig-zu.png", &s.closed},
                        {"welle7-strukturen-kaefig-offen.png", &s.open}};
    int code = 0;
    for (const Out& o : outs)
        if (!write_png(dir, o.name, *o.rgb)) code = 6;
    return code;
}

// Ansicht A auf Klappziele, Lager, Geschütz und Soldat; Ansicht B auf den Käfig. Schräg von -y oben.
std::array<world::CameraView, 2> structure_views(const world::World& map, vec3 socket) {
    const vec3 centre = targets_centre_of(socket);
    const vec3 ca{centre.x, centre.y + 2.0f, ground_z(map, centre.x, centre.y) + 1.5f};
    const vec3 cb{kCageAt.x, kCageAt.y, kCageAt.z + 1.0f};
    return {make_view(ca + vec3{0.0f, -24.0f, 11.0f}, ca), make_view(cb + vec3{0.0f, -16.0f, 10.0f}, cb)};
}

// Was beide Szenen von restta_main bekommen.
struct SceneEnv {
    const files::FileSystem& fs;
    tools::ToolGl& gl;
    Checker& check;
    const std::string& out;  // Zielordner der PNG
};

// Modelle, Eigenschaften und Diagnosen einer Szene; die Diagnosen sammeln sich bis drawer.prepare.
struct SceneData {
    gfx::ModelLibrary& library;
    const units::AttrTable* attrs = nullptr;
    restta::Diagnostics& diag;
};

// Klappziele, Käfig und Maßstäbe auf der Karte: Bilder und Prüfungen; terrain mit hochgeladenem batch.
int shoot_on_map(SceneEnv& env, SceneData& data, const StructureGround& ground) {
    const world::World& map = ground.map;
    gfx::TextureRegistry& registry = *env.gl.registry;
    const std::optional<vec3> socket = find_socket(map.map());
    env.check.check(socket.has_value(), "Zielsockel Target Red in c1m1a gefunden");
    if (!socket) return 5;

    units::UnitList list;
    const std::array<StructurePick, kStructurePicks> picks = structure_picks(*socket);
    const StructureIds ids = add_structures(list, picks, map);
    units::UnitDrawer drawer(data.library, units::type_table());
    if (data.attrs) drawer.set_attributes(data.attrs);
    drawer.set_texture_alpha([&registry](render::TextureId id) { return registry.is_alpha(id); });
    drawer.set_map_light(map_light(map.heightfield()));
    restta::debug::Registry debug_registry;
    drawer.register_debug(debug_registry);
    drawer.prepare(list, &data.diag);
    for (const restta::Diagnostic& d : data.diag) rlog::warn("[%s] %s", d.code.c_str(), d.text.c_str());
    StructureScene sc{env.gl, ground, data.library, list, drawer, picks, ids};
    check_structures_loaded(env.check, sc);

    const std::array<world::CameraView, 2> views = structure_views(map, *socket);
    const StructureShots shots = shoot_structures(sc, debug_registry, views);
    if (!shots_complete(shots)) {
        rlog::error("Bilder unvollständig");
        return 5;
    }
    check_structure_shots(env.check, sc, shots, views);
    const int code = write_structure_shots(env.out, shots);
    drawer.clear();
    data.library.release_all();
    ground.terrain.release();
    return code;
}

int scene_structures(SceneEnv& env) {
    gfx::TextureRegistry& registry = *env.gl.registry;
    const world::TextureLookup lookup = [&registry](std::string_view path) { return registry.get_id(path); };
    gfx::ModelLibrary library(env.fs, lookup, [&registry](bool on) { return registry.set_low_res_all(on); });
    restta::Diagnostics diag;
    if (const restta::Status st = library.load_shared(&diag); !st)
        rlog::warn("Gemeinsame Modelldaten: %s", st.error().c_str());
    auto attrs = units::load_db_attr(env.fs, &diag);
    env.check.check(static_cast<bool>(attrs), "units/st_db_attr.txt gelesen");

    // Karte C1M1A mit Terrain und Kartenobjekten (Zielsockel), wie die Szene des Einsatzes.
    world::World map;
    const restta::Status loaded = map.load(env.fs, "c1m1a", lookup, &diag);
    env.check.check(static_cast<bool>(loaded), "Karte c1m1a geladen");
    if (!loaded) return 5;
    render::TerrainRenderer terrain(env.gl.renderer);
    terrain.set_texture_resolver(tools::registry_resolver(registry));
    auto batch = world::build_terrain_batch(map.map(), map.heightfield(), lookup, &diag);
    env.check.check(batch && terrain.upload(*batch), "Terrain c1m1a hochgeladen");
    if (!batch) return 5;
    SceneData data{library, attrs ? &*attrs : nullptr, diag};
    return shoot_on_map(env, data, StructureGround{map, terrain, *batch});
}

// Szene Einheiten (Welle 6)

struct UnitPick {
    const char* label{};
    units::UnitKind kind{};
    units::TypeId type{};
    vec3 at;
    float yaw{};
    float speed{};  // m/s, Tempo der Gehanimation 1
};

constexpr int kUnits = 3;

// Die drei Einheiten: Soldat (Typ 122 mit Vorgabewaffe aus dem Typkatalog), Warrior (26), Arbeiter (27).
constexpr UnitPick kUnitPicks[kUnits] = {
    {"Leutnant", units::UnitKind::Soldier, 122, {0.0f, -2.0f, 0.0f}, 0.0f, 1.0f / 0.167f},
    {"Warrior", units::UnitKind::Bug, 26, {7.0f, 4.0f, 0.0f}, restta::kPi, 1.0f / 0.1f},
    {"Arbeiter", units::UnitKind::Bug, 27, {-6.0f, 3.0f, 0.0f}, 0.0f, 1.0f / 0.3f},
};

using UnitIds = std::array<units::UnitId, kUnits>;

UnitIds add_walkers(units::UnitList& list, std::span<const units::TypeEntry> types) {
    UnitIds ids = {};
    for (int i = 0; i < kUnits; ++i) {
        const UnitPick& pick = kUnitPicks[i];
        units::Unit u;
        u.label = pick.label;
        u.kind = pick.kind;
        u.type = pick.type;
        u.place(pick.at, pick.yaw);
        u.velocity = vec3{std::cos(pick.yaw), std::sin(pick.yaw), 0.0f} * pick.speed;
        u.set_anim(units::UnitAnim::Walk, 1);
        if (u.kind == units::UnitKind::Soldier) u.weapons[0].type = types[static_cast<size_t>(u.type)].default_weapon;
        ids[static_cast<size_t>(i)] = list.add(std::move(u));
    }
    list.select(ids[0]);  // Auswahlmarkierung am Soldaten
    return ids;
}

// Zeichner, Einheiten und Ansicht der Szene Einheiten.
struct UnitScene {
    tools::ToolGl& gl;
    const gfx::ModelLibrary& library;
    units::UnitDrawer& drawer;
    units::UnitList& list;
    const UnitIds& ids;
    const world::CameraView& view;

    // Ein Bild: Tick der Logik, dann Zeichnen; liefert die RGB-Daten.
    Image frame(uint64_t tick, units::UnitDrawStats* st) {
        tick_units(drawer, list, tick);
        render::RendererSceneSink sink(gl.renderer);
        gl.renderer.begin_frame();
        sink.set_view(view.view);
        drawer.draw(list, sink, view, draw_time(tick));
        if (st) *st = drawer.last_stats();
        return finish_frame(gl, sink);
    }
};

// Bilder A (Mitte des Laufs) und B (letztes Bild).
struct UnitShots {
    Image a, b;
    units::UnitDrawStats stats_a, stats_b;
    int frame_a = 0;  // Nummer von Bild A
    int frame_b = 0;  // Nummer von Bild B
    int frames = 0;   // gezeichnet
};

UnitShots shoot_units(UnitScene& sc, int max_frames) {
    UnitShots s;
    s.frame_a = max_frames / 2;
    s.frame_b = max_frames;
    int& n = s.frames;
    while (n < max_frames && sc.gl.window.pump()) {
        pf::Event e;
        while (sc.gl.window.poll_event(e)) {
        }
        ++n;
        units::UnitDrawStats st;
        Image rgb = sc.frame(static_cast<uint64_t>(n), &st);
        if (n == s.frame_a) {
            s.a = std::move(rgb);
            s.stats_a = st;
        } else if (n == max_frames) {
            s.b = std::move(rgb);
            s.stats_b = st;
        }
    }
    return s;
}

void check_loaded_units(Checker& check, const UnitScene& sc, std::span<const units::TypeEntry> types) {
    const UnitIds& ids = sc.ids;
    for (int i = 0; i < kUnits; ++i) {
        const auto info = sc.drawer.info(ids[static_cast<size_t>(i)]);
        const units::Unit& u = *sc.list.find(ids[static_cast<size_t>(i)]);
        check.check(info && info->loaded, "%s: Modell %s geladen (Maßstab %.2f), Waffen %zu", kUnitPicks[i].label,
                    info ? info->model.c_str() : "-", static_cast<double>(sc.drawer.model_scale(u)),
                    info ? info->weapons : size_t(0));
    }
    const auto info = sc.drawer.info(ids[0]);
    check.check(info && info->weapons == 1, "Leutnant: Waffe %s am Punkt p",
                std::string(types[static_cast<size_t>(sc.list.find(ids[0])->weapons[0].type)].name).c_str());
}

void check_unit_shots(Checker& check, const UnitScene& sc, const UnitShots& s) {
    const UnitIds& ids = sc.ids;
    for (const units::UnitDrawStats* st : {&s.stats_a, &s.stats_b}) {
        check.check(st->drawn == kUnits && st->culled == 0 && st->polygons > 0 && st->weapons == 1 && st->markers == 1,
                    "Bild %s: %u gezeichnet, %u verworfen, %u Polygone, %u abgelehnt, %u Waffen, %u Markierungen",
                    st == &s.stats_a ? "A" : "B", st->drawn, st->culled, st->polygons, st->rejected, st->weapons,
                    st->markers);
    }
    for (int i = 0; i < kUnits; ++i) {
        const char* label = kUnitPicks[i].label;
        const units::Unit& u = *sc.list.find(ids[static_cast<size_t>(i)]);
        const auto info = sc.drawer.info(ids[static_cast<size_t>(i)]);
        if (!info) continue;
        const gfx::LoadedModel* lm = sc.library.get(sc.library.find(info->model));
        if (!lm) {
            check.check(false, "%s: Modell fehlt", label);
            continue;
        }
        const Rect r = model_rect(*lm, u, sc.view, 1.0f);
        const int la = lit_pixels(s.a, r), lb = lit_pixels(s.b, r);
        check.check(la >= 300 && lb >= 300, "%s sichtbar: Rechteck %d,%d bis %d,%d, %d bzw. %d Pixel", label, r.x0,
                    r.y0, r.x1, r.y1, la, lb);
        const int changed = changed_pixels(s.a, s.b, r);
        check.check(changed >= 200,
                    "%s Pose ändert sich: %d Pixel verschieden zwischen Bild %d und %d (%s, Zeit "
                    "%.0f von %.0f)",
                    label, changed, s.frame_a, s.frame_b, info->animation.c_str(), static_cast<double>(info->time),
                    static_cast<double>(info->length));
    }
}

int scene_units(SceneEnv& env, int max_frames) {
    gfx::TextureRegistry& registry = *env.gl.registry;
    gfx::ModelLibrary library(
        env.fs, [&registry](std::string_view path) { return registry.get_id(path); },
        [&registry](bool on) { return registry.set_low_res_all(on); });
    restta::Diagnostics diag;
    auto attrs = units::load_db_attr(env.fs, &diag);
    env.check.check(static_cast<bool>(attrs), "units/st_db_attr.txt gelesen");

    const auto types = units::type_table();
    units::UnitList list;
    const UnitIds ids = add_walkers(list, types);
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
    const world::CameraView view = make_view({0.0f, -24.0f, 9.0f}, {0.0f, 2.0f, 1.2f});
    UnitScene sc{env.gl, library, drawer, list, ids, view};
    check_loaded_units(env.check, sc, types);

    const UnitShots shots = shoot_units(sc, max_frames);
    const size_t want = static_cast<size_t>(kWidth) * kHeight * 3;
    if (shots.a.size() != want || shots.b.size() != want) {
        rlog::error("Nur %d von %d Bildern gezeichnet", shots.frames, max_frames);
        return 5;
    }
    check_unit_shots(env.check, sc, shots);
    int code = 0;
    if (!write_png(env.out, "welle7-unitshot-einheiten-a.png", shots.a)) code = 6;
    if (!write_png(env.out, "welle7-unitshot-einheiten-b.png", shots.b)) code = 6;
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
        return tools::finish(2);
    }
    if (opt.scene != "strukturen" && opt.scene != "einheiten") {
        rlog::error("Unbekannte Szene %s (strukturen oder einheiten)", opt.scene.c_str());
        return tools::finish(2);
    }
    const files::FileSystem fs(opt.data);
    tools::ToolGl gl;
    if (!gl.open(fs, {"restta_unitshot", kWidth, kHeight, opt.background})) return tools::finish(3);

    Checker check;
    SceneEnv env{fs, gl, check, opt.out};
    int code = opt.scene == "einheiten" ? scene_units(env, opt.max_frames) : scene_structures(env);
    rlog::info("Prüfungen: %d ok, %d Fehler", check.ok, check.failed);
    if (code == 0 && check.failed) code = 5;
    gl.close();
    return tools::finish(code);
}

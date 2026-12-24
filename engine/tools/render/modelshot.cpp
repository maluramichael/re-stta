// restta_modelshot: zeichnet je ein Modell aus vier Gruppen (Soldat, Bug, Fahrzeug, Gegenstand) in der Ruhelage über
// gfx::ModelLibrary, render::draw_mesh und eine render::SceneSink auf den Renderer (wie RendererSceneSink, siehe
// ModelSceneSink) mit Licht, prüft die Pixel und schreibt den
// Rückpuffer des letzten Bildes als restta_modelshot.png neben die Exe (Paket w5-modellbib).
//
// Bild 640 x 480 in 4 x 2 Feldern zu 160 x 240: Spalte = Modell, obere Reihe Licht von vorn links oben (aus Sicht der
// Kamera), untere Reihe dasselbe Modell mit genau entgegengesetztem Licht (von hinten). Je Feld eine eigene Ansicht
// (Tiefe aus Eintrag 6 der Tabelle 0x560990 wie im Einsatz, Mitte in der Feldmitte, Clip-Ebenen nah und die vier
// Feldränder), Kamera schräg von vorn oben, Abstand so groß, dass kein Knoten in die Ausblendung über +0x78 kommt
// (render/mesh_draw.h).
//
// Prüfungen (Exit 0 nur, wenn alle passen):
//   - jedes Modell lädt, hat Dreiecke und jedes benutzte Material eine Textur
//   - je Feld: kein Knoten ausgeblendet oder weggelassen, Polygone angenommen
//   - je Feld: mindestens 1,5 % der Pixel nicht schwarz, Schwerpunkt im mittleren Teil des Feldes (Modell an seiner
//     Stelle)
//   - je Modell: die dem Licht zugewandte Seite ist heller. Beide Felder zeigen dieselben Flächen an denselben Pixeln
//     (gleiche Ansicht, Rückseiten verworfen, nur das Licht ist umgedreht); oben ist die sichtbare Seite dem Licht
//     zugewandt, unten abgewandt. Geprüft: mittlere Helligkeit oben mindestens 15 über unten und an mindestens 70 %
//     der Pixel oben nicht dunkler als unten. Der paarweise Vergleich hebt die Unterschiede der Texturen auf.
//     Zusätzlich im Log (ohne Prüfung): Helligkeit linke minus rechte Hälfte der Silhouette.
//
// Aufruf: restta_modelshot [--data ORDNER] [--frames N] [--background] [--out NAME]
//   --data       Spielordner (sonst RESTTA_DATA)
//   --frames N   nach N Bildern beenden (Vorgabe 30); Prüfung und PNG aus dem letzten Bild
//   --background Fenster ohne Fokus
//   --out NAME   Dateiname des PNG neben der Exe (Vorgabe restta_modelshot.png)
// Log: restta_modelshot.log neben der Exe.
#include "assets/pdo.h"
#include "assets/png.h"
#include "core/files.h"
#include "core/log.h"
#include "gfx/model_library.h"
#include "gfx/texture_registry.h"
#include "platform/platform.h"
#include "render/lighting.h"
#include "render/mesh_draw.h"
#include "render/renderer.h"
#include "render/scene_sink.h"
#include "render/scene_state.h"
#include "tools/tool_args.h"
#include "tools/tool_checks.h"
#include "tools/tool_window.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <span>
#include <string>
#include <vector>

namespace {

namespace pf = restta::platform;
namespace rlog = restta::log;
namespace files = restta::files;
namespace gfx = restta::gfx;
namespace render = restta::render;
namespace assets = restta::assets;
namespace tools = restta::tools;
using restta::mat4;
using restta::vec3;
using tools::Checker;
using tools::luminance;

constexpr int kWidth = 640;
constexpr int kHeight = 480;
constexpr int kCellW = 160;
constexpr int kCellH = 240;
constexpr int kHalfCellW = kCellW / 2, kHalfCellH = kCellH / 2;
constexpr int kQuarterCellW = kCellW / 4, kQuarterCellH = kCellH / 4;
constexpr int kModels = 4;
// Hintergrund: begin_frame löscht schwarz; ein Pixel mit Helligkeit darüber gehört zu einem Modell.
constexpr uint32_t kBackground = 3;

// Modelle aus EXPORT/Pows der Installation, Pfade in der Schreibweise der Exe (.pow, Ordner Export/Pows).
struct ModelPick {
    const char* group;
    const char* path;
};
constexpr ModelPick kPicks[kModels] = {
    {"Soldat", "Export/Pows/tmar1manims.pow"},  // Marine, Körper mit Animationen
    {"Bug", "Export/Pows/cwarm.pow"},           // Warrior Bug
    {"Fahrzeug", "Export/Pows/dropship.pow"},   // Landungsschiff
    {"Gegenstand", "Export/Pows/ammo_drop.pow"},
};

struct Options {
    std::string data;
    std::string out = "restta_modelshot.png";
    int max_frames = 30;
    bool background = false;
};

Options parse_args(int argc, char** argv) {
    Options o;
    for (tools::ArgReader a(argc, argv); a.next();) {
        if (!a.value("--frames", o.max_frames) && !a.flag("--background", o.background) && !a.value("--data", o.data) &&
            !a.value("--out", o.out))
            a.unknown();
    }
    tools::data_from_env(o.data);
    if (o.max_frames < 1) o.max_frames = 1;
    return o;
}

// Ein geladenes Modell mit Ruhelage und Kamera.
struct Shot {
    const ModelPick* pick = nullptr;
    const gfx::LoadedModel* model = nullptr;
    std::vector<mat4> pose;
    vec3 centre;
    float radius = 0;
    float distance = 0;
    float scale = 0;
};

// Mittelpunkt und Radius der Ecken von Abschnitt 0 in der Ruhelage, Abstand und Maßstab der Ansicht.
void frame_model(Shot& s) {
    const assets::PdoLevel& level = s.model->model.levels[0];
    vec3 lo{1e30f, 1e30f, 1e30f}, hi{-1e30f, -1e30f, -1e30f};
    for (size_t j = 0; j < level.nodes.size(); ++j) {
        for (const assets::PdoVertex& v : level.nodes[j].vertices) {
            const vec3 p = restta::transform_point(s.pose[j], v.pos);
            lo = {std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z)};
            hi = {std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z)};
        }
    }
    s.centre = (lo + hi) * 0.5f;
    float rad = 0.0f, fade_need = 0.0f;
    for (size_t j = 0; j < level.nodes.size(); ++j) {
        const assets::PdoNode& node = level.nodes[j];
        for (const assets::PdoVertex& v : node.vertices) {
            rad = std::max(rad, restta::distance(restta::transform_point(s.pose[j], v.pos), s.centre));
        }
        if (node.triangles.empty()) continue;
        // Ausblendung bei r - d >= -6 (0x10028420): Abstand zum Knotenursprung mindestens r + 7,5.
        const float r = std::bit_cast<float>(node.raw[0x78 / 4]);
        const vec3 origin = restta::transform_point(s.pose[j], {0, 0, 0});
        fade_need = std::max(fade_need, r + restta::distance(origin, s.centre) + 7.5f);
    }
    s.radius = std::max(rad, 0.01f);
    s.distance = std::max(2.6f * s.radius, fade_need);
    // Projizierter Radius höchstens 0,95 der halben Feldbreite.
    s.scale = 0.95f * kHalfCellW * (s.distance - s.radius) / s.radius;
}

// Ansicht eines Feldes: Tiefe wie im Einsatz, Mitte in der Feldmitte, Ebenen nah und die vier Feldränder.
render::ViewParams cell_view(int col, int row, float scale, const mat4& world_to_view) {
    render::ViewParams v;
    const render::DepthLayer& l = render::depth_layer(6);
    v.near_z = l.near_z;
    v.far_z = l.far_z;
    v.depth_min = l.depth_min;
    v.depth_max = l.depth_max;
    v.scale_x = scale;
    v.scale_y = -scale;  // Sichtraum y oben, Bildschirm y unten
    v.center_x = static_cast<float>(col * kCellW + kHalfCellW);
    v.center_y = static_cast<float>(row * kCellH + kHalfCellH);
    v.view = world_to_view;
    const float hw = kHalfCellW, hh = kHalfCellH;
    const vec3 normals[5] = {{0, 0, -1}, {scale, 0, -hw}, {-scale, 0, -hw}, {0, scale, -hh}, {0, -scale, -hh}};
    v.clip_plane_count = 5;
    for (int i = 0; i < 5; ++i) {
        v.clip_planes[static_cast<size_t>(i)].normal = restta::normalize(normals[i]);
        v.clip_planes[static_cast<size_t>(i)].point = i == 0 ? vec3{0, 0, -l.near_z} : vec3{0, 0, 0};
    }
    return v;
}

struct CellPixels {
    int count = 0;
    double cx = 0, cy = 0;       // Schwerpunkt, Pixel im Feld
    double left = 0, right = 0;  // mittlere Helligkeit links und rechts der Mitte der Silhouette
};

CellPixels measure(const std::vector<uint8_t>& rgb, int col, int row) {
    CellPixels c;
    const int x0 = col * kCellW, y0 = row * kCellH;
    int minx = kCellW, maxx = -1;
    for (int y = 0; y < kCellH; ++y) {
        for (int x = 0; x < kCellW; ++x) {
            const uint8_t* p = &rgb[(static_cast<size_t>(y0 + y) * kWidth + static_cast<size_t>(x0 + x)) * 3];
            if (luminance(p) <= kBackground) continue;
            ++c.count;
            c.cx += x;
            c.cy += y;
            minx = std::min(minx, x);
            maxx = std::max(maxx, x);
        }
    }
    if (!c.count) return c;
    c.cx /= c.count;
    c.cy /= c.count;
    const double mid = (minx + maxx) * 0.5;
    double sl = 0, sr = 0;
    int nl = 0, nr = 0;
    for (int y = 0; y < kCellH; ++y) {
        for (int x = 0; x < kCellW; ++x) {
            const uint8_t* p = &rgb[(static_cast<size_t>(y0 + y) * kWidth + static_cast<size_t>(x0 + x)) * 3];
            const uint32_t lum = luminance(p);
            if (lum <= kBackground) continue;
            if (x < mid) {
                sl += lum;
                ++nl;
            } else {
                sr += lum;
                ++nr;
            }
        }
    }
    c.left = nl ? sl / nl : 0;
    c.right = nr ? sr / nr : 0;
    return c;
}

// Paarweiser Vergleich der beiden Felder einer Spalte an denselben Pixeln (Pixel, die in einem der beiden nicht
// schwarz sind).
struct RowCompare {
    int count = 0;
    double top = 0, bottom = 0;  // mittlere Helligkeit
    double not_darker = 0;       // Anteil der Pixel, an denen oben nicht dunkler als unten ist
};

RowCompare compare_rows(const std::vector<uint8_t>& rgb, int col) {
    RowCompare r;
    int not_darker = 0;
    for (int y = 0; y < kCellH; ++y) {
        for (int x = 0; x < kCellW; ++x) {
            const size_t xi = static_cast<size_t>(col * kCellW + x);
            const uint32_t a = luminance(&rgb[(static_cast<size_t>(y) * kWidth + xi) * 3]);
            const uint32_t b = luminance(&rgb[(static_cast<size_t>(y + kCellH) * kWidth + xi) * 3]);
            if (a <= kBackground && b <= kBackground) continue;
            ++r.count;
            r.top += a;
            r.bottom += b;
            if (a >= b) ++not_darker;
        }
    }
    if (r.count) {
        r.top /= r.count;
        r.bottom /= r.count;
        r.not_darker = static_cast<double>(not_darker) / r.count;
    }
    return r;
}

// Wie render::RendererSceneSink ohne Terrain. RendererSceneSink selbst braucht TerrainRenderer::draw aus
// render/gl_terrain.cpp (Paket w5-terrain-gl), das dieser Bau nicht enthält; nach der Integration von Welle 5 kann das
// Werkzeug RendererSceneSink direkt nehmen (gleiches Verhalten, draw_terrain ruft es hier nicht).
class ModelSceneSink final : public render::SceneSink {
public:
    explicit ModelSceneSink(render::Renderer& renderer) : renderer_(renderer) {}
    void set_view(const render::ViewParams& view) override { renderer_.set_view(view); }
    const render::ViewParams& view() const override { return renderer_.view(); }
    bool submit_polygon(render::PolyKind kind, std::span<const render::PolyVertex> vertices, render::TextureId texture,
                        uint32_t clip_mask = render::kAllClipPlanes) override {
        return renderer_.submit_polygon(kind, vertices, texture, clip_mask);
    }
    void draw_terrain(std::span<const uint32_t>) override {}
    void flush(bool include_hud) override { renderer_.flush(include_hud); }
    void flush_alpha() override { renderer_.flush_alpha(); }

private:
    render::Renderer& renderer_;
};

// Die vier Modelle laden und einrahmen; ein fehlendes Modell ist eine fehlgeschlagene Prüfung.
std::vector<Shot> load_shots(gfx::ModelLibrary& library, Checker& check) {
    restta::Diagnostics diag;
    std::vector<Shot> shots;
    for (const ModelPick& pick : kPicks) {
        auto id = library.load(pick.path, 1.0f, &diag);
        if (!id) {
            check.check(false, "%s %s laden: %s", pick.group, pick.path, id.error().c_str());
            continue;
        }
        Shot s;
        s.pick = &pick;
        s.model = library.get(*id);
        s.pose = render::rest_pose(s.model->model);
        size_t verts = 0, tris = 0, untextured = 0;
        for (const assets::PdoNode& node : s.model->model.levels[0].nodes) {
            verts += node.vertices.size();
            tris += node.triangles.size();
            for (const assets::PdoTriangle& t : node.triangles) untextured += s.model->texture(t.material) ? 0 : 1;
        }
        frame_model(s);
        check.check(tris > 0 && untextured == 0,
                    "%s %s: %zu Abschnitte, %zu Knoten, %zu Ecken, %zu Dreiecke, %zu ohne "
                    "Textur; Mitte %.2f %.2f %.2f, Radius %.2f, Abstand %.2f",
                    pick.group, s.model->file.c_str(), s.model->model.levels.size(),
                    s.model->model.levels[0].nodes.size(), verts, tris, untextured, s.centre.x, s.centre.y, s.centre.z,
                    s.radius, s.distance);
        shots.push_back(std::move(s));
    }
    for (const restta::Diagnostic& d : diag) rlog::warn("Modell [%s] %s", d.code.c_str(), d.text.c_str());
    return shots;
}

using CellStats = std::array<std::array<render::MeshDrawStats, 2>, kModels>;

// Alle acht Felder eines Bildes: oben Licht von vorn links oben, unten genau entgegengesetzt (im Sichtraum, Richtung,
// in die es fällt).
void draw_cells(ModelSceneSink& sink, const std::vector<Shot>& shots, gfx::TextureRegistry& registry,
                CellStats& stats) {
    const vec3 fall = restta::normalize(vec3{0.5f, -0.35f, -0.8f});
    const render::Light light_front{fall, 1.0f, {195.0f, 195.0f, 195.0f}};
    const render::Light light_back{-fall, 1.0f, {195.0f, 195.0f, 195.0f}};
    const vec3 view_dir = restta::normalize(vec3{0.55f, -1.0f, 0.45f});  // vom Modell zur Kamera
    for (int col = 0; col < kModels; ++col) {
        const Shot& s = shots[static_cast<size_t>(col)];
        const vec3 eye = s.centre + view_dir * s.distance;
        const mat4 world_to_view = mat4::look_at(eye, s.centre, {0, 0, 1});
        for (int row = 0; row < 2; ++row) {
            const render::ViewParams view = cell_view(col, row, s.scale, world_to_view);
            sink.set_view(view);
            render::MeshDrawParams p;
            p.world_to_view = world_to_view;
            p.terms = render::derive_terms(view);
            p.lighting.ambient = {60.0f, 60.0f, 60.0f, 255.0f};
            p.lighting.lights = std::span<const render::Light>(row == 0 ? &light_front : &light_back, 1);
            p.texture_alpha = [&registry](render::TextureId id) { return registry.is_alpha(id); };
            stats[static_cast<size_t>(col)][static_cast<size_t>(row)] =
                render::draw_mesh(sink, s.model->model.levels[0], {s.pose, s.model->material_textures}, p);
            sink.flush(false);
            sink.flush_alpha();
        }
    }
}

struct Frames {
    std::vector<uint8_t> rgb;  // letztes Bild
    CellStats stats{};
    int count = 0;
};

Frames draw_frames(tools::ToolGl& gl, const std::vector<Shot>& shots, int max_frames) {
    ModelSceneSink sink(gl.renderer);
    Frames f;
    while (f.count < max_frames && gl.window.pump()) {
        pf::Event e;
        while (gl.window.poll_event(e)) {
        }
        gl.renderer.begin_frame();
        draw_cells(sink, shots, *gl.registry, f.stats);
        gl.renderer.end_frame();
        ++f.count;
        if (f.count == 1) {
            const render::FrameStats& st = gl.renderer.stats();
            rlog::info("Bild 1: %u Polygone, %u verworfen, %u abgelehnt, %u Batches", st.polygons, st.culled,
                       st.rejected, st.batches);
        }
        if (f.count == max_frames) f.rgb = gl.renderer.read_logical_rgb();
        gl.window.swap();
    }
    return f;
}

// Feld (col, row) gezeichnet und sichtbar an seiner Stelle; liefert die Pixel des Feldes.
CellPixels check_cell(Checker& check, const Frames& f, const Shot& s, const std::array<int, 2>& cell) {
    const int col = cell[0], row = cell[1];
    const int min_pixels = kCellW * kCellH * 15 / 1000;
    const render::MeshDrawStats& ms = f.stats[static_cast<size_t>(col)][static_cast<size_t>(row)];
    check.check(ms.nodes_hidden == 0 && ms.nodes_faded == 0 && ms.submitted > 0,
                "%s Feld %d/%d: %u Knoten, %u Dreiecke, %u Rückseiten, %u angenommen, %u abgelehnt, %u "
                "weggelassen, %u ausgeblendet",
                s.pick->group, col, row, ms.nodes, ms.triangles, ms.back_faces, ms.submitted, ms.rejected,
                ms.nodes_hidden, ms.nodes_faded);
    const CellPixels px = measure(f.rgb, col, row);
    const bool placed = std::fabs(px.cx - kHalfCellW) < kQuarterCellW && std::fabs(px.cy - kHalfCellH) < kQuarterCellH;
    check.check(px.count >= min_pixels && placed,
                "%s Feld %d/%d sichtbar an seiner Stelle: %d Pixel (mindestens %d), Schwerpunkt %.1f %.1f",
                s.pick->group, col, row, px.count, min_pixels, px.cx, px.cy);
    return px;
}

void check_frames(Checker& check, const Frames& f, const std::vector<Shot>& shots) {
    for (int col = 0; col < kModels; ++col) {
        const Shot& s = shots[static_cast<size_t>(col)];
        CellPixels px[2];
        for (int row = 0; row < 2; ++row) px[row] = check_cell(check, f, s, {col, row});
        const RowCompare rc = compare_rows(f.rgb, col);
        check.check(rc.count > 0 && rc.top >= rc.bottom + 15.0 && rc.not_darker >= 0.7,
                    "%s: dem Licht zugewandte Seite heller: Helligkeit %.1f (Licht von vorn) gegen %.1f (von hinten), "
                    "an %.0f %% der %d Pixel nicht dunkler",
                    s.pick->group, rc.top, rc.bottom, rc.not_darker * 100.0, rc.count);
        rlog::info("%s: links minus rechts %.1f (Licht von vorn links) bzw. %.1f (von hinten rechts)", s.pick->group,
                   px[0].left - px[0].right, px[1].left - px[1].right);
    }
}

// Prüfungen und PNG aus dem letzten Bild; liefert den Exit-Code.
int check_and_write(Checker& check, const Frames& f, const std::vector<Shot>& shots, const Options& opt) {
    if (f.rgb.size() != static_cast<size_t>(kWidth) * kHeight * 3) {
        rlog::error("Nur %d von %d Bildern gezeichnet, kein Bild", f.count, opt.max_frames);
        return 5;
    }
    check_frames(check, f, shots);
    int code = 0;
    const std::vector<uint8_t> png = assets::encode_png_rgb(kWidth, kHeight, f.rgb);
    files::FileSystem out(pf::exe_dir());
    if (out.write_all(opt.out, png)) {
        rlog::info("%s%s geschrieben (%zu Byte) nach %d Bildern", pf::exe_dir().c_str(), opt.out.c_str(), png.size(),
                   f.count);
    } else {
        rlog::error("%s nicht geschrieben", opt.out.c_str());
        code = 6;
    }
    rlog::info("Prüfungen: %d ok, %d Fehler", check.ok, check.failed);
    if (code == 0 && check.failed) code = 5;
    return code;
}

// Modelle laden, zeichnen, prüfen; liefert den Exit-Code. Die Bibliothek gibt ihre Texturen vor dem Register frei.
int run(tools::ToolGl& gl, const files::FileSystem& fs, const Options& opt) {
    gfx::TextureRegistry& registry = *gl.registry;
    Checker check;
    gfx::ModelLibrary library(
        fs, [&registry](std::string_view path) { return registry.get_id(path); },
        [&registry](bool on) { return registry.set_low_res_all(on); });
    const std::vector<Shot> shots = load_shots(library, check);
    if (shots.size() != kModels) return 4;
    const int code = check_and_write(check, draw_frames(gl, shots, opt.max_frames), shots, opt);
    library.release_all();
    return code;
}

}  // namespace

int restta_main(int argc, char** argv) {
    rlog::open(pf::exe_dir() + "restta_modelshot.log");
    const Options opt = parse_args(argc, argv);
    rlog::info("restta_modelshot: --data %s --frames %d", opt.data.c_str(), opt.max_frames);
    if (opt.data.empty()) {
        rlog::error("Kein Spielordner: --data ORDNER oder RESTTA_DATA");
        return tools::finish(2);
    }
    const files::FileSystem fs(opt.data);
    tools::ToolGl gl;
    if (!gl.open(fs, {"restta_modelshot", kWidth, kHeight, opt.background})) return tools::finish(3);
    const int code = run(gl, fs, opt);
    gl.close();
    return tools::finish(code);
}

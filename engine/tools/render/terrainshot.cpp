// restta_terrainshot: Testszene für render::TerrainRenderer (Paket w5-terrain-gl; docs/engine/renderer.md R10,
// docs/engine/welt-terrain.md W8, architektur.md 10).
//
// Fenster und logische Fläche 640x480. Ein erfundener TerrainBatch wie aus world/terrain_mesh: zwei Kacheln zu 8 x 8
// Zellen (Zellkante 20 m, je Zelle 5 x 5 Ecken im Abstand 5 m, flach auf z = 0), Kachel 0 bei y 0..160, Kachel 1 bei
// y 160..320, x 0..160. Zwei Großtexturen (1 x 2 Texel, oben und unten verschieden) und zwei Oberflächentexturen
// (2 x 1 Texel, links und rechts verschieden), alle über Renderer::create_texture_rgba und einen eigenen Resolver;
// damit fällt auf, wenn ein Stapel die UV des anderen nimmt. Zellen x = 0 tragen in Kachel 0 die Oberfläche D0, sonst
// D1 (Kachel 1 umgekehrt), also zwei Zeichenaufrufe je Kachel in Stapel 2. Die Punktfarbe ist absichtlich magenta:
// das Original zeichnet sie nicht. Zelle (1, 1) hat Randabblendung 155 (Nebel höchstens 100), die letzte Zellreihe von
// Kachel 1 Randabblendung 255 (ganz Nebel), Zelle (1, 5) läuft absichtlich im Uhrzeigersinn (Rückseite).
//
// Die Ansicht wird von Hand nach der Konvention aus world/camera.h gebaut (look_at, Blick entlang -z, scale_y
// negativ, Mitte der Fläche, Tiefenebene 6, sechs Clip-Ebenen nah, fern, links, rechts, unten, oben). Erwartete
// Bildschirmlagen rechnet die CPU-Pipeline (render::project), Farben unabhängig in double.
//
// Sechs Bildarten reihum (Bild n zeigt Art n mod 6), jede mit Prüfungen per Renderer::read_logical_pixel:
//   0 nah:   Kacheln 0, 1 und ein ungültiger Index; Lage der linken Kante, beide Stapel multipliziert (Großtextur mal
//            Oberfläche, je zwei Texel), Randabblendung 155, Rückseite fehlt, Polygon über submit_polygon 5 cm über
//            dem Boden sichtbar (mit Textur) und 5 cm darunter verdeckt, Zähler
//   1 fern:  Nebel in der Ferne (zwischen den Nebelwerten der umgebenden Ecken), Kartenrand ganz im Nebel ergibt
//            F · F / 255 = square_fog_colour(F) wie Mischart 6
//   2 nah:   nur Kachel 0 mit Umgebungsfarbe (set_ambient); Kachel 1 fehlt
//   3 nah:   Durchgang 5 aus: Mischart 0 wird ONE/ZERO, zu sehen ist nur die Oberflächentextur
//   4 nah:   Durchgang 2 aus: nur Großtextur mal Umgebungsfarbe
//   5 nah:   nahe Ebene 60 m, ferne 150 m: davor und dahinter nichts
// In jeder Art danach ein HUD-Polygon mit 2x2-Textur und Punktfilter (Renderer zeichnet nach dem Terrain weiter).
// Vorab ohne Bild: Fehler von upload (Index außerhalb der Kachel, mehr als 65536 Ecken, Indexzahl kein Vielfaches
// von 3), ready, tile_count, set_ambient.
//
// Aufruf: restta_terrainshot [--frames N] [--background]
//   --frames N     nach N Bildern beenden (mindestens 6, damit jede Art einmal läuft); Exit 0 nur ohne Fehler
//   --background   Fenster ohne Fokus öffnen
// Log restta_terrainshot.log und Bild restta_terrainshot.png (erstes Bild, Art 0) neben der Exe.
#include "assets/png.h"
#include "core/files.h"
#include "core/log.h"
#include "core/math.h"
#include "platform/platform.h"
#include "render/blend_state.h"
#include "render/passes.h"
#include "render/projection.h"
#include "render/renderer.h"
#include "render/scene_state.h"
#include "render/terrain_batch.h"
#include "render/terrain_renderer.h"
#include "tools/tool_args.h"
#include "tools/tool_checks.h"
#include "tools/tool_window.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <vector>

namespace {

namespace pf = restta::platform;
namespace rlog = restta::log;
namespace tools = restta::tools;
using restta::mat4;
using restta::vec2;
using restta::vec3;
using namespace restta::render;
using tools::Box;
using tools::channel;
using tools::PixelChecker;
using tools::Spot;

constexpr int kWidth = 640;
constexpr int kHeight = 480;
constexpr int kPhases = 6;
constexpr double kPi = 3.14159265358979323846;

constexpr float kCell = 20.0f;  // Zellkante in m
constexpr float kStep = 5.0f;   // Gitterschritt
constexpr int kCellsX = 8, kCellsY = 16;

// Texturkennungen.
constexpr TextureId kBig0 = 1, kBig1 = 2, kSurf0 = 3, kSurf1 = 4, kHudTex = 7, kSolidTex = 8;

constexpr Argb kBackground = 0xff203040;
constexpr Argb kPointColour = 0xffff00ff;  // Punktfarbe der Ecken, darf nicht erscheinen
// Texel der Großtexturen (oben = v klein, unten = v groß) und Oberflächentexturen (links = u klein, rechts = u groß).
constexpr Argb kB0Top = 0xffc8b478, kB0Bottom = 0xff78c8a0;
constexpr Argb kB1Top = 0xffb478dc, kB1Bottom = 0xfff0dc64;
constexpr Argb kD0Left = 0xffffa080, kD0Right = 0xff80ffc8;
constexpr Argb kD1Left = 0xffa0c8ff, kD1Right = 0xffffff78;
constexpr Argb kSolid = 0xff28c8c8;
constexpr Argb kMagenta = 0xffff00ff;
constexpr Argb kAmbient = argb(0xff, 0x80, 0xc0, 0x40);

using Options = tools::FrameOptions;

Options parse_args(int argc, char** argv) {
    return tools::parse_frame_options(argc, argv, 30);
}

// Farben (unabhängig, double)

// Texturen einer Stelle: Großtextur, Umgebungsfarbe, Oberfläche.
struct Layers {
    Argb big = 0;
    Argb ambient = 0;
    Argb surface = 0;
};

// Terrain bei Durchgang 5 an: (Großtextur · Umgebung, Nebel f) · (Oberfläche, Nebel f).
Argb terrain(const Layers& l, Argb fog, double f) {
    return tools::modulate(tools::fogged(tools::modulate(l.big, l.ambient), fog, f), tools::fogged(l.surface, fog, f));
}

// Prüfungen

// Jeder Kanal zwischen den Kanälen von a und b (mit Toleranz).
void between(PixelChecker& check, const Spot& at, Argb got, const std::array<Argb, 2>& range) {
    const Argb a = range[0], b = range[1];
    bool pass = true;
    for (int i = 0; i < 3; ++i) {
        const int lo = std::min(channel(a, i), channel(b, i)) - tools::kColourTolerance;
        const int hi = std::max(channel(a, i), channel(b, i)) + tools::kColourTolerance;
        pass = pass && channel(got, i) >= lo && channel(got, i) <= hi;
    }
    char buf[256];
    std::snprintf(buf, sizeof buf, "%s bei (%d,%d): %d,%d,%d zwischen %d,%d,%d und %d,%d,%d", at.what, at.x, at.y,
                  channel(got, 0), channel(got, 1), channel(got, 2), channel(a, 0), channel(a, 1), channel(a, 2),
                  channel(b, 0), channel(b, 1), channel(b, 2));
    check.plain(pass, buf);
}

// Deutlich anders als die Farbe c (ein Kanal um mehr als 30).
void differs(PixelChecker& check, const Spot& at, Argb got, Argb c) {
    bool pass = false;
    for (int i = 0; i < 3; ++i) pass = pass || std::abs(channel(got, i) - channel(c, i)) > 30;
    char buf[256];
    std::snprintf(buf, sizeof buf, "%s bei (%d,%d): %d,%d,%d nicht %d,%d,%d", at.what, at.x, at.y, channel(got, 0),
                  channel(got, 1), channel(got, 2), channel(c, 0), channel(c, 1), channel(c, 2));
    check.plain(pass, buf);
}

// Stapel

uint16_t corner(int m, int n) {
    return static_cast<uint16_t>(m * 5 + n);
}

// Umlaufsinn der Dreiecke einer Zelle von oben gesehen.
enum class Winding { CounterClockwise, Clockwise };

// Eine Zelle des Stapels: Lage in Zellen, erste Ecke, Umlaufsinn.
struct CellRef {
    int x = 0, y = 0;
    uint16_t base = 0;
    Winding winding = Winding::CounterClockwise;
};

// Zwei Dreiecke je Gitterquadrat mit der Diagonale von world::Heightfield::square_triangles (gerade Quadrate a-c,
// ungerade b-d), aber von oben gesehen gegen den Uhrzeigersinn (sichtbar bei CULL_CW). Clockwise: Reihenfolge von
// square_triangles selbst ((a, c, b), (a, d, c) bzw. (a, d, b), (b, d, c)), also im Uhrzeigersinn.
std::array<uint16_t, 6> square_indices(const CellRef& cell, int sx, int sy) {
    const uint16_t a = static_cast<uint16_t>(cell.base + corner(sy, sx));
    const uint16_t b = static_cast<uint16_t>(cell.base + corner(sy, sx + 1));
    const uint16_t c = static_cast<uint16_t>(cell.base + corner(sy + 1, sx + 1));
    const uint16_t d = static_cast<uint16_t>(cell.base + corner(sy + 1, sx));
    const bool cw = cell.winding == Winding::Clockwise;
    const bool even = (((cell.x * 4 + sx) ^ (cell.y * 4 + sy)) & 1) == 0;
    if (even) return cw ? std::array<uint16_t, 6>{a, c, b, a, d, c} : std::array<uint16_t, 6>{a, b, c, a, c, d};
    return cw ? std::array<uint16_t, 6>{a, d, b, b, d, c} : std::array<uint16_t, 6>{a, b, d, b, c, d};
}

void cell_indices(const CellRef& cell, std::vector<uint16_t>& out) {
    for (int sy = 0; sy < 4; ++sy) {
        for (int sx = 0; sx < 4; ++sx) {
            const std::array<uint16_t, 6> t = square_indices(cell, sx, sy);
            out.insert(out.end(), t.begin(), t.end());
        }
    }
}

uint8_t edge_of_cell(int cx, int cy) {
    if (cy == kCellsY - 1) return 255;   // Kartenrand: ganz Nebel
    if (cx == 1 && cy == 1) return 155;  // Nebel höchstens 100
    return 0;
}

Winding winding_of_cell(int cx, int cy) {
    return cx == 1 && cy == 5 ? Winding::Clockwise : Winding::CounterClockwise;
}

// Ecken und Dreiecke einer Zelle von Kachel ty.
void add_cell(TerrainBatch& b, int ty, const CellRef& cell) {
    const int cx = cell.x, cy = cell.y;
    for (int m = 0; m < 5; ++m) {
        for (int n = 0; n < 5; ++n) {
            TerrainVertex v;
            v.pos = vec3{cx * kCell + n * kStep, cy * kCell + m * kStep, 0.0f};
            v.uv_base = vec2{v.pos.x / (8 * kCell), (v.pos.y - ty * 8 * kCell) / (8 * kCell)};
            v.uv_detail = vec2{n * 0.25f, m * 0.25f};
            v.colour = kPointColour;
            v.edge_fade = edge_of_cell(cx, cy);
            b.vertices.push_back(v);
        }
    }
    cell_indices(cell, b.indices);
}

// Kachel ty: Zellen nach Oberflächentextur geordnet, erst Spalte 0, dann der Rest.
TerrainTile make_tile(TerrainBatch& b, int ty) {
    TerrainTile tile;
    tile.tile_x = 0;
    tile.tile_y = static_cast<uint32_t>(ty);
    tile.first_vertex = static_cast<uint32_t>(b.vertices.size());
    tile.box_min = vec3{0.0f, ty * 8 * kCell, 0.0f};
    tile.box_max = vec3{8 * kCell, (ty + 1) * 8 * kCell, 0.0f};
    const TextureId big = ty == 0 ? kBig0 : kBig1;
    const TextureId surf_col0 = ty == 0 ? kSurf0 : kSurf1;
    const TextureId surf_rest = ty == 0 ? kSurf1 : kSurf0;
    const uint32_t tile_first_index = static_cast<uint32_t>(b.indices.size());
    uint16_t cell_no = 0;
    for (int group = 0; group < 2; ++group) {
        const uint32_t group_first = static_cast<uint32_t>(b.indices.size());
        for (int ly = 0; ly < 8; ++ly) {
            for (int lx = 0; lx < 8; ++lx) {
                if ((lx == 0) != (group == 0)) continue;
                const int cx = lx, cy = ty * 8 + ly;
                add_cell(b, ty, {cx, cy, static_cast<uint16_t>(cell_no * 25), winding_of_cell(cx, cy)});
                ++cell_no;
            }
        }
        TerrainDraw d;
        d.texture = group == 0 ? surf_col0 : surf_rest;
        d.first_index = group_first;
        d.index_count = static_cast<uint32_t>(b.indices.size()) - group_first;
        tile.detail.push_back(d);
    }
    tile.vertex_count = static_cast<uint32_t>(b.vertices.size()) - tile.first_vertex;
    tile.base.texture = big;
    tile.base.first_index = tile_first_index;
    tile.base.index_count = static_cast<uint32_t>(b.indices.size()) - tile_first_index;
    return tile;
}

TerrainBatch make_batch() {
    TerrainBatch b;
    b.cells_x = kCellsX;
    b.cells_y = kCellsY;
    for (int ty = 0; ty < 2; ++ty) b.tiles.push_back(make_tile(b, ty));
    return b;
}

// Ansicht (Konvention world/camera.h)

ViewParams make_view(vec3 eye, vec3 target, float near_z, float far_z) {
    const float focal = static_cast<float>(320.0 / std::tan(20.0 * kPi / 180.0));  // waagerecht 40 Grad
    const DepthLayer& layer = depth_layer(6);
    ViewParams v;
    v.near_z = near_z;
    v.far_z = far_z;
    v.depth_min = layer.depth_min;
    v.depth_max = layer.depth_max;
    v.scale_x = focal;
    v.scale_y = -focal;  // Sichtraum y oben, Bildschirm y unten
    v.center_x = kWidth / 2.0f;
    v.center_y = kHeight / 2.0f;
    v.model = mat4::identity();
    v.view = mat4::look_at(eye, target, vec3{0.0f, 0.0f, 1.0f});
    v.fog_colour = kDefaultFogColour;
    // Clip-Ebenen im Sichtraum, innen heißt n · p - d >= 0: nah, fern, links, rechts, unten, oben.
    const float cx = v.center_x, cy = v.center_y;
    const float w = static_cast<float>(kWidth), h = static_cast<float>(kHeight);
    v.clip_plane_count = 6;
    v.clip_planes[0] = ClipPlaneDef{vec3{0, 0, -1}, vec3{0, 0, -near_z}};
    v.clip_planes[1] = ClipPlaneDef{vec3{0, 0, 1}, vec3{0, 0, -far_z}};
    v.clip_planes[2] = ClipPlaneDef{vec3{v.scale_x, 0, -cx}, vec3{0, 0, 0}};
    v.clip_planes[3] = ClipPlaneDef{vec3{-v.scale_x, 0, -(w - cx)}, vec3{0, 0, 0}};
    v.clip_planes[4] = ClipPlaneDef{vec3{0, -v.scale_y, -(h - cy)}, vec3{0, 0, 0}};
    v.clip_planes[5] = ClipPlaneDef{vec3{0, v.scale_y, -cy}, vec3{0, 0, 0}};
    return v;
}

constexpr vec3 kNearEye{10.0f, -20.0f, 15.0f}, kNearTarget{10.0f, 60.0f, 0.0f};
constexpr vec3 kFarEye{10.0f, 60.0f, 150.0f}, kFarTarget{10.0f, 290.0f, 0.0f};

struct Scene {
    Renderer* r = nullptr;
    TerrainRenderer* t = nullptr;
    PixelChecker* check = nullptr;
    ViewParams view;            // Ansicht des laufenden Bildes
    std::vector<uint8_t> shot;  // RGB des ersten Bildes
};

// Bildschirmlage eines Weltpunkts über die CPU-Pipeline; Pixel = gerundete D3D-Koordinate (Pixelmitte ganzzahlig).
ScreenVertex screen_of(const ViewParams& v, vec3 world) {
    return project(derive_terms(v), transform_point(v.view, world));
}

struct Px {
    int x, y;
    bool on_screen;
};
Px pixel_of(const ViewParams& v, vec3 world) {
    const ScreenVertex s = screen_of(v, world);
    const int x = static_cast<int>(std::lround(s.x)), y = static_cast<int>(std::lround(s.y));
    return {x, y, s.rhw > 0.0f && x >= 2 && y >= 2 && x < kWidth - 2 && y < kHeight - 2};
}

void expect_at(Scene& s, const char* what, vec3 world, Argb want) {
    const Px p = pixel_of(s.view, world);
    if (!p.on_screen) {
        char buf[200];
        std::snprintf(buf, sizeof buf, "%s: Punkt (%.1f, %.1f, %.2f) nicht im Bild", what, world.x, world.y, world.z);
        s.check->fail(buf);
        return;
    }
    s.check->colour({what, p.x, p.y}, s.r->read_logical_pixel(p.x, p.y), want);
}

void expect_not(Scene& s, const char* what, vec3 world, Argb not_this) {
    const Px p = pixel_of(s.view, world);
    if (!p.on_screen) {
        s.check->fail(what);
        return;
    }
    differs(*s.check, {what, p.x, p.y}, s.r->read_logical_pixel(p.x, p.y), not_this);
}

// Nebelwert der Ecke wie die CPU-Pipeline (Tiefe aus project, fog_factor).
int fog_at(const ViewParams& v, vec3 world) {
    return fog_factor(screen_of(v, world).depth);
}

// Quad auf dem Boden (Höhe z) über dem Rechteck b, in den Sichtraum gerechnet.
std::vector<PolyVertex> ground_quad(const ViewParams& v, const Box& b, float z, Argb c) {
    const vec3 w[4] = {{b.x0, b.y0, z}, {b.x1, b.y0, z}, {b.x1, b.y1, z}, {b.x0, b.y1, z}};
    const float uv[4][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
    std::vector<PolyVertex> out(4);
    for (int i = 0; i < 4; ++i) {
        out[static_cast<size_t>(i)].pos = transform_point(v.view, w[i]);
        out[static_cast<size_t>(i)].colour = c;
        out[static_cast<size_t>(i)].u = uv[i][0];
        out[static_cast<size_t>(i)].v = uv[i][1];
    }
    return out;
}

void draw_hud(Renderer& r) {
    ViewParams hud;
    apply_update(hud, depth_layer_update(0, kWidth / 2.0f, kHeight / 2.0f));
    r.set_view(hud);
    r.submit_screen_polygon(tools::screen_quad({520, 380, 584, 444}, 1.0f, kWhite), kHudTex);
    r.flush(false);
    r.flush_alpha();
    r.flush_hud();
}

void check_hud(Scene& s) {
    const auto at = [&](const char* what, int x, int y, Argb want) {
        s.check->colour({what, x, y}, s.r->read_logical_pixel(x, y), want);
    };
    at("HUD nach dem Terrain: oben links rot", 520, 395, 0xffff0000);
    at("HUD nach dem Terrain: Punktfilter, erstes Pixel des grünen Texels", 552, 395, 0xff00ff00);
    at("HUD nach dem Terrain: unten links blau", 551, 412, 0xff0000ff);
    at("HUD nach dem Terrain: letztes Pixel unten rechts weiß", 583, 443, kWhite);
}

// Erwartete Zähler des TerrainRenderer.
struct TerrainCounts {
    uint32_t tiles = 0, draws = 0, triangles = 0;
};

void stats_check(Scene& s, const TerrainCounts& want, const char* what) {
    const TerrainDrawStats& st = s.t->stats();
    char buf[200];
    std::snprintf(buf, sizeof buf, "%s: Zähler %u Kacheln, %u Aufrufe, %u Dreiecke (erwartet %u, %u, %u)", what,
                  unsigned(st.tiles), unsigned(st.draws), unsigned(st.triangles), unsigned(want.tiles),
                  unsigned(want.draws), unsigned(want.triangles));
    s.check->plain(st.tiles == want.tiles && st.draws == want.draws && st.triangles == want.triangles, buf);
}

constexpr uint32_t kTrianglesPerTile = 64 * kTerrainTrianglesPerCell;  // 2048

// Ansicht der Art phase: 1 fern, 5 nah mit engen Ebenen, sonst nah.
ViewParams view_of_phase(int phase) {
    if (phase == 1) return make_view(kFarEye, kFarTarget, 1.0f, 500.0f);
    if (phase == 5) return make_view(kNearEye, kNearTarget, 60.0f, 150.0f);
    return make_view(kNearEye, kNearTarget, 1.0f, 500.0f);
}

// Zustand der Art phase vor dem Bild: Umgebungsfarbe (2), Durchgang 5 aus (3), Durchgang 2 aus (4).
void enter_phase(Scene& s, int phase) {
    if (phase == 2) {
        const Argb old = s.t->set_ambient(kAmbient);
        s.check->plain(old == kDefaultTerrainAmbient, "set_ambient gibt die alte Farbe zurück (Vorgabe 0xffffffff)");
    }
    if (phase == 3) tools::set_pass(*s.r, Pass::Layer5, tools::PassState::Off);
    if (phase == 4) tools::set_pass(*s.r, Pass::TerrainSecond, tools::PassState::Off);
}

// Nach dem Bild wieder die Vorgaben.
void leave_phase(Scene& s, int phase) {
    if (phase == 2) s.t->set_ambient(kDefaultTerrainAmbient);
    if (phase == 3) tools::set_pass(*s.r, Pass::Layer5, tools::PassState::On);
    if (phase == 4) tools::set_pass(*s.r, Pass::TerrainSecond, tools::PassState::On);
}

void draw_phase(Scene& s, int phase) {
    Renderer& r = *s.r;
    r.begin_frame();
    tools::clear_colour_depth(r, kBackground);
    r.set_view(s.view);
    std::vector<uint32_t> tiles;
    if (phase == 0)
        tiles = {0, 1, 99};
    else if (phase == 2)
        tiles = {0};
    else
        tiles = {0, 1};
    s.t->draw(tiles);
    if (phase == 0) {
        // Polygone der CPU-Pipeline in derselben Tiefe: 5 cm über dem Boden mit Textur (sichtbar), 5 cm darunter
        // (verdeckt).
        r.submit_polygon(PolyKind::World, ground_quad(s.view, {0.5f, 24.0f, 4.5f, 34.0f}, 0.05f, kWhite), kSolidTex);
        r.submit_polygon(PolyKind::World, ground_quad(s.view, {15.5f, 24.0f, 19.5f, 34.0f}, -0.05f, kMagenta),
                         kNoTexture);
    }
    r.flush(false);
    r.flush_alpha();
    r.flush_hud();
    draw_hud(r);
    r.end_frame();
}

void check_phase_near(Scene& s) {
    const Argb fog = kDefaultFogColour;
    stats_check(s, {2, 6, 4 * kTrianglesPerTile}, "Art 0 (Index 99 übergangen)");
    expect_at(s, "Linke Kante: außerhalb der Kachel Hintergrund", vec3{-0.3f, 40.0f, 0.0f}, kBackground);
    expect_not(s, "Linke Kante: innerhalb Terrain", vec3{0.3f, 40.0f, 0.0f}, kBackground);
    expect_at(s, "Stapel multipliziert: Großtextur oben mal D0 links", vec3{2.5f, 20.0f, 0.0f},
              terrain({kB0Top, kWhite, kD0Left}, fog, 255));
    expect_at(s, "Stapel multipliziert: Großtextur oben mal D0 rechts", vec3{17.5f, 20.0f, 0.0f},
              terrain({kB0Top, kWhite, kD0Right}, fog, 255));
    expect_at(s, "Stapel multipliziert: Großtextur unten mal D1 links", vec3{22.5f, 140.0f, 0.0f},
              terrain({kB0Bottom, kWhite, kD1Left}, fog, 255));
    expect_at(s, "Stapel multipliziert: Großtextur unten mal D1 rechts", vec3{37.5f, 140.0f, 0.0f},
              terrain({kB0Bottom, kWhite, kD1Right}, fog, 255));
    expect_at(s, "Randabblendung 155: Nebel 100 in beiden Stapeln", vec3{22.5f, 30.0f, 0.0f},
              terrain({kB0Top, kWhite, kD1Left}, fog, 100));
    expect_at(s, "Zelle im Uhrzeigersinn: Rückseite entfernt (Flag 0x2000000)", vec3{30.0f, 110.0f, 0.0f}, kBackground);
    expect_not(s, "Kachel 1 gezeichnet", vec3{2.5f, 200.0f, 0.0f}, kBackground);
    expect_at(s, "Polygon 5 cm über dem Boden sichtbar, Textur nach dem Terrain", vec3{2.5f, 29.0f, 0.05f}, kSolid);
    expect_at(s, "Polygon 5 cm unter dem Boden verdeckt", vec3{17.5f, 29.0f, -0.05f},
              terrain({kB0Top, kWhite, kD0Right}, fog, 255));
    // Windung: CPU-Projektion eines Dreiecks der Kachel (gegen den Uhrzeigersinn von oben) und desselben in der
    // Reihenfolge von Heightfield::square_triangles.
    const ScreenVertex a = screen_of(s.view, vec3{0, 20, 0}), b = screen_of(s.view, vec3{5, 20, 0}),
                       cc = screen_of(s.view, vec3{5, 25, 0});
    s.check->plain(!culled_cw(a, b, cc) && culled_cw(a, cc, b),
                   "Windung: von oben gegen den Uhrzeigersinn sichtbar, Reihenfolge von square_triangles (a, c, b) "
                   "fiele dem Rückseitentest zum Opfer");
}

void check_phase_far(Scene& s) {
    PixelChecker& c = *s.check;
    const Argb fog = kDefaultFogColour;
    stats_check(s, {2, 6, 4 * kTrianglesPerTile}, "Art 1");
    // Ferne: Ecken der umgebenden Gitterquadrate geben den Bereich des Nebels.
    const vec3 p{3.0f, 290.0f, 0.0f};
    int fmin = 255, fmax = 0;
    for (int i = 0; i <= 2; ++i) {
        for (int j = 0; j <= 3; ++j) {
            const int f = fog_at(s.view, vec3{0.0f + i * kStep, 280.0f + j * kStep, 0.0f});
            fmin = std::min(fmin, f);
            fmax = std::max(fmax, f);
        }
    }
    char buf[160];
    std::snprintf(buf, sizeof buf, "Nebel in der Ferne teilweise: Ecken %d bis %d (zwischen 20 und 235)", fmin, fmax);
    c.plain(fmin > 20 && fmax < 235 && fmax - fmin < 20, buf);
    const Px px = pixel_of(s.view, p);
    if (px.on_screen) {
        between(c, {"Nebel in der Ferne (Großtextur unten mal D1 links)", px.x, px.y},
                s.r->read_logical_pixel(px.x, px.y),
                {terrain({kB1Bottom, kWhite, kD1Left}, fog, fmin), terrain({kB1Bottom, kWhite, kD1Left}, fog, fmax)});
    } else {
        c.fail("Nebel in der Ferne: Punkt nicht im Bild");
    }
    // Kartenrand: beide Stapel ganz Nebelfarbe, multipliziert F · F / 255.
    const Argb sq = square_fog_colour(fog);
    c.plain((sq & 0x00ffffffu) == (tools::modulate(fog, fog) & 0x00ffffffu),
            "square_fog_colour(F) gleich F · F / 255 (RGB)");
    expect_at(s, "Kartenrand ganz im Nebel: F · F wie Mischart 6", vec3{3.0f, 310.0f, 0.0f}, sq);
}

void check_phase_ambient(Scene& s) {
    const Argb fog = kDefaultFogColour;
    stats_check(s, {1, 3, 2 * kTrianglesPerTile}, "Art 2 (nur Kachel 0)");
    expect_at(s, "Umgebungsfarbe wirkt auf Stapel 1", vec3{2.5f, 20.0f, 0.0f},
              terrain({kB0Top, kAmbient, kD0Left}, fog, 255));
    expect_at(s, "Kachel 0 bis an die Grenze", vec3{3.0f, 150.0f, 0.0f},
              terrain({kB0Bottom, kAmbient, kD0Left}, fog, 255));
    expect_at(s, "Nicht angeforderte Kachel 1 fehlt", vec3{3.0f, 170.0f, 0.0f}, kBackground);
}

void check_phase_passes(Scene& s, int phase) {
    if (phase == 3) {
        stats_check(s, {2, 6, 4 * kTrianglesPerTile}, "Art 3");
        expect_at(s, "Durchgang 5 aus: Stapel 2 überschreibt (D0 links)", vec3{2.5f, 20.0f, 0.0f}, kD0Left);
        expect_at(s, "Durchgang 5 aus: Stapel 2 überschreibt (D0 rechts)", vec3{17.5f, 20.0f, 0.0f}, kD0Right);
        expect_at(s, "Durchgang 5 aus: Stapel 2 überschreibt (D1 links)", vec3{22.5f, 140.0f, 0.0f}, kD1Left);
        expect_at(s, "Durchgang 5 aus: Stapel 2 überschreibt (D1 rechts)", vec3{37.5f, 140.0f, 0.0f}, kD1Right);
        return;
    }
    stats_check(s, {2, 2, 2 * kTrianglesPerTile}, "Art 4 (nur Stapel 1)");
    expect_at(s, "Durchgang 2 aus: nur Großtextur oben", vec3{2.5f, 20.0f, 0.0f}, kB0Top);
    expect_at(s, "Durchgang 2 aus: nur Großtextur unten", vec3{22.5f, 140.0f, 0.0f}, kB0Bottom);
}

void check_phase_planes(Scene& s) {
    stats_check(s, {2, 6, 4 * kTrianglesPerTile}, "Art 5");
    expect_at(s, "Nahe Ebene 60 m: davor nichts", vec3{2.5f, 20.0f, 0.0f}, kBackground);
    expect_not(s, "Zwischen den Ebenen Terrain", vec3{3.0f, 100.0f, 0.0f}, kBackground);
    expect_at(s, "Ferne Ebene 150 m: dahinter nichts", vec3{3.0f, 150.0f, 0.0f}, kBackground);
}

void frame(Scene& s, int phase, int frame_no) {
    s.view = view_of_phase(phase);
    enter_phase(s, phase);
    draw_phase(s, phase);
    leave_phase(s, phase);
    if (frame_no == 0) s.shot = s.r->read_logical_rgb();

    switch (phase) {
        case 0:
            check_phase_near(s);
            break;
        case 1:
            check_phase_far(s);
            break;
        case 2:
            check_phase_ambient(s);
            break;
        case 3:
        case 4:
            check_phase_passes(s, phase);
            break;
        case 5:
            check_phase_planes(s);
            break;
        default:
            break;
    }
    check_hud(s);
}

// Fehlerfälle von upload, ohne Bild.
void upload_errors(Scene& s) {
    TerrainRenderer& t = *s.t;
    PixelChecker& c = *s.check;
    c.plain(!t.ready() && t.tile_count() == 0, "vor upload: nicht bereit, 0 Kacheln");

    TerrainBatch bad;
    bad.vertices.resize(3);
    bad.indices = {0, 1, 5};
    TerrainTile tile;
    tile.vertex_count = 3;
    tile.base = TerrainDraw{kBig0, 0, 3};
    bad.tiles.push_back(tile);
    const restta::Status e1 = t.upload(bad);
    c.plain(!e1 && !t.ready(), "upload: Index außerhalb der Kachel abgelehnt");
    if (!e1) rlog::info("       Meldung: %s", e1.error().c_str());

    bad.indices = {0, 1, 2, 0};
    bad.tiles[0].base = TerrainDraw{kBig0, 0, 4};
    c.plain(!t.upload(bad), "upload: Indexzahl kein Vielfaches von 3 abgelehnt");

    TerrainBatch big;
    big.vertices.resize(65537);
    big.indices = {0, 1, 2};
    TerrainTile huge;
    huge.vertex_count = 65537;
    huge.base = TerrainDraw{kBig0, 0, 3};
    big.tiles.push_back(huge);
    c.plain(!t.upload(big), "upload: mehr als 65536 Ecken in einer Kachel abgelehnt");
}

struct Tex {
    TextureId id;
    GlTextureRef ref;
};

// Texturen: Großtexturen 1 x 2 (oben, unten), Oberflächen 2 x 1 (links, rechts), HUD 2 x 2, Polygon einfarbig.
std::vector<Tex> make_textures(Renderer& renderer, PixelChecker& check) {
    const auto texels = [](std::initializer_list<Argb> cs) {
        std::vector<uint8_t> out;
        for (const Argb c : cs) out.insert(out.end(), {argb_r(c), argb_g(c), argb_b(c), argb_a(c)});
        return out;
    };
    std::vector<Tex> textures;
    const auto add = [&](TextureId id, int w, int h, std::vector<uint8_t> px) {
        const GlTextureRef ref = renderer.create_texture_rgba(w, h, px);
        textures.push_back(Tex{id, ref});
        return ref.name != 0;
    };
    bool tex_ok = add(kBig0, 1, 2, texels({kB0Top, kB0Bottom}));
    tex_ok = add(kBig1, 1, 2, texels({kB1Top, kB1Bottom})) && tex_ok;
    tex_ok = add(kSurf0, 2, 1, texels({kD0Left, kD0Right})) && tex_ok;
    tex_ok = add(kSurf1, 2, 1, texels({kD1Left, kD1Right})) && tex_ok;
    tex_ok = add(kHudTex, 2, 2, texels({0xffff0000, 0xff00ff00, 0xff0000ff, kWhite})) && tex_ok;
    tex_ok = add(kSolidTex, 2, 2, texels({kSolid, kSolid, kSolid, kSolid})) && tex_ok;
    check.plain(tex_ok, "Hilfstexturen angelegt");
    return textures;
}

// Stapel hochladen und prüfen; vorher draw ohne Stapel und die Fehlerfälle von upload.
void upload_batch(Scene& scene) {
    TerrainRenderer& terrain = *scene.t;
    PixelChecker& check = *scene.check;
    // Ohne Stapel zeichnet draw nichts.
    terrain.draw(std::vector<uint32_t>{0});
    check.plain(terrain.stats().tiles == 0 && terrain.stats().draws == 0, "draw ohne Stapel: nichts");
    upload_errors(scene);

    const TerrainBatch batch = make_batch();
    const restta::Status up = terrain.upload(batch);
    if (!up) rlog::error("upload: %s", up.error().c_str());
    check.plain(up && terrain.ready() && terrain.tile_count() == 2, "upload: 2 Kacheln bereit");
    char buf[160];
    std::snprintf(buf, sizeof buf, "Stapel: %zu Ecken, %zu Indizes, je Kachel 1 + %zu Zeichenaufrufe",
                  batch.vertices.size(), batch.indices.size(), batch.tiles[0].detail.size());
    check.plain(batch.vertices.size() == 2 * 64 * 25 && batch.indices.size() == 2 * 64 * 32 * 3, buf);
}

// Bilder bis max_frames, Esc oder Fensterende; liefert die Zahl der Bilder.
int run_frames(pf::Window& window, Scene& scene, int max_frames) {
    int frames = 0;
    bool running = true;
    while (running && frames < max_frames && window.pump()) {
        pf::Event e;
        while (window.poll_event(e)) {
            if (e.type == pf::EventType::KeyDown && e.key == pf::Key::Escape) running = false;
        }
        const int phase = frames % kPhases;
        scene.check->verbose = frames < kPhases;
        if (scene.check->verbose) rlog::info("---- Bild %d, Art %d", frames + 1, phase);
        frame(scene, phase, frames);
        window.swap();
        ++frames;
    }
    return frames;
}

// Erstes Bild als PNG neben die Exe; liefert code, bei einem Fehler 4, wenn code noch 0 ist.
int write_shot(const std::vector<uint8_t>& shot, int code) {
    if (shot.size() != static_cast<size_t>(kWidth) * kHeight * 3) {
        rlog::error("Kein Bild für das PNG");
        return code ? code : 4;
    }
    const std::vector<uint8_t> png = restta::assets::encode_png_rgb(kWidth, kHeight, shot);
    restta::files::FileSystem out(pf::exe_dir());
    if (!out.write_all("restta_terrainshot.png", png)) {
        rlog::error("restta_terrainshot.png nicht geschrieben");
        return code ? code : 4;
    }
    rlog::info("%srestta_terrainshot.png geschrieben (%zu Byte)", pf::exe_dir().c_str(), png.size());
    return code;
}

}  // namespace

int restta_main(int argc, char** argv) {
    rlog::open(pf::exe_dir() + "restta_terrainshot.log");
    const Options opt = parse_args(argc, argv);
    rlog::info("restta_terrainshot: --frames %d", opt.max_frames);

    pf::Window window;
    Renderer renderer;
    if (const tools::Opened opened =
            tools::open_renderer(window, renderer, {"restta_terrainshot", kWidth, kHeight, opt.background});
        opened != tools::Opened::Yes) {
        rlog::close();
        return opened == tools::Opened::NoWindow ? 2 : 3;
    }

    PixelChecker check;
    TerrainRenderer terrain(renderer);
    Scene scene;
    scene.r = &renderer;
    scene.t = &terrain;
    scene.check = &check;

    const std::vector<Tex> textures = make_textures(renderer, check);
    const TextureResolver resolve = [&textures](TextureId id) {
        for (const Tex& t : textures) {
            if (t.id == id) return t.ref;
        }
        return GlTextureRef{};
    };
    renderer.set_texture_resolver(resolve);
    terrain.set_texture_resolver(resolve);
    upload_batch(scene);
    const int frames = run_frames(window, scene, opt.max_frames);

    // release vor Renderer::shutdown; danach nicht mehr bereit.
    terrain.release();
    check.plain(!terrain.ready() && terrain.tile_count() == 0, "release: Puffer frei");

    const bool enough = frames >= kPhases;
    if (!enough) rlog::error("Nur %d Bilder, für alle Arten sind %d nötig", frames, kPhases);
    const int code = write_shot(scene.shot, check.failed == 0 && enough ? 0 : 1);
    for (const Tex& t : textures) renderer.destroy_texture(t.ref);
    renderer.shutdown();
    window.close();
    rlog::write(code == 0 ? rlog::Level::Info : rlog::Level::Error,
                "Ende nach %d Bildern: %d Prüfungen ok, %d Fehler: %s", frames, check.ok, check.failed,
                code == 0 ? "alles ok" : "FEHLER");
    rlog::close();
    return code;
}

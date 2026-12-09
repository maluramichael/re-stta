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

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <string>
#include <vector>

namespace {

namespace pf = restta::platform;
namespace rlog = restta::log;
using restta::mat4;
using restta::vec2;
using restta::vec3;
using namespace restta::render;

constexpr int kWidth = 640;
constexpr int kHeight = 480;
constexpr int kTolerance = 3;  // je Kanal, Rundung beim Mischen und Filtern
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
constexpr Argb kWhite = argb(0xff, 0xff, 0xff, 0xff);

struct Options {
    int max_frames = 30;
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

// ---------------------------------------------------------------- Farben (unabhängig, double)

int ch(Argb c, int i) {
    switch (i) {
        case 0:
            return argb_r(c);
        case 1:
            return argb_g(c);
        case 2:
            return argb_b(c);
        default:
            return argb_a(c);
    }
}

Argb make(double r, double g, double b) {
    const auto q = [](double v) { return static_cast<uint8_t>(std::lround(std::clamp(v, 0.0, 255.0))); };
    return argb(255, q(r), q(g), q(b));
}

// Kanalweise a · b / 255 (Stufe 0 MODULATE bzw. DESTCOLOR / ZERO).
Argb mul(Argb a, Argb b) {
    return make(ch(a, 0) * ch(b, 0) / 255.0, ch(a, 1) * ch(b, 1) / 255.0, ch(a, 2) * ch(b, 2) / 255.0);
}

// Nebel je Ecke: f = 255 Farbe, 0 Nebelfarbe.
Argb fogged(Argb c, Argb fog, double f) {
    const double t = f / 255.0;
    return make(ch(fog, 0) + (ch(c, 0) - ch(fog, 0)) * t, ch(fog, 1) + (ch(c, 1) - ch(fog, 1)) * t,
                ch(fog, 2) + (ch(c, 2) - ch(fog, 2)) * t);
}

// Terrain bei Durchgang 5 an: (Großtextur · Umgebung, Nebel f) · (Oberfläche, Nebel f).
Argb terrain(Argb big, Argb ambient, Argb surface, Argb fog, double f) {
    return mul(fogged(mul(big, ambient), fog, f), fogged(surface, fog, f));
}

// ---------------------------------------------------------------- Prüfungen

struct Checker {
    int ok = 0;
    int failed = 0;
    bool verbose = true;

    void report(bool pass, const char* fmt_what) {
        if (pass)
            ++ok;
        else
            ++failed;
        if (verbose || !pass) {
            rlog::write(pass ? rlog::Level::Info : rlog::Level::Error, "%s %s", pass ? "ok    " : "Fehler", fmt_what);
        }
    }
    void plain(bool pass, const char* what) { report(pass, what); }
    void colour(const char* what, int x, int y, Argb got, Argb want) {
        bool pass = true;
        for (int i = 0; i < 3; ++i) pass = pass && std::abs(ch(got, i) - ch(want, i)) <= kTolerance;
        char buf[256];
        std::snprintf(buf, sizeof buf, "%s bei (%d,%d): %d,%d,%d erwartet %d,%d,%d", what, x, y, ch(got, 0), ch(got, 1),
                      ch(got, 2), ch(want, 0), ch(want, 1), ch(want, 2));
        report(pass, buf);
    }
    // Jeder Kanal zwischen den Kanälen von a und b (mit Toleranz).
    void between(const char* what, int x, int y, Argb got, Argb a, Argb b) {
        bool pass = true;
        for (int i = 0; i < 3; ++i) {
            const int lo = std::min(ch(a, i), ch(b, i)) - kTolerance;
            const int hi = std::max(ch(a, i), ch(b, i)) + kTolerance;
            pass = pass && ch(got, i) >= lo && ch(got, i) <= hi;
        }
        char buf[256];
        std::snprintf(buf, sizeof buf, "%s bei (%d,%d): %d,%d,%d zwischen %d,%d,%d und %d,%d,%d", what, x, y,
                      ch(got, 0), ch(got, 1), ch(got, 2), ch(a, 0), ch(a, 1), ch(a, 2), ch(b, 0), ch(b, 1), ch(b, 2));
        report(pass, buf);
    }
    // Deutlich anders als die Farbe c (ein Kanal um mehr als 30).
    void differs(const char* what, int x, int y, Argb got, Argb c) {
        bool pass = false;
        for (int i = 0; i < 3; ++i) pass = pass || std::abs(ch(got, i) - ch(c, i)) > 30;
        char buf[256];
        std::snprintf(buf, sizeof buf, "%s bei (%d,%d): %d,%d,%d nicht %d,%d,%d", what, x, y, ch(got, 0), ch(got, 1),
                      ch(got, 2), ch(c, 0), ch(c, 1), ch(c, 2));
        report(pass, buf);
    }
};

// ---------------------------------------------------------------- Stapel

uint16_t corner(int m, int n) {
    return static_cast<uint16_t>(m * 5 + n);
}

// Zwei Dreiecke je Gitterquadrat mit der Diagonale von world::Heightfield::square_triangles (gerade Quadrate a-c,
// ungerade b-d), aber von oben gesehen gegen den Uhrzeigersinn (sichtbar bei CULL_CW). cw: Reihenfolge von
// square_triangles selbst ((a, c, b), (a, d, c) bzw. (a, d, b), (b, d, c)), also im Uhrzeigersinn.
void cell_indices(int cell_x, int cell_y, uint16_t base, bool cw, std::vector<uint16_t>& out) {
    for (int sy = 0; sy < 4; ++sy) {
        for (int sx = 0; sx < 4; ++sx) {
            const uint16_t a = static_cast<uint16_t>(base + corner(sy, sx));
            const uint16_t b = static_cast<uint16_t>(base + corner(sy, sx + 1));
            const uint16_t c = static_cast<uint16_t>(base + corner(sy + 1, sx + 1));
            const uint16_t d = static_cast<uint16_t>(base + corner(sy + 1, sx));
            const bool even = (((cell_x * 4 + sx) ^ (cell_y * 4 + sy)) & 1) == 0;
            std::array<uint16_t, 6> t{};
            if (even)
                t = cw ? std::array<uint16_t, 6>{a, c, b, a, d, c} : std::array<uint16_t, 6>{a, b, c, a, c, d};
            else
                t = cw ? std::array<uint16_t, 6>{a, d, b, b, d, c} : std::array<uint16_t, 6>{a, b, d, b, c, d};
            out.insert(out.end(), t.begin(), t.end());
        }
    }
}

uint8_t edge_of_cell(int cx, int cy) {
    if (cy == kCellsY - 1) return 255;   // Kartenrand: ganz Nebel
    if (cx == 1 && cy == 1) return 155;  // Nebel höchstens 100
    return 0;
}

bool cw_cell(int cx, int cy) {
    return cx == 1 && cy == 5;
}

TerrainBatch make_batch() {
    TerrainBatch b;
    b.cells_x = kCellsX;
    b.cells_y = kCellsY;
    for (int ty = 0; ty < 2; ++ty) {
        TerrainTile tile;
        tile.tile_x = 0;
        tile.tile_y = static_cast<uint32_t>(ty);
        tile.first_vertex = static_cast<uint32_t>(b.vertices.size());
        tile.box_min = vec3{0.0f, ty * 8 * kCell, 0.0f};
        tile.box_max = vec3{8 * kCell, (ty + 1) * 8 * kCell, 0.0f};
        const TextureId big = ty == 0 ? kBig0 : kBig1;
        // Zellen nach Oberflächentextur geordnet: erst Spalte 0, dann der Rest.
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
                    const uint16_t base = static_cast<uint16_t>(cell_no * 25);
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
                    cell_indices(cx, cy, base, cw_cell(cx, cy), b.indices);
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
        b.tiles.push_back(std::move(tile));
    }
    return b;
}

// ---------------------------------------------------------------- Ansicht (Konvention world/camera.h)

const float kFocal = static_cast<float>(320.0 / std::tan(20.0 * kPi / 180.0));  // waagerecht 40 Grad

ViewParams make_view(vec3 eye, vec3 target, float near_z, float far_z) {
    const DepthLayer& layer = depth_layer(6);
    ViewParams v;
    v.near_z = near_z;
    v.far_z = far_z;
    v.depth_min = layer.depth_min;
    v.depth_max = layer.depth_max;
    v.scale_x = kFocal;
    v.scale_y = -kFocal;  // Sichtraum y oben, Bildschirm y unten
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

const vec3 kNearEye{10.0f, -20.0f, 15.0f}, kNearTarget{10.0f, 60.0f, 0.0f};
const vec3 kFarEye{10.0f, 60.0f, 150.0f}, kFarTarget{10.0f, 290.0f, 0.0f};

struct Scene {
    Renderer* r = nullptr;
    TerrainRenderer* t = nullptr;
    Checker* check = nullptr;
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

void expect_at(Scene& s, const ViewParams& v, const char* what, vec3 world, Argb want) {
    const Px p = pixel_of(v, world);
    if (!p.on_screen) {
        char buf[200];
        std::snprintf(buf, sizeof buf, "%s: Punkt (%.1f, %.1f, %.2f) nicht im Bild", what, world.x, world.y, world.z);
        s.check->plain(false, buf);
        return;
    }
    s.check->colour(what, p.x, p.y, s.r->read_logical_pixel(p.x, p.y), want);
}

void expect_not(Scene& s, const ViewParams& v, const char* what, vec3 world, Argb not_this) {
    const Px p = pixel_of(v, world);
    if (!p.on_screen) {
        s.check->plain(false, what);
        return;
    }
    s.check->differs(what, p.x, p.y, s.r->read_logical_pixel(p.x, p.y), not_this);
}

// Nebelwert der Ecke wie die CPU-Pipeline (Tiefe aus project, fog_factor).
int fog_at(const ViewParams& v, vec3 world) {
    return fog_factor(screen_of(v, world).depth);
}

// Quad auf dem Boden (Höhe z) über dem Rechteck x0..x1, y0..y1, in den Sichtraum gerechnet.
std::vector<PolyVertex> ground_quad(const ViewParams& v, float x0, float y0, float x1, float y1, float z, Argb c) {
    const vec3 w[4] = {{x0, y0, z}, {x1, y0, z}, {x1, y1, z}, {x0, y1, z}};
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

std::vector<PolyVertex> screen_quad(float x0, float y0, float x1, float y1, float z, Argb c) {
    const auto at = [&](float x, float y, float u, float vv) {
        PolyVertex p;
        p.pos = vec3{x, y, z};
        p.colour = c;
        p.u = u;
        p.v = vv;
        return p;
    };
    return {at(x0, y0, 0, 0), at(x1, y0, 1, 0), at(x1, y1, 1, 1), at(x0, y1, 0, 1)};
}

void draw_hud(Renderer& r) {
    ViewParams hud;
    apply_update(hud, depth_layer_update(0, kWidth / 2.0f, kHeight / 2.0f));
    r.set_view(hud);
    r.submit_screen_polygon(screen_quad(520, 380, 584, 444, 1.0f, kWhite), kHudTex);
    r.flush(false);
    r.flush_alpha();
    r.flush_hud();
}

void check_hud(Scene& s) {
    const auto at = [&](const char* what, int x, int y, Argb want) {
        s.check->colour(what, x, y, s.r->read_logical_pixel(x, y), want);
    };
    at("HUD nach dem Terrain: oben links rot", 520, 395, 0xffff0000);
    at("HUD nach dem Terrain: Punktfilter, erstes Pixel des grünen Texels", 552, 395, 0xff00ff00);
    at("HUD nach dem Terrain: unten links blau", 551, 412, 0xff0000ff);
    at("HUD nach dem Terrain: letztes Pixel unten rechts weiß", 583, 443, kWhite);
}

void stats_check(Scene& s, uint32_t tiles, uint32_t draws, uint32_t triangles, const char* what) {
    const TerrainDrawStats& st = s.t->stats();
    char buf[200];
    std::snprintf(buf, sizeof buf, "%s: Zähler %u Kacheln, %u Aufrufe, %u Dreiecke (erwartet %u, %u, %u)", what,
                  unsigned(st.tiles), unsigned(st.draws), unsigned(st.triangles), unsigned(tiles), unsigned(draws),
                  unsigned(triangles));
    s.check->plain(st.tiles == tiles && st.draws == draws && st.triangles == triangles, buf);
}

constexpr uint32_t kTrianglesPerTile = 64 * kTerrainTrianglesPerCell;  // 2048

void frame(Scene& s, int phase, int frame_no) {
    Renderer& r = *s.r;
    TerrainRenderer& t = *s.t;
    Checker& c = *s.check;
    const bool far_view = phase == 1;
    const ViewParams v = far_view     ? make_view(kFarEye, kFarTarget, 1.0f, 500.0f)
                         : phase == 5 ? make_view(kNearEye, kNearTarget, 60.0f, 150.0f)
                                      : make_view(kNearEye, kNearTarget, 1.0f, 500.0f);
    if (phase == 2) {
        const Argb old = t.set_ambient(kAmbient);
        c.plain(old == kDefaultTerrainAmbient, "set_ambient gibt die alte Farbe zurück (Vorgabe 0xffffffff)");
    }
    if (phase == 3) r.enable_pass(Pass::Layer5, false);
    if (phase == 4) r.enable_pass(Pass::TerrainSecond, false);

    r.begin_frame();
    r.clear(true, true, kBackground);
    r.set_view(v);
    std::vector<uint32_t> tiles;
    if (phase == 0)
        tiles = {0, 1, 99};
    else if (phase == 2)
        tiles = {0};
    else
        tiles = {0, 1};
    t.draw(tiles);
    if (phase == 0) {
        // Polygone der CPU-Pipeline in derselben Tiefe: 5 cm über dem Boden mit Textur (sichtbar), 5 cm darunter
        // (verdeckt).
        r.submit_polygon(PolyKind::World, ground_quad(v, 0.5f, 24.0f, 4.5f, 34.0f, 0.05f, kWhite), kSolidTex);
        r.submit_polygon(PolyKind::World, ground_quad(v, 15.5f, 24.0f, 19.5f, 34.0f, -0.05f, kMagenta), kNoTexture);
    }
    r.flush(false);
    r.flush_alpha();
    r.flush_hud();
    draw_hud(r);
    r.end_frame();

    if (phase == 2) t.set_ambient(kDefaultTerrainAmbient);
    if (phase == 3) r.enable_pass(Pass::Layer5, true);
    if (phase == 4) r.enable_pass(Pass::TerrainSecond, true);
    if (frame_no == 0) s.shot = r.read_logical_rgb();

    const Argb fog = kDefaultFogColour;
    switch (phase) {
        case 0: {
            stats_check(s, 2, 6, 4 * kTrianglesPerTile, "Art 0 (Index 99 übergangen)");
            expect_at(s, v, "Linke Kante: außerhalb der Kachel Hintergrund", vec3{-0.3f, 40.0f, 0.0f}, kBackground);
            expect_not(s, v, "Linke Kante: innerhalb Terrain", vec3{0.3f, 40.0f, 0.0f}, kBackground);
            expect_at(s, v, "Stapel multipliziert: Großtextur oben mal D0 links", vec3{2.5f, 20.0f, 0.0f},
                      terrain(kB0Top, kWhite, kD0Left, fog, 255));
            expect_at(s, v, "Stapel multipliziert: Großtextur oben mal D0 rechts", vec3{17.5f, 20.0f, 0.0f},
                      terrain(kB0Top, kWhite, kD0Right, fog, 255));
            expect_at(s, v, "Stapel multipliziert: Großtextur unten mal D1 links", vec3{22.5f, 140.0f, 0.0f},
                      terrain(kB0Bottom, kWhite, kD1Left, fog, 255));
            expect_at(s, v, "Stapel multipliziert: Großtextur unten mal D1 rechts", vec3{37.5f, 140.0f, 0.0f},
                      terrain(kB0Bottom, kWhite, kD1Right, fog, 255));
            expect_at(s, v, "Randabblendung 155: Nebel 100 in beiden Stapeln", vec3{22.5f, 30.0f, 0.0f},
                      terrain(kB0Top, kWhite, kD1Left, fog, 100));
            expect_at(s, v, "Zelle im Uhrzeigersinn: Rückseite entfernt (Flag 0x2000000)", vec3{30.0f, 110.0f, 0.0f},
                      kBackground);
            expect_not(s, v, "Kachel 1 gezeichnet", vec3{2.5f, 200.0f, 0.0f}, kBackground);
            expect_at(s, v, "Polygon 5 cm über dem Boden sichtbar, Textur nach dem Terrain", vec3{2.5f, 29.0f, 0.05f},
                      kSolid);
            expect_at(s, v, "Polygon 5 cm unter dem Boden verdeckt", vec3{17.5f, 29.0f, -0.05f},
                      terrain(kB0Top, kWhite, kD0Right, fog, 255));
            // Windung: CPU-Projektion eines Dreiecks der Kachel (gegen den Uhrzeigersinn von oben) und desselben in der
            // Reihenfolge von Heightfield::square_triangles.
            const ScreenVertex a = screen_of(v, vec3{0, 20, 0}), b = screen_of(v, vec3{5, 20, 0}),
                               cc = screen_of(v, vec3{5, 25, 0});
            c.plain(!culled_cw(a, b, cc) && culled_cw(a, cc, b),
                    "Windung: von oben gegen den Uhrzeigersinn sichtbar, Reihenfolge von square_triangles (a, c, b) "
                    "fiele dem Rückseitentest zum Opfer");
            break;
        }
        case 1: {
            stats_check(s, 2, 6, 4 * kTrianglesPerTile, "Art 1");
            // Ferne: Ecken der umgebenden Gitterquadrate geben den Bereich des Nebels.
            const vec3 p{3.0f, 290.0f, 0.0f};
            int fmin = 255, fmax = 0;
            for (int i = 0; i <= 2; ++i) {
                for (int j = 0; j <= 3; ++j) {
                    const int f = fog_at(v, vec3{0.0f + i * kStep, 280.0f + j * kStep, 0.0f});
                    fmin = std::min(fmin, f);
                    fmax = std::max(fmax, f);
                }
            }
            char buf[160];
            std::snprintf(buf, sizeof buf, "Nebel in der Ferne teilweise: Ecken %d bis %d (zwischen 20 und 235)", fmin,
                          fmax);
            c.plain(fmin > 20 && fmax < 235 && fmax - fmin < 20, buf);
            const Px px = pixel_of(v, p);
            if (px.on_screen) {
                c.between("Nebel in der Ferne (Großtextur unten mal D1 links)", px.x, px.y,
                          r.read_logical_pixel(px.x, px.y), terrain(kB1Bottom, kWhite, kD1Left, fog, fmin),
                          terrain(kB1Bottom, kWhite, kD1Left, fog, fmax));
            } else {
                c.plain(false, "Nebel in der Ferne: Punkt nicht im Bild");
            }
            // Kartenrand: beide Stapel ganz Nebelfarbe, multipliziert F · F / 255.
            const Argb sq = square_fog_colour(fog);
            c.plain((sq & 0x00ffffffu) == (mul(fog, fog) & 0x00ffffffu),
                    "square_fog_colour(F) gleich F · F / 255 (RGB)");
            expect_at(s, v, "Kartenrand ganz im Nebel: F · F wie Mischart 6", vec3{3.0f, 310.0f, 0.0f}, sq);
            break;
        }
        case 2: {
            stats_check(s, 1, 3, 2 * kTrianglesPerTile, "Art 2 (nur Kachel 0)");
            expect_at(s, v, "Umgebungsfarbe wirkt auf Stapel 1", vec3{2.5f, 20.0f, 0.0f},
                      terrain(kB0Top, kAmbient, kD0Left, fog, 255));
            expect_at(s, v, "Kachel 0 bis an die Grenze", vec3{3.0f, 150.0f, 0.0f},
                      terrain(kB0Bottom, kAmbient, kD0Left, fog, 255));
            expect_at(s, v, "Nicht angeforderte Kachel 1 fehlt", vec3{3.0f, 170.0f, 0.0f}, kBackground);
            break;
        }
        case 3: {
            stats_check(s, 2, 6, 4 * kTrianglesPerTile, "Art 3");
            expect_at(s, v, "Durchgang 5 aus: Stapel 2 überschreibt (D0 links)", vec3{2.5f, 20.0f, 0.0f}, kD0Left);
            expect_at(s, v, "Durchgang 5 aus: Stapel 2 überschreibt (D0 rechts)", vec3{17.5f, 20.0f, 0.0f}, kD0Right);
            expect_at(s, v, "Durchgang 5 aus: Stapel 2 überschreibt (D1 links)", vec3{22.5f, 140.0f, 0.0f}, kD1Left);
            expect_at(s, v, "Durchgang 5 aus: Stapel 2 überschreibt (D1 rechts)", vec3{37.5f, 140.0f, 0.0f}, kD1Right);
            break;
        }
        case 4: {
            stats_check(s, 2, 2, 2 * kTrianglesPerTile, "Art 4 (nur Stapel 1)");
            expect_at(s, v, "Durchgang 2 aus: nur Großtextur oben", vec3{2.5f, 20.0f, 0.0f}, kB0Top);
            expect_at(s, v, "Durchgang 2 aus: nur Großtextur unten", vec3{22.5f, 140.0f, 0.0f}, kB0Bottom);
            break;
        }
        case 5: {
            stats_check(s, 2, 6, 4 * kTrianglesPerTile, "Art 5");
            expect_at(s, v, "Nahe Ebene 60 m: davor nichts", vec3{2.5f, 20.0f, 0.0f}, kBackground);
            expect_not(s, v, "Zwischen den Ebenen Terrain", vec3{3.0f, 100.0f, 0.0f}, kBackground);
            expect_at(s, v, "Ferne Ebene 150 m: dahinter nichts", vec3{3.0f, 150.0f, 0.0f}, kBackground);
            break;
        }
        default:
            break;
    }
    check_hud(s);
}

// Fehlerfälle von upload, ohne Bild.
void upload_errors(Scene& s) {
    TerrainRenderer& t = *s.t;
    Checker& c = *s.check;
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

}  // namespace

int restta_main(int argc, char** argv) {
    rlog::open(pf::exe_dir() + "restta_terrainshot.log");
    const Options opt = parse_args(argc, argv);
    rlog::info("restta_terrainshot: --frames %d", opt.max_frames);

    pf::WindowConfig wc;
    wc.width = kWidth;
    wc.height = kHeight;
    wc.title = "restta_terrainshot";
    wc.activate = !opt.background;
    pf::Window window;
    if (!window.open(wc)) {
        rlog::error("Fenster oder OpenGL-Kontext nicht geöffnet");
        rlog::close();
        return 2;
    }
    Renderer renderer;
    if (const restta::Status st = renderer.init(window); !st) {
        rlog::error("Renderer: %s", st.error().c_str());
        window.close();
        rlog::close();
        return 3;
    }

    Checker check;
    TerrainRenderer terrain(renderer);
    Scene scene;
    scene.r = &renderer;
    scene.t = &terrain;
    scene.check = &check;

    // Texturen: Großtexturen 1 x 2 (oben, unten), Oberflächen 2 x 1 (links, rechts), HUD 2 x 2, Polygon einfarbig.
    const auto texels = [](std::initializer_list<Argb> cs) {
        std::vector<uint8_t> out;
        for (const Argb c : cs) out.insert(out.end(), {argb_r(c), argb_g(c), argb_b(c), argb_a(c)});
        return out;
    };
    struct Tex {
        TextureId id;
        GlTextureRef ref;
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
    const TextureResolver resolve = [&textures](TextureId id) {
        for (const Tex& t : textures) {
            if (t.id == id) return t.ref;
        }
        return GlTextureRef{};
    };
    renderer.set_texture_resolver(resolve);
    terrain.set_texture_resolver(resolve);

    // Ohne Stapel zeichnet draw nichts.
    terrain.draw(std::vector<uint32_t>{0});
    check.plain(terrain.stats().tiles == 0 && terrain.stats().draws == 0, "draw ohne Stapel: nichts");
    upload_errors(scene);

    const TerrainBatch batch = make_batch();
    const restta::Status up = terrain.upload(batch);
    if (!up) rlog::error("upload: %s", up.error().c_str());
    check.plain(up && terrain.ready() && terrain.tile_count() == 2, "upload: 2 Kacheln bereit");
    {
        char buf[160];
        std::snprintf(buf, sizeof buf, "Stapel: %zu Ecken, %zu Indizes, je Kachel 1 + %zu Zeichenaufrufe",
                      batch.vertices.size(), batch.indices.size(), batch.tiles[0].detail.size());
        check.plain(batch.vertices.size() == 2 * 64 * 25 && batch.indices.size() == 2 * 64 * 32 * 3, buf);
    }

    int frames = 0;
    bool running = true;
    while (running && frames < opt.max_frames && window.pump()) {
        pf::Event e;
        while (window.poll_event(e)) {
            if (e.type == pf::EventType::KeyDown && e.key == pf::Key::Escape) running = false;
        }
        const int phase = frames % kPhases;
        check.verbose = frames < kPhases;
        if (check.verbose) rlog::info("---- Bild %d, Art %d", frames + 1, phase);
        frame(scene, phase, frames);
        window.swap();
        ++frames;
    }

    // release vor Renderer::shutdown; danach nicht mehr bereit.
    terrain.release();
    check.plain(!terrain.ready() && terrain.tile_count() == 0, "release: Puffer frei");

    const bool enough = frames >= kPhases;
    if (!enough) rlog::error("Nur %d Bilder, für alle Arten sind %d nötig", frames, kPhases);
    int code = check.failed == 0 && enough ? 0 : 1;
    if (scene.shot.size() == static_cast<size_t>(kWidth) * kHeight * 3) {
        const std::vector<uint8_t> png = restta::assets::encode_png_rgb(kWidth, kHeight, scene.shot);
        restta::files::FileSystem out(pf::exe_dir());
        if (out.write_all("restta_terrainshot.png", png)) {
            rlog::info("%srestta_terrainshot.png geschrieben (%zu Byte)", pf::exe_dir().c_str(), png.size());
        } else {
            rlog::error("restta_terrainshot.png nicht geschrieben");
            code = code ? code : 4;
        }
    } else {
        rlog::error("Kein Bild für das PNG");
        code = code ? code : 4;
    }
    for (const Tex& t : textures) renderer.destroy_texture(t.ref);
    renderer.shutdown();
    window.close();
    rlog::write(code == 0 ? rlog::Level::Info : rlog::Level::Error,
                "Ende nach %d Bildern: %d Prüfungen ok, %d Fehler: %s", frames, check.ok, check.failed,
                code == 0 ? "alles ok" : "FEHLER");
    rlog::close();
    return code;
}

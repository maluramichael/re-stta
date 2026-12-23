// restta_menushot: zeichnet das Hauptmenü (Bildschirm 0x23) samt Willkommenszeile über render::CanvasRenderer,
// ui::FontSet, gfx::TextureRegistry und render::GlTextureBackend und schreibt den Rückpuffer des letzten Bildes als
// restta_menushot.png neben die Exe (Paket w4-canvas). Zweck: der ganze Weg Canvas -> Renderer -> GL gegen den
// Screenshot des Originals (gegenprobe-off-all-12s.png), Vergleich mit einem Skript außerhalb des Repos.
//
// Aufruf: restta_menushot [--data ORDNER] [--frames N] [--background] [--lang EXT] [--out NAME]
//   --data       Spielordner (sonst RESTTA_DATA)
//   --frames N   nach N Bildern beenden (Vorgabe 30); das PNG kommt aus dem letzten Bild
//   --background Fenster ohne Fokus
//   --lang EXT   Sprache für Locale und Schrift (Vorgabe eng)
//   --out NAME   Dateiname des PNG neben der Exe (Vorgabe restta_menushot.png)
//   --internal-menu [REITER]  das interne Menü (F10, mit Developer) über dem Bild, optional in diesem Reiter
// Log: restta_menushot.log neben der Exe. Exit 0 nur mit geschriebenem PNG.
//
// Was das Original im Hauptmenü zeichnet (Nvidia-Stand; entry_23_message_529c00 0x529c00 legt die Ansicht mit
// Tabelleneintrag 7 (Schlüssel 300, near 1, far 2, Tiefe 0.08..0.19) an und hängt die Zeichenfunktion 0x52a000 ein,
// Nachbau level_select_screen_draw_52a000 in src/re/game/text_w23_6.cpp, dort trotz des Namens das Hauptmenü):
//   1. Rahmen [0] der Rahmenliste 0x58b948 = "FederalNetwork" bei (0, 0), z 2.0 (list58_call_53a780_53b030 0x53b030)
//   2. Willkommenszeile: Bild mit Kennung 1 aus "FederalNetwork" (list_58_find_next_by_key_539f20), x = Bild.x +
//      Bild.w / 2 (ganzzahlig, cdq/sar), y = Bild.y; Text Locale-Zeile 0x1d6 mit LtName (+0x50) des Zugs aus
//      platoons/inplay.plt (geladen in 0x529c00 über fn_4af440, nur wenn die Datei da ist und die GUID passt), sonst
//      Zeile 0x1d5; Schrift 1 ("text blocks", global_5b1910_get 0x402da0 liest 0x5b1910 = Schriften 0x5b190c[1]),
//      mittig mit Schatten (string_draw_minus_scaled_width_shadow_5387f0 0x5387f0), z 1.0, Farbe 0xffcfe1ff
//   3. Rahmen [6] = "StarshipTroopersBackground" bei (0, 0), z 2.0
//   4. Rahmen [1] = "SelectOption" bei (640 - Breite, 480 - Höhe) = (187, 389) (Konstanten 0x55c960, 0x55c964), z 1.5
//   5. Knöpfe (input_dispatch_833_all_4054b0), hier alle im Normalbild (Box 100)
// Zeichnen hier in Malerreihenfolge: Hintergrund, FederalNetwork (Reihenfolge der Rahmen wie restta_b2d_compose, dort
// gegen denselben Screenshot belegt), SelectOption mit Knöpfen, Text, Schatten. Die z-Werte des Originals bildet der
// Canvas über Ebenen nach (render/canvas_clip.h layer_depth): Rahmen 200, Knopfleiste und Schatten 250, Text 300.
// Wie im Original liegt der Schatten (z 1.5) hinter dem Text (z 1.0) und wird nach ihm gezeichnet, darum verdecken ihn
// die Glyphenvierecke (Tiefe ohne Alphatest, Kopf von ui/text.cpp).
// Nicht gezeichnet: Mauszeiger (oben links) und Versionszeile "Ver: ..." (unten Mitte), beide kommen nicht aus
// 0x52a000.
#include "app/internal_menu.h"
#include "assets/b2d.h"
#include "assets/png.h"
#include "core/files.h"
#include "core/log.h"
#include "game_data/locale.h"
#include "game_data/platoon_file.h"
#include "gfx/texture_registry.h"
#include "platform/platform.h"
#include "render/canvas_renderer.h"
#include "render/gl_texture_backend.h"
#include "render/renderer.h"
#include "ui/text.h"

#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace {

namespace pf = restta::platform;
namespace rlog = restta::log;
namespace files = restta::files;
namespace assets = restta::assets;
namespace gfx = restta::gfx;
namespace render = restta::render;
namespace ui = restta::ui;
namespace gd = restta::game_data;

constexpr int kWidth = 640;
constexpr int kHeight = 480;
constexpr int kLineWelcome = 0x1d5;      // ohne Zug
constexpr int kLineWelcomeBack = 0x1d6;  // mit LtName ("%s")
constexpr render::Argb kTextColour = ui::kUiTextColour;
constexpr render::Argb kFrameColour = 0xffffffff;
constexpr int kButtonNormal = 100;  // Knopfbox normal (architektur.md 16)
// Ebenen für die z-Werte des Originals (Kopf).
constexpr int kLayerFrames = 200;
constexpr int kLayerBar = 250;
constexpr int kLayerText = 300;

struct Options {
    std::string data;
    std::string lang = "eng";
    std::string out = "restta_menushot.png";
    int max_frames = 30;
    bool background = false;
    bool internal_menu = false;  // --internal-menu [REITER]: internes Menü (F10) über dem Bild
    std::string menu_tab;
};

Options parse_args(int argc, char** argv) {
    Options o;
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "--frames") && i + 1 < argc)
            o.max_frames = std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "--background"))
            o.background = true;
        else if (!std::strcmp(argv[i], "--internal-menu")) {
            o.internal_menu = true;
            if (i + 1 < argc && argv[i + 1][0] != '-') o.menu_tab = argv[++i];
        } else if (!std::strcmp(argv[i], "--data") && i + 1 < argc)
            o.data = argv[++i];
        else if (!std::strcmp(argv[i], "--lang") && i + 1 < argc)
            o.lang = argv[++i];
        else if (!std::strcmp(argv[i], "--out") && i + 1 < argc)
            o.out = argv[++i];
        else
            rlog::warn("Unbekanntes Argument: %s", argv[i]);
    }
    if (o.data.empty()) {
        if (const char* env = std::getenv("RESTTA_DATA"); env && *env) o.data = env;
    }
    if (o.max_frames < 1) o.max_frames = 1;
    return o;
}

void log_diagnostics(const char* what, const restta::Diagnostics& d) {
    for (const auto& x : d) rlog::warn("%s Zeile %d [%s] %s", what, x.line, x.code.c_str(), x.text.c_str());
}

// Ein Rahmen des Dokuments: Bilder in umgekehrter Dateireihenfolge (0x53b030 läuft die vorn angehängte Liste ab),
// nur mit Textur; danach die Knöpfe im Zustandsbild button_box (-1: keine Knöpfe).
struct FrameDrawer {
    const assets::B2dDocument& doc;
    gfx::TextureRegistry& registry;
    std::map<int, render::TextureId> ids;

    render::TextureId texture(int uid) {
        auto it = ids.find(uid);
        if (it != ids.end()) return it->second;
        const assets::B2dTexture* t = doc.find_texture(uid);
        const render::TextureId id = t ? registry.get_id(doc.texture_path(*t)) : render::kNoTexture;
        ids.emplace(uid, id);
        return id;
    }

    void bitmap(ui::Canvas& c, const assets::B2dBitmap& b, float x, float y) {
        const render::TextureId id = texture(b.texture_uid);
        if (id == render::kNoTexture) return;
        c.quad(id, ui::RectF::xywh(x, y, static_cast<float>(b.w), static_cast<float>(b.h)),
               ui::RectF{b.u, b.v, b.u + b.du, b.v + b.dv}, kFrameColour);
    }

    int draw(ui::Canvas& c, const assets::B2dFrame& f, int ox, int oy, int button_box) {
        int n = 0;
        for (auto it = f.bitmaps.rbegin(); it != f.bitmaps.rend(); ++it) {
            if (texture(it->texture_uid) == render::kNoTexture) continue;
            bitmap(c, *it, static_cast<float>(ox + it->x), static_cast<float>(oy + it->y));
            ++n;
        }
        if (button_box < 0) return n;
        for (const assets::B2dButton& k : f.buttons) {
            if (k.invisible()) continue;
            const assets::B2dFrame* s = doc.find_frame(k.frame);
            const assets::B2dBitmap* b = s ? s->find_id(button_box) : nullptr;
            if (!b) {
                rlog::warn("Knopf %s: kein Zustandsbild %d in [%s]", k.control.c_str(), button_box, k.frame.c_str());
                continue;
            }
            bitmap(c, *b, static_cast<float>(ox + k.x), static_cast<float>(oy + k.y));
            ++n;
        }
        return n;
    }
};

// "%s" der Locale-Zeile durch name ersetzen (va_format im Original ist sprintf; die Zeile hat genau ein %s).
std::string format_name(std::string_view line, std::string_view name) {
    std::string out(line);
    const size_t p = out.find("%s");
    if (p != std::string::npos) out.replace(p, 2, name);
    return out;
}

int finish(int code) {
    rlog::info("Ende, Exit %d", code);
    rlog::close();
    return code;
}

}  // namespace

int restta_main(int argc, char** argv) {
    rlog::open(pf::exe_dir() + "restta_menushot.log");
    const Options opt = parse_args(argc, argv);
    rlog::info("restta_menushot: --data %s --frames %d --lang %s", opt.data.c_str(), opt.max_frames, opt.lang.c_str());
    if (opt.data.empty()) {
        rlog::error("Kein Spielordner: --data ORDNER oder RESTTA_DATA");
        return finish(2);
    }
    const files::FileSystem fs(opt.data);

    // Daten ohne GL: Locale, Interface, Zug.
    const auto language = gd::language_from_ext(opt.lang);
    restta::Diagnostics ld;
    auto locale = gd::load_locale(fs, language ? *language : gd::Language::English, &ld);
    log_diagnostics("Locale", ld);
    if (!locale) {
        rlog::error("Locale: %s", locale.error().c_str());
        return finish(2);
    }
    restta::Diagnostics bd;
    auto doc = assets::load_b2d(fs, "Interface/Interface.b2d", &bd);
    log_diagnostics("Interface/Interface.b2d", bd);
    if (!doc) {
        rlog::error("%s", doc.error().c_str());
        return finish(2);
    }
    const assets::B2dFrame* background = doc->find_frame("StarshipTroopersBackground");
    const assets::B2dFrame* federal = doc->find_frame("FederalNetwork");
    const assets::B2dFrame* select = doc->find_frame("SelectOption");
    const assets::B2dBitmap* text_box = federal ? federal->find_id(1) : nullptr;
    if (!background || !federal || !select || !text_box) {
        rlog::error("Rahmen des Hauptmenüs oder Textfeld (Kennung 1 in FederalNetwork) fehlen");
        return finish(2);
    }
    restta::Diagnostics pd;
    auto platoon = gd::load_platoon(fs, gd::kSlotInPlay, &pd);
    std::string welcome;
    if (platoon) {
        welcome = format_name(locale->line(kLineWelcomeBack), platoon->lieutenant);
        rlog::info("Zug %s geladen, Willkommenszeile aus Zeile 0x%x",
                   std::string(gd::platoon_path(gd::kSlotInPlay)).c_str(), kLineWelcomeBack);
    } else {
        welcome = std::string(locale->line(kLineWelcome));
        rlog::info("Kein Zug (%s), Willkommenszeile aus Zeile 0x%x", platoon.error().c_str(), kLineWelcome);
    }

    pf::WindowConfig wc;
    wc.width = kWidth;
    wc.height = kHeight;
    wc.title = "restta_menushot";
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

    ui::FontSet fonts;
    restta::Diagnostics fd;
    const restta::Status fst =
        fonts.load(fs, opt.lang, [&registry](std::string_view path) { return registry.get_id(path); }, &fd);
    log_diagnostics("Schrift", fd);
    int code = 0;
    if (!fst) {
        rlog::error("Schrift: %s", fst.error().c_str());
        code = 4;
    }

    render::CanvasRenderer canvas(renderer);
    FrameDrawer frames{*doc, registry, {}};
    const int bar_x = kWidth - select->width;
    const int bar_y = kHeight - select->height;
    const int text_centre = text_box->x + text_box->w / 2;
    const float text_x = static_cast<float>(text_centre);
    const float text_y = static_cast<float>(text_box->y);
    rlog::info("SelectOption bei %d,%d; Willkommenszeile mittig bei %.1f,%.1f, Breite %d", bar_x, bar_y, text_x, text_y,
               fonts.width(ui::FontId::TextBlocks, welcome));

    std::vector<uint8_t> rgb;
    int frame_count = 0;
    std::unique_ptr<restta::app::InternalMenu> menu;
    if (opt.internal_menu) {
        menu = std::make_unique<restta::app::InternalMenu>(restta::config::Settings{},
                                                           restta::app::MenuMode{.developer = true});
        menu->on_key(pf::Key::F10);
        const size_t tab_count = menu->menu().tabs().size();
        for (size_t i = 0; i < tab_count && !opt.menu_tab.empty() &&
                           menu->menu().tabs()[static_cast<size_t>(menu->menu().tab())] != opt.menu_tab;
             ++i)
            menu->on_key(pf::Key::Tab);
    }
    while (code == 0 && frame_count < opt.max_frames && window.pump()) {
        pf::Event e;
        while (window.poll_event(e)) {
        }
        renderer.begin_frame();
        canvas.begin_frame();
        canvas.set_layer(kLayerFrames);
        int drawn = frames.draw(canvas, *background, 0, 0, -1);
        drawn += frames.draw(canvas, *federal, 0, 0, -1);
        canvas.set_layer(kLayerBar);
        drawn += frames.draw(canvas, *select, bar_x, bar_y, kButtonNormal);

        ui::TextStyle text;
        text.font = ui::FontId::TextBlocks;
        text.colour = kTextColour;
        text.align = ui::TextAlign::Center;
        canvas.set_layer(kLayerText);
        fonts.draw(canvas, welcome, text_x, text_y, text);
        // Schatten wie 0x5387f0: (x - 1, y + 1), schwarz, hinter dem Text (Ebene der Knopfleiste, z 1.5).
        ui::TextStyle shadow = text;
        shadow.colour = 0xff000000;
        canvas.set_layer(kLayerBar);
        fonts.draw(canvas, welcome, text_x - 1.0f, text_y + 1.0f, shadow);
        if (menu) menu->draw(canvas, fonts, kWidth, kHeight);
        renderer.end_frame();
        ++frame_count;
        if (frame_count == 1) {
            const render::FrameStats& st = renderer.stats();
            rlog::info("Bild 1: %d Bilder der Rahmen, %u Polygone, %u Batches, %u abgelehnt", drawn, st.polygons,
                       st.batches, st.rejected);
        }
        if (frame_count == opt.max_frames) {
            rgb.resize(static_cast<size_t>(kWidth) * kHeight * 3);
            for (int y = 0; y < kHeight; ++y) {
                for (int x = 0; x < kWidth; ++x) {
                    const render::Argb p = renderer.read_logical_pixel(x, y);
                    uint8_t* d = &rgb[(static_cast<size_t>(y) * kWidth + x) * 3];
                    d[0] = render::argb_r(p);
                    d[1] = render::argb_g(p);
                    d[2] = render::argb_b(p);
                }
            }
        }
        window.swap();
    }

    if (code == 0) {
        if (rgb.empty()) {
            rlog::error("Nur %d von %d Bildern gezeichnet, kein PNG", frame_count, opt.max_frames);
            code = 5;
        } else {
            const std::vector<uint8_t> png = assets::encode_png_rgb(kWidth, kHeight, rgb);
            const std::string path = pf::exe_dir() + opt.out;
            files::FileSystem out(pf::exe_dir());
            if (out.write_all(opt.out, png)) {
                rlog::info("%s geschrieben (%zu Byte) nach %d Bildern", path.c_str(), png.size(), frame_count);
            } else {
                rlog::error("%s nicht geschrieben", path.c_str());
                code = 6;
            }
        }
    }

    registry.unload_all();
    gl_textures.shutdown();
    renderer.shutdown();
    window.close();
    return finish(code);
}

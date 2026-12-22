// restta_hudshot: zeichnet das HUD des Einsatzes (ui/ingame/hud.h) über einem schwarzen Bild mit einem erfundenen
// Strike-Team (fünf Soldaten in den Plätzen 1 bis 5, zwei gewählt, Formationsleiste offen, laufender Dialog) und
// schreibt den Rückpuffer des letzten Bildes als PNG (Paket w6-hud). Seit w7-hud-ton mit Schrift und Locale: Sprechkopf
// mit Gesicht und Beschriftung (STTH_DEF SS1 von C1M1A, Zahlen wie 0x57a728), Gesicht und Rang je Platz (Gesichter 2
// bis 6, Ränge 0 bis 4), großes Gesicht in UnitInfo; mit --letterbox die Kinobalken einer Skriptfahrt. Seit w8-hud ist
// Platz 1 der Leutnant mit freiem Sonderbefehl "call retrieval" (command_14), Munitionsbalken der aktiven Waffe auf
// 60 %, Markierung der aktiven Waffe und Leer-Symbol auf weapon_2.
// Zweck: Lage der Leisten gegen das Referenzbild des Originals (Einsatz C1M1A, 1040x827), Vergleich außerhalb des
// Repos.
//
// Aufruf: restta_hudshot [--data ORDNER] [--frames N] [--background] [--width W] [--height H] [--out DATEI]
//                        [--letterbox] [--lang ENDUNG]
//   --data       Spielordner (sonst RESTTA_DATA)
//   --frames N   nach N Bildern beenden (Vorgabe 30); das PNG kommt aus dem letzten Bild
//   --background Fenster ohne Fokus
//   --width, --height  logische Fläche (Vorgabe 1040 x 827 wie das Referenzbild)
//   --out DATEI  Name neben der Exe oder Pfad mit Ordner (Vorgabe restta_hudshot.png neben der Exe)
//   --letterbox  Kinobalken an (Skriptfahrt der Kamera)
//   --lang       Endung der Locale (Vorgabe eng)
// Log: restta_hudshot.log neben der Exe. Exit 0 nur mit geschriebenem PNG.
#include "assets/png.h"
#include "core/files.h"
#include "core/log.h"
#include "game/events.h"
#include "game/units/unit.h"
#include "game_data/locale.h"
#include "gfx/texture_registry.h"
#include "input/input_frame.h"
#include "mission/commands.h"
#include "mission/script.h"
#include "platform/platform.h"
#include "render/canvas_renderer.h"
#include "render/gl_texture_backend.h"
#include "render/renderer.h"
#include "ui/ingame/hud.h"
#include "ui/ingame/hud_table.h"
#include "ui/text.h"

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
namespace ui = restta::ui;
namespace ingame = restta::ui::ingame;
namespace units = restta::game::units;

struct Options {
    std::string data;
    std::string out = "restta_hudshot.png";
    int max_frames = 30;
    int width = 1040;
    int height = 827;
    bool background = false;
    bool letterbox = false;
    std::string lang = "eng";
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
        else if (!std::strcmp(argv[i], "--width") && i + 1 < argc)
            o.width = std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "--height") && i + 1 < argc)
            o.height = std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "--letterbox"))
            o.letterbox = true;
        else if (!std::strcmp(argv[i], "--lang") && i + 1 < argc)
            o.lang = argv[++i];
        else
            rlog::warn("Unbekanntes Argument: %s", argv[i]);
    }
    if (o.data.empty()) {
        if (const char* env = std::getenv("RESTTA_DATA"); env && *env) o.data = env;
    }
    if (o.max_frames < 1) o.max_frames = 1;
    if (o.width < 320) o.width = 320;
    if (o.height < 240) o.height = 240;
    return o;
}

// TextRenderer, der nichts zeichnet (das Bild zeigt nur Rahmen und Knöpfe).
class NullText final : public ui::TextRenderer {
public:
    int width(ui::FontId, std::string_view) const override { return 0; }
    int line_height(ui::FontId) const override { return 0; }
    std::vector<std::string_view> wrap(ui::FontId, std::string_view text, float) const override { return {text}; }
    float draw(ui::Canvas&, std::string_view, float, float, const ui::TextStyle&) const override { return 0; }
    float draw_block(ui::Canvas&, std::string_view, const ui::RectF&, const ui::TextStyle&) const override { return 0; }
};

// Erfundenes Strike-Team: fünf Soldaten in den Plätzen 0 bis 4 mit fallender Gesundheit.
void make_team(units::UnitList& list) {
    for (int i = 0; i < 5; ++i) {
        units::Unit u;
        u.kind = units::UnitKind::Soldier;
        u.side = units::Side::Human;
        u.flags = units::UnitStrikeTeam;
        u.platoon_slot = i;
        u.label = std::string("Soldat") + static_cast<char>('A' + i);
        u.max_health = 1.0f;
        u.health = 1.0f - 0.2f * static_cast<float>(i);
        u.weapons[0].type = 1;
        u.weapons[0].ammo = 40;
        if (i == 0) {
            // w8-hud: Leutnant mit zweiter, leerer Waffe.
            u.flags |= units::UnitLeader;
            u.weapons[1].type = 2;
            u.weapons[1].ammo = 0;
        }
        list.add(u);
    }
}

// Klick über InputSampler auf den Knopf id (Drücken, dann Loslassen in zwei Ticks).
void click(ingame::Hud& hud, ingame::HudContext& ctx, int id, int width, int height) {
    const ui::Button* b = hud.button(id);
    if (!b) return;
    const ui::RectF r = b->screen_rect();
    restta::input::InputSampler sampler;
    sampler.set_view(width, height);
    sampler.set_cursor_area(restta::input::Rect{0, 0, width, height});
    pf::Event e;
    e.type = pf::EventType::MouseMove;
    e.x = static_cast<int>((r.x0 + r.x1) * 0.5f);
    e.y = static_cast<int>((r.y0 + r.y1) * 0.5f);
    sampler.on_event(e);
    e.type = pf::EventType::MouseDown;
    e.button = pf::MouseLeft;
    sampler.on_event(e);
    hud.tick_input(sampler.end_tick(1.0 / 30.0), ctx);
    e.type = pf::EventType::MouseUp;
    sampler.on_event(e);
    hud.tick_input(sampler.end_tick(1.0 / 30.0), ctx);
}

bool write_png(const std::string& out, const std::vector<uint8_t>& png) {
    const size_t slash = out.find_last_of("/\\");
    if (slash == std::string::npos) {
        files::FileSystem fs(pf::exe_dir());
        return fs.write_all(out, png);
    }
    files::FileSystem fs(out.substr(0, slash + 1));
    return fs.write_all(out.substr(slash + 1), png);
}

int finish(int code) {
    rlog::info("Ende, Exit %d", code);
    rlog::close();
    return code;
}

}  // namespace

int restta_main(int argc, char** argv) {
    rlog::open(pf::exe_dir() + "restta_hudshot.log");
    const Options opt = parse_args(argc, argv);
    rlog::info("restta_hudshot: --data %s --frames %d, Fläche %dx%d", opt.data.c_str(), opt.max_frames, opt.width,
               opt.height);
    if (opt.data.empty()) {
        rlog::error("Kein Spielordner: --data ORDNER oder RESTTA_DATA");
        return finish(2);
    }
    const files::FileSystem fs(opt.data);

    pf::WindowConfig wc;
    wc.width = opt.width;
    wc.height = opt.height;
    wc.title = "restta_hudshot";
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
    renderer.set_logical_size(opt.width, opt.height);
    render::GlTextureBackend gl_textures;
    gfx::TextureRegistry registry(fs, &gl_textures);
    renderer.set_texture_resolver([&registry](render::TextureId id) -> render::GlTextureRef {
        if (!registry.ensure_loaded(id)) return {};
        return {render::GlTextureBackend::gl_name(registry.backend_handle(id)), registry.has_mipmaps(id)};
    });
    renderer.set_texture_alpha_query([&registry](render::TextureId id) { return registry.is_alpha(id); });

    int code = 0;
    ingame::Hud hud;
    const restta::Status hs =
        hud.load(fs, [&registry](std::string_view path) { return registry.get_id(path); }, opt.width, opt.height);
    if (!hs) {
        rlog::error("HUD: %s", hs.error().c_str());
        code = 4;
    }
    // Schrift und Locale für Zielzeile und Beschriftung des Sprechkopfs (w7-hud-ton).
    ui::FontSet fonts;
    if (const restta::Status fst =
            fonts.load(fs, opt.lang, [&registry](std::string_view path) { return registry.get_id(path); });
        !fst)
        rlog::warn("Schrift: %s, Texte fehlen", fst.error().c_str());
    const auto language = restta::game_data::language_from_ext(opt.lang);
    auto locale = restta::game_data::load_locale(fs, language ? *language : restta::game_data::Language::English);
    if (locale) {
        const restta::game_data::LocaleTable* loc = &*locale;
        hud.set_locale([loc](int line) { return std::string(loc->line(line)); });
    } else {
        rlog::warn("Locale: %s", locale.error().c_str());
    }
    // Gesicht und Rang je Platz: Gesicht 2 + Platz, Rang = Platz (erfunden, sichtbar verschieden).
    hud.set_slot_portraits(
        [](const units::Unit& u) { return ingame::Hud::SlotPortrait{2 + u.platoon_slot, u.platoon_slot}; });
    hud.set_letterbox(opt.letterbox);

    // Stand: fünf Soldaten, Plätze 1 und 2 gewählt, Formationsleiste offen (Knopf f), Dialog läuft, Kompass gedreht.
    units::UnitList list;
    restta::game::EventQueue events;
    restta::mission::DirectCommandSink sink(list, &events);
    ingame::HudContext ctx{list, sink, events};
    restta::mission::MissionStatus status;
    status.level = "C1M1A";
    status.dialogue = "C1M1A_Dialogue_SS1";
    status.dialogue_number = 1;
    status.dialogue_def = restta::mission::DialogueDef{14, 65, 908, -1, -1, 0};  // SS1 (0x57a728)
    status.objective_line = 0x262;  // Ziel 1 von C1M1A (locale_get_string_offset(0x261, 1))
    make_team(list);
    // w8-hud: "call retrieval" am Leutnant (Platz 1) frei wie die Quelle der Integration (app/mission_systems.cpp).
    hud.set_special_commands([](const units::Unit& u) -> uint32_t {
        return u.has(units::UnitLeader) ? ingame::special_bit(ingame::SpecialCommand::CallRetrieval) : 0u;
    });
    if (code == 0) {
        hud.update(list, status);  // Vorrat gesehen (40 Schuss)
        // Munition des Leutnants: Gewehr auf 60 %, zweite Waffe leer (Leer-Symbol auf weapon_2).
        if (units::Unit* lt = list.find(1)) lt->weapons[0].ammo = 24;
        click(hud, ctx, ingame::kSlotButtonFirst, opt.width, opt.height);
        hud.update(list, status);
        list.select(list.find(2)->id);
        hud.update(list, status);
        click(hud, ctx, ingame::kFormationIconButton, opt.width, opt.height);
        hud.set_compass(0.6f);
        // Sprechkopf ganz eingeblendet (8 Takte), Zielzeile ausgeblinkt (30 Takte), Kinobalken ganz da (15 Takte).
        for (int i = 0; i < 40; ++i) hud.update(list, status);
        for (const std::string& l : hud.debug_lines()) rlog::info("hud| %s", l.c_str());
    }

    render::CanvasRenderer canvas(renderer);
    const NullText null_text;
    const ui::TextRenderer& text = fonts.loaded() ? static_cast<const ui::TextRenderer&>(fonts) : null_text;
    std::vector<uint8_t> rgb;
    int frame_count = 0;
    while (code == 0 && frame_count < opt.max_frames && window.pump()) {
        pf::Event e;
        while (window.poll_event(e)) {
        }
        renderer.begin_frame();
        canvas.begin_frame();
        hud.draw(canvas, text);
        renderer.end_frame();
        ++frame_count;
        if (frame_count == 1) {
            const render::FrameStats& st = renderer.stats();
            rlog::info("Bild 1: %u Polygone, %u Batches, %u abgelehnt", st.polygons, st.batches, st.rejected);
        }
        if (frame_count == opt.max_frames) rgb = renderer.read_logical_rgb();
        window.swap();
    }

    if (code == 0) {
        if (rgb.empty()) {
            rlog::error("Nur %d von %d Bildern gezeichnet, kein PNG", frame_count, opt.max_frames);
            code = 5;
        } else {
            const std::vector<uint8_t> png = restta::assets::encode_png_rgb(opt.width, opt.height, rgb);
            if (write_png(opt.out, png)) {
                rlog::info("%s geschrieben (%zu Byte) nach %d Bildern", opt.out.c_str(), png.size(), frame_count);
            } else {
                rlog::error("%s nicht geschrieben", opt.out.c_str());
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

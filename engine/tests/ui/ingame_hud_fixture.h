// Invented HUD, world and helpers of the ingame HUD tests (test_ingame_hud.cpp, test_ingame_hud_map.cpp).
#pragma once

#include "test.h"

#include "assets/b2d.h"
#include "game/events.h"
#include "game/units/unit.h"
#include "input/input_frame.h"
#include "input_feed.h"
#include "mission/commands.h"
#include "mission/script.h"
#include "ui/canvas.h"
#include "ui/ingame/hud.h"
#include "ui/ingame/hud_table.h"

#include <string>
#include <vector>

namespace restta::test_hud {

namespace units = game::units;
namespace ingame = ui::ingame;

// Kleine erfundene B2D-Datei mit den Rahmen, die das HUD braucht (Größen wie hud.b2d, wenige Knöpfe).
inline constexpr std::string_view kTestB2d =
    "; Blue Tongue 2D file\r\n"
    "[T0]\r\nF=\".\\a.ppm\"\r\nUId=1\r\n"
    "[F0]\r\nD=\"StrikeTeam\" 321 138\r\n"
    "B0=\"h1\" -1 1000 55 45 30 2 0 0 0.0 0.0 0.0 0.0\r\n"
    "B1=\"h2\" -1 1001 98 45 30 2 0 0 0.0 0.0 0.0 0.0\r\n"
    "B2=\"bg\" 1 0 32 0 185 138 0 0 0.0 0.0 0.5 0.5\r\n"
    "PB0=\"slot_2\" \"my_button\" 0 97 12 32 32\r\n"
    "PB1=\"group_1\" \"my_button\" 0 87 21 9 18\r\n"
    "PB2=\"f\" \"my_button\" 0 1 112 31 22\r\n"
    "PB3=\"slot_1\" \"my_button\" 0 54 12 32 32\r\n"
    "[F1]\r\nD=\"Command\" 89 332\r\n"
    "B0=\"bg\" 1 0 0 76 89 256 0 0 0.0 0.0 0.5 1.0\r\n"
    "PB0=\"command_1\" \"my_button\" 0 12 80 32 32\r\n"
    "PB1=\"command_2\" \"my_button\" 0 47 80 32 32\r\n"
    "PB2=\"command_3\" \"my_button\" 0 12 116 32 32\r\n"
    "PB3=\"command_4\" \"my_button\" 0 47 116 32 32\r\n"
    "[F2]\r\nD=\"UnitInfo\" 155 156\r\n"
    "B0=\"bg\" 1 0 5 12 150 144 0 0 0.0 0.0 0.5 0.5\r\n"
    "PB0=\"agg_4\" \"my_button\" 0 119 33 16 16\r\n"
    "PB1=\"agg_3\" \"my_button\" 0 131 53 16 16\r\n"
    "PB2=\"agg_1\" \"my_button\" 0 136 99 16 16\r\n"
    "PB3=\"agg_2\" \"my_button\" 0 138 75 16 16\r\n"
    "[F3]\r\nD=\"formation_panel\" 61 123\r\n"
    "PB0=\"form_1\" \"my_button\" 0 8 30 20 20\r\n"
    "PB1=\"form_2\" \"my_button\" 0 30 26 20 20\r\n"
    "[F4]\r\nD=\"my_button\" 32 96\r\n"
    "B0=\"n\" 1 100 0 0 32 32 0 0 0.5 0.2 0.125 0.125\r\n"
    "B1=\"p\" 1 101 0 32 32 32 0 0 0.5 0.2 0.125 0.125\r\n"
    "B2=\"h\" 1 102 0 64 32 32 0 0 0.5 0.2 0.125 0.125\r\n"
    "[F5]\r\nD=\"white32\" 32 32\r\nB0=\"w\" 1 0 0 0 32 32 0 0 0.0 0.0 1.0 1.0\r\n"
    "[F6]\r\nD=\"commands_std\" 409 70\r\n"
    "B0=\"move\" 1 0 1 3 32 32 0 0 0.0 0.0 1.0 1.0\r\n"
    "B1=\"stop\" 1 1 34 3 32 32 0 0 0.0 0.0 1.0 1.0\r\n"
    "[F7]\r\nD=\"GreyOutFrame\" 32 32\r\nB0=\"g\" 1 0 0 0 32 32 0 0 0.6 0.6 0.125 0.125\r\n"
    "[F8]\r\nD=\"health_small\" 30 2\r\nB0=\"hs\" 1 0 0 0 30 2 0 0 0.0 0.8 0.1 0.01\r\n"
    "[F9]\r\nD=\"InfoBar\" 301 11\r\nB0=\"ib\" 1 0 0 0 174 11 0 0 0.0 0.5 0.6 0.04\r\n"
    "[F10]\r\nD=\"agression_icon\" 36 77\r\n"
    "B0=\"a1\" 1 1 0 0 16 16 0 0 0.70 0.23 0.06 0.06\r\n"
    "B1=\"a0\" 1 0 0 20 16 16 0 0 0.78 0.23 0.06 0.06\r\n"
    "B2=\"a5\" 1 5 20 0 16 16 0 0 0.70 0.16 0.06 0.06\r\n";

// Erfundener Sprechkopf (Rahmen TalkingHeadPanel 264x78).
inline constexpr std::string_view kTestHead =
    "; Blue Tongue 2D file\r\n"
    "[T0]\r\nF=\"..\\Hud\\a.ppm\"\r\nUId=2\r\n"
    "[F0]\r\nD=\"TalkingHeadPanel\" 264 78\r\n"
    "B0=\"l\" 2 0 0 0 32 14 0 0 0.12 0.09 0.12 0.05\r\n"
    "B1=\"face\" 2 1 189 14 64 64 0 0 0.71 0.06 0.25 0.25\r\n";

inline constexpr ui::TextureId kTex = 7;

inline ui::TextureLookup test_textures() {
    return [](std::string_view) { return kTex; };
}

using Feed = test_ui::InputFeed;

// Erfundenes Strike-Team: Einheiten in den Plätzen 0 und 1, eine gegnerische Zielscheibe.
struct World {
    units::UnitList list;
    game::EventQueue events;
    mission::DirectCommandSink sink{list, &events};
    units::UnitId a = 0, b = 0, enemy = 0;
    mission::MissionStatus status;

    World() {
        units::Unit u;
        u.kind = units::UnitKind::Soldier;
        u.side = units::Side::Human;
        u.flags = units::UnitStrikeTeam;
        u.platoon_slot = 0;
        u.health = 0.5f;
        a = list.add(u);
        u.platoon_slot = 1;
        u.health = 1.0f;
        b = list.add(u);
        units::Unit t;
        t.kind = units::UnitKind::Structure;
        t.side = units::Side::Computer;
        t.flags = units::UnitNoSelect;
        enemy = list.add(t);
        status.level = "TEST";
    }
    ingame::HudContext ctx() { return ingame::HudContext{list, sink, events}; }
    int count(game::EventKind k) const {
        int n = 0;
        for (const game::GameEvent& e : events.events()) n += e.kind == k ? 1 : 0;
        return n;
    }
    const game::GameEvent* last(game::EventKind k) const {
        const game::GameEvent* r = nullptr;
        for (const game::GameEvent& e : events.events())
            if (e.kind == k) r = &e;
        return r;
    }
};

struct Built {
    assets::B2dDocument doc, head;
    ingame::Hud hud;
    explicit Built(int w = 640, int h = 480) {
        auto d = assets::parse_b2d(kTestB2d);
        REQUIRE(d.ok());
        doc = d.take();
        doc.path = "hud/hud.b2d";  // Texturpfade gelten relativ zum Ordner der Datei (B2dDocument::texture_path)
        auto t = assets::parse_b2d(kTestHead);
        REQUIRE(t.ok());
        head = t.take();
        head.path = "Common/TalkingHead.b2d";
        REQUIRE(hud.build({doc, &head}, test_textures(), w, h));
    }
};

inline ui::RectF rect_of(const ingame::Hud& hud, int id) {
    const ui::Button* b = hud.button(id);
    return b ? b->screen_rect() : ui::RectF{};
}

// Linksklick in die Mitte des Knopfs: Drücken in einem Tick, Loslassen im nächsten (wie click der Debug-Schnittstelle).
// Taste, die beim Klick gehalten wird.
enum class Modifier { None, Ctrl };

inline void click_button(ingame::Hud& hud, World& w, int id, Modifier mod = Modifier::None) {
    const bool ctrl = mod == Modifier::Ctrl;
    const ui::RectF r = rect_of(hud, id);
    Feed f;
    f.move(static_cast<int>((r.x0 + r.x1) / 2), static_cast<int>((r.y0 + r.y1) / 2));
    if (ctrl) f.key_down(platform::Key::LeftCtrl);
    f.press(platform::MouseLeft);
    ingame::HudContext ctx = w.ctx();
    hud.tick_input(f.frame(), ctx);
    f.release(platform::MouseLeft);
    if (ctrl) f.key_up(platform::Key::LeftCtrl);
    hud.tick_input(f.frame(), ctx);
}

// TextRenderer-Attrappe: zeichnet nichts, merkt sich die Texte.
class RecordingText final : public ui::TextRenderer {
public:
    struct Drawn {
        std::string text;
        float x, y;
        ui::FontId font;
        ui::Argb colour;
    };
    mutable std::vector<Drawn> drawn;
    int width(ui::FontId, std::string_view text) const override { return static_cast<int>(text.size()) * 6; }
    int line_height(ui::FontId) const override { return 10; }
    std::vector<std::string_view> wrap(ui::FontId, std::string_view text, float) const override { return {text}; }
    // NOLINTNEXTLINE(readability-function-size): the signature of ui::TextRenderer
    float draw(ui::Canvas&, std::string_view text, float x, float y, const ui::TextStyle& s) const override {
        drawn.push_back({std::string(text), x, y, s.font, s.colour});
        return static_cast<float>(text.size()) * 6;
    }
    float draw_block(ui::Canvas&, std::string_view, const ui::RectF&, const ui::TextStyle&) const override { return 0; }
};

}  // namespace restta::test_hud

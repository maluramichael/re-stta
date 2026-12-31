// Tests für ui/ingame/gestures.h: Klick wählt, Umschalt fügt hinzu, Rahmen, Rechtsklick gibt Move bzw. Attack, Drehen
// meldet CameraRotated, Klicks auf das HUD gehen an das HUD, Zeigermodus aus dem HUD.
#include "test.h"

#include "assets/b2d.h"
#include "game/events.h"
#include "game/turrets.h"
#include "game/units/unit.h"
#include "input/input_frame.h"
#include "input_feed.h"
#include "mission/commands.h"
#include "mission/script.h"
#include "ui/cursor.h"
#include "ui/ingame/gestures.h"
#include "ui/ingame/hover_cursor.h"
#include "ui/ingame/hud.h"
#include "ui/ingame/hud_table.h"

#include <cstdlib>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace restta {
namespace {

namespace units = game::units;
namespace ingame = ui::ingame;

// WorldPicker-Attrappe: jede Einheit steht an einem festen Bildschirmpunkt (Trefferradius 6 Pixel), der Boden liegt
// überall bei (x, y, 0).
class FakePicker final : public ingame::WorldPicker {
public:
    struct Spot {
        int x, y;
    };
    std::map<units::UnitId, Spot> spots;
    units::UnitId unit_at(int x, int y) const override {
        for (const auto& [id, s] : spots)
            if (std::abs(s.x - x) <= 6 && std::abs(s.y - y) <= 6) return id;
        return units::kNoUnit;
    }
    std::vector<units::UnitId> units_in_rect(const ui::RectF& r) const override {
        std::vector<units::UnitId> out;
        for (const auto& [id, s] : spots)
            if (r.contains(static_cast<float>(s.x), static_cast<float>(s.y))) out.push_back(id);
        return out;
    }
    std::optional<vec3> ground_at(int x, int y) const override {
        return vec3{static_cast<float>(x), static_cast<float>(y), 0.0f};
    }
};

// CommandSink-Attrappe: zeichnet auf und gibt an DirectCommandSink weiter.
class RecordingSink final : public mission::CommandSink {
public:
    RecordingSink(units::UnitList& list, game::EventQueue& events) : direct(list, &events) {}
    std::vector<mission::Command> issued;
    void issue(const mission::Command& cmd) override {
        issued.push_back(cmd);
        direct.issue(cmd);
    }
    mission::DirectCommandSink direct;
};

using Feed = test_ui::InputFeed;

struct Scene {
    units::UnitList list;
    game::EventQueue events;
    RecordingSink sink{list, events};
    FakePicker picker;
    ingame::MissionGestures gestures{picker};
    units::UnitId a = 0, b = 0, reid = 0, enemy = 0;

    Scene() {
        units::Unit u;
        u.kind = units::UnitKind::Soldier;
        u.side = units::Side::Human;
        u.flags = units::UnitStrikeTeam;
        u.platoon_slot = 0;
        a = list.add(u);
        u.platoon_slot = 1;
        b = list.add(u);
        units::Unit r;  // vom Skript gelenkt, nicht wählbar (Major Reid)
        r.side = units::Side::Human;
        r.flags = units::UnitScripted | units::UnitNoSelect;
        reid = list.add(r);
        units::Unit t;
        t.kind = units::UnitKind::Bug;
        t.side = units::Side::Computer;
        t.position = vec3{50, 60, 0};
        enemy = list.add(t);
        picker.spots[a] = {100, 100};
        picker.spots[b] = {140, 100};
        picker.spots[reid] = {200, 100};
        picker.spots[enemy] = {300, 300};
    }
    void tick(Feed& f) { gestures.tick(f.frame(), list, sink, events); }
    // Klick: Drücken in einem Tick, Loslassen im nächsten.
    void click(Feed& f, int x, int y, uint8_t button = platform::MouseLeft) {
        f.move(x, y);
        f.press(button);
        tick(f);
        f.release(button);
        tick(f);
    }
    int count(game::EventKind k) const {
        int n = 0;
        for (const game::GameEvent& e : events.events()) n += e.kind == k ? 1 : 0;
        return n;
    }
};

constexpr std::string_view kHudB2d =
    "; Blue Tongue 2D file\r\n"
    "[T0]\r\nF=\".\\a.ppm\"\r\nUId=1\r\n"
    "[F0]\r\nD=\"StrikeTeam\" 321 138\r\nPB0=\"slot_1\" \"my_button\" 0 54 12 32 32\r\n"
    "[F1]\r\nD=\"Command\" 89 332\r\nPB0=\"command_1\" \"my_button\" 0 12 80 32 32\r\n"
    "PB1=\"command_3\" \"my_button\" 0 12 116 32 32\r\n"
    "[F2]\r\nD=\"UnitInfo\" 155 156\r\nPB0=\"agg_1\" \"my_button\" 0 136 99 16 16\r\n"
    "[F3]\r\nD=\"formation_panel\" 61 123\r\nPB0=\"form_1\" \"my_button\" 0 8 30 20 20\r\n"
    "[F4]\r\nD=\"my_button\" 32 96\r\nB0=\"n\" 1 100 0 0 32 32 0 0 0.5 0.2 0.125 0.125\r\n";

}  // namespace

TEST("ui: ingame Gesten Klick wählt, Umschalt fügt hinzu") {
    Scene s;
    Feed f;
    s.click(f, 100, 100);
    CHECK(s.list.selected() == std::vector<units::UnitId>{s.a});
    CHECK_EQ(s.count(game::EventKind::SelectionChanged), 1);
    s.click(f, 141, 99);
    CHECK(s.list.selected() == std::vector<units::UnitId>{s.b});
    f.key_down(platform::Key::LeftShift);
    s.click(f, 100, 100);
    f.key_up(platform::Key::LeftShift);
    CHECK((s.list.selected() == std::vector<units::UnitId>{s.a, s.b}));
    CHECK_EQ(s.count(game::EventKind::SelectionChanged), 3);
    CHECK(s.sink.issued.empty());
    // Nicht wählbare eigene Einheit (Skript): kein Wechsel der Auswahl.
    s.list.clear_selection();
    s.click(f, 200, 100);
    CHECK(s.list.selected().empty());
}

TEST("ui: ingame Gesten Rahmen wählt mehrere") {
    Scene s;
    Feed f;
    f.move(90, 90);
    f.press(platform::MouseLeft);
    s.tick(f);
    f.move(150, 95);
    s.tick(f);
    f.move(210, 110);
    s.tick(f);
    REQUIRE(s.gestures.drag_rect().has_value());
    CHECK_NEAR(s.gestures.drag_rect()->x0, 90, 1e-6);
    CHECK_NEAR(s.gestures.drag_rect()->x1, 210, 1e-6);
    ui::RecordingCanvas canvas;
    s.gestures.draw(canvas);
    CHECK_EQ(canvas.quads().size(), size_t{4});
    f.release(platform::MouseLeft);
    s.tick(f);
    CHECK(!s.gestures.drag_rect().has_value());
    // a und b, nicht Reid (nicht wählbar) und nicht der Bug.
    CHECK((s.list.selected() == std::vector<units::UnitId>{s.a, s.b}));
    CHECK(s.sink.issued.empty());
    // Fläche bis 16 (0x55c568) ist ein Klick: 4 x 4 Pixel neben allen Einheiten mit Auswahl bewegt.
    f.move(400, 400);
    f.press(platform::MouseLeft);
    s.tick(f);
    f.move(404, 404);
    f.release(platform::MouseLeft);
    s.tick(f);
    REQUIRE(s.sink.issued.size() == 1);
    CHECK(s.sink.issued[0].kind == mission::CommandKind::Move);
    CHECK_NEAR(s.sink.issued[0].point.x, 404, 1e-6);
}

TEST("ui: ingame Gesten Rechtsklick gibt Move bzw. Attack") {
    Scene s;
    Feed f;
    // Ohne Auswahl kein Befehl.
    s.click(f, 400, 250, platform::MouseRight);
    CHECK(s.sink.issued.empty());
    s.click(f, 100, 100);
    s.click(f, 420, 260, platform::MouseRight);
    REQUIRE(s.sink.issued.size() == 1);
    CHECK(s.sink.issued[0].kind == mission::CommandKind::Move);
    CHECK(s.sink.issued[0].units.empty());  // an die Auswahl
    CHECK_NEAR(s.sink.issued[0].point.x, 420, 1e-6);
    CHECK_NEAR(s.sink.issued[0].point.y, 260, 1e-6);
    CHECK(s.list.find(s.a)->order.kind == units::OrderKind::Move);
    s.click(f, 302, 298, platform::MouseRight);
    REQUIRE(s.sink.issued.size() == 2);
    CHECK(s.sink.issued[1].kind == mission::CommandKind::Attack);
    CHECK_EQ(s.sink.issued[1].target, s.enemy);
    CHECK(s.list.find(s.a)->order.kind == units::OrderKind::Attack);
    CHECK_EQ(s.list.find(s.a)->order.target, s.enemy);
    // Linksklick auf den Gegner greift ebenso an (rect_click_apply_47f4d0).
    s.click(f, 300, 300);
    REQUIRE(s.sink.issued.size() == 3);
    CHECK(s.sink.issued[2].kind == mission::CommandKind::Attack);
}

TEST("ui: ingame Gesten Ctrl + click is an attack-move only with the setting on") {
    Scene s;
    Feed f;
    s.click(f, 100, 100);
    bool enabled = false;
    s.gestures.set_attack_move([&] { return enabled; });
    const auto ctrl_click = [&] {
        f.key_down(platform::Key::LeftCtrl);
        s.click(f, 420, 260);
        f.key_up(platform::Key::LeftCtrl);
        return s.sink.issued.back().attack_move;
    };
    CHECK(!ctrl_click());
    enabled = true;
    CHECK(ctrl_click());
    CHECK(s.list.find(s.a)->order.attack_move);
    s.click(f, 430, 260);
    CHECK(!s.sink.issued.back().attack_move);  // a plain click stays a move
    CHECK(!s.list.find(s.a)->order.attack_move);
}

TEST("ui: ingame Gesten Linksklick auf ein bedienbares Tor bedient es, ein verschlossenes greift an") {
    Scene s;
    Feed f;
    units::Unit d;  // Tor des Gegners (Computer), nicht wählbar
    d.kind = units::UnitKind::Object;
    d.side = units::Side::Computer;
    d.flags = units::UnitNoSelect;
    const units::UnitId door = s.list.add(d);
    s.picker.spots[door] = {400, 100};
    s.click(f, 100, 100);  // Auswahl
    s.click(f, 400, 100);  // Tor noch nicht bedienbar: wie jedes Ziel des Gegners ein Angriff
    REQUIRE(s.sink.issued.size() == 1);
    CHECK(s.sink.issued[0].kind == mission::CommandKind::Attack);
    CHECK_EQ(s.count(game::EventKind::UnitUsed), 0);
    s.list.find(door)->flags |= units::UnitUsable;
    s.click(f, 400, 100);  // 0x24f meldet Modus 4: 0x22f an das Tor, kein Befehl an die Auswahl
    REQUIRE(s.sink.issued.size() == 2);
    CHECK(s.sink.issued[1].kind == mission::CommandKind::Use);
    CHECK_EQ(s.sink.issued[1].target, door);
    CHECK_EQ(s.count(game::EventKind::UnitUsed), 1);
    CHECK(s.list.find(s.a)->order.kind == units::OrderKind::Attack);  // unverändert vom ersten Klick
    // Auch ohne Auswahl bedient der Klick das Tor.
    s.list.clear_selection();
    s.click(f, 400, 100);
    REQUIRE(s.sink.issued.size() == 3);
    CHECK_EQ(s.count(game::EventKind::UnitUsed), 2);
}

TEST("ui: cursor promises what the left click does") {
    Scene s;
    Feed f;
    units::Unit t;
    t.type = game::kTwin50Type;
    t.kind = units::UnitKind::Object;
    t.side = units::Side::Human;
    t.flags = units::UnitNoSelect | units::UnitUsable;
    const units::UnitId gun = s.list.add(t);
    s.picker.spots[gun] = {400, 100};
    const auto shape = [&](int x, int y) {
        return ingame::hover_cursor_shape(ingame::hover_target(s.list, s.picker, {x, y}));
    };
    const auto clicked = [&](int x, int y) {
        const size_t before = s.sink.issued.size();
        s.click(f, x, y);
        return s.sink.issued.size() > before ? std::optional(s.sink.issued.back().kind) : std::nullopt;
    };
    // Nothing selected: only the gun answers with a command.
    CHECK_EQ(shape(400, 100), ui::kCursorHand);
    CHECK(clicked(400, 100) == mission::CommandKind::Use);
    CHECK_EQ(shape(300, 300), ui::kCursorDefault);
    CHECK(!clicked(300, 300));
    CHECK_EQ(shape(500, 400), ui::kCursorDefault);
    CHECK(!clicked(500, 400));
    CHECK_EQ(shape(200, 100), ui::kCursorSelectBlocked);
    CHECK(!clicked(200, 100));
    CHECK_EQ(shape(100, 100), ui::kCursorSelect);
    CHECK(!clicked(100, 100));
    REQUIRE(s.list.selected() == std::vector<units::UnitId>{s.a});
    // With a selection.
    CHECK_EQ(shape(400, 100), ui::kCursorHand);
    CHECK(clicked(400, 100) == mission::CommandKind::Use);
    CHECK_EQ(shape(300, 300), ui::kCursorAttack);
    CHECK(clicked(300, 300) == mission::CommandKind::Attack);
    CHECK_EQ(shape(500, 400), ui::kCursorMove);
    CHECK(clicked(500, 400) == mission::CommandKind::Move);
    CHECK_EQ(shape(200, 100), ui::kCursorMove);
    CHECK(clicked(200, 100) == mission::CommandKind::Move);
    // A gun that is taken (game/turrets.cpp clears the flag) is no longer offered.
    s.list.find(gun)->flags &= ~static_cast<uint32_t>(units::UnitUsable);
    CHECK_EQ(shape(400, 100), ui::kCursorMove);
    CHECK(clicked(400, 100) == mission::CommandKind::Move);
}

TEST("ui: ingame Gesten Drehen meldet CameraRotated und gibt keinen Befehl") {
    Scene s;
    Feed f;
    s.click(f, 100, 100);
    f.move(320, 240);
    f.press(platform::MouseRight);
    s.tick(f);
    for (int i = 1; i <= 10; ++i) {
        f.move_with_delta(320 + 12 * i, 240);
        s.tick(f);
    }
    CHECK(s.gestures.rotating());
    f.release(platform::MouseRight);
    s.tick(f);
    CHECK_EQ(s.count(game::EventKind::CameraRotated), 1);  // einmal je Ziehen
    CHECK(s.sink.issued.empty());
    CHECK(!s.gestures.rotating());
    // Ein zweites Ziehen meldet wieder.
    f.press(platform::MouseRight);
    s.tick(f);
    f.move_with_delta(f.x + 20, f.y + 5);
    s.tick(f);
    f.release(platform::MouseRight);
    s.tick(f);
    CHECK_EQ(s.count(game::EventKind::CameraRotated), 2);
}

TEST("ui: ingame Gesten Klicks auf das HUD gehen an das HUD") {
    Scene s;
    auto doc = assets::parse_b2d(kHudB2d);
    REQUIRE(doc.ok());
    doc->path = "hud/hud.b2d";
    ingame::Hud hud;
    REQUIRE(hud.build({*doc}, [](std::string_view) { return ui::TextureId{3}; }, 640, 480));
    s.gestures.set_hud(&hud);
    const mission::MissionStatus status;
    Feed f;
    s.click(f, 100, 100);  // a wählen
    hud.update(s.list, status);
    // Rechtsklick und Linksklick auf die Leiste StrikeTeam (rechts unten): kein Befehl, keine Auswahländerung.
    const int changes = s.count(game::EventKind::SelectionChanged);
    s.click(f, 630, 470, platform::MouseRight);
    s.click(f, 630, 470);
    CHECK(s.sink.issued.empty());
    CHECK_EQ(s.count(game::EventKind::SelectionChanged), changes);
    // Move-Knopf des HUD, dann Linksklick auf den Boden: Move dorthin.
    const ui::RectF r = hud.button(ingame::kCommandButtonFirst)->screen_rect();
    ingame::HudContext ctx{s.list, s.sink, s.events};
    f.move(static_cast<int>(r.x0) + 5, static_cast<int>(r.y0) + 5);
    f.press(platform::MouseLeft);
    const input::InputFrame down = f.frame();
    hud.tick_input(down, ctx);
    s.gestures.tick(down, s.list, s.sink, s.events);
    f.release(platform::MouseLeft);
    const input::InputFrame up = f.frame();
    hud.tick_input(up, ctx);
    s.gestures.tick(up, s.list, s.sink, s.events);
    CHECK(hud.pending() == ingame::PendingCommand::Move);
    CHECK(s.sink.issued.empty());
    s.click(f, 500, 200);
    REQUIRE(s.sink.issued.size() == 1);
    CHECK(s.sink.issued[0].kind == mission::CommandKind::Move);
    CHECK_NEAR(s.sink.issued[0].point.x, 500, 1e-6);
    CHECK(hud.pending() == ingame::PendingCommand::None);
    CHECK(hud.last_command().find("linksklick") != std::string::npos);
    // Attack-Knopf, dann Rechtsklick: bricht ab.
    const ui::RectF ra = hud.button(ingame::kCommandButtonFirst + 2)->screen_rect();
    f.move(static_cast<int>(ra.x0) + 5, static_cast<int>(ra.y0) + 5);
    f.press(platform::MouseLeft);
    hud.tick_input(f.frame(), ctx);
    f.release(platform::MouseLeft);
    hud.tick_input(f.frame(), ctx);
    CHECK(hud.pending() == ingame::PendingCommand::Attack);
    s.click(f, 500, 200, platform::MouseRight);
    CHECK(hud.pending() == ingame::PendingCommand::None);
    CHECK_EQ(s.sink.issued.size(), size_t{1});
}

TEST("ui: ingame Gesten the middle button arms Artillery, the click gives the point") {
    Scene s;
    const std::string doc_text = std::string(kHudB2d).replace(std::string(kHudB2d).find("PB1=\"command_3\""), 0,
                                                              "PB2=\"command_14\" \"my_button\" 0 12 259 32 32\r\n");
    auto doc = assets::parse_b2d(doc_text);
    REQUIRE(doc.ok());
    doc->path = "hud/hud.b2d";
    ingame::Hud hud;
    REQUIRE(hud.build({*doc}, [](std::string_view) { return ui::TextureId{3}; }, 640, 480));
    uint32_t offered = 0;
    hud.set_special_commands([&offered](const units::Unit&) { return offered; });
    s.gestures.set_hud(&hud);
    const mission::MissionStatus status;
    Feed f;
    s.click(f, 100, 100);
    hud.update(s.list, status);
    s.click(f, 500, 200, platform::MouseMiddle);  // nobody has a launcher in hand
    CHECK(hud.pending() == ingame::PendingCommand::None);
    offered = ingame::special_bit(ingame::SpecialCommand::Artillery);
    hud.update(s.list, status);
    s.click(f, 20, 300, platform::MouseMiddle);  // over the HUD (0x47e910 asks for that first)
    CHECK(hud.pending() == ingame::PendingCommand::None);
    s.click(f, 500, 200, platform::MouseMiddle);
    REQUIRE(hud.pending() == ingame::PendingCommand::Special);
    CHECK(hud.pending_special() == ingame::SpecialCommand::Artillery);
    s.click(f, 500, 200);
    CHECK(hud.pending() == ingame::PendingCommand::None);
    const game::GameEvent& e = s.events.events().back();
    CHECK(e.kind == game::EventKind::SpecialCommand);
    CHECK_EQ(e.a, static_cast<int32_t>(ingame::SpecialCommand::Artillery));
    CHECK_EQ(e.other, units::kNoUnit);
    CHECK_NEAR(e.pos.x, 500, 1e-6);
    CHECK(s.sink.issued.empty());
}

TEST("ui: ingame Gesten Sonderbefehl: der Linksklick nach der Taste gibt das Ziel, der Rechtsklick bricht ab") {
    Scene s;
    const std::string doc_text = std::string(kHudB2d).replace(std::string(kHudB2d).find("PB1=\"command_3\""), 0,
                                                              "PB2=\"command_14\" \"my_button\" 0 12 259 32 32\r\n"
                                                              "PB3=\"command_15\" \"my_button\" 0 47 259 32 32\r\n");
    auto doc = assets::parse_b2d(doc_text);
    REQUIRE(doc.ok());
    doc->path = "hud/hud.b2d";
    ingame::Hud hud;
    REQUIRE(hud.build({*doc}, [](std::string_view) { return ui::TextureId{3}; }, 640, 480));
    hud.set_special_commands([](const units::Unit&) -> uint32_t {
        return ingame::special_bit(ingame::SpecialCommand::Heal) |
               ingame::special_bit(ingame::SpecialCommand::LayMines);
    });
    s.gestures.set_hud(&hud);
    const mission::MissionStatus status;
    Feed f;
    s.click(f, 100, 100);  // a wählen
    hud.update(s.list, status);
    ingame::HudContext ctx{s.list, s.sink, s.events};
    input::ActionEvent heal;
    heal.action = input::Action::HudCommand;  // Taste H: 0x727(0, 0)
    REQUIRE(hud.on_action(heal, ctx));
    CHECK(hud.pending() == ingame::PendingCommand::Special);
    // Linksklick auf b: Ereignis mit Ziel b, kein Move-Befehl.
    s.picker.spots[s.b] = {400, 300};  // außerhalb der HUD-Rahmen (UnitInfo deckt links oben ab)
    s.click(f, 400, 300);
    CHECK(hud.pending() == ingame::PendingCommand::None);
    CHECK(s.sink.issued.empty());
    int found = 0;
    for (const game::GameEvent& e : s.events.events())
        if (e.kind == game::EventKind::SpecialCommand && e.a == static_cast<int32_t>(ingame::SpecialCommand::Heal) &&
            e.other == s.b)
            ++found;
    CHECK_EQ(found, 1);
    CHECK_EQ(s.list.selected().size(), size_t{1});  // der Klick wählte b nicht
    // Heal ohne Einheit unter dem Zeiger: der Klick ist verbraucht, der Modus bleibt, es gibt keinen Move.
    REQUIRE(hud.on_action(heal, ctx));
    s.click(f, 500, 200);
    CHECK(hud.pending() == ingame::PendingCommand::Special);
    CHECK(s.sink.issued.empty());
    // Rechtsklick bricht ab, ohne Befehl.
    s.click(f, 500, 200, platform::MouseRight);
    CHECK(hud.pending() == ingame::PendingCommand::None);
    CHECK(s.sink.issued.empty());
    // LayMines (Index 6) nimmt den Boden.
    input::ActionEvent mines;
    mines.action = input::Action::HudCommand;
    mines.b = 6;
    REQUIRE(hud.on_action(mines, ctx));
    s.click(f, 500, 200);
    CHECK(hud.pending() == ingame::PendingCommand::None);
    CHECK(s.sink.issued.empty());
}

TEST("ui: ingame Gesten COM7 sets waypoints by left clicks on the world, also on a unit") {
    Scene s;
    std::string b2d(kHudB2d);  // add COM7 to the command frame
    b2d.insert(b2d.find("[F2]"), "PB2=\"command_7\" \"my_button\" 0 8 152 32 32\r\n");
    auto doc = assets::parse_b2d(b2d);
    REQUIRE(doc.ok());
    doc->path = "hud/hud.b2d";
    ingame::Hud hud;
    REQUIRE(hud.build({*doc}, [](std::string_view) { return ui::TextureId{3}; }, 640, 480));
    s.gestures.set_hud(&hud);
    Feed f;
    s.click(f, 100, 100);  // a
    ingame::HudContext ctx{s.list, s.sink, s.events};
    input::ActionEvent e;
    e.action = input::Action::HudCommand;
    e.a = 1;
    e.b = static_cast<int>(ingame::StdCommand::AssignWaypoints);
    hud.update(s.list, mission::MissionStatus{});
    CHECK(hud.on_action(e, ctx));
    REQUIRE(hud.pending() == ingame::PendingCommand::Waypoints);
    s.click(f, 400, 200);
    CHECK_EQ(hud.waypoints().size(), size_t{1});
    s.picker.spots[s.b] = {240, 200};  // out from under the unit panel
    s.click(f, 240, 200);              // on soldier b: a point, no selection change
    CHECK_EQ(hud.waypoints().size(), size_t{2});
    s.click(f, 300, 300);  // on the bug: a point, no attack
    CHECK_EQ(hud.waypoints().size(), size_t{3});
    CHECK(s.sink.issued.empty());
    CHECK(s.list.selected() == std::vector<units::UnitId>{s.a});
    s.click(f, 500, 200, platform::MouseRight);
    CHECK(hud.pending() == ingame::PendingCommand::None);
}

}  // namespace restta

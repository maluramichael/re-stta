// Tests der Widget-Bäume für die Debug-Schnittstelle (ui/debug_ui.h): Auflisten mit Namen und Wurzelkoordinaten,
// Auflösen von Name und Kennung zur Mitte mit den Bedingungen eines echten Klicks.
#include "../test.h"

#include "ui/button.h"
#include "ui/debug_ui.h"
#include "ui/frame_widget.h"

#include <memory>
#include <string>
#include <vector>

using namespace restta;
using ui::RectF;

namespace {

// Ein Bildschirm wie im Front End: Rahmen "SelectOption" bei (400, 300) mit drei Knöpfen, darüber ein Deckel.
struct Tree {
    ui::UiRoot root;
    ui::FrameWidget* frame = nullptr;
    ui::Button* training = nullptr;
    ui::Button* hidden = nullptr;
    ui::Button* off = nullptr;
    ui::Button* covered = nullptr;
    ui::Button* half = nullptr;

    Tree() {
        auto f = std::make_unique<ui::FrameWidget>(RectF::xywh(400, 300, 240, 180), std::vector<ui::FrameBox>{}, 240.0f,
                                                   180.0f);
        f->set_frame_name("SelectOption");
        frame = &root.add(std::move(f));
        training = &button(*frame, RectF::xywh(10, 20, 40, 16), 0x05, "Training");
        hidden = &button(*frame, RectF::xywh(10, 40, 40, 16), 0x01, "NewGame");
        hidden->set_visible(false);
        off = &button(*frame, RectF::xywh(10, 60, 40, 16), 0x00, "ContinueGame");
        off->enabled = false;
        covered = &button(*frame, RectF::xywh(100, 20, 40, 16), 0x04, "ExitGame");
        half = &button(*frame, RectF::xywh(100, 60, 40, 20), 0x03, "GameOptions");
        // Deckel über ExitGame ganz und über der Mitte von GameOptions (oberstes Kind, wird zuerst getroffen).
        root.add(std::make_unique<ui::Button>(RectF::xywh(495, 315, 50, 30), -1));
        root.add(std::make_unique<ui::Button>(RectF::xywh(500, 360, 50, 12), -1));
    }

    static ui::Button& button(ui::Widget& parent, const RectF& r, int id, const char* name) {
        auto b = std::make_unique<ui::Button>(r, id);
        b->set_control_name(name);
        return parent.add(std::move(b));
    }
};

// Zustand der Ebene: nimmt Eingabe, ohne Eingabe (Ladebildschirm) oder Bildschirm schließt (mit Eingabe).
enum class LayerState { Input, NoInput, Closing };

std::vector<ui::DebugLayer> one_layer(const ui::UiRoot& root, LayerState state = LayerState::Input) {
    ui::DebugLayer l;
    l.title = "Front End 0x23 MainMenuScreen";
    l.root = &root;
    l.input = state != LayerState::NoInput;
    l.closing = state == LayerState::Closing;
    return {l};
}

}  // namespace

TEST("ui: debug_nodes listet Typ, Name, Wurzelrechteck, sichtbar und aktiv") {
    Tree t;
    const std::vector<ui::DebugNode> nodes = ui::debug_nodes(t.root);
    REQUIRE(nodes.size() == 8);
    CHECK_EQ(nodes[0].type, std::string("FrameWidget"));
    CHECK_EQ(nodes[0].name, std::string("SelectOption"));
    CHECK_EQ(nodes[0].depth, 0);
    CHECK_EQ(nodes[1].type, std::string("Button"));
    CHECK_EQ(nodes[1].name, std::string("Training"));
    CHECK_EQ(nodes[1].id, 0x05);
    CHECK_EQ(nodes[1].depth, 1);
    CHECK(nodes[1].rect == RectF::xywh(410, 320, 40, 16));  // Rahmen + Knopf
    CHECK(nodes[1].visible && nodes[1].enabled);
    CHECK_EQ(nodes[1].state, std::string("normal"));
    CHECK(!nodes[2].visible);
    CHECK(!nodes[3].enabled);
    // Unsichtbarer Elter macht die Kinder unsichtbar, inaktiver inaktiv.
    t.frame->enabled = false;
    for (const ui::DebugNode& n : ui::debug_nodes(t.root))
        if (n.depth == 1) CHECK(!n.enabled);
    t.frame->enabled = true;
    t.frame->set_visible(false);
    for (const ui::DebugNode& n : ui::debug_nodes(t.root))
        if (n.depth == 1) CHECK(!n.visible);
}

TEST("ui: resolve_click Name und Kennung zur Mitte") {
    const Tree t;
    const auto layers = one_layer(t.root);
    const ui::ClickPoint a = ui::resolve_click(layers, "training");  // ohne Groß-/Kleinschreibung
    REQUIRE(a.ok);
    CHECK_EQ(a.x, 430);  // 410 + 40 / 2
    CHECK_EQ(a.y, 328);  // 320 + 16 / 2
    CHECK(a.widget == t.training);
    CHECK(t.root.hit_test(static_cast<float>(a.x), static_cast<float>(a.y)) == t.training);
    const ui::ClickPoint b = ui::resolve_click(layers, "0x5");
    REQUIRE(b.ok);
    CHECK(b.widget == t.training);
    CHECK(ui::resolve_click(layers, "5").ok);
}

TEST("ui: resolve_click Fehler ohne Klickpunkt") {
    const Tree t;
    const auto layers = one_layer(t.root);
    const auto err = [&](const char* target) { return ui::resolve_click(layers, target).error; };
    CHECK(!ui::resolve_click(layers, "Gibtsnicht").ok);
    CHECK(err("Gibtsnicht").find("nicht gefunden") != std::string::npos);
    CHECK(err("NewGame").find("unsichtbar") != std::string::npos);
    CHECK(err("ContinueGame").find("inaktiv") != std::string::npos);
    CHECK(err("ExitGame").find("verdeckt") != std::string::npos);
    CHECK(err("SelectOption").find("nicht anklickbar") != std::string::npos);  // Rahmen trifft nie
    CHECK(err("0x99").find("nicht gefunden") != std::string::npos);
    // Ebene ohne Eingabe bzw. Bildschirm schließt.
    CHECK(ui::resolve_click(one_layer(t.root, LayerState::NoInput), "Training").error.find("ohne Eingabe") !=
          std::string::npos);
    CHECK(ui::resolve_click(one_layer(t.root, LayerState::Closing), "Training").error.find("schließt") !=
          std::string::npos);
}

TEST("ui: resolve_click weicht einer verdeckten Mitte aus") {
    const Tree t;
    const auto layers = one_layer(t.root);
    // GameOptions (500,360 40x20): Mitte 520,370 liegt unter dem zweiten Deckel (500,360 50x12), ab y 372 frei.
    const ui::ClickPoint p = ui::resolve_click(layers, "GameOptions");
    REQUIRE(p.ok);
    CHECK(p.widget == t.half);
    CHECK(p.y >= 372);
    CHECK(t.root.hit_test(static_cast<float>(p.x), static_cast<float>(p.y)) == t.half);
}

TEST("ui: resolve_click nimmt das erste klickbare Widget über alle Ebenen") {
    // Oberste Ebene ohne Eingabe (Ladebildschirm) hat denselben Namen; geklickt wird auf der Ebene mit Eingabe.
    const Tree top;
    const Tree below;
    std::vector<ui::DebugLayer> layers = one_layer(top.root, LayerState::NoInput);
    layers.push_back(one_layer(below.root, LayerState::Input)[0]);
    const ui::ClickPoint p = ui::resolve_click(layers, "Training");
    REQUIRE(p.ok);
    CHECK_EQ(p.layer, size_t{1});
    CHECK(p.widget == below.training);
}

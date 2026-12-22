// Tests für ui/button.h: Klick beim Loslassen, Klickverzögerung, Zustandsbilder über RecordingCanvas.
#include "../test.h"

#include <memory>
#include <vector>

#include "input/input_frame.h"
#include "ui/button.h"

using namespace restta;
using restta::platform::Event;
using restta::platform::EventType;

namespace {

struct Feed {
    input::InputSampler sampler;
    int x = 0, y = 0;

    void move(int nx, int ny) {
        x = nx;
        y = ny;
        Event e;
        e.type = EventType::MouseMove;
        e.x = nx;
        e.y = ny;
        sampler.on_event(e);
    }
    void left(bool down) {
        Event e;
        e.type = down ? EventType::MouseDown : EventType::MouseUp;
        e.x = x;
        e.y = y;
        e.button = platform::MouseLeft;
        sampler.on_event(e);
    }
    void window_focus_lost() {
        Event e;
        e.type = EventType::FocusLost;
        sampler.on_event(e);
    }
    input::InputFrame frame() { return sampler.end_tick(1.0 / 30.0); }
};

// Meldungen an den Bildschirm; UiEvent::Pointer (0x82e, je Takt Art 4 und als Fokus Art 3) getrennt gezählt.
struct Events {
    std::vector<ui::UiEvent> list;
    std::vector<ui::PointerKind> pointers;
    void attach(ui::UiRoot& root) {
        root.on_event = [this](const ui::WidgetEvent& e) {
            if (e.type == ui::UiEvent::Pointer) {
                pointers.push_back(e.pointer);
            } else {
                list.push_back(e.type);
            }
        };
    }
    int count(ui::UiEvent t) const {
        int n = 0;
        for (const ui::UiEvent e : list) n += e == t ? 1 : 0;
        return n;
    }
};

// Drei Bilder wie ein B2D-Knopfrahmen (Boxen 100, 101, 102 untereinander in einer Textur).
const ui::ButtonImage kNormal{11, ui::RectF{0.5f, 0.0f, 0.65625f, 0.15625f}, 40, 40};
const ui::ButtonImage kPressed{11, ui::RectF{0.5f, 0.34375f, 0.65625f, 0.5f}, 40, 40};
const ui::ButtonImage kHover{11, ui::RectF{0.5f, 0.171875f, 0.65625f, 0.328125f}, 40, 40};

ui::Button& add_button(ui::UiRoot& root, ui::ButtonMode mode = ui::ButtonMode::ClickOnRelease) {
    ui::Button& b = root.emplace<ui::Button>(ui::RectF::xywh(100, 100, 40, 40), 7, mode);
    b.set_image(ui::ButtonState::Normal, kNormal);
    b.set_image(ui::ButtonState::Pressed, kPressed);
    b.set_image(ui::ButtonState::Hover, kHover);
    return b;
}

ui::DrawCall only_quad(const ui::UiRoot& root) {
    ui::RecordingCanvas c;
    root.draw(c);
    const std::vector<ui::DrawCall> q = c.quads();
    if (q.size() != 1) return ui::DrawCall{};
    return q[0];
}

}  // namespace

TEST("ui: Knopf klickt beim Loslassen über sich (B2D-Knopf, ohne Verzögerung)") {
    ui::UiRoot root;
    Events ev;
    ev.attach(root);
    ui::Button& b = add_button(root);
    Feed in;
    in.move(110, 110);
    root.update(in.frame());
    CHECK(b.state() == ui::ButtonState::Hover);
    CHECK(ev.list == std::vector<ui::UiEvent>{ui::UiEvent::HoverBegin});
    ev.list.clear();

    in.left(true);
    root.update(in.frame());
    CHECK(b.state() == ui::ButtonState::Pressed);
    CHECK(root.focus() == &b);  // Fokus fängt den Zeiger (0x405890)
    const std::vector<ui::UiEvent> press = {ui::UiEvent::PressBegin, ui::UiEvent::HoverEnd, ui::UiEvent::FocusGained};
    CHECK(ev.list == press);
    ev.list.clear();

    ev.pointers.clear();
    for (int i = 0; i < 5; ++i) root.update(in.frame());  // gehalten: kein Klick
    CHECK_EQ(ev.count(ui::UiEvent::Click), 0);
    // Der gefangene Knopf gibt je Takt Art 4 und Art 3 als 0x82e an den Bildschirm weiter (0x405f63).
    REQUIRE(ev.pointers.size() == 10u);
    CHECK(ev.pointers[0] == ui::PointerKind::Move);
    CHECK(ev.pointers[1] == ui::PointerKind::Keys);
    ev.list.clear();

    in.left(false);
    root.update(in.frame());
    const std::vector<ui::UiEvent> release = {ui::UiEvent::HoverBegin, ui::UiEvent::PressEnd, ui::UiEvent::FocusLost,
                                              ui::UiEvent::Click};
    CHECK(ev.list == release);
    CHECK(b.state() == ui::ButtonState::Hover);
    CHECK(root.focus() == nullptr);
    CHECK_EQ(b.click_delay(), 0);
}

TEST("ui: Knopf ohne Klick beim Loslassen daneben") {
    ui::UiRoot root;
    Events ev;
    ev.attach(root);
    ui::Button& b = add_button(root);
    Feed in;
    in.move(110, 110);
    in.left(true);
    root.update(in.frame());
    CHECK(b.state() == ui::ButtonState::Pressed);
    in.move(300, 300);  // Verlassen: bleibt gedrückt und gefangen (ohne Flag 0x400)
    root.update(in.frame());
    CHECK(b.state() == ui::ButtonState::Pressed);
    CHECK(root.focus() == &b);
    in.move(110, 110);  // zurück: Hover-Betreten ändert den gedrückten Zustand nicht
    root.update(in.frame());
    CHECK(b.state() == ui::ButtonState::Pressed);
    in.move(300, 300);
    in.left(false);
    root.update(in.frame());
    CHECK_EQ(ev.count(ui::UiEvent::Click), 0);
    CHECK(b.state() == ui::ButtonState::Normal);
    CHECK(root.focus() == nullptr);
}

TEST("ui: Knopf Tipper innerhalb eines Takts klickt") {
    ui::UiRoot root;
    Events ev;
    ev.attach(root);
    const ui::Button& b = add_button(root);
    Feed in;
    in.move(110, 110);
    in.left(true);
    in.left(false);
    root.update(in.frame());
    CHECK_EQ(ev.count(ui::UiEvent::Click), 1);
    CHECK(b.state() == ui::ButtonState::Hover);
    // Loslassen über einem Knopf, der nicht gedrückt war: nichts.
    ui::UiRoot root2;
    Events ev2;
    ev2.attach(root2);
    add_button(root2);
    Feed in2;
    in2.move(300, 300);
    in2.left(true);
    root2.update(in2.frame());
    in2.move(110, 110);
    in2.left(false);
    root2.update(in2.frame());
    CHECK_EQ(ev2.count(ui::UiEvent::Click), 0);
}

TEST("ui: Knopf mit Verzögerung klickt nach N Takten (0x40654a)") {
    ui::UiRoot root;
    Events ev;
    ev.attach(root);
    ui::Button& b = add_button(root, ui::ButtonMode::ClickAfterDelay);
    CHECK_EQ(b.click_delay(), ui::Button::kDelayedClickTicks);
    CHECK_EQ(ui::Button::kDelayedClickTicks, 2);
    Feed in;
    in.move(110, 110);
    root.update(in.frame());
    in.left(true);
    root.update(in.frame());  // Takt T: Drücken, Ziel T + 2
    CHECK(b.click_pending());
    CHECK(b.state() == ui::ButtonState::Pressed);
    CHECK(root.focus() == nullptr);  // Flag 8: kein Fokus
    CHECK_EQ(ev.count(ui::UiEvent::Click), 0);
    in.left(false);
    root.update(in.frame());  // T + 1
    CHECK_EQ(ev.count(ui::UiEvent::Click), 0);
    root.update(in.frame());  // T + 2
    CHECK_EQ(ev.count(ui::UiEvent::Click), 1);
    CHECK(!b.click_pending());
    CHECK(b.state() == ui::ButtonState::Hover);  // Zeiger noch darüber (hit_test_node_404540)
    for (int i = 0; i < 5; ++i) root.update(in.frame());
    CHECK_EQ(ev.count(ui::UiEvent::Click), 1);

    // Andere Verzögerung, Zeiger beim Auslösen woanders: Normalzustand.
    b.set_click_delay(5);
    in.left(true);
    root.update(in.frame());
    const uint32_t start = root.ticks();
    in.left(false);
    in.move(400, 400);
    while (ev.count(ui::UiEvent::Click) == 1 && root.ticks() < start + 20) root.update(in.frame());
    CHECK_EQ(root.ticks(), start + 5);
    CHECK(b.state() == ui::ButtonState::Normal);
}

TEST("ui: Knopf Bild je Zustand") {
    ui::UiRoot root;
    ui::Button& b = add_button(root);
    b.tint = 0xffc0c0c0;
    Feed in;
    in.move(300, 300);
    root.update(in.frame());
    ui::DrawCall q = only_quad(root);
    CHECK_EQ(q.texture, 11u);
    CHECK(q.uv == kNormal.uv);
    CHECK(q.dst == ui::RectF::xywh(100, 100, 40, 40));
    CHECK_EQ(q.colour, 0xffc0c0c0u);

    in.move(110, 110);
    root.update(in.frame());
    REQUIRE(b.state() == ui::ButtonState::Hover);
    q = only_quad(root);
    CHECK(q.uv == kHover.uv);  // Box 102
    CHECK_EQ(q.colour, 0xffc0c0c0u);

    in.left(true);
    root.update(in.frame());
    REQUIRE(b.state() == ui::ButtonState::Pressed);
    q = only_quad(root);
    CHECK(q.uv == kPressed.uv);  // Box 101

    // Fehlt das Bild des Zustands: Box 100 in der Ersatzfarbe (+0x24 bzw. +0x20).
    b.clear_image(ui::ButtonState::Pressed);
    b.pressed_fallback = 0xff00ff00;
    q = only_quad(root);
    CHECK(q.uv == kNormal.uv);
    CHECK_EQ(q.colour, 0xff00ff00u);
    in.left(false);
    root.update(in.frame());
    b.clear_image(ui::ButtonState::Hover);
    b.hover_fallback = 0xff0000ffu;
    q = only_quad(root);
    CHECK(q.uv == kNormal.uv);
    CHECK_EQ(q.colour, 0xff0000ffu);

    // Bildgröße ist die der Box, nicht die des Knopfs.
    b.set_image(ui::ButtonState::Hover, ui::ButtonImage{12, ui::RectF{0, 0, 1, 1}, 64, 16});
    q = only_quad(root);
    CHECK(q.dst == ui::RectF::xywh(100, 100, 64, 16));
    CHECK_EQ(q.texture, 12u);
}

TEST("ui: Knopf inaktiv gedämpft, unsichtbar nicht gezeichnet") {
    // 0x406713: Kanäle mal 0.3f, abgeschnitten; Alpha bleibt.
    CHECK_EQ(ui::dimmed_colour(0x80ff8040u), 0x804c2613u);
    CHECK_EQ(ui::dimmed_colour(0xffffffffu), 0xff4c4c4cu);
    CHECK_EQ(ui::dimmed_colour(0x00000000u), 0x00000000u);
    CHECK_EQ(ui::dimmed_colour(0x12030a64u), 0x1200031eu);
    ui::UiRoot root;
    ui::Button& b = add_button(root);
    b.enabled = false;
    Feed in;
    in.move(110, 110);
    root.update(in.frame());
    CHECK(root.hit_test(110, 110) == nullptr);  // inaktiv: kein Treffer
    CHECK(b.state() == ui::ButtonState::Normal);
    const ui::DrawCall q = only_quad(root);
    CHECK(q.uv == kNormal.uv);
    CHECK_EQ(q.colour, 0xff4c4c4cu);
    b.set_visible(false);
    ui::RecordingCanvas c;
    root.draw(c);
    CHECK(c.calls().empty());
}

TEST("ui: Knopf zweimal zeichnen ändert nichts") {
    ui::UiRoot root;
    Events ev;
    ev.attach(root);
    ui::Button& b = add_button(root);
    Feed in;
    in.move(110, 110);
    in.left(true);
    root.update(in.frame());
    const ui::ButtonState s = b.state();
    const size_t n = ev.list.size();
    ui::RecordingCanvas c1, c2;
    root.draw(c1);
    root.draw(c2);
    CHECK(c1.calls() == c2.calls());
    CHECK(!c1.calls().empty());
    CHECK(b.state() == s);
    CHECK(root.focus() == &b);
    CHECK_EQ(ev.list.size(), n);
}

TEST("ui: Knopf ohne Bilder ist unsichtbare Trefferfläche") {
    ui::UiRoot root;
    Events ev;
    ev.attach(root);
    root.emplace<ui::Button>(ui::RectF::xywh(88, 135, 489, 8), 0x99);  // wie eine Spielstandzeile
    Feed in;
    in.move(100, 138);
    in.left(true);
    in.left(false);
    root.update(in.frame());
    CHECK_EQ(ev.count(ui::UiEvent::Click), 1);
    ui::RecordingCanvas c;
    root.draw(c);
    CHECK(c.calls().empty());
}

TEST("ui: gedrückter Knopf behält den Fokus ohne Zwang (ORIGINAL)") {
    // 0x814 an den Knopf antwortet 0 (0x405fe6 über message_on_2_release_notify_538140).
    ui::UiRoot root;
    Events ev;
    ev.attach(root);
    ui::Button& b = add_button(root);
    ui::Button& other = root.emplace<ui::Button>(ui::RectF::xywh(0, 0, 10, 10), 8);
    Feed in;
    in.move(110, 110);
    in.left(true);
    root.update(in.frame());
    REQUIRE(root.focus() == &b);
    ev.list.clear();
    CHECK(!root.set_focus(&other));
    CHECK(root.focus() == &b);
    CHECK(ev.list.empty());
    CHECK(root.release_focus(true));
    CHECK(ev.list == std::vector<ui::UiEvent>{ui::UiEvent::FocusLost});
}

TEST("ui: Abbau der Wurzel meldet nichts mehr") {
    Events ev;
    auto root = std::make_unique<ui::UiRoot>();
    ev.attach(*root);
    ui::Button& b = add_button(*root);
    Feed in;
    in.move(110, 110);
    in.left(true);
    root->update(in.frame());
    REQUIRE(root->focus() == &b);
    const size_t n = ev.list.size();
    root.reset();  // gibt den Fokus mit Zwang ab, aber ohne FocusLost an den (womöglich schon abgebauten) Besitzer
    CHECK_EQ(ev.list.size(), n);
}

TEST("ui: Knopf verstecken und Fensterfokus verlieren") {
    ui::UiRoot root;
    Events ev;
    ev.attach(root);
    ui::Button& b = add_button(root);
    Feed in;
    in.move(110, 110);
    in.left(true);
    root.update(in.frame());
    REQUIRE(root.focus() == &b);
    b.set_visible(false);  // 0x830: Fokus mit Zwang abgeben, Normalzustand
    CHECK(root.focus() == nullptr);
    CHECK(b.state() == ui::ButtonState::Normal);
    b.set_visible(true);
    in.left(false);
    root.update(in.frame());
    CHECK_EQ(ev.count(ui::UiEvent::Click), 0);

    // ABWEICHUNG (button.cpp): Fensterfokus weg, Loslass-Kante fehlt -> Knopf lässt los.
    in.left(true);
    root.update(in.frame());
    REQUIRE(root.focus() == &b);
    in.window_focus_lost();
    root.update(in.frame());
    CHECK(root.focus() == nullptr);
    CHECK(b.state() == ui::ButtonState::Normal);
    CHECK_EQ(ev.count(ui::UiEvent::Click), 0);
}

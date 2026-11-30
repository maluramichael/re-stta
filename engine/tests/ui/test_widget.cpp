// Tests für ui/canvas.h und ui/widget.h: Treffertest, Hover, Fokus, Ereignisarten, Zerstören, Zeichnen.
#include "../test.h"

#include <string>
#include <vector>

#include "input/input_frame.h"
#include "ui/canvas.h"
#include "ui/widget.h"

using namespace restta;
using restta::platform::Event;
using restta::platform::EventType;
using restta::platform::Key;

namespace {

// Liefert Plattform-Ereignisse an einen InputSampler und schließt je Takt ein InputFrame ab.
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
    void mouse(uint8_t button, bool down) {
        Event e;
        e.type = down ? EventType::MouseDown : EventType::MouseUp;
        e.x = x;
        e.y = y;
        e.button = button;
        sampler.on_event(e);
    }
    void key(Key k, bool down) {
        Event e;
        e.type = down ? EventType::KeyDown : EventType::KeyUp;
        e.key = k;
        sampler.on_event(e);
    }
    input::InputFrame frame() { return sampler.end_tick(1.0 / 30.0); }
};

// Widget, das jeden Rückruf mitschreibt.
struct Probe : ui::Widget {
    Probe(std::vector<std::string>& log, std::string name, const ui::RectF& r, int id = -1)
        : Widget(r, id), log(log), name(std::move(name)) {}
    std::vector<std::string>& log;
    std::string name;
    bool refuse = false;           // Fokusabgabe ohne Zwang ablehnen
    bool consume = false;          // Zeigerereignisse als behandelt melden
    bool destroy_on_pointer = false;
    bool take_focus_on_press = false;

    void on_hover_enter(ui::UiRoot&) override { log.push_back(name + ":enter"); }
    void on_hover_leave(ui::UiRoot&) override { log.push_back(name + ":leave"); }
    bool on_pointer(ui::UiRoot& root, const ui::PointerEvent& e) override {
        log.push_back(name + ":p" + std::to_string(static_cast<int>(e.kind)));
        if (take_focus_on_press && e.kind == ui::PointerKind::LeftDown && e.hit == this) root.set_focus(this);
        if (destroy_on_pointer) root.destroy(*this);
        return consume;
    }
    void on_focus_gained(ui::UiRoot&) override { log.push_back(name + ":gained"); }
    bool on_focus_lost(ui::UiRoot&, bool forced) override {
        log.push_back(name + (forced ? ":lost!" : ":lost?"));
        return !refuse;
    }
    void on_hidden(ui::UiRoot&) override { log.push_back(name + ":hidden"); }
    void draw(ui::Canvas& c, const ui::RectF& screen) const override {
        c.quad(static_cast<ui::TextureId>(id), screen, ui::RectF{0, 0, 1, 1}, 0xffffffff);
    }
};

std::unique_ptr<Probe> probe(std::vector<std::string>& log, const char* name, float x, float y, float w, float h,
                             int id = -1) {
    return std::make_unique<Probe>(log, name, ui::RectF::xywh(x, y, w, h), id);
}

}  // namespace

TEST("ui: RectF halboffen, Schnitt wie rect_intersect") {
    const ui::RectF r = ui::RectF::xywh(10, 20, 30, 40);
    CHECK(r.contains(10, 20));
    CHECK(!r.contains(40, 30));   // rechte Kante gehört nicht dazu
    CHECK(!r.contains(20, 60));   // untere Kante auch nicht
    CHECK(r.contains(39.5f, 59.5f));
    ui::RectF out;
    CHECK(ui::intersect(r, ui::RectF::xywh(30, 50, 100, 100), &out));
    CHECK(out == (ui::RectF{30, 50, 40, 60}));
    // Berühren an einer Kante ist leer (0x536130: x0 >= x1 bzw. y0 >= y1).
    CHECK(!ui::intersect(r, ui::RectF::xywh(40, 20, 10, 10), &out));
    CHECK(!ui::intersect(r, ui::RectF::xywh(0, 60, 100, 10), &out));
}

TEST("ui: RecordingCanvas zeichnet Aufrufe auf") {
    ui::RecordingCanvas c;
    c.set_layer(300);
    c.push_clip(ui::RectF{0, 0, 10, 10});
    c.quad(7, ui::RectF{1, 2, 3, 4}, ui::RectF{0, 0, 0.5f, 0.5f}, 0xff102030);
    c.quad_rotated(8, ui::RectF{0, 0, 2, 2}, ui::RectF{0, 0, 1, 1}, 0x80ffffff, 1.5f, 1, 1);
    CHECK_EQ(c.clip_depth(), 1);
    c.pop_clip();
    c.pop_clip();  // zu viel
    CHECK_EQ(c.clip_depth(), 0);
    CHECK_EQ(c.unbalanced_pops(), 1);
    REQUIRE(c.calls().size() == 6u);
    CHECK(c.calls()[0].kind == ui::DrawCall::Kind::Layer);
    CHECK_EQ(c.calls()[0].layer, 300);
    CHECK(c.calls()[1].kind == ui::DrawCall::Kind::PushClip);
    CHECK(c.calls()[1].dst == (ui::RectF{0, 0, 10, 10}));
    const std::vector<ui::DrawCall> q = c.quads();
    REQUIRE(q.size() == 2u);
    CHECK_EQ(q[0].texture, 7u);
    CHECK_EQ(q[0].colour, 0xff102030u);
    CHECK_EQ(q[0].layer, 300);
    CHECK(q[1].kind == ui::DrawCall::Kind::QuadRotated);
    CHECK_NEAR(q[1].angle, 1.5, 1e-6);
    c.clear();
    CHECK(c.calls().empty());
    CHECK_EQ(c.layer(), 0);
}

TEST("ui: Treffertest oberstes Kind gewinnt") {
    std::vector<std::string> log;
    ui::UiRoot root;
    Probe& a = root.add(probe(log, "a", 0, 0, 100, 100));
    Probe& b = root.add(probe(log, "b", 50, 50, 100, 100));
    Probe& c = a.add(probe(log, "c", 10, 10, 20, 20));
    CHECK(root.hit_test(60, 60) == &b);    // zuletzt eingefügt liegt oben
    CHECK(root.hit_test(40, 40) == &a);
    CHECK(root.hit_test(15, 15) == &c);    // Kinder vor dem Elter
    CHECK(root.hit_test(5, 5) == &a);
    CHECK(root.hit_test(200, 200) == nullptr);
    CHECK(c.screen_rect() == ui::RectF::xywh(10, 10, 20, 20));
    // Kind von b liegt über a, auch wo b selbst a verdeckt.
    Probe& d = b.add(probe(log, "d", 0, 0, 10, 10));
    CHECK(root.hit_test(55, 55) == &d);
    CHECK(d.screen_rect() == ui::RectF::xywh(50, 50, 10, 10));
}

TEST("ui: Treffertest überspringt unsichtbare und inaktive") {
    std::vector<std::string> log;
    ui::UiRoot root;
    Probe& a = root.add(probe(log, "a", 0, 0, 100, 100));
    Probe& b = root.add(probe(log, "b", 0, 0, 100, 100));
    Probe& c = b.add(probe(log, "c", 10, 10, 20, 20));
    CHECK(root.hit_test(15, 15) == &c);
    c.enabled = false;  // ohne Bit 2
    CHECK(root.hit_test(15, 15) == &b);
    b.set_visible(false);  // Bit 0, auch für die Kinder
    CHECK(!c.visible());
    CHECK(root.hit_test(15, 15) == &a);
    b.set_visible(true);
    b.enabled = false;  // inaktiver Elter: auch seine Kinder sind nicht zu treffen
    c.enabled = true;
    CHECK(root.hit_test(15, 15) == &a);
    // Eine Gruppe trifft nie selbst, nur ihre Kinder.
    ui::Group& g = root.emplace<ui::Group>(ui::RectF::xywh(0, 0, 100, 100));
    CHECK(root.hit_test(50, 50) == &a);
    Probe& e = g.add(probe(log, "e", 40, 40, 20, 20));
    CHECK(root.hit_test(50, 50) == &e);
}

TEST("ui: Treffertest halboffen und am Elter beschnitten (ORIGINAL)") {
    // ORIGINAL: child_hit_test_4047b0 schneidet jedes Rechteck mit dem geerbten Clip (Anfang: Anzeige) und prüft den
    // Punkt im beschnittenen Rechteck, x >= links und x < rechts.
    std::vector<std::string> log;
    ui::UiRoot root;
    Probe& p = root.add(probe(log, "p", 100, 100, 50, 50));
    Probe& c = p.add(probe(log, "c", 30, 30, 50, 50));  // ragt rechts unten aus dem Elter
    CHECK(root.hit_test(140, 140) == &c);
    CHECK(root.hit_test(160, 160) == nullptr);  // im Kind, aber außerhalb des Elters
    CHECK(root.hit_test(150, 120) == nullptr);  // rechte Kante des Elters
    CHECK(root.hit_test(149.9f, 120) == &p);
    Probe& z = root.add(probe(log, "z", 300, 300, 0, 10));
    Probe& zc = z.add(probe(log, "zc", 0, 0, 10, 10));  // Elter ohne Breite verbirgt seine Kinder
    CHECK(root.hit_test(305, 305) == nullptr);
    (void)zc;
    Probe& edge = root.add(probe(log, "edge", 620, 460, 40, 40));  // ragt über die Anzeige hinaus
    CHECK(root.hit_test(630, 470) == &edge);
    CHECK(root.hit_test(645, 470) == nullptr);
}

TEST("ui: Hover meldet Verlassen vor Betreten") {
    std::vector<std::string> log;
    ui::UiRoot root;
    root.add(probe(log, "a", 0, 0, 100, 100));
    root.add(probe(log, "b", 100, 0, 100, 100));
    Feed in;
    in.move(10, 10);
    root.update(in.frame());
    CHECK(root.hover() != nullptr);
    log.clear();
    in.move(150, 10);
    root.update(in.frame());
    REQUIRE(log.size() >= 2u);
    CHECK_EQ(log[0], std::string("a:leave"));
    CHECK_EQ(log[1], std::string("b:enter"));
    log.clear();
    root.update(in.frame());  // ruhig: kein Wechsel, nur Art 4 an den Treffer
    REQUIRE(log.size() == 1u);
    CHECK_EQ(log[0], std::string("b:p4"));
    log.clear();
    in.move(300, 300);
    root.update(in.frame());
    REQUIRE(log.size() == 1u);
    CHECK_EQ(log[0], std::string("b:leave"));
    CHECK(root.hover() == nullptr);
}

TEST("ui: Ereignisarten in der Reihenfolge des Originals") {
    // 0x47a000: Art 4 (Zeigerlage), 6 (links gedrückt), 5 (links los), 8 (rechts gedrückt), 7 (rechts los); dann
    // Art 3 (Tastatur) nur an den Fokus. Die Spielcursor-Abbildung ist bei 640x480 ohne Rand die Identität.
    std::vector<std::string> log;
    ui::UiRoot root;
    Probe& a = root.add(probe(log, "a", 0, 0, 100, 100));
    Feed in;
    in.move(10, 10);
    in.mouse(platform::MouseRight, true);
    in.mouse(platform::MouseLeft, true);
    in.mouse(platform::MouseLeft, false);
    in.mouse(platform::MouseRight, false);
    in.mouse(platform::MouseMiddle, true);  // erzeugt keine Art
    const input::InputFrame f = in.frame();
    CHECK_EQ(f.mouse().x, 10);
    CHECK_EQ(f.mouse().y, 10);
    root.update(f);
    const std::vector<std::string> want = {"a:enter", "a:p4", "a:p6", "a:p5", "a:p8", "a:p7"};
    CHECK(log == want);
    CHECK_EQ(root.ticks(), 1u);
    // Mit Fokus: erst der Fokus, Tastatur zuletzt und nur an ihn.
    REQUIRE(root.set_focus(&a));
    log.clear();
    in.key(Key::A, true);
    root.update(in.frame());
    const std::vector<std::string> want2 = {"a:p4", "a:p3"};
    CHECK(log == want2);
}

TEST("ui: Zustellung erst an den Fokus, dann an den Treffer") {
    std::vector<std::string> log;
    ui::UiRoot root;
    Probe& f = root.add(probe(log, "f", 0, 0, 50, 50));
    root.add(probe(log, "h", 100, 100, 50, 50));
    REQUIRE(root.set_focus(&f));
    log.clear();
    Feed in;
    in.move(120, 120);
    root.update(in.frame());
    const std::vector<std::string> want = {"h:enter", "f:p4", "h:p4", "f:p3"};
    CHECK(log == want);
    // Behandelt der Fokus das Ereignis, bekommt der Treffer es nicht.
    f.consume = true;
    log.clear();
    root.update(in.frame());
    const std::vector<std::string> want2 = {"f:p4", "f:p3"};
    CHECK(log == want2);
    // Ist der Treffer selbst der Fokus, kommt das Ereignis nur einmal an (ABWEICHUNG, widget.cpp).
    f.consume = false;
    in.move(10, 10);
    root.update(in.frame());
    log.clear();
    root.update(in.frame());
    const std::vector<std::string> want3 = {"f:p4", "f:p3"};
    CHECK(log == want3);
}

TEST("ui: Fokusablehnung ohne Zwang") {
    std::vector<std::string> log;
    ui::UiRoot root;
    Probe& a = root.add(probe(log, "a", 0, 0, 10, 10));
    Probe& b = root.add(probe(log, "b", 20, 0, 10, 10));
    REQUIRE(root.set_focus(&a));
    CHECK(root.set_focus(&a));  // schon Fokus: nichts
    a.refuse = true;
    log.clear();
    CHECK(!root.set_focus(&b));
    CHECK(root.focus() == &a);
    const std::vector<std::string> want = {"a:lost?"};
    CHECK(log == want);
    CHECK(!root.release_focus(false));
    CHECK(root.focus() == &a);
    log.clear();
    CHECK(root.release_focus(true));  // mit Zwang hilft keine Ablehnung
    CHECK(root.focus() == nullptr);
    const std::vector<std::string> want2 = {"a:lost!"};
    CHECK(log == want2);
    CHECK(root.set_focus(&b));
    CHECK(root.focus() == &b);
}

TEST("ui: Drücken ins Leere gibt den Fokus mit Zwang ab") {
    std::vector<std::string> log;
    ui::UiRoot root;
    Probe& a = root.add(probe(log, "a", 0, 0, 10, 10));
    a.refuse = true;
    REQUIRE(root.set_focus(&a));
    Feed in;
    in.move(300, 300);
    in.mouse(platform::MouseLeft, true);
    log.clear();
    root.update(in.frame());
    CHECK(root.focus() == nullptr);
    const std::vector<std::string> want = {"a:p4", "a:p6", "a:lost!"};
    CHECK(log == want);
    // Rechts ins Leere nimmt den Fokus nicht.
    REQUIRE(root.set_focus(&a));
    in.mouse(platform::MouseLeft, false);
    in.mouse(platform::MouseRight, true);
    root.update(in.frame());
    CHECK(root.focus() == &a);
}

TEST("ui: Zerstören gibt den Fokus mit Zwang ab") {
    std::vector<std::string> log;
    ui::UiRoot root;
    Probe& p = root.add(probe(log, "p", 0, 0, 100, 100));
    Probe& c = p.add(probe(log, "c", 10, 10, 20, 20));
    Probe& other = root.add(probe(log, "o", 200, 0, 10, 10));
    c.refuse = true;
    REQUIRE(root.set_focus(&c));
    Feed in;
    in.move(15, 15);
    root.update(in.frame());
    CHECK(root.hover() == &c);
    log.clear();
    root.destroy(p);  // Elter des Fokus
    CHECK(root.focus() == nullptr);
    CHECK(root.hover() == nullptr);
    const std::vector<std::string> want = {"c:lost!"};  // Hover ohne Meldung vergessen (0x404b50)
    CHECK(log == want);
    REQUIRE(root.widgets().children().size() == 1u);
    CHECK(root.widgets().children()[0].get() == &other);
    // Zerstören über den Elter geht denselben Weg.
    Probe& q = other.add(probe(log, "q", 0, 0, 5, 5));
    REQUIRE(root.set_focus(&q));
    log.clear();
    other.destroy_child(q);
    CHECK(root.focus() == nullptr);
    CHECK(other.children().empty());
    CHECK(log == std::vector<std::string>{"q:lost!"});
}

TEST("ui: Zerstören im Takt wird aufgeschoben") {
    std::vector<std::string> log;
    ui::UiRoot root;
    Probe& a = root.add(probe(log, "a", 0, 0, 100, 100));
    root.add(probe(log, "b", 0, 0, 100, 100));
    Probe& top = root.add(probe(log, "t", 0, 0, 100, 100));
    top.destroy_on_pointer = true;
    Feed in;
    in.move(10, 10);
    in.mouse(platform::MouseLeft, true);
    root.update(in.frame());
    // t bekam Art 4 und hat sich zerstört; Art 6 geht schon an das nächste Widget darunter.
    const std::vector<std::string> want = {"t:enter", "t:p4", "b:p6"};
    CHECK(log == want);
    CHECK_EQ(root.widgets().children().size(), 2u);
    CHECK(root.hit_test(10, 10) != &a);
}

TEST("ui: Zeichnen in Baumreihenfolge ohne unsichtbare") {
    std::vector<std::string> log;
    ui::UiRoot root;
    Probe& a = root.add(probe(log, "a", 10, 10, 100, 100, 1));
    a.add(probe(log, "a1", 5, 5, 10, 10, 2));
    Probe& b = root.add(probe(log, "b", 200, 0, 10, 10, 3));
    b.add(probe(log, "b1", 1, 1, 2, 2, 4));
    ui::RecordingCanvas c;
    root.draw(c);
    std::vector<ui::DrawCall> q = c.quads();
    REQUIRE(q.size() == 4u);
    CHECK_EQ(q[0].texture, 1u);
    CHECK_EQ(q[1].texture, 2u);
    CHECK(q[1].dst == ui::RectF::xywh(15, 15, 10, 10));
    CHECK_EQ(q[2].texture, 3u);
    CHECK_EQ(q[3].texture, 4u);
    b.set_visible(false);
    c.clear();
    root.draw(c);
    q = c.quads();
    REQUIRE(q.size() == 2u);
    CHECK_EQ(q[1].texture, 2u);
}

TEST("ui: Verstecken gibt den Fokus mit Zwang ab") {
    std::vector<std::string> log;
    ui::UiRoot root;
    Probe& p = root.add(probe(log, "p", 0, 0, 100, 100));
    Probe& c = p.add(probe(log, "c", 0, 0, 10, 10));
    c.refuse = true;
    REQUIRE(root.set_focus(&c));
    log.clear();
    p.set_visible(false);
    const std::vector<std::string> want = {"p:hidden", "c:lost!", "c:hidden"};
    CHECK(log == want);
    CHECK(root.focus() == nullptr);
    p.set_visible(true);
    CHECK(c.visible());
}

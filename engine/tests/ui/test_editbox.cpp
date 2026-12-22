// Tests für ui/editbox.h: Fokus per Klick, Bearbeitung über input::TextEdit, Submit, Cancel.
#include "../test.h"

#include <string>
#include <vector>

#include "input/input_frame.h"
#include "ui/button.h"
#include "ui/editbox.h"

using namespace restta;
using restta::platform::Event;
using restta::platform::EventType;
using restta::platform::Key;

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
    void key(Key k, bool down) {
        Event e;
        e.type = down ? EventType::KeyDown : EventType::KeyUp;
        e.key = k;
        sampler.on_event(e);
    }
    void text(uint32_t codepoint) {
        Event e;
        e.type = EventType::Text;
        e.codepoint = codepoint;
        sampler.on_event(e);
    }
    input::InputFrame frame() { return sampler.end_tick(1.0 / 30.0); }
};

struct Events {
    std::vector<ui::UiEvent> list;
    void attach(ui::UiRoot& root) {
        root.on_event = [this](const ui::WidgetEvent& e) {
            if (e.type != ui::UiEvent::Pointer) list.push_back(e.type);
        };
    }
};

// Wurzel mit einem Eingabefeld bei (100, 100), 200 x 20.
struct Fixture {
    ui::UiRoot root;
    Events ev;
    Feed in;
    ui::EditBox* box = nullptr;

    explicit Fixture(int limit = ui::EditBox::kDefaultLimit) {
        ev.attach(root);
        box = &root.emplace<ui::EditBox>(ui::RectF::xywh(100, 100, 200, 20), 3, limit);
    }
    void tick() { root.update(in.frame()); }
    void click(int px, int py) {
        in.move(px, py);
        in.left(true);
        in.left(false);
        tick();
    }
    // Taste drücken (ein Takt) und loslassen (nächster Takt).
    void tap(Key k) {
        in.key(k, true);
        tick();
        in.key(k, false);
        tick();
    }
    void type(const char* keys) {
        for (const char* p = keys; *p; ++p) {
            switch (*p) {
                case 'a':
                    tap(Key::A);
                    break;
                case 'b':
                    tap(Key::B);
                    break;
                case 'c':
                    tap(Key::C);
                    break;
                case 'd':
                    tap(Key::D);
                    break;
                case 'e':
                    tap(Key::E);
                    break;
                default:
                    break;
            }
        }
    }
};

}  // namespace

TEST("ui: Eingabefeld Klick gibt den Fokus, Tasten nur mit Fokus") {
    Fixture f;
    CHECK_EQ(f.box->limit(), 0x100);
    f.type("ab");  // ohne Fokus: Art 3 geht an niemanden
    CHECK_EQ(f.box->text(), std::string(""));
    f.box->set_text("xy");
    f.click(150, 110);
    CHECK(f.root.focus() == f.box);
    CHECK(f.ev.list == std::vector<ui::UiEvent>{ui::UiEvent::FocusGained});
    CHECK_EQ(f.box->saved_text(), std::string("xy"));
    CHECK(f.box->hovered());
    f.type("ab");
    CHECK_EQ(f.box->text(), std::string("xyab"));
    // Klick ins Leere nimmt den Fokus (0x4045d0, Art 6 ohne Treffer).
    f.ev.list.clear();
    f.click(10, 10);
    CHECK(f.root.focus() == nullptr);
    CHECK(f.ev.list == std::vector<ui::UiEvent>{ui::UiEvent::FocusLost});
    CHECK(!f.box->hovered());
    f.type("c");
    CHECK_EQ(f.box->text(), std::string("xyab"));
}

TEST("ui: Eingabefeld Cursor, Anker und Umschalt") {
    Fixture f;
    f.click(150, 110);
    f.type("abcd");
    CHECK_EQ(f.box->text(), std::string("abcd"));
    CHECK_EQ(f.box->cursor(), 4);
    CHECK_EQ(f.box->anchor(), 4);
    f.tap(Key::Left);
    CHECK_EQ(f.box->cursor(), 3);
    CHECK_EQ(f.box->anchor(), 3);
    // Umschalt hält den Anker: Markierung von 1 bis 3.
    f.in.key(Key::LeftShift, true);
    f.tick();
    f.tap(Key::Left);
    f.tap(Key::Left);
    CHECK_EQ(f.box->cursor(), 1);
    CHECK_EQ(f.box->anchor(), 3);
    // Großbuchstabe mit Umschalt ersetzt die Markierung.
    f.tap(Key::E);
    CHECK_EQ(f.box->text(), std::string("aEd"));
    CHECK_EQ(f.box->cursor(), 2);
    CHECK_EQ(f.box->anchor(), 2);
    f.in.key(Key::LeftShift, false);
    f.tick();
    f.tap(Key::Home);
    CHECK_EQ(f.box->cursor(), 0);
    CHECK_EQ(f.box->anchor(), 0);
    f.tap(Key::End);
    CHECK_EQ(f.box->cursor(), 3);
    CHECK_EQ(f.box->anchor(), 3);
}

TEST("ui: Eingabefeld Rücktaste und Entf") {
    Fixture f;
    f.box->set_text("abcde");
    f.click(150, 110);
    f.tap(Key::Backspace);
    CHECK_EQ(f.box->text(), std::string("abcd"));
    CHECK_EQ(f.box->cursor(), 4);
    f.tap(Key::Home);
    f.tap(Key::Delete);
    CHECK_EQ(f.box->text(), std::string("bcd"));
    CHECK_EQ(f.box->cursor(), 0);
    f.tap(Key::Backspace);  // am Anfang: nichts
    CHECK_EQ(f.box->text(), std::string("bcd"));
    f.tap(Key::End);
    f.tap(Key::Delete);  // am Ende: nichts
    CHECK_EQ(f.box->text(), std::string("bcd"));
    // Markierung löschen.
    f.in.key(Key::LeftShift, true);
    f.tick();
    f.tap(Key::Left);
    f.tap(Key::Left);
    f.in.key(Key::LeftShift, false);
    f.tick();
    f.tap(Key::Delete);
    CHECK_EQ(f.box->text(), std::string("b"));
    CHECK_EQ(f.box->cursor(), 1);
}

TEST("ui: Eingabefeld Längengrenze") {
    Fixture f(4);  // höchstens 3 Zeichen (Einfügen nur bei Länge + 1 < Grenze)
    CHECK_EQ(f.box->limit(), 4);
    f.click(150, 110);
    f.type("abcde");
    CHECK_EQ(f.box->text(), std::string("abc"));
    f.box->set_text("abcdefgh");
    CHECK_EQ(f.box->text(), std::string("abc"));
    f.box->reset(8);
    CHECK_EQ(f.box->text(), std::string(""));
    CHECK_EQ(f.box->limit(), 8);
}

TEST("ui: Eingabefeld Enter bestätigt (Submit)") {
    Fixture f;
    f.click(150, 110);
    f.type("ab");
    f.ev.list.clear();
    f.tap(Key::Enter);
    // 0x8ab an den Bildschirm, dann Fokus mit Zwang abgeben (0x832).
    const std::vector<ui::UiEvent> want = {ui::UiEvent::Submit, ui::UiEvent::FocusLost};
    CHECK(f.ev.list == want);
    CHECK(f.box->submitted());
    CHECK(!f.box->cancelled());
    CHECK(f.root.focus() == nullptr);
    CHECK_EQ(f.box->text(), std::string("ab"));
    f.type("c");
    CHECK_EQ(f.box->text(), std::string("ab"));
    // Ziffernblock-Enter ebenso.
    f.click(150, 110);
    f.ev.list.clear();
    f.tap(Key::KpEnter);
    CHECK(f.ev.list == want);
}

TEST("ui: Eingabefeld Esc stellt den Text wieder her (Cancel)") {
    Fixture f;
    f.box->set_text("Alpha");
    f.click(150, 110);
    f.tap(Key::Backspace);
    f.type("ab");
    CHECK_EQ(f.box->text(), std::string("Alphab"));
    f.ev.list.clear();
    f.tap(Key::Escape);
    const std::vector<ui::UiEvent> want = {ui::UiEvent::Cancel, ui::UiEvent::FocusLost};
    CHECK(f.ev.list == want);
    CHECK_EQ(f.box->text(), std::string("Alpha"));
    CHECK_EQ(f.box->cursor(), 5);
    CHECK_EQ(f.box->anchor(), 5);
    CHECK(f.box->cancelled());
    CHECK(f.root.focus() == nullptr);
}

TEST("ui: Eingabefeld Zeichen aus der Texteingabe des Systems") {
    Fixture f;
    f.box->set_char_source(input::CharSource::System);
    f.click(150, 110);
    f.in.text('x');
    f.in.text(0xe4);    // ä, cp1252 0xe4
    f.in.text(0x20ac);  // Euro, cp1252 0x80
    f.tick();
    CHECK_EQ(f.box->text(), std::string("x\xe4\x80"));
    f.tap(Key::A);  // Tasten tippen in dieser Quelle nicht
    CHECK_EQ(f.box->text(), std::string("x\xe4\x80"));
    f.box->reset();  // Quelle bleibt
    f.in.text('q');
    f.tick();
    CHECK_EQ(f.box->text(), std::string("q"));
}

TEST("ui: Eingabefeld gibt den Fokus an einen Knopf ab") {
    // Fokus im Feld, Klick auf einen Knopf: 0x406a10 macht den Knopf zum Fokus und schickt ihm das Ereignis; der
    // Knopf ist dann schon Fokus und zeigt keinen gedrückten Zustand (0x405890), klickt aber beim Loslassen.
    Fixture f;
    ui::Button& b = f.root.emplace<ui::Button>(ui::RectF::xywh(400, 100, 40, 40), 9);
    f.click(150, 110);
    REQUIRE(f.root.focus() == f.box);
    f.ev.list.clear();
    f.in.move(410, 110);
    f.in.left(true);
    f.tick();
    CHECK(f.root.focus() == &b);
    CHECK(b.state() == ui::ButtonState::Hover);
    f.in.left(false);
    f.tick();
    int clicks = 0, lost = 0;
    for (const ui::UiEvent e : f.ev.list) {
        clicks += e == ui::UiEvent::Click ? 1 : 0;
        lost += e == ui::UiEvent::FocusLost ? 1 : 0;
    }
    CHECK_EQ(clicks, 1);
    CHECK_EQ(lost, 2);  // Feld beim Drücken, Knopf beim Loslassen
    CHECK(f.root.focus() == nullptr);
}

TEST("ui: Eingabefeld Blinkzeit zählt Takte") {
    Fixture f;
    for (int i = 0; i < 30; ++i) f.tick();
    CHECK_NEAR(f.box->blink_time(), 1.0, 1e-9);
}

// Tests der Textfeld-Logik nach text_field_keys_406ac0 (docs/engine/eingabe.md 5: TextEdit).
#include "test.h"

#include "input/text_edit.h"

#include <string>

using namespace restta::input;
using restta::platform::Event;
using restta::platform::EventType;
using restta::platform::Key;

namespace {

constexpr bool kKeepAnchor = true;  // Auswahl vom alten Anker bis zur neuen Stelle

// Eingabe über den echten Sampler, ein Takt je tick().
struct Field {
    InputSampler sampler;
    TextEdit edit;
    Layout layout = Layout::English;
    double dt = 1.0 / 30.0;

    explicit Field(int limit = 256) : edit(limit) {}

    void down(Key k) {
        Event e;
        e.type = EventType::KeyDown;
        e.key = k;
        sampler.on_event(e);
    }
    void up(Key k) {
        Event e;
        e.type = EventType::KeyUp;
        e.key = k;
        sampler.on_event(e);
    }
    void text(uint32_t cp) {
        Event e;
        e.type = EventType::Text;
        e.codepoint = cp;
        sampler.on_event(e);
    }
    TextEditResult tick() { return edit.update(sampler.end_tick(dt), layout); }
    // Taste ab und los innerhalb eines Takts.
    TextEditResult tap(Key k) {
        down(k);
        up(k);
        return tick();
    }
    TextEditResult tap_with(Key mod, Key k) {
        down(mod);
        down(k);
        up(k);
        const TextEditResult r = tick();
        up(mod);
        tick();
        return r;
    }
};

}  // namespace

TEST("input: TextEdit tippt Zeichen, Umschalt wählt die Tabelle") {
    Field f;
    for (const Key k : {Key::H, Key::A, Key::L, Key::L, Key::O}) f.tap(k);
    CHECK_EQ(f.edit.text(), std::string("hallo"));
    CHECK_EQ(f.edit.cursor(), 5);
    CHECK_EQ(f.edit.anchor(), 5);
    f.tap_with(Key::RightShift, Key::D1);
    f.tap_with(Key::LeftShift, Key::Q);
    f.tap(Key::Space);
    CHECK_EQ(f.edit.text(), std::string("hallo!Q "));
    // Tasten ohne Zeichen in beiden Tabellen tippen nichts.
    f.tap(Key::Tab);
    f.tap(Key::F1);
    f.tap(Key::KpMinus);
    CHECK_EQ(f.edit.text(), std::string("hallo!Q "));
}

TEST("input: TextEdit Wiederholung nach 0.33 s, dann je Takt") {
    Field f;
    f.down(Key::A);
    f.tick();  // Druck: ein Zeichen
    CHECK_EQ(f.edit.text().size(), size_t(1));
    for (int i = 1; i <= 9; ++i) f.tick();  // bis 0.30 s keine Wiederholung
    CHECK_EQ(f.edit.text().size(), size_t(1));
    f.tick();  // Takt 10: 0.333 s
    CHECK_EQ(f.edit.text().size(), size_t(2));
    f.tick();  // danach höchstens einmal je Takt (1/30 > 0.03)
    CHECK_EQ(f.edit.text().size(), size_t(3));
    f.tick();
    CHECK_EQ(f.edit.text().size(), size_t(4));
    f.up(Key::A);
    f.tick();
    f.tick();
    CHECK_EQ(f.edit.text(), std::string("aaaa"));
    CHECK(f.edit.held_key() == Key::Unknown);
}

TEST("input: TextEdit Wiederholung bei 50 Takten je Sekunde") {
    Field f;
    f.dt = 0.02;
    f.down(Key::B);
    f.tick();
    int ticks = 0;
    while (f.edit.text().size() < 2 && ticks < 100) {
        f.tick();
        ++ticks;
    }
    CHECK_EQ(ticks, 17);  // -0.3 + 17 * 0.02 = 0.04 > 0.03
    f.tick();             // 0.02: nicht
    CHECK_EQ(f.edit.text().size(), size_t(2));
    f.tick();  // 0.04: ja
    CHECK_EQ(f.edit.text().size(), size_t(3));
    f.tick();
    f.tick();
    CHECK_EQ(f.edit.text().size(), size_t(4));
}

TEST("input: TextEdit Pfeile, Pos1, Ende auch über den Ziffernblock") {
    Field f;
    f.edit.set_text("abcd");
    CHECK_EQ(f.edit.cursor(), 4);
    f.tap(Key::Left);
    CHECK_EQ(f.edit.cursor(), 3);
    f.tap(Key::Kp4);
    CHECK_EQ(f.edit.cursor(), 2);
    CHECK_EQ(f.edit.anchor(), 2);
    CHECK_EQ(f.edit.text(), std::string("abcd"));  // Ziffernblock tippt kein Zeichen
    f.tap(Key::Right);
    CHECK_EQ(f.edit.cursor(), 3);
    f.tap(Key::Kp6);
    CHECK_EQ(f.edit.cursor(), 4);
    f.tap(Key::Right);  // am Ende bleibt er stehen
    CHECK_EQ(f.edit.cursor(), 4);
    f.tap(Key::Home);
    CHECK_EQ(f.edit.cursor(), 0);
    f.tap(Key::Left);  // am Anfang bleibt er stehen
    CHECK_EQ(f.edit.cursor(), 0);
    f.tap(Key::End);
    CHECK_EQ(f.edit.cursor(), 4);
    f.tap(Key::Kp7);
    CHECK_EQ(f.edit.cursor(), 0);
    f.tap(Key::Kp1);
    CHECK_EQ(f.edit.cursor(), 4);
    CHECK_EQ(f.edit.anchor(), 4);
    CHECK_EQ(f.edit.text(), std::string("abcd"));
}

TEST("input: TextEdit Markierung mit Umschalt, Ersetzen, Löschen") {
    Field f;
    f.edit.set_text("abcdef");
    f.down(Key::LeftShift);
    f.tap(Key::Left);
    f.tap(Key::Left);
    CHECK_EQ(f.edit.cursor(), 4);
    CHECK_EQ(f.edit.anchor(), 6);
    CHECK(f.edit.has_selection());
    f.tap(Key::X);  // mit Umschalt: Großbuchstabe ersetzt die Markierung
    f.up(Key::LeftShift);
    f.tick();
    CHECK_EQ(f.edit.text(), std::string("abcdX"));
    CHECK_EQ(f.edit.cursor(), 5);
    CHECK(!f.edit.has_selection());

    // Pos1 mit Umschalt markiert bis zum Anfang, Rücktaste löscht die Markierung.
    f.edit.set_cursor(2);
    f.tap_with(Key::RightShift, Key::Home);
    CHECK_EQ(f.edit.cursor(), 0);
    CHECK_EQ(f.edit.anchor(), 2);
    f.tap(Key::Backspace);
    CHECK_EQ(f.edit.text(), std::string("cdX"));
    CHECK_EQ(f.edit.cursor(), 0);
    CHECK_EQ(f.edit.anchor(), 0);

    // Ende mit Umschalt, Entf löscht die Markierung.
    f.edit.set_cursor(1);
    f.tap_with(Key::LeftShift, Key::End);
    CHECK_EQ(f.edit.cursor(), 3);
    CHECK_EQ(f.edit.anchor(), 1);
    f.tap(Key::Delete);
    CHECK_EQ(f.edit.text(), std::string("c"));
    CHECK_EQ(f.edit.cursor(), 1);

    // Pfeil ohne Umschalt hebt die Markierung auf, der Anker folgt dem Cursor.
    f.edit.set_text("abc");
    f.edit.set_cursor(1, kKeepAnchor);  // Anker bleibt bei 3
    CHECK(f.edit.has_selection());
    f.tap(Key::Left);
    CHECK_EQ(f.edit.cursor(), 0);
    CHECK_EQ(f.edit.anchor(), 0);
}

TEST("input: TextEdit Rücktaste und Entf an den Enden") {
    Field f;
    f.edit.set_text("abc");
    f.edit.set_cursor(0);
    f.tap(Key::Backspace);  // am Anfang nichts
    CHECK_EQ(f.edit.text(), std::string("abc"));
    CHECK_EQ(f.edit.cursor(), 0);
    f.tap(Key::Delete);  // vor dem Cursor bleibt, Zeichen dahinter fällt weg
    CHECK_EQ(f.edit.text(), std::string("bc"));
    CHECK_EQ(f.edit.cursor(), 0);
    f.tap(Key::End);
    f.tap(Key::KpPeriod);  // Entf über den Ziffernblock, am Ende nichts
    CHECK_EQ(f.edit.text(), std::string("bc"));
    CHECK_EQ(f.edit.cursor(), 2);
    f.tap(Key::Backspace);
    CHECK_EQ(f.edit.text(), std::string("b"));
    CHECK_EQ(f.edit.cursor(), 1);
    f.edit.set_text("xyz");
    f.edit.set_cursor(1);
    f.tap(Key::Backspace);  // Zeichen vor dem Cursor in der Mitte
    CHECK_EQ(f.edit.text(), std::string("yz"));
    CHECK_EQ(f.edit.cursor(), 0);
}

TEST("input: TextEdit Grenze wie +0x32c") {
    Field f(5);  // höchstens 4 Zeichen
    for (const Key k : {Key::A, Key::B, Key::C, Key::D, Key::E, Key::F}) f.tap(k);
    CHECK_EQ(f.edit.text(), std::string("abcd"));
    CHECK_EQ(f.edit.cursor(), 4);
    // Markierung ersetzen geht auch an der Grenze.
    f.tap_with(Key::LeftShift, Key::Left);
    f.tap(Key::Z);
    CHECK_EQ(f.edit.text(), std::string("abcz"));
    // set_text kürzt.
    f.edit.set_text("123456789");
    CHECK_EQ(f.edit.text(), std::string("1234"));
    CHECK_EQ(f.edit.cursor(), 4);
    Field one(1);  // Grenze 1: kein Zeichen passt
    one.tap(Key::A);
    CHECK(one.edit.text().empty());
    CHECK_EQ(TextEdit(0).limit(), 1);
}

TEST("input: TextEdit Strg sperrt Zeichen, nicht die Bearbeitung") {
    Field f;
    f.edit.set_text("ab");
    f.down(Key::LeftCtrl);
    f.tap(Key::C);
    CHECK_EQ(f.edit.text(), std::string("ab"));
    f.tap(Key::Backspace);
    CHECK_EQ(f.edit.text(), std::string("a"));
    f.up(Key::LeftCtrl);
    f.down(Key::RightCtrl);
    f.tap(Key::V);
    CHECK_EQ(f.edit.text(), std::string("a"));
    f.up(Key::RightCtrl);
    f.tick();
    f.tap(Key::V);
    CHECK_EQ(f.edit.text(), std::string("av"));
}

TEST("input: TextEdit Enter und Esc") {
    Field f;
    f.tap(Key::A);
    CHECK(f.tap(Key::Enter) == TextEditResult::Confirm);
    CHECK(f.tap(Key::KpEnter) == TextEditResult::Confirm);
    CHECK(f.tap(Key::Escape) == TextEditResult::Cancel);
    CHECK(f.tap(Key::B) == TextEditResult::None);
    CHECK_EQ(f.edit.text(), std::string("ab"));
    // Das erste Ergebnis im Takt gewinnt, spätere Tasten des Takts wirken nicht mehr.
    f.down(Key::Escape);
    f.down(Key::Enter);
    f.down(Key::C);
    CHECK(f.tick() == TextEditResult::Cancel);
    CHECK_EQ(f.edit.text(), std::string("ab"));
}

TEST("input: TextEdit Deutsch mit Umlauten und Y/Z-Tausch") {
    // Positionscodes: Key::Y (0x15) ist auf QWERTZ die Taste Z, Key::Z (0x2c) die Taste Y.
    for (int swap = 0; swap < 2; ++swap) {
        Field f;
        f.layout = Layout::German;
        f.sampler.set_layout(Layout::German);
        f.sampler.set_yz_swap(swap != 0);
        f.tap(Key::Y);
        f.tap(Key::Z);
        f.tap(Key::Semicolon);
        f.tap(Key::Apostrophe);
        f.tap(Key::LeftBracket);
        f.tap(Key::Minus);
        f.tap_with(Key::LeftShift, Key::Semicolon);
        f.tap_with(Key::LeftShift, Key::Y);
        CHECK_EQ(f.edit.text(), std::string("zy\xf6\xe4\xfc\xdf\xd6Z"));
    }
    Field us;  // gleiche Tasten mit US-Lage
    us.tap(Key::Y);
    us.tap(Key::Z);
    CHECK_EQ(us.edit.text(), std::string("yz"));
}

TEST("input: TextEdit Loslassen einer anderen Taste beendet die Wiederholung (ORIGINAL)") {
    Field f;
    f.down(Key::LeftShift);
    f.tick();
    f.down(Key::A);
    f.tick();  // "A"
    for (int i = 0; i < 10; ++i) f.tick();
    CHECK_EQ(f.edit.text(), std::string("AA"));  // Wiederholung läuft
    // Andere Taste los: Wiederholung endet, obwohl A gehalten bleibt. Wie im Original kommt die Wiederholung
    // dieses Takts noch vor der Auswertung der Loslass-Kanten, schon ohne Umschalt.
    f.up(Key::LeftShift);
    f.tick();
    for (int i = 0; i < 20; ++i) f.tick();
    CHECK_EQ(f.edit.text(), std::string("AAa"));
    CHECK(f.edit.held_key() == Key::Unknown);
}

TEST("input: TextEdit Drücke eines Takts in Reihenfolge des Eintreffens") {
    Field f;
    f.down(Key::S);  // 0x1f
    f.down(Key::Q);  // 0x10, Scancode kleiner
    f.up(Key::S);
    f.up(Key::Q);
    f.tick();
    CHECK_EQ(f.edit.text(), std::string("sq"));
    f.down(Key::X);  // doppelter Tipper
    f.up(Key::X);
    f.down(Key::X);
    f.up(Key::X);
    f.tick();
    CHECK_EQ(f.edit.text(), std::string("sqxx"));
    // Die zuletzt gedrückte Taste wiederholt sich.
    f.down(Key::D);
    f.down(Key::F);
    f.tick();
    for (int i = 0; i < 10; ++i) f.tick();
    CHECK_EQ(f.edit.text(), std::string("sqxxdff"));
}

TEST("input: TextEdit Zeichen aus der Texteingabe des Systems") {
    Field f(4);
    f.edit.set_char_source(CharSource::System);
    f.down(Key::A);  // Positionscode tippt in diesem Modus nichts
    f.text('a');
    f.text(0x20ac);  // Euro
    f.text(0x3b1);   // nicht in cp1252: verworfen
    f.up(Key::A);
    f.tick();
    CHECK_EQ(f.edit.text(), std::string("a\x80"));
    f.tap(Key::Left);
    f.text('@');
    f.text('x');  // Grenze 4: höchstens 3 Zeichen
    f.tick();
    CHECK_EQ(f.edit.text(), std::string("a@\x80"));
    f.tap(Key::Backspace);  // Bearbeitung weiter über Positionscodes
    CHECK_EQ(f.edit.text(), std::string("a\x80"));
}

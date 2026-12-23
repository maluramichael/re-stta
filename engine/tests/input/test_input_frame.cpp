// Tests der Takt-Abtastung (docs/engine/eingabe.md 5: Kanten, Modifikatoren, Cursor, Fokus).
#include "test.h"

#include "input/input_frame.h"

using namespace restta::input;
using restta::platform::Event;
using restta::platform::EventType;
using restta::platform::Key;

namespace {

constexpr double kTick = 1.0 / 30.0;
constexpr bool kRepeat = true;    // Wiederholung des Systems bei gehaltener Taste
constexpr bool kRelative = true;  // Spielcursor folgt der Rohbewegung

Event key_down(Key k, bool repeat = false) {
    Event e;
    e.type = EventType::KeyDown;
    e.key = k;
    e.repeat = repeat;
    return e;
}
Event key_up(Key k) {
    Event e;
    e.type = EventType::KeyUp;
    e.key = k;
    return e;
}
Event mouse(EventType t, int x, int y, uint8_t button = 0) {
    Event e;
    e.type = t;
    e.x = x;
    e.y = y;
    e.button = button;
    return e;
}
Event delta(int dx, int dy) {
    Event e;
    e.type = EventType::MouseDelta;
    e.dx = dx;
    e.dy = dy;
    return e;
}
Event simple(EventType t) {
    Event e;
    e.type = t;
    return e;
}

}  // namespace

TEST("input: Kanten ab, gehalten, los") {
    InputSampler s;
    s.on_event(key_down(Key::A));
    InputFrame f = s.end_tick(kTick);
    CHECK(f.down(Key::A));
    CHECK(f.pressed(Key::A));
    CHECK(!f.released(Key::A));
    REQUIRE(f.presses().size() == 1);
    CHECK(f.presses()[0] == Key::A);
    CHECK_NEAR(f.dt(), kTick, 1e-12);

    f = s.end_tick(kTick);  // gehalten über Takte
    CHECK(f.down(Key::A));
    CHECK(!f.pressed(Key::A));
    CHECK(!f.released(Key::A));
    CHECK(f.presses().empty());

    s.on_event(key_down(Key::A, kRepeat));  // Wiederholung des Systems: keine neue Kante
    f = s.end_tick(kTick);
    CHECK(f.down(Key::A));
    CHECK(!f.pressed(Key::A));

    s.on_event(key_up(Key::A));
    f = s.end_tick(kTick);
    CHECK(!f.down(Key::A));
    CHECK(!f.pressed(Key::A));
    CHECK(f.released(Key::A));

    f = s.end_tick(kTick);
    CHECK(!f.released(Key::A));
}

TEST("input: Tipper innerhalb eines Takts ergibt beide Kanten") {
    InputSampler s;
    s.on_event(key_down(Key::Space));
    s.on_event(key_up(Key::Space));
    InputFrame f = s.end_tick(kTick);
    CHECK(!f.down(Key::Space));
    CHECK(f.pressed(Key::Space));
    CHECK(f.released(Key::Space));

    // Gehaltene Taste los und wieder ab im selben Takt: beide Kanten, weiter gehalten.
    s.on_event(key_down(Key::B));
    s.end_tick(kTick);
    s.on_event(key_up(Key::B));
    s.on_event(key_down(Key::B));
    f = s.end_tick(kTick);
    CHECK(f.down(Key::B));
    CHECK(f.pressed(Key::B));
    CHECK(f.released(Key::B));

    // Doppelter Tipper: zwei Drücke in presses(), Reihenfolge des Eintreffens.
    s.on_event(key_down(Key::X));
    s.on_event(key_up(Key::X));
    s.on_event(key_down(Key::C));
    s.on_event(key_down(Key::X));
    s.on_event(key_up(Key::X));
    f = s.end_tick(kTick);
    REQUIRE(f.presses().size() == 3);
    CHECK(f.presses()[0] == Key::X);
    CHECK(f.presses()[1] == Key::C);
    CHECK(f.presses()[2] == Key::X);
}

TEST("input: ungültige und doppelte Ereignisse") {
    InputSampler s;
    s.on_event(key_up(Key::Q));  // los ohne ab
    s.on_event(key_down(Key::Unknown));
    InputFrame f = s.end_tick(kTick);
    CHECK(!f.released(Key::Q));
    CHECK(!f.down(Key::Unknown));
    CHECK(!f.pressed(Key::Unknown));
    // Erstes Ereignis einer schon gehaltenen Taste mit repeat (z.B. nach Fokusgewinn): gehalten, ohne Kante.
    s.on_event(key_down(Key::W, kRepeat));
    f = s.end_tick(kTick);
    CHECK(f.down(Key::W));
    CHECK(!f.pressed(Key::W));
    s.on_event(key_up(Key::W));
    f = s.end_tick(kTick);
    CHECK(f.released(Key::W));
}

TEST("input: Umschalt, Strg, Alt von beiden Seiten") {
    const struct {
        Key key;
        uint8_t mod;
    } cases[] = {{Key::LeftShift, ModShift}, {Key::RightShift, ModShift}, {Key::LeftCtrl, ModCtrl},
                 {Key::RightCtrl, ModCtrl},  {Key::LeftAlt, ModAlt},      {Key::RightAlt, ModAlt}};
    for (const auto& c : cases) {
        InputSampler s;
        s.on_event(key_down(c.key));
        InputFrame f = s.end_tick(kTick);
        CHECK_EQ(int(f.mods()), int(c.mod));
        CHECK_EQ(f.shift(), c.mod == ModShift);
        CHECK_EQ(f.ctrl(), c.mod == ModCtrl);
        CHECK_EQ(f.alt(), c.mod == ModAlt);
        s.on_event(key_up(c.key));
        f = s.end_tick(kTick);
        CHECK_EQ(int(f.mods()), 0);
    }
    InputSampler s;
    s.on_event(key_down(Key::RightShift));
    s.on_event(key_down(Key::LeftCtrl));
    s.on_event(key_down(Key::RightAlt));
    CHECK_EQ(int(s.end_tick(kTick).mods()), int(ModShift | ModCtrl | ModAlt));
}

TEST("input: Fokusverlust lässt alles los, ohne Loslass-Kanten") {
    InputSampler s;
    s.on_event(key_down(Key::A));
    s.on_event(key_down(Key::LeftShift));
    s.on_event(mouse(EventType::MouseDown, 10, 10, restta::platform::MouseLeft));
    s.end_tick(kTick);
    s.on_event(key_down(Key::Tab));  // Druck im selben Takt wie der Fokusverlust: verworfen
    s.on_event(simple(EventType::FocusLost));
    InputFrame f = s.end_tick(kTick);
    CHECK(f.focus_lost());
    CHECK(!f.focused());
    CHECK(!f.down(Key::A));
    CHECK(!f.released(Key::A));
    CHECK(!f.pressed(Key::Tab));
    CHECK(f.presses().empty());
    CHECK_EQ(int(f.mods()), 0);
    CHECK_EQ(int(f.mouse().buttons), 0);
    CHECK_EQ(int(f.mouse().released), 0);
    // Später gemeldetes Loslassen ergibt nichts.
    s.on_event(simple(EventType::FocusGained));
    s.on_event(key_up(Key::A));
    f = s.end_tick(kTick);
    CHECK(f.focused());
    CHECK(!f.focus_lost());
    CHECK(!f.released(Key::A));
}

TEST("input: clear_keys verwirft Kanten, gehaltene Tasten bleiben stumm") {
    InputSampler s;
    s.on_event(key_down(Key::Enter));
    s.on_event(key_down(Key::LeftShift));
    s.end_tick(kTick);
    s.on_event(key_down(Key::K));  // gesammelt, dann verworfen
    s.clear_keys();
    InputFrame f = s.end_tick(kTick);
    CHECK(!f.down(Key::Enter));
    CHECK(!f.pressed(Key::Enter));
    CHECK(!f.pressed(Key::K));
    CHECK(!f.down(Key::K));
    CHECK(f.presses().empty());
    CHECK(f.shift());  // Umschalt bleibt gehalten
    // ABWEICHUNG zum Original: auch im nächsten Takt kein neuer Druck der gehaltenen Taste.
    s.on_event(key_down(Key::Enter, kRepeat));
    f = s.end_tick(kTick);
    CHECK(!f.pressed(Key::Enter));
    CHECK(!f.down(Key::Enter));
    // Loslassen ohne Kante, danach normal.
    s.on_event(key_up(Key::Enter));
    f = s.end_tick(kTick);
    CHECK(!f.released(Key::Enter));
    s.on_event(key_down(Key::Enter));
    f = s.end_tick(kTick);
    CHECK(f.pressed(Key::Enter));
    CHECK(f.down(Key::Enter));
}

namespace {

// Y drücken und loslassen mit Layout (1 = Deutsch) und Schalter (1 = an).
void check_yz_swap(int layout, int on) {
    InputSampler s;
    s.set_layout(layout ? Layout::German : Layout::English);
    s.set_yz_swap(on != 0);
    s.on_event(key_down(Key::Y));
    InputFrame f = s.end_tick(kTick);
    const bool swapped = layout == 1 && on == 1;
    CHECK_EQ(f.yz_swapped(), swapped);
    CHECK_EQ(f.down(Key::Z), swapped);
    CHECK_EQ(f.pressed(Key::Z), swapped);
    CHECK_EQ(f.down(Key::Y), !swapped);
    REQUIRE(f.presses().size() == 1);
    CHECK(f.presses()[0] == (swapped ? Key::Z : Key::Y));
    s.on_event(key_up(Key::Y));
    f = s.end_tick(kTick);
    CHECK_EQ(f.released(Key::Z), swapped);
    CHECK_EQ(f.released(Key::Y), !swapped);
}

}  // namespace

TEST("input: Y/Z-Tausch nur bei Deutsch und eingeschaltet") {
    for (int layout = 0; layout < 2; ++layout) {
        for (int on = 0; on < 2; ++on) check_yz_swap(layout, on);
    }
}

TEST("input: Umschalten des Y/Z-Tauschs bei gehaltener Taste") {
    InputSampler s;
    s.set_layout(Layout::German);
    s.on_event(key_down(Key::Z));
    s.end_tick(kTick);
    s.set_yz_swap(true);  // wie im Original: Z los, Y gedrückt (Puffervergleich)
    InputFrame f = s.end_tick(kTick);
    CHECK(f.released(Key::Z));
    CHECK(f.pressed(Key::Y));
    CHECK(f.down(Key::Y));
    CHECK(!f.down(Key::Z));
    f = s.end_tick(kTick);
    CHECK(!f.pressed(Key::Y));
    s.on_event(key_up(Key::Z));  // Loslassen der Taste kommt als Y an, nichts bleibt hängen
    f = s.end_tick(kTick);
    CHECK(f.released(Key::Y));
    CHECK(!f.down(Key::Y));
    CHECK(!f.down(Key::Z));
}

TEST("input: Maustasten, Rad, Rohbewegung") {
    using restta::platform::MouseLeft;
    using restta::platform::MouseMiddle;
    using restta::platform::MouseRight;
    InputSampler s;
    s.on_event(mouse(EventType::MouseDown, 5, 5, MouseLeft));
    s.on_event(mouse(EventType::MouseDown, 5, 5, MouseRight));
    s.on_event(mouse(EventType::MouseUp, 5, 5, MouseRight));  // Tipper rechts
    Event w = simple(EventType::MouseWheel);
    w.wheel = 1;
    s.on_event(w);
    s.on_event(w);
    w.wheel = -1;
    s.on_event(w);
    s.on_event(delta(3, -2));
    s.on_event(delta(4, 7));
    InputFrame f = s.end_tick(kTick);
    CHECK_EQ(int(f.mouse().buttons), int(MouseLeft));
    CHECK_EQ(int(f.mouse().pressed), int(MouseLeft | MouseRight));
    CHECK_EQ(int(f.mouse().released), int(MouseRight));
    CHECK_EQ(f.mouse().wheel, 1);
    CHECK_EQ(f.mouse().dx, 7);
    CHECK_EQ(f.mouse().dy, 5);
    f = s.end_tick(kTick);
    CHECK_EQ(int(f.mouse().buttons), int(MouseLeft));
    CHECK_EQ(int(f.mouse().pressed), 0);
    CHECK_EQ(f.mouse().wheel, 0);
    CHECK_EQ(f.mouse().dx, 0);
    s.on_event(mouse(EventType::MouseDown, 5, 5, MouseLeft));  // schon gedrückt: keine Kante
    s.on_event(mouse(EventType::MouseUp, 5, 5, MouseMiddle));  // nicht gedrückt: keine Kante
    f = s.end_tick(kTick);
    CHECK_EQ(int(f.mouse().pressed), 0);
    CHECK_EQ(int(f.mouse().released), 0);
}

TEST("input: Spielcursor folgt dem Systemcursor im Bereich") {
    InputSampler s;
    s.set_view(1280, 960, nullptr);
    s.on_event(mouse(EventType::MouseMove, 640, 480));
    InputFrame f = s.end_tick(kTick);
    CHECK_EQ(f.mouse().x, 320);
    CHECK_EQ(f.mouse().y, 240);
    s.on_event(mouse(EventType::MouseMove, -50, 5000));  // außerhalb: begrenzt
    f = s.end_tick(kTick);
    CHECK_EQ(f.mouse().x, 0);
    CHECK_EQ(f.mouse().y, 479);
    // Bereich ändert sich (wie set_4_fields_2ac_533820): Cursor neu abgebildet und begrenzt.
    s.set_cursor_area(Rect{10, 20, 100, 50});
    s.on_event(mouse(EventType::MouseMove, 1279, 959));
    f = s.end_tick(kTick);
    CHECK_EQ(f.mouse().x, 109);
    CHECK_EQ(f.mouse().y, 69);
    CHECK_EQ(f.area().x, 10);
    CHECK_EQ(f.area().w, 100);
    // Resized ändert die Abbildung.
    Event r = simple(EventType::Resized);
    r.x = 100;
    r.y = 50;
    s.on_event(r);
    s.on_event(mouse(EventType::MouseMove, 50, 25));
    f = s.end_tick(kTick);
    CHECK_EQ(f.mouse().x, 60);
    CHECK_EQ(f.mouse().y, 45);
}

TEST("input: Spielcursor mit Briefkasten") {
    InputSampler s;
    const Rect lb{240, 0, 1440, 1080};
    s.set_view(1920, 1080, &lb);
    s.on_event(mouse(EventType::MouseMove, 240, 0));
    InputFrame f = s.end_tick(kTick);
    CHECK_EQ(f.mouse().x, 0);
    CHECK_EQ(f.mouse().y, 0);
    s.on_event(mouse(EventType::MouseMove, 1679, 1079));
    f = s.end_tick(kTick);
    CHECK_EQ(f.mouse().x, 639);
    CHECK_EQ(f.mouse().y, 479);
    s.on_event(mouse(EventType::MouseMove, 100, 500));  // linker Rand
    f = s.end_tick(kTick);
    CHECK_EQ(f.mouse().x, 0);
    s.on_event(mouse(EventType::MouseMove, 1900, 500));  // rechter Rand
    f = s.end_tick(kTick);
    CHECK_EQ(f.mouse().x, 639);
}

TEST("input: Spielcursor aus Rohbewegung wie das Original") {
    InputSampler s;
    s.set_relative_cursor(true);
    s.set_cursor(320, 240);
    s.on_event(mouse(EventType::MouseMove, 0, 0));  // Systemcursor zählt im relativen Modus nicht
    s.on_event(delta(10, -5));
    s.on_event(delta(3, 1));
    InputFrame f = s.end_tick(kTick);
    CHECK_EQ(f.mouse().x, 333);
    CHECK_EQ(f.mouse().y, 236);
    CHECK_EQ(f.mouse().dx, 13);
    s.on_event(delta(-10000, 10000));  // geklemmt auf [min, min + Größe - 1]
    f = s.end_tick(kTick);
    CHECK_EQ(f.mouse().x, 0);
    CHECK_EQ(f.mouse().y, 479);
    s.on_event(delta(5, -1));  // vom Rand sofort zurück, kein angesammelter Überschuss
    f = s.end_tick(kTick);
    CHECK_EQ(f.mouse().x, 5);
    CHECK_EQ(f.mouse().y, 478);
    // Faktor
    s.set_relative_cursor(kRelative, 0.5);
    s.on_event(delta(3, 0));
    s.on_event(delta(1, 0));
    f = s.end_tick(kTick);
    CHECK_EQ(f.mouse().x, 7);
    // Bereich verkleinert: Cursor wird hineingeklemmt.
    s.set_cursor_area(Rect{0, 0, 4, 4});
    f = s.end_tick(kTick);
    CHECK_EQ(f.mouse().x, 3);
    CHECK_EQ(f.mouse().y, 3);
}

TEST("input: Texteingabe auf cp1252") {
    InputSampler s;
    for (const uint32_t cp : {0x41u, 0xe4u, 0x20acu, 0x85u, 0x100u, 0x0au, 0xdfu, 0x1f600u}) {
        Event e = simple(EventType::Text);
        e.codepoint = cp;
        s.on_event(e);
    }
    const InputFrame f = s.end_tick(kTick);
    CHECK_EQ(f.text(), std::string("A\xe4\x80\xdf"));
    CHECK(s.end_tick(kTick).text().empty());
}

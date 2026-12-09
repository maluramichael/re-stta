// Schaufenster (app/showcase.h, Handbuch 31): Schalter, Kachel, Tempostufen, Pausenregel, Filter der echten Eingaben,
// Ablauf bis "fertig" und das Zeichnen der Einblendung.
#include "test.h"

#include "app/command_line.h"
#include "app/display_control.h"
#include "app/showcase.h"

#include <string>
#include <string_view>
#include <vector>

using restta::app::CommandLine;
using restta::app::Showcase;
using restta::app::ShowcaseInput;
using restta::app::ShowcaseWindow;
using restta::platform::Event;
using restta::platform::EventType;
using restta::platform::Key;

namespace {

// Benannte Wahrheitswerte an den Aufrufen (code/03).
constexpr bool kSilent = false;      // showcase_input: ohne Ton
constexpr bool kSound = true;        // showcase_input: mit Ton
constexpr bool kHeld = true;         // text: gehaltene Taste (Wiederholung)
constexpr bool kForeground = false;  // start_window_*: kein Hintergrundmodus
constexpr bool kBackground = true;   // start_window_*: Hintergrundmodus

CommandLine parse(std::vector<std::string_view> args) {
    return restta::app::parse_command_line(std::span<const std::string_view>(args));
}

Event key_down(Key k, bool repeat = false) {
    Event e;
    e.type = EventType::KeyDown;
    e.key = k;
    e.repeat = repeat;
    return e;
}

Event text(char32_t c, bool repeat = false) {
    Event e;
    e.type = EventType::Text;
    e.codepoint = static_cast<uint32_t>(c);
    e.repeat = repeat;
    return e;
}

}  // namespace

TEST("app: Schaufenster, Kachel aus x,y,b,h") {
    using restta::app::parse_showcase_window;
    const auto w = parse_showcase_window("100,50,960,540");
    REQUIRE(w.has_value());
    CHECK((*w == ShowcaseWindow{100, 50, 960, 540}));
    // Bildschirme links und über dem Hauptbildschirm haben negative Lagen.
    const auto neg = parse_showcase_window("-1920,-30,1280,720");
    REQUIRE(neg.has_value());
    CHECK_EQ(neg->x, -1920);
    CHECK_EQ(neg->y, -30);
    // Kachel außerhalb der Bildschirme (versteckter Lauf) ist erlaubt.
    CHECK(parse_showcase_window("-32000,-32000,640,480").has_value());
    for (const char* bad :
         {"", "1,2,3", "1,2,3,4,5", "a,2,3,4", "0,0,0,480", "0,0,640,0", "0,0,-5,480", "0,0,99999,480"})
        CHECK(!parse_showcase_window(bad).has_value());
}

TEST("app: Schaufenster, Tempo aus -showcase-speed") {
    using restta::app::parse_showcase_speed;
    CHECK_EQ(parse_showcase_speed("1").value_or(-1), 1);
    CHECK_EQ(parse_showcase_speed("128").value_or(-1), 128);
    CHECK_EQ(parse_showcase_speed("max").value_or(-1), 0);  // 0 ist ungebremst (LoopConfig::speed)
    CHECK_EQ(parse_showcase_speed("MAX").value_or(-1), 0);
    for (const char* bad : {"", "0", "129", "-4", "schnell", "4x"}) CHECK(!parse_showcase_speed(bad).has_value());
}

TEST("app: Schaufenster, Stufen der Tempotasten") {
    using restta::app::showcase_speed_step;
    int s = 1;
    const int up[] = {2, 4, 8, 16, 32, 64, 128, 0, 0};  // darüber max, max bleibt max
    for (const int want : up) {
        s = showcase_speed_step(s, +1);
        CHECK_EQ(s, want);
    }
    const int down[] = {128, 64, 32, 16, 8, 4, 2, 1, 1};  // aus max zurück auf 128, aus 1 bleibt 1
    for (const int want : down) {
        s = showcase_speed_step(s, -1);
        CHECK_EQ(s, want);
    }
    // Ein Wert zwischen den Stufen (--speed 3) springt zur nächsten Stufe in der Richtung.
    CHECK_EQ(showcase_speed_step(3, +1), 4);
    CHECK_EQ(showcase_speed_step(3, -1), 2);
    CHECK_EQ(showcase_speed_step(100, +1), 128);
    CHECK_EQ(showcase_speed_step(5, 0), 5);
    CHECK_EQ(restta::app::showcase_speed_text(8), std::string("8x"));
    CHECK_EQ(restta::app::showcase_speed_text(0), std::string("max"));
}

TEST("app: Schaufenster, Pause ab dem Ende des Zeichnens") {
    using restta::app::showcase_frame_seconds;
    CHECK_NEAR(showcase_frame_seconds(0.0), 0.007, 1e-12);    // mindestens 7 ms
    CHECK_NEAR(showcase_frame_seconds(0.002), 0.007, 1e-12);  // doppelt wäre 4 ms: die 7 ms gelten
    CHECK_NEAR(showcase_frame_seconds(0.010), 0.020, 1e-12);  // doppelt so lang wie das Bild
    CHECK_NEAR(showcase_frame_seconds(0.017), 0.034, 1e-12);
    CHECK_NEAR(showcase_frame_seconds(5.0), 0.25, 1e-12);  // höchstens 0,25 s
}

TEST("app: Schaufenster, echte Eingaben ändern den Lauf nicht") {
    // Esc und Schließen beenden; Fokus und Größe gehen durch, sonst stimmt die Anzeige nicht.
    CHECK(restta::app::showcase_input(key_down(Key::Escape), kSilent) == ShowcaseInput::Quit);
    CHECK(restta::app::showcase_input(key_down(Key::Escape), kSound) == ShowcaseInput::Quit);
    Event quit;
    quit.type = EventType::Quit;
    CHECK(restta::app::showcase_input(quit, kSilent) == ShowcaseInput::Pass);
    for (const EventType t : {EventType::FocusGained, EventType::FocusLost, EventType::Resized}) {
        Event e;
        e.type = t;
        CHECK(restta::app::showcase_input(e, kSilent) == ShowcaseInput::Pass);
    }
    // Maus, Rad, Rohbewegung, Alt+Enter, andere Tasten und Text fallen weg.
    for (const EventType t : {EventType::MouseMove, EventType::MouseDown, EventType::MouseUp, EventType::MouseWheel,
                              EventType::MouseDelta, EventType::DisplayToggle, EventType::KeyUp}) {
        Event e;
        e.type = t;
        CHECK(restta::app::showcase_input(e, kSilent) == ShowcaseInput::Drop);
    }
    for (const Key k : {Key::Enter, Key::Space, Key::F10, Key::A, Key::D1})
        CHECK(restta::app::showcase_input(key_down(k), kSilent) == ShowcaseInput::Drop);
    CHECK(restta::app::showcase_input(text('x'), kSilent) == ShowcaseInput::Drop);
}

TEST("app: Schaufenster, Tempotasten zählen den Druck, nicht die Wiederholung, und nicht mit Ton") {
    using restta::app::showcase_input;
    CHECK(showcase_input(text('+'), kSilent) == ShowcaseInput::Faster);
    CHECK(showcase_input(text('-'), kSilent) == ShowcaseInput::Slower);
    CHECK(showcase_input(text('+', kHeld), kSilent) == ShowcaseInput::Drop);  // gehaltene Taste springt nicht
    CHECK(showcase_input(text('-', kHeld), kSilent) == ShowcaseInput::Drop);
    CHECK(showcase_input(text('+'), kSound) == ShowcaseInput::Drop);  // mit Ton keine Tempotasten
    CHECK(showcase_input(text('-'), kSound) == ShowcaseInput::Drop);
    // Ziffernblock und Hauptblock schicken dasselbe Zeichen, die Tasten selbst bleiben ohne Wirkung (sonst zählte ein
    // Druck doppelt).
    for (const Key k : {Key::KpPlus, Key::KpMinus, Key::Minus, Key::Equals})
        CHECK(showcase_input(key_down(k), kSilent) == ShowcaseInput::Drop);

    Showcase sc({.sound = false, .hold = false, .speed = 4});
    CHECK_EQ(sc.on_input(ShowcaseInput::Faster).value_or(-1), 8);
    CHECK_EQ(sc.speed(), 8);
    CHECK_EQ(sc.on_input(ShowcaseInput::Slower).value_or(-1), 4);
    CHECK(!sc.on_input(ShowcaseInput::Drop).has_value());
    CHECK(!sc.on_input(ShowcaseInput::Quit).has_value());
    Showcase with_sound({.sound = true, .hold = false, .speed = 1});
    CHECK(!with_sound.on_input(ShowcaseInput::Faster).has_value());
    CHECK_EQ(with_sound.speed(), 1);
    Showcase at_start({.sound = false, .hold = false, .speed = 1});
    CHECK(!at_start.on_input(ShowcaseInput::Slower).has_value());  // unter 1x geht es nicht
}

TEST("app: Schaufenster, Einblendung und Ende nach 10 Sekunden") {
    Showcase sc({.sound = false, .hold = false, .speed = 4});
    sc.set_mission("C1M2");
    std::vector<std::string> lines = sc.overlay(2);
    REQUIRE(lines.size() == 2);
    CHECK_EQ(lines[0], std::string("Mission C1M2"));
    CHECK_EQ(lines[1], std::string("Hilfen: 2   Tempo 4x"));
    sc.set_step("zum Loch 1");
    CHECK_EQ(sc.overlay(2)[0], std::string("Mission C1M2: zum Loch 1"));

    const Showcase menu({.sound = false, .hold = false, .speed = 1});
    CHECK_EQ(menu.overlay(0)[0], std::string("Menu"));  // außerhalb eines Einsatzes

    CHECK(!sc.finished());
    CHECK(!sc.quit_due(1000.0));
    sc.finish(100.0, 0);
    sc.finish(500.0, 3);  // nur der erste Aufruf zählt
    CHECK(sc.finished());
    lines = sc.overlay(3);
    REQUIRE(lines.size() == 1);
    CHECK_EQ(lines[0], std::string("fertig, Hilfen: 3"));
    CHECK(!sc.quit_due(109.9));
    CHECK(sc.quit_due(110.0));

    // Ein Skript, das mit Fehler endet, hat nicht "fertig" gespielt: der Text sagt es.
    Showcase failed({.sound = false, .hold = false, .speed = 1});
    failed.finish(10.0, 3);
    CHECK_EQ(failed.overlay(1)[0], std::string("abgebrochen, Exit 3, Hilfen: 1"));

    // Mit -showcase-hold bleibt das Fenster offen.
    Showcase hold({.sound = false, .hold = true, .speed = 1});
    hold.finish(100.0, 0);
    CHECK(!hold.quit_due(100000.0));
    CHECK_EQ(hold.overlay(0)[0], std::string("fertig, Hilfen: 0"));
}

TEST("app: Schaufenster, Schalter der Kommandozeile mit einfachem und doppeltem Strich") {
    // Genau die Zeile, die tools/showcase.ps1 des Playbooks im Trockenlauf druckt (-DryRun, "-" bzw. "--").
    for (const char* dash : {"-", "--"}) {
        const std::string d = dash;
        const std::string showcase = d + "showcase", window = d + "showcase-window", speed = d + "showcase-speed",
                          sound = d + "showcase-sound", hold = d + "showcase-hold";
        const CommandLine cl =
            parse({"--data", "D:/Games/stta/restta", showcase, window, "0,40,960,540", speed, "4", sound, hold});
        CHECK(cl.warnings.empty());
        CHECK(cl.showcase);
        REQUIRE(cl.showcase_window.has_value());
        CHECK((*cl.showcase_window == ShowcaseWindow{0, 40, 960, 540}));
        CHECK_EQ(cl.speed_factor(), 4);
        CHECK(cl.showcase_sound);
        CHECK(cl.showcase_hold);
        // Kein Hintergrundmodus: das Fenster steht sichtbar in der Kachel.
        CHECK(!cl.background_requested());
        CHECK(cl.speed_mode());
    }
    // max ist ungebremst.
    const CommandLine fast = parse({"-showcase", "-showcase-speed", "max"});
    CHECK(fast.warnings.empty());
    CHECK_EQ(fast.speed_factor(), 0);
    // Ohne -showcase-speed Echtzeit; ohne die Schalter ändert sich nichts.
    const CommandLine plain = parse({"-showcase"});
    CHECK_EQ(plain.speed_factor(), 1);
    CHECK(!plain.showcase_sound);
    const CommandLine none = parse({});
    CHECK(!none.showcase);
    CHECK(!none.showcase_window.has_value());
    // --speed gilt, wenn beides steht (der Entwicklerschalter geht vor).
    CHECK_EQ(parse({"-showcase", "-showcase-speed", "4", "--speed", "2"}).speed_factor(), 2);
}

TEST("app: Schaufenster, falsche Werte geben eine Warnung und lassen die Einstellung leer") {
    const CommandLine bad = parse({"-showcase-window", "1,2,3", "-showcase-speed", "schnell"});
    CHECK_EQ(bad.warnings.size(), 2u);
    CHECK(!bad.showcase_window.has_value());
    CHECK_EQ(bad.speed_factor(), 1);
    const CommandLine missing = parse({"-showcase-window"});
    CHECK_EQ(missing.warnings.size(), 1u);
}

TEST("app: Schaufenster, Fenster genau auf der Kachel, ohne Fokus, nie Vollbild") {
    using restta::app::start_window_config;
    using restta::app::start_window_mode;
    const restta::config::DisplaySettings d;
    const CommandLine cl =
        parse({"--showcase", "--showcase-window", "-1920,40,960,540", "--fullscreen", "--mode", "fullscreen"});
    const restta::platform::WindowConfig wc = start_window_config(d, cl, kForeground);
    CHECK(wc.placed);
    CHECK_EQ(wc.x, -1920);
    CHECK_EQ(wc.y, 40);
    CHECK_EQ(wc.outer_width, 960);
    CHECK_EQ(wc.outer_height, 540);
    CHECK(!wc.activate);  // nimmt keinen Fokus; damit sind Alt+Enter und jeder Wechsel in den Vollbildmodus aus
    CHECK(wc.visible);
    CHECK(!wc.fullscreen);
    CHECK(start_window_mode(d, cl, kForeground) == restta::platform::WindowMode::Windowed);  // auch mit --fullscreen
    // Ohne Kachel gilt die Vorgabe, ohne -showcase bleibt alles beim Alten (kein Platz, Aktivierung wie bisher).
    const restta::platform::WindowConfig fallback = start_window_config(d, parse({"-showcase"}), kForeground);
    CHECK(fallback.placed);
    CHECK_EQ(fallback.outer_width, restta::app::kDefaultShowcaseWindow.width);
    const restta::platform::WindowConfig plain = start_window_config(d, parse({}), kForeground);
    CHECK(!plain.placed);
    CHECK(plain.activate);
    // Der Hintergrundmodus (Testläufe) geht vor: hinten, ohne Kachel.
    const restta::platform::WindowConfig bg = start_window_config(d, cl, kBackground);
    CHECK(!bg.placed);
    CHECK(!bg.activate);
    // -showcase zusammen mit --headless ist ein Fehler, jeder Schalter allein nicht.
    CHECK(!restta::app::check_showcase(parse({"-showcase", "--headless"})));
    CHECK(restta::app::check_showcase(parse({"-showcase"})));
    CHECK(restta::app::check_showcase(parse({"--headless"})));
    CHECK(restta::app::showcase_orphans(parse({"-showcase", "-showcase-hold"})).empty());
    CHECK_EQ(restta::app::showcase_orphans(parse({"-showcase-window", "0,0,640,480", "-showcase-hold"})).size(), 2u);
}

TEST("app: Schaufenster, Zeilen aus showcase.ps1 -DryRun des Playbooks lesen ohne Warnung") {
    // Wörtlich aus dem Trockenlauf mit -Speed 4 -Sound -Hold (Eintrag mit "dash": "--" bzw. ohne, dann mit "-").
    const CommandLine dashes = parse({"--data", "D:/Games/stta/restta", "--seed", "5", "--script",
                                      "tools/restta-scripts/kampagne-c1-sieg.txt", "--showcase", "--showcase-window",
                                      "0,0,1920,2088", "--showcase-speed", "4", "--showcase-sound", "--showcase-hold"});
    CHECK(dashes.warnings.empty());
    CHECK(dashes.showcase && dashes.showcase_sound && dashes.showcase_hold);
    CHECK_EQ(dashes.speed_factor(), 4);
    CHECK(dashes.debug_interface());
    const CommandLine single = parse({"--data", "D:/Games/stta/restta", "-showcase", "-showcase-window",
                                      "1920,0,1920,2088", "-showcase-speed", "4", "-showcase-sound", "-showcase-hold"});
    CHECK(single.warnings.empty());
    CHECK_EQ(single.showcase_window->x, 1920);
    // -Speed max: ungebremst.
    const CommandLine fast = parse({"-showcase", "-showcase-window", "0,0,960,540", "-showcase-speed", "max"});
    CHECK(fast.warnings.empty());
    CHECK_EQ(fast.speed_factor(), 0);
    // Eine Kachel außerhalb der Bildschirme (versteckter Lauf) und eine mit negativem Ursprung.
    CHECK(parse({"-showcase", "-showcase-window", "-32000,-32000,960,540"}).warnings.empty());
    CHECK(parse({"-showcase", "-showcase-window", "-1920,0,960,540"}).warnings.empty());
}

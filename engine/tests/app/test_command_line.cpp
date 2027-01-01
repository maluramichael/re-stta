// Tests der Startschalter (app/command_line.h): Originalschalter, eigene Schalter, Testschalter --settings, --click,
// --key, --shot mit ihren Ereignissen und dem Bildschirmfoto (app/screenshot.h), seit Welle 6 --mission und --seed. Die
// Startablauf-Tests liegen seit Welle 4 in tests/app/test_startup.cpp.
#include "test.h"

#include "app/command_line.h"
#include "app/screenshot.h"
#include "app/sweep.h"
#include "core/files.h"
#include "input/cursor.h"
#include "input/input_frame.h"
#include "mission/level_table.h"
#include "re/png.h"
#include "render/display.h"

#include <cstdint>
#include <ctime>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using restta::app::CommandLine;
using restta::app::parse_command_line;
using restta::platform::Event;
using restta::platform::EventType;
using restta::platform::Key;

namespace {

CommandLine parse(std::vector<std::string_view> args) {
    return parse_command_line(std::span<const std::string_view>(args));
}

}  // namespace

TEST("app: Startschalter des Originals als ganze Wörter") {
    // ABWEICHUNG zum strstr des Originals: "sounddevice 2" setzt nicht "sound".
    CommandLine a = parse({"sounddevice", "2"});
    CHECK(!a.sound.has_value());
    REQUIRE(a.sound_device.has_value());
    CHECK_EQ(*a.sound_device, 2);
    CHECK(a.sound_enabled());

    CommandLine b = parse({"sound", "0", "soundsetlatency", "120", "soundsoftwareonly", "nonexclusive", "nomovies",
                           "debuglog", "cbugeye"});
    REQUIRE(b.sound.has_value());
    CHECK(!*b.sound);
    CHECK(!b.sound_enabled());
    REQUIRE(b.sound_latency.has_value());
    CHECK_EQ(*b.sound_latency, 120);
    CHECK(b.sound_software_only);
    CHECK(b.nonexclusive);
    CHECK(b.no_movies);
    CHECK(b.debug_log);
    CHECK(b.cbugeye);
    CHECK(b.warnings.empty());

    // Groß-/Kleinschreibung zählt wie im Original, Teilwörter treffen nicht.
    const CommandLine c = parse({"NoMovies", "nomoviesx"});
    CHECK(!c.no_movies);
    CHECK_EQ(c.warnings.size(), size_t{2});
}

TEST("app: Startschalter sound ohne Zahl behält die Vorgabe (ORIGINAL)") {
    // ORIGINAL: sscanf("sound %d") scheitert ohne Zahl, der Ton bleibt an (0x401b10).
    const CommandLine a = parse({"sound"});
    CHECK(!a.sound.has_value());
    CHECK(a.sound_enabled());
    CHECK(a.warnings.empty());
    // "sound" vor einem anderen Schalter: der Schalter bleibt ein Schalter.
    const CommandLine b = parse({"sound", "nomovies"});
    CHECK(!b.sound.has_value());
    CHECK(b.no_movies);
    // Zahl wie %d: Vorzeichen, Rest nach den Ziffern zählt nicht.
    CommandLine c = parse({"sound", "-3x"});
    REQUIRE(c.sound.has_value());
    CHECK(*c.sound);
    // sounddevice und soundsetlatency ohne Zahl: 0 (switch_value).
    CommandLine d = parse({"sounddevice", "soundsetlatency"});
    REQUIRE(d.sound_device.has_value());
    CHECK_EQ(*d.sound_device, 0);
    REQUIRE(d.sound_latency.has_value());
    CHECK_EQ(*d.sound_latency, 0);
}

TEST("app: eigene Startschalter mit --") {
    const CommandLine a = parse({"--frames", "60", "--ticks", "90", "--data", "D:/Spiel dir", "--fullscreen",
                                 "--background", "--tone", "--nosound", "--novsync", "--debug"});
    CHECK_EQ(a.frames, 60);
    CHECK_EQ(a.ticks, 90);
    CHECK_EQ(a.data_dir, std::string("D:/Spiel dir"));
    CHECK(a.fullscreen);
    CHECK(a.background);
    CHECK(a.tone);
    CHECK(a.no_sound);
    CHECK(!a.sound_enabled());
    CHECK(a.no_vsync);
    CHECK(a.debug);
    CHECK(a.warnings.empty());

    const CommandLine b = parse({"--frames", "x", "--ticks", "-1", "--quatsch", "--data"});
    CHECK_EQ(b.frames, 0);
    CHECK_EQ(b.ticks, 0);
    CHECK_EQ(b.warnings.size(), size_t{4});

    const char* argv[] = {"restta.exe", "--frames", "5", "nomovies"};
    const CommandLine c = parse_command_line(4, argv);
    CHECK_EQ(c.frames, 5);
    CHECK(c.no_movies);
}

TEST("app: Testschalter --settings, --click, --key, --shot") {
    CommandLine a = parse({"--settings", "C:/tmp/x/eigene.ini", "--click", "320,240,30", "--click", " 0, 479 ,1",
                           "--key", "Esc,40", "--key", "enter,2", "--shot", "60", "--shot", "10,60,5"});
    CHECK(a.warnings.empty());
    CHECK_EQ(a.settings_path, std::string("C:/tmp/x/eigene.ini"));
    REQUIRE(a.clicks.size() == 2);
    CHECK_EQ(a.clicks[0].x, 320);
    CHECK_EQ(a.clicks[0].y, 240);
    CHECK_EQ(a.clicks[0].frame, 30);
    CHECK_EQ(a.clicks[1].x, 0);
    CHECK_EQ(a.clicks[1].y, 479);
    CHECK_EQ(a.clicks[1].frame, 1);
    REQUIRE(a.keys.size() == 2);
    CHECK(a.keys[0].key == Key::Escape);
    CHECK_EQ(a.keys[0].frame, 40);
    CHECK(a.keys[1].key == Key::Enter);
    // Bilder aufsteigend ohne doppelte.
    REQUIRE(a.shots.size() == 3);
    CHECK_EQ(a.shots[0], 5);
    CHECK_EQ(a.shots[1], 10);
    CHECK_EQ(a.shots[2], 60);
    CHECK(restta::app::wants_shot(a, 60));
    CHECK(!restta::app::wants_shot(a, 61));
    CHECK_EQ(restta::app::last_scripted_frame(a), 60);

    // Kaputte Werte: Warnung, nichts übernommen; der Wert gehört trotzdem zum Schalter.
    const CommandLine b = parse({"--click", "1,2", "--click", "-1,2,3", "--click", "1,2,0", "--key", "Hyper,3", "--key",
                                 "A", "--shot", "0", "--shot", "4,x", "--settings"});
    CHECK(b.clicks.empty());
    CHECK(b.keys.empty());
    CHECK(b.shots.empty());
    CHECK(b.settings_path.empty());
    CHECK_EQ(b.warnings.size(), size_t{8});
}

TEST("app: Tastennamen für --key") {
    CHECK(restta::key_from_name("Esc") == Key::Escape);
    CHECK(restta::key_from_name("ESCAPE") == Key::Escape);
    CHECK(restta::key_from_name("Return") == Key::Enter);
    CHECK(restta::key_from_name("space") == Key::Space);
    CHECK(restta::key_from_name("F12") == Key::F12);
    CHECK(restta::key_from_name("z") == Key::Z);
    CHECK(restta::key_from_name("0") == Key::D0);
    CHECK(restta::key_from_name("PageDown") == Key::PageDown);
    CHECK(restta::key_from_name("KpMinus") == Key::KpMinus);
    CHECK(restta::key_from_name("kpplus") == Key::KpPlus);
    CHECK(restta::key_from_name("Kp7") == Key::Kp7);
    CHECK(restta::key_from_name("KpEnter") == Key::KpEnter);
    CHECK(restta::key_from_name("Shift") == Key::LeftShift);
    CHECK(!restta::key_from_name("Kp10").has_value());
    CHECK(!restta::key_from_name("").has_value());
    CHECK(!restta::key_from_name("F13").has_value());
}

TEST("app: --click und --key ergeben Ereignisse nach ihrem Bild und Loslassen im nächsten") {
    const CommandLine cl = parse({"--click", "320,240,30", "--key", "Enter,30", "--click", "10,20,31"});
    const restta::render::Display d;  // 640x480 im Fenster 640x480
    CHECK(restta::app::scripted_events(cl, 29, d).empty());

    const std::vector<Event> e30 = restta::app::scripted_events(cl, 30, d);
    REQUIRE(e30.size() == 3);
    CHECK(e30[0].type == EventType::MouseMove);
    CHECK(e30[1].type == EventType::MouseDown);
    CHECK_EQ(e30[1].button, uint8_t{restta::platform::MouseLeft});
    CHECK_EQ(e30[1].x, 320);
    CHECK_EQ(e30[1].y, 240);
    CHECK(e30[2].type == EventType::KeyDown);
    CHECK(e30[2].key == Key::Enter);

    // Bild 31: erst das Loslassen aus Bild 30, dann der neue Klick.
    const std::vector<Event> e31 = restta::app::scripted_events(cl, 31, d);
    REQUIRE(e31.size() == 4);
    CHECK(e31[0].type == EventType::MouseUp);
    CHECK_EQ(e31[0].x, 320);
    CHECK(e31[1].type == EventType::KeyUp);
    CHECK(e31[2].type == EventType::MouseMove);
    CHECK(e31[3].type == EventType::MouseDown);
    CHECK_EQ(e31[3].x, 10);
    CHECK_EQ(e31[3].y, 20);
    const std::vector<Event> e32 = restta::app::scripted_events(cl, 32, d);
    REQUIRE(e32.size() == 1);
    CHECK(e32[0].type == EventType::MouseUp);
}

namespace {

// --click auf (x, y) im Fenster der Anzeige d und über die Cursor-Abbildung zurück auf den logischen Pixel.
void check_click_roundtrip(const restta::render::Display& d, int x, int y) {
    const restta::render::DisplayRect v = d.viewport();
    const restta::input::Rect view{v.x, v.y, v.width, v.height};
    const restta::input::Rect area{0, 0, 640, 480};
    // Bei kleineren Fenstern fallen mehrere logische Pixel auf ein Fensterpixel; geprüft wird dort nur der Rand.
    const bool exact = v.width >= 640 && v.height >= 480;
    CommandLine cl;
    cl.clicks.push_back({x, y, 1});
    const std::vector<Event> e = restta::app::scripted_events(cl, 1, d);
    REQUIRE(e.size() == 2);
    const restta::input::Point p = restta::input::window_to_game(e[1].x, e[1].y, view, area);
    if (exact) {
        CHECK_EQ(p.x, x);
        CHECK_EQ(p.y, y);
    } else {
        CHECK(p.x >= x - 2 && p.x <= x + 2);
        CHECK(p.y >= y - 2 && p.y <= y + 2);
    }
}

}  // namespace

TEST("app: --click trifft über die Eingabe denselben logischen Pixel, auch mit Briefkasten") {
    // Fensterpixel aus dem Briefkasten der Anzeige, zurück über die Cursor-Abbildung der Eingabe wie in
    // Engine::on_input (Briefkasten der Anzeige, Bereich der logischen Fläche).
    const int sizes[][2] = {{640, 480}, {960, 720}, {1280, 720}, {800, 600}, {1024, 1024}, {333, 250}};
    for (const auto& s : sizes) {
        restta::render::Display d;
        d.set_window_size(s[0], s[1]);
        for (const int x : {0, 1, 319, 320, 638, 639}) {
            for (const int y : {0, 1, 239, 240, 478, 479}) check_click_roundtrip(d, x, y);
        }
    }
}

TEST("app: --log names the log file of a run") {
    CHECK(parse({"--log", "D:/tmp/run/restta.log"}).log_path == "D:/tmp/run/restta.log");
    CHECK(parse({}).log_path.empty());
}

TEST("app: Debug-Schnittstelle --script und --debug-dir") {
    const CommandLine none = parse({"--frames", "10"});
    CHECK(!none.debug_interface());
    const CommandLine a = parse({"--script", "C:/x/c1m1a.txt", "--background"});
    CHECK(a.debug_interface());
    CHECK_EQ(a.script_path, std::string("C:/x/c1m1a.txt"));
    CHECK(a.debug_dir.empty());
    CHECK(a.background);
    const CommandLine b = parse({"--debug-dir", "D:/tmp/dbg"});
    CHECK(b.debug_interface());
    CHECK_EQ(b.debug_dir, std::string("D:/tmp/dbg"));
    CHECK(b.warnings.empty());
    const CommandLine c = parse({"--script"});
    CHECK(!c.debug_interface());
    CHECK_EQ(c.warnings.size(), size_t{1});
}

namespace {

// logical_to_window für (x, 318) trifft den Fensterpunkt, an dem --click drückt.
void check_logical_to_window(const restta::render::Display& d, int x) {
    CommandLine cl;
    cl.clicks.push_back({x, 318, 1});
    const std::vector<Event> e = restta::app::scripted_events(cl, 1, d);
    REQUIRE(e.size() == 2);
    const restta::input::Point w = restta::app::logical_to_window(d, x, 318);
    CHECK_EQ(w.x, e[0].x);
    CHECK_EQ(w.y, e[0].y);
}

}  // namespace

TEST("app: logical_to_window gleich dem Punkt von --click") {
    for (const auto& s : {std::pair{640, 480}, std::pair{1280, 720}, std::pair{333, 250}}) {
        restta::render::Display d;
        d.set_window_size(s.first, s.second);
        for (const int x : {0, 112, 639}) check_logical_to_window(d, x);
    }
}

TEST("app: --click über den InputSampler: Drücken und Loslassen mit Spielcursor") {
    const CommandLine cl = parse({"--click", "320,240,30"});
    const restta::render::Display d;
    restta::input::InputSampler s;
    const restta::render::DisplayRect v = d.viewport();
    const restta::input::Rect view{v.x, v.y, v.width, v.height};
    s.set_view(d.window_width(), d.window_height(), &view);
    for (const Event& e : restta::app::scripted_events(cl, 30, d)) s.on_event(e);
    const restta::input::InputFrame a = s.end_tick(1.0 / 30.0);
    CHECK_EQ(a.mouse().pressed, uint8_t{restta::platform::MouseLeft});
    CHECK_EQ(a.mouse().x, 320);
    CHECK_EQ(a.mouse().y, 240);
    for (const Event& e : restta::app::scripted_events(cl, 31, d)) s.on_event(e);
    const restta::input::InputFrame b = s.end_tick(1.0 / 30.0);
    CHECK_EQ(b.mouse().released, uint8_t{restta::platform::MouseLeft});
    CHECK_EQ(b.mouse().buttons, uint8_t{0});
    CHECK_EQ(b.mouse().x, 320);
    CHECK_EQ(b.mouse().y, 240);
}

TEST("app: --key mit Haltedauer NAME,BILD,BILDER") {
    CommandLine a = parse({"--key", "Left,50,12", "--key", "KpMinus,40", "--key", "Up, 7 , 3 "});
    CHECK(a.warnings.empty());
    REQUIRE(a.keys.size() == 3);
    CHECK(a.keys[0].key == Key::Left);
    CHECK_EQ(a.keys[0].frame, 50);
    CHECK_EQ(a.keys[0].hold, 12);
    CHECK_EQ(a.keys[1].hold, 1);  // Vorgabe wie vor Welle 5
    CHECK_EQ(a.keys[2].frame, 7);
    CHECK_EQ(a.keys[2].hold, 3);
    CHECK_EQ(restta::app::last_scripted_frame(a), 62);

    const restta::render::Display d;
    const std::vector<Event> e50 = restta::app::scripted_events(a, 50, d);
    REQUIRE(e50.size() == 1);
    CHECK(e50[0].type == EventType::KeyDown);
    CHECK(e50[0].key == Key::Left);
    for (uint64_t f = 51; f < 62; ++f) {
        for (const Event& e : restta::app::scripted_events(a, f, d)) CHECK(e.key != Key::Left);
    }
    const std::vector<Event> e62 = restta::app::scripted_events(a, 62, d);
    REQUIRE(e62.size() == 1);
    CHECK(e62[0].type == EventType::KeyUp);
    CHECK(e62[0].key == Key::Left);

    // Kaputte Haltedauer: Warnung, Taste nicht übernommen.
    const CommandLine b = parse({"--key", "Left,5,0", "--key", "Left,5,x", "--key", "Left,5,2,1"});
    CHECK(b.keys.empty());
    CHECK_EQ(b.warnings.size(), size_t{3});
}

TEST("app: --key mit Ziffernblock kommt als Taste im InputFrame an (Einsatz)") {
    // Wie Engine::on_input: Testschalter -> InputSampler -> InputFrame je Tick; der Empfänger (Front End oder Einsatz)
    // bekommt denselben InputFrame. KpMinus zoomt im Einsatz beim Drücken (input/bindings.cpp, L_47ccba), Kp4 und Kp6
    // wählen Voreinstellungen; gehaltene Tasten sehen jeden Tick down().
    const CommandLine cl = parse({"--key", "KpMinus,10", "--key", "Kp4,10,3", "--key", "KpEnter,10"});
    REQUIRE(cl.warnings.empty());
    const restta::render::Display d;
    restta::input::InputSampler s;
    for (const Event& e : restta::app::scripted_events(cl, 10, d)) s.on_event(e);
    const restta::input::InputFrame a = s.end_tick(1.0 / 30.0);
    CHECK(a.pressed(Key::KpMinus));
    CHECK(a.down(Key::KpMinus));
    CHECK(a.pressed(Key::Kp4));
    CHECK(a.pressed(Key::KpEnter));
    REQUIRE(a.presses().size() == 3);
    CHECK(a.presses()[0] == Key::KpMinus);

    for (const Event& e : restta::app::scripted_events(cl, 11, d)) s.on_event(e);
    const restta::input::InputFrame b = s.end_tick(1.0 / 30.0);
    CHECK(b.released(Key::KpMinus));
    CHECK(!b.down(Key::KpMinus));
    CHECK(b.down(Key::Kp4));  // noch gehalten
    CHECK(!b.pressed(Key::Kp4));

    for (const Event& e : restta::app::scripted_events(cl, 12, d)) s.on_event(e);
    CHECK(s.end_tick(1.0 / 30.0).down(Key::Kp4));
    for (const Event& e : restta::app::scripted_events(cl, 13, d)) s.on_event(e);
    const restta::input::InputFrame c = s.end_tick(1.0 / 30.0);
    CHECK(c.released(Key::Kp4));
    CHECK(!c.down(Key::Kp4));

    // Drücken und Loslassen zwischen zwei Ticks (Bildrate über 30 Hz): beide Kanten im selben InputFrame, der Druck
    // geht nicht verloren (input/input_frame.h).
    restta::input::InputSampler q;
    for (const Event& e : restta::app::scripted_events(cl, 10, d)) q.on_event(e);
    for (const Event& e : restta::app::scripted_events(cl, 11, d)) q.on_event(e);
    const restta::input::InputFrame f = q.end_tick(1.0 / 30.0);
    CHECK(f.pressed(Key::KpMinus));
    CHECK(f.released(Key::KpMinus));
}

TEST("app: Bildschirmfoto als PNG (--shot)") {
    // Leser mit erfundenem Bild: Rot = x, Grün = y, Blau 7, Alpha wird verworfen.
    const auto read = [](int x, int y) -> restta::render::Argb {
        return 0x12000007u | (static_cast<uint32_t>(x) << 16) | (static_cast<uint32_t>(y) << 8);
    };
    const std::vector<uint8_t> rgb = restta::app::capture_rgb(4, 3, read);
    REQUIRE(rgb.size() == size_t{4 * 3 * 3});
    CHECK_EQ(rgb[0], uint8_t{0});
    CHECK_EQ(rgb[2], uint8_t{7});
    const size_t px = (2 * 4 + 3) * 3;  // x 3, y 2
    CHECK_EQ(rgb[px], uint8_t{3});
    CHECK_EQ(rgb[px + 1], uint8_t{2});
    CHECK_EQ(rgb[px + 2], uint8_t{7});
    CHECK(restta::app::capture_rgb(0, 3, read).empty());
    CHECK(restta::app::capture_rgb(4, 3, {}).empty());

    CHECK_EQ(restta::app::shot_file_name(60), std::string("restta_shot_60.png"));
    const std::string dir = test::temp_dir("app_shot");
    const std::string path = restta::app::write_shot(dir, 60, restta::app::RgbView{4, 3, rgb});
    REQUIRE(!path.empty());
    const restta::files::FileSystem fs(dir);
    const auto png = fs.read_all("restta_shot_60.png");
    REQUIRE(png.has_value());
    re::Pixels shot;
    REQUIRE(re::decode_png({png->data(), png->size()}, &shot));
    REQUIRE(shot.width == 4);
    REQUIRE(shot.height == 3);
    CHECK_EQ(shot.argb[0], 0xff000007u);
    CHECK_EQ(shot.argb[2 * 4 + 3], 0xff030207u);
    // write_png_file: dieselben Pixel.
    const std::string native = dir + "/native.png";
    REQUIRE(restta::app::write_png_file(native, 4, 3, rgb));
    const auto file = fs.read_all("native.png");
    REQUIRE(file.has_value());
    re::Pixels again;
    REQUIRE(re::decode_png({file->data(), file->size()}, &again));
    CHECK(again.argb == shot.argb);
    // Falsche Größe: nichts geschrieben.
    CHECK(restta::app::write_shot(dir, 61, restta::app::RgbView{5, 3, rgb}).empty());
    CHECK(!fs.exists("restta_shot_61.png"));
}

// Welle 6: --mission, --seed

TEST("app: Startschalter --mission und --seed") {
    CommandLine a = parse({"--mission", "C1M1A", "--seed", "1", "--background"});
    CHECK_EQ(a.mission, std::string("C1M1A"));
    REQUIRE(a.seed.has_value());
    CHECK_EQ(*a.seed, uint32_t{1});
    CHECK(a.background);
    CHECK(a.warnings.empty());

    // Größte Saat (unsigned int von srand) und 0 gehen.
    CommandLine b = parse({"--seed", "4294967295"});
    REQUIRE(b.seed.has_value());
    CHECK_EQ(*b.seed, uint32_t{4294967295u});
    CHECK(parse({"--seed", "0"}).seed.has_value());

    // Fehlerfälle: kein Wert, keine Zahl, negativ, zu groß. Der falsche Wert gehört zum Schalter (kein zweites
    // "Unbekanntes Argument").
    for (const std::string_view bad : {"x", "-1", "4294967296", "1.5", ""}) {
        const CommandLine c = parse({"--seed", bad});
        CHECK(!c.seed.has_value());
        CHECK_EQ(c.warnings.size(), size_t{1});
    }
    const CommandLine d = parse({"--mission"});
    CHECK(d.mission.empty());
    CHECK_EQ(d.warnings.size(), size_t{1});
    const CommandLine e = parse({"--seed"});
    CHECK(!e.seed.has_value());
    CHECK_EQ(e.warnings.size(), size_t{1});
}

TEST("app: --mission über die Leveltabelle, Training aus den Trainingsknöpfen, unbekannt ist ein Fehler") {
    using restta::app::resolve_mission;
    namespace mission = restta::mission;
    const auto levels = mission::level_table();
    const auto training = mission::training_levels();
    REQUIRE(!levels.empty());

    auto a = resolve_mission("C1M1A", levels, training);
    REQUIRE(a.ok());
    REQUIRE(a->level != nullptr);
    CHECK(a->level == &levels[0]);
    CHECK(a->training);

    // Ohne Groß-/Kleinschreibung wie index_by_name_59647c_4f0380, Leerzeichen am Rand zählen nicht.
    auto b = resolve_mission(" c1m2 ", levels, training);
    REQUIRE(b.ok());
    CHECK_EQ(std::string(b->level->name), std::string("C1M2"));
    CHECK(!b->training);

    // Jedes Training der Knöpfe TR_1 bis TR_4 ist Training, jeder andere Level nicht.
    int trainings = 0;
    for (const mission::LevelEntry& e : levels) {
        auto r = resolve_mission(e.name, levels, training);
        REQUIRE(r.ok());
        CHECK(r->level == &e);
        if (r->training) ++trainings;
    }
    CHECK_EQ(trainings, static_cast<int>(training.size()));

    auto c = resolve_mission("C9M9", levels, training);
    CHECK(!c.ok());
    CHECK(c.error().find("C9M9") != std::string::npos);
    CHECK(c.error().find("C1M1A") != std::string::npos);  // nennt die bekannten Namen
    CHECK(!resolve_mission("", levels, training).ok());
    CHECK(!resolve_mission("C1M1A", {}, training).ok());  // ohne Tabelle
}

TEST("app: Saat des Einsatzes aus --seed, sonst aus der Uhrzeit wie srand(time(NULL))") {
    using restta::app::mission_seed;
    const CommandLine with = parse({"--seed", "7"});
    const auto a = mission_seed(with, 1700000000);
    CHECK_EQ(a.seed, uint32_t{7});
    CHECK(a.from_command_line);

    const CommandLine without = parse({});
    const auto b = mission_seed(without, 1700000000);
    CHECK_EQ(b.seed, uint32_t{1700000000u});
    CHECK(!b.from_command_line);
    // time_t über 32 Bit: srand bekommt die unteren 32 Bit.
    const auto c = mission_seed(without, static_cast<std::time_t>(0x100000005LL));
    CHECK_EQ(c.seed, uint32_t{5});
}

TEST("app: --sweep mit und ohne Zahl, falsche Zahl, Zusammenspiel mit --mission (w7-ablauf)") {
    using restta::app::check_sweep;
    using restta::app::kDefaultSweepTicks;
    // Ohne Schalter kein Durchlauf.
    CHECK_EQ(parse({}).sweep, 0);
    CHECK(check_sweep(parse({})).ok());

    // Ohne Zahl: Vorgabe 300 (13.19); ein folgender Schalter bleibt stehen.
    const CommandLine a = parse({"--sweep"});
    CHECK_EQ(a.sweep, kDefaultSweepTicks);
    CHECK_EQ(a.sweep, 300);
    CHECK(a.warnings.empty());
    const CommandLine b = parse({"--sweep", "--background", "nomovies"});
    CHECK_EQ(b.sweep, 300);
    CHECK(b.background);
    CHECK(b.no_movies);
    CHECK(b.warnings.empty());
    const CommandLine b2 = parse({"--sweep", "nomovies"});  // Originalschalter direkt dahinter: kein Wert
    CHECK_EQ(b2.sweep, 300);
    CHECK(b2.no_movies);

    // Mit Zahl.
    const CommandLine c = parse({"--sweep", "50", "--seed", "1"});
    CHECK_EQ(c.sweep, 50);
    REQUIRE(c.seed.has_value());
    CHECK(c.warnings.empty());
    CHECK_EQ(parse({"--sweep", "+7"}).sweep, 7);

    // Falsche Zahl: Warnung, Vorgabe bleibt, der Wert gehört zum Schalter (kein zweites "Unbekanntes Argument").
    for (const std::string_view bad : {"0", "-5", "12x", "1.5", "99999999999"}) {
        CommandLine d = parse({"--sweep", bad});
        CHECK_EQ(d.sweep, 300);
        REQUIRE(d.warnings.size() == 1);
        CHECK(d.warnings[0].find("--sweep") != std::string::npos);
        CHECK(d.warnings[0].find(std::string(bad)) != std::string::npos);
    }
    // Kein Zahlenanfang: das Argument bleibt stehen und ist ein unbekanntes Argument.
    CommandLine e = parse({"--sweep", "abc"});
    CHECK_EQ(e.sweep, 300);
    REQUIRE(e.warnings.size() == 1);
    CHECK(e.warnings[0].find("Unbekanntes Argument") != std::string::npos);

    // Zusammen mit --mission: Fehler (Start scheitert), in beiden Reihenfolgen.
    CHECK(check_sweep(parse({"--sweep"})).ok());
    CHECK(check_sweep(parse({"--mission", "C1M2"})).ok());  // --mission allein betrifft check_sweep nicht
    const auto f = check_sweep(parse({"--sweep", "10", "--mission", "C1M2"}));
    CHECK(!f.ok());
    CHECK(f.error().find("--mission") != std::string::npos);
    CHECK(f.error().find("C1M2") != std::string::npos);
    CHECK(!check_sweep(parse({"--mission", "C1M1A", "--sweep"})).ok());
}

TEST("app: -skipintro schaltet die Intro-Filme ab") {
    CHECK(parse({"-skipintro"}).no_movies);
    CHECK(parse({"-skipintro"}).warnings.empty());
    CHECK(!parse({}).no_movies);
}

TEST("app: Startschalter -autopilot-seed (einfacher und doppelter Strich) wirkt wie --seed") {
    for (const std::string_view name : {"-autopilot-seed", "--autopilot-seed"}) {
        const CommandLine a = parse({"nomovies", name, "7", "--headless"});
        CHECK(a.warnings.empty());
        REQUIRE(a.autopilot_seed.has_value());
        CHECK_EQ(*a.autopilot_seed, uint32_t{7});
        REQUIRE(a.seed.has_value());  // die Saat des Einsatzes und neuer Züge ist dieselbe
        CHECK_EQ(*a.seed, uint32_t{7});
        const auto s = restta::app::mission_seed(a, 1700000000);
        CHECK(s.from_command_line);
        CHECK_EQ(s.seed, uint32_t{7});
    }
    // Größte Saat und 0.
    CHECK_EQ(*parse({"-autopilot-seed", "4294967295"}).seed, uint32_t{4294967295u});
    CHECK_EQ(*parse({"-autopilot-seed", "0"}).seed, uint32_t{0});
    // Ohne den Schalter bleibt --seed wie es war.
    const CommandLine plain = parse({"--seed", "3"});
    CHECK(!plain.autopilot_seed.has_value());
    // Falsche Werte: Warnung, keine Saat, das Argument gehört zum Schalter.
    for (const std::string_view bad : {"x", "-1", "4294967296", "1.5", ""}) {
        const CommandLine c = parse({"-autopilot-seed", bad});
        CHECK(!c.seed.has_value());
        CHECK(!c.autopilot_seed.has_value());
        CHECK_EQ(c.warnings.size(), size_t{1});
    }
    const CommandLine none = parse({"-autopilot-seed"});
    CHECK(!none.seed.has_value());
    CHECK_EQ(none.warnings.size(), size_t{1});
}

TEST("app: -autopilot-seed zusammen mit --seed: --seed geht vor, verschiedene Werte warnen") {
    for (const bool seed_first : {true, false}) {  // die Reihenfolge der Argumente ändert nichts
        const CommandLine same = seed_first ? parse({"--seed", "5", "-autopilot-seed", "5"})
                                            : parse({"-autopilot-seed", "5", "--seed", "5"});
        CHECK(same.warnings.empty());
        CHECK_EQ(*same.seed, uint32_t{5});
        const CommandLine diff = seed_first ? parse({"--seed", "5", "-autopilot-seed", "9"})
                                            : parse({"-autopilot-seed", "9", "--seed", "5"});
        CHECK_EQ(*diff.seed, uint32_t{5});
        CHECK_EQ(*diff.autopilot_seed, uint32_t{9});
        REQUIRE(diff.warnings.size() == 1);
        CHECK(diff.warnings[0].find("überstimmt") != std::string::npos);
    }
}

TEST("app: -autopilot-from and -autopilot-to choose sections of a route") {
    const CommandLine a = parse({"--script", "tests/playthrough", "-autopilot-from", "04", "--autopilot-to", "c1m5"});
    CHECK(a.warnings.empty());
    CHECK_EQ(a.autopilot_from, std::string("04"));
    CHECK_EQ(a.autopilot_to, std::string("c1m5"));
    CHECK_EQ(parse({"--script", "x", "-autopilot-to"}).warnings.size(), size_t{1});
}

TEST("app: -showcase-nomusic turns off music and movies") {
    const CommandLine a = parse({"-showcase-nomusic"});
    CHECK(a.warnings.empty());
    CHECK(a.no_music);
    CHECK(a.no_movies);
    CHECK(!parse({}).no_music);
    CHECK(parse({"-showcase-classicview"}).classic_view);
    CHECK_NEAR(parse({"-showcase-tempo", "2.6"}).record_tempo, 2.6, 1e-9);
    CHECK_NEAR(parse({"-showcase-tempo", "0.5"}).record_tempo, 1.0, 1e-9);
    CHECK_EQ(parse({"-showcase-tempo", "0.5"}).warnings.size(), size_t{1});
}

TEST("app: -showcase-record nimmt unsichtbar in 1920x1080 auf, --res geht vor") {
    const CommandLine a = parse({"-showcase-record", "lauf.mp4"});
    CHECK(a.warnings.empty());
    CHECK_EQ(a.record_video_path, std::string("lauf.mp4"));
    CHECK(a.headless);
    CHECK_EQ(a.res_width.value_or(0), 1920);
    CHECK_EQ(a.res_height.value_or(0), 1080);
    const CommandLine b = parse({"--showcase-record", "lauf.mp4", "--res", "1280x720"});
    CHECK_EQ(b.res_width.value_or(0), 1280);
    CHECK_EQ(b.res_height.value_or(0), 720);
    CHECK(!parse({}).headless);
}

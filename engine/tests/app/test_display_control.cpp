// Entscheidungen der Anzeige ohne Fenster (app/display_control.h, Handbuch 22 Pflichtfälle 5 und 10). Die Klasse am
// unsichtbaren Fenster (Modi, Alt+Enter, Nachrichten) prüft restta_platformtest.
#include "test.h"

#include "app/background.h"
#include "app/display_control.h"
#include "input/input_frame.h"

#include <cstdlib>
#include <string>

using namespace restta;
using app::CaptureArm;
using config::BorderStyle;
using config::ScreenMode;
using platform::WindowMode;

namespace {

platform::Event mouse_down(int x, int y, uint8_t button = platform::MouseLeft) {
    platform::Event e;
    e.type = platform::EventType::MouseDown;
    e.x = x;
    e.y = y;
    e.button = button;
    return e;
}

platform::Event of(platform::EventType type) {
    platform::Event e;
    e.type = type;
    return e;
}

}  // namespace

TEST("app: Anzeige: Startschalter gehen für den Lauf vor restta.ini") {
    config::DisplaySettings d;
    d.width = 800;
    d.height = 600;
    d.mode = ScreenMode::Borderless;
    app::CommandLine cl;
    config::DisplaySettings e = app::effective_display(d, cl);
    CHECK(e.mode == ScreenMode::Borderless);
    CHECK_EQ(e.width, 800);
    CHECK(e.integer_scale);
    CHECK(e.borders == BorderStyle::Blur);
    CHECK(e.mouse_capture);

    cl.mode = ScreenMode::Window;
    cl.res_width = 1280;
    cl.res_height = 960;
    cl.integer_scale = false;
    cl.borders = BorderStyle::Black;
    cl.mouse_capture = false;
    e = app::effective_display(d, cl);
    CHECK(e.mode == ScreenMode::Window);
    CHECK_EQ(e.width, 1280);
    CHECK_EQ(e.height, 960);
    CHECK(!e.integer_scale);
    CHECK(e.borders == BorderStyle::Black);
    CHECK(!e.mouse_capture);
    CHECK_EQ(d.width, 800);  // die Einstellung selbst bleibt

    const render::DisplayOptions o = app::render_options(e);
    CHECK(!o.integer_scale);
    CHECK(o.borders == render::Borders::Black);
    CHECK(app::render_options(config::DisplaySettings{}) ==
          (render::DisplayOptions{true, 0.0f, render::Borders::Blur}));
}

// Hintergrundbetrieb als benannte Werte statt bool-Literal am Aufruf (tools/sauber.py)
static constexpr bool kVisible = false;
static constexpr bool kBackground = true;
// Die übrigen Eingänge von CaptureArm::update ebenso.
static constexpr bool kAllowed = true;
static constexpr bool kForbidden = false;
static constexpr bool kPlaying = true;
static constexpr bool kInMenu = false;
static constexpr bool kFullscreen = true;
static constexpr bool kForeground = true;
static constexpr bool kNotForeground = false;
static constexpr bool kMinimized = true;
static constexpr bool kNotMinimized = false;

TEST("app: Startfenster ohne eigene Größe: größtes Vielfaches von 640x480, --res und eigene Größe gewinnen") {
    config::DisplaySettings d;  // Vorgabe 640x480
    app::CommandLine cl;
    const auto size = app::auto_start_size(d, cl, kVisible, 2);
    REQUIRE(size.has_value());
    CHECK_EQ(size->first, 1280);
    CHECK_EQ(size->second, 960);
    CHECK(!app::auto_start_size(d, cl, kVisible, 1).has_value());     // passt nur einfach: wie eingestellt
    CHECK(!app::auto_start_size(d, cl, kBackground, 2).has_value());  // Hintergrund
    cl.res_width = 640;
    cl.res_height = 480;
    CHECK(!app::auto_start_size(d, cl, kVisible, 2).has_value());  // --res gewinnt, auch 640x480
    cl.res_width.reset();
    cl.res_height.reset();
    d.width = 800;
    d.height = 600;
    CHECK(!app::auto_start_size(d, cl, kVisible, 2).has_value());  // eigene Größe in restta.ini
    d = config::DisplaySettings{};
    cl.headless = true;
    CHECK(!app::auto_start_size(d, cl, kVisible, 2).has_value());
    cl.headless = false;
    cl.showcase = true;
    CHECK(!app::auto_start_size(d, cl, kVisible, 2).has_value());
    cl.showcase = false;
    cl.record_path = "x.rinp";
    CHECK(!app::auto_start_size(d, cl, kVisible, 2).has_value());  // Aufzeichnungen bleiben gleich
}

TEST("app: Fenstermodus beim Start: --mode vor --fullscreen vor Mode, im Hintergrund immer Fenster") {
    config::DisplaySettings d;
    app::CommandLine cl;
    CHECK(app::start_window_mode(d, cl, kVisible) == WindowMode::Windowed);
    d.mode = ScreenMode::Borderless;
    CHECK(app::start_window_mode(d, cl, kVisible) == WindowMode::Borderless);
    cl.fullscreen = true;
    CHECK(app::start_window_mode(d, cl, kVisible) == WindowMode::Fullscreen);
    cl.mode = ScreenMode::Window;
    CHECK(app::start_window_mode(d, cl, kVisible) == WindowMode::Windowed);
    cl.mode = ScreenMode::Fullscreen;
    CHECK(app::start_window_mode(d, cl, kVisible) == WindowMode::Fullscreen);
    CHECK(app::start_window_mode(d, cl, kBackground) == WindowMode::Windowed);
}

TEST("app: no vsync in a background run") {
    config::DisplaySettings d;
    d.vsync = true;
    app::CommandLine cl;
    CHECK(app::start_vsync(d, cl, kVisible));
    CHECK(!app::start_vsync(d, cl, kBackground));
    d.vsync = false;
    CHECK(!app::start_vsync(d, cl, kVisible));
    d.vsync = true;
    cl.no_vsync = true;
    CHECK(!app::start_vsync(d, cl, kVisible));
    cl.no_vsync = false;
    cl.speed = 4;
    CHECK(!app::start_vsync(d, cl, kVisible));
    cl.speed = std::nullopt;
    cl.headless = true;
    CHECK(!app::start_vsync(d, cl, kVisible));
}

TEST("app: Fenster eines Laufs: Größe, Hintergrund ohne Aktivierung, kopflos unsichtbar") {
    config::DisplaySettings d;
    d.mode = ScreenMode::Fullscreen;
    app::CommandLine cl;
    platform::WindowConfig wc = app::start_window_config(d, cl, kVisible);
    CHECK_EQ(wc.width, 640);
    CHECK_EQ(wc.height, 480);
    CHECK(!wc.fullscreen);  // den Modus stellt DisplayControl ein
    CHECK(wc.activate);
    CHECK(wc.visible);
    cl.res_width = 1920;
    cl.res_height = 1080;
    cl.headless = true;
    wc = app::start_window_config(d, cl, kBackground);
    CHECK_EQ(wc.width, 1920);
    CHECK_EQ(wc.height, 1080);
    CHECK(!wc.activate);
    CHECK(!wc.visible);
}

TEST("app: Alt+Enter wechselt zwischen Fenster und FullscreenMode") {
    CHECK(app::toggled_mode(WindowMode::Windowed, ScreenMode::Borderless) == ScreenMode::Borderless);
    CHECK(app::toggled_mode(WindowMode::Windowed, ScreenMode::Fullscreen) == ScreenMode::Fullscreen);
    CHECK(app::toggled_mode(WindowMode::Windowed, ScreenMode::Window) == ScreenMode::Borderless);
    CHECK(app::toggled_mode(WindowMode::Borderless, ScreenMode::Fullscreen) == ScreenMode::Window);
    CHECK(app::toggled_mode(WindowMode::Fullscreen, ScreenMode::Borderless) == ScreenMode::Window);
}

TEST("app: Mausfang nur, wenn alles ja sagt (alle 64 Kombinationen)") {
    int wanted = 0;
    for (int bits = 0; bits < 64; ++bits) {
        const bool allowed = bits & 1, playing = bits & 2, armed = bits & 4, foreground = bits & 8;
        const bool minimized = bits & 16, background = bits & 32;
        const bool got = app::mouse_capture_wanted({allowed, playing, armed, foreground, minimized, background});
        CHECK_EQ(got, allowed && playing && armed && foreground && !minimized && !background);
        wanted += got;
    }
    CHECK_EQ(wanted, 1);
}

TEST("app: Mausfang: erst nach Klick ins Bild scharf, frei bei Fokusverlust und im Menü") {
    const render::DisplayRect image{160, 0, 960, 720};
    CaptureArm arm;
    const auto step = [&](bool playing, bool fullscreen = false) {
        return arm.update({kAllowed, playing, fullscreen, kForeground, kNotMinimized, kVisible});
    };
    CHECK(!step(true));                        // Titelleiste bleibt greifbar
    arm.on_event(mouse_down(20, 100), image);  // Klick auf den Rand
    CHECK(!step(true));
    arm.on_event(mouse_down(500, 100, platform::MouseMiddle), image);
    CHECK(!step(true));
    arm.on_event(mouse_down(160, 0), image);  // linke obere Ecke des Bildes
    CHECK(step(true));
    // Fokusverlust (Alt+Tab, Minimieren, Fenster ziehen) entschärft, nicht nur löst.
    arm.on_event(of(platform::EventType::FocusLost), image);
    CHECK(!step(true));
    arm.on_event(of(platform::EventType::FocusGained), image);
    CHECK(!step(true));
    arm.on_event(mouse_down(500, 100, platform::MouseRight), image);
    CHECK(step(true));
    // Menü oder Pause: frei und entschärft; die Rückkehr braucht wieder einen Klick.
    CHECK(!step(false));
    CHECK(!arm.armed());
    CHECK(!step(true));
    // Ein Klick im Menü ("Weiter", "Launch") schärft für den Einsatz.
    CHECK(!step(false));
    arm.on_event(mouse_down(500, 100), image);
    CHECK(!step(false));  // im Menü kein Fang
    CHECK(step(true));
    // Vollbild: ohne Klick.
    CaptureArm full;
    CHECK(full.update({kAllowed, kPlaying, kFullscreen, kForeground, kNotMinimized, kVisible}));
    CHECK(!full.update({kAllowed, kInMenu, kFullscreen, kForeground, kNotMinimized, kVisible}));
    // Nie im Hintergrund, nie ohne Erlaubnis, nie ohne Vordergrund oder minimiert.
    CHECK(!full.update({kAllowed, kPlaying, kFullscreen, kForeground, kNotMinimized, kBackground}));
    CHECK(!full.update({kForbidden, kPlaying, kFullscreen, kForeground, kNotMinimized, kVisible}));
    CHECK(!full.update({kAllowed, kPlaying, kFullscreen, kNotForeground, kNotMinimized, kVisible}));
    CHECK(!full.update({kAllowed, kPlaying, kFullscreen, kForeground, kMinimized, kVisible}));
}

TEST("app: Fangrechteck ist das Bild im Fensterinhalt") {
    const auto a = app::capture_rect(render::DisplayRect{160, 0, 960, 720}, 1280, 720);
    REQUIRE(a.has_value());
    CHECK((*a == std::array<int, 4>{160, 0, 960, 720}));
    const auto b = app::capture_rect(render::DisplayRect{160, -30, 1280, 960}, 1600, 900);  // aufgerundet
    REQUIRE(b.has_value());
    CHECK((*b == std::array<int, 4>{160, 0, 1280, 900}));
    CHECK(!app::capture_rect(render::DisplayRect{}, 640, 480).has_value());
    CHECK(!app::capture_rect(render::DisplayRect{0, 0, 640, 480}, 0, 0).has_value());
}

namespace {
// Mouse in the menu: window point (WM_MOUSEMOVE) in, game cursor out, with the picture at image in a w x h window.
class MenuMouse {
public:
    MenuMouse(const render::DisplayRect& image, int w, int h) {
        sampler_.set_cursor_area(input::Rect{0, 0, 640, 480});
        const input::Rect view{image.x, image.y, image.width, image.height};
        sampler_.set_view(w, h, &view);
    }
    input::MouseFrame operator()(int x, int y) {
        platform::Event e;
        e.type = platform::EventType::MouseMove;
        e.x = x;
        e.y = y;
        sampler_.on_event(e);
        return sampler_.end_tick(0.05).mouse();
    }

private:
    input::InputSampler sampler_;
};
}  // namespace

// RST-3788: bei 3440x1440 blieb der Mauszeiger im Menü nach einem Teil der Fläche hängen. Die ganze Kette vom
// Fensterpunkt (WM_MOUSEMOVE) bis zum Spielcursor: Im Fangrechteck ist jede Ecke des Menüs erreichbar.
TEST("app: Maus erreicht das ganze Menü in Fenster, randlos und Vollbild") {
    const std::pair<int, int> windows[] = {
        {640, 480},   {1280, 960},  {1000, 800},                 // Fenster
        {1920, 1080}, {2560, 1080}, {3440, 1440}, {1080, 1920},  // randlos und Vollbild (Bildschirmgröße)
    };
    for (const auto& [w, h] : windows) {
        for (const bool integer_scale : {false, true}) {
            render::DisplayOptions options;
            options.integer_scale = integer_scale;
            const render::DisplayRect image =
                render::image_rect(render::PixelSize{w, h}, render::PixelSize{640, 480}, options);
            const auto clip = app::capture_rect(image, w, h);
            CHECK(clip.has_value());
            if (!clip) continue;
            MenuMouse at(image, w, h);
            const auto [cx, cy, cw, ch] = *clip;
            CHECK_EQ(at(cx, cy).x, 0);
            CHECK_EQ(at(cx, cy).y, 0);
            CHECK_EQ(at(cx + cw - 1, cy + ch - 1).x, 639);
            CHECK_EQ(at(cx + cw - 1, cy + ch - 1).y, 479);
            CHECK(std::abs(at(cx + cw / 2, cy + ch / 2).x - 320) <= 1);
            CHECK(std::abs(at(cx + cw / 2, cy + ch / 2).y - 240) <= 1);
            CHECK_EQ(at(w - 1, h - 1).x, 639);  // auf dem Rand: am Rand des Menüs, nicht darüber
            CHECK_EQ(at(0, 0).y, 0);
        }
    }
}

// RST-5601: a click hits the logical pixel that is drawn under it. The picture covers logical pixel v from v * scale to
// (v + 1) * scale and OpenGL samples at window pixel centres, so the reference is the centre x + 0.5.
TEST("app: click hits the pixel shown, whole window at whole and fractional scales") {
    const std::pair<int, int> windows[] = {
        {640, 480}, {800, 600}, {960, 720}, {1000, 800}, {1280, 720}, {1280, 960}, {1920, 1080}, {500, 400},
    };
    for (const auto& [w, h] : windows) {
        render::Display display;
        display.set_window_size(w, h);
        const render::DisplayRect image = display.viewport();
        MenuMouse at(image, w, h);
        // Integer reference: v is shown at x when v * size <= (x + 0.5) * logical < (v + 1) * size.
        const auto shown = [](int v, int offset, int size, int logical) {
            const int centre = (2 * offset + 1) * logical;
            return 2 * v * size <= centre && centre < 2 * (v + 1) * size;
        };
        int wrong = 0;
        for (int x = image.x; x < image.x + image.width; ++x)
            if (!shown(at(x, image.y).x, x - image.x, image.width, 640)) ++wrong;
        for (int y = image.y; y < image.y + image.height; ++y)
            if (!shown(at(image.x, y).y, y - image.y, image.height, 480)) ++wrong;
        CHECK_EQ(wrong, 0);
    }
}

TEST("app: Ausgabe des Befehls display") {
    app::DisplayReport r;
    r.window_width = 1920;
    r.window_height = 1080;
    r.logical_width = 640;
    r.logical_height = 480;
    r.image = {320, 60, 1280, 960};
    r.capture_allowed = true;
    r.capture_armed = true;
    debug::Output out;
    app::print_display_report(r, out);
    REQUIRE(out.lines().size() == 9u);
    CHECK_EQ(out.lines()[0], std::string("modus: fenster"));
    CHECK_EQ(out.lines()[1], std::string("fenster: 1920x1080"));
    CHECK_EQ(out.lines()[2], std::string("logisch: 640x480"));
    CHECK_EQ(out.lines()[3], std::string("faktor: 2.000"));
    CHECK_EQ(out.lines()[4], std::string("bild: 320,60 1280x960"));
    CHECK_EQ(out.lines()[5], std::string("ganzzahlig: ja"));
    CHECK_EQ(out.lines()[7], std::string("ränder: unscharf"));
    CHECK_EQ(out.lines()[8], std::string("fang: erlaubt ja, scharf ja, aktiv nein"));
    // Ohne Anzeige keine logische Größe; Bild über das ganze Fenster hat keine Ränder.
    r.logical_width = 0;
    r.mode = WindowMode::Borderless;
    r.image = {0, 0, 1920, 1080};
    out.clear();
    app::print_display_report(r, out);
    REQUIRE(out.lines().size() == 7u);
    CHECK_EQ(out.lines()[0], std::string("modus: randlos"));
    CHECK_EQ(out.lines()[5], std::string("ränder: keine"));
}

TEST("app: Hintergrundmodus über RESTTA_BACKGROUND (Pflichtfall 10, Teil ohne Fenster)") {
    const char* before_value = std::getenv(app::kBackgroundEnv);
    const std::string before = before_value ? before_value : "";
    REQUIRE(platform::set_env(app::kBackgroundEnv, "1"));
    CHECK(app::background_mode());
    CHECK(app::start_window_mode(config::DisplaySettings{}, app::CommandLine{}, app::background_mode()) ==
          WindowMode::Windowed);
    REQUIRE(platform::set_env(app::kBackgroundEnv, "0"));
    CHECK(!app::background_mode());
    REQUIRE(platform::set_env(app::kBackgroundEnv, before.c_str()));
}
